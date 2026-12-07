#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

struct DeathwarderPetControlTag
{
    using Type = bool Unit::*;
    friend Type Access(DeathwarderPetControlTag);
};
template struct FixtureAccess<DeathwarderPetControlTag, &Unit::m_ControlledByPlayer>;

namespace
{
constexpr uint32 BrokenIsles = 1220, SlaveEnclave = 8096, Deathwarder = 125951, Curio = 141708;
constexpr uint32 Echoes = 39576, EarlierDeathwarder = 104733;
constexpr ObjectGuid::LowType Spawn = 25310150;
Position const Ledge{3034.6f, 4220.64f, 657.262f, 0.49f};

void Greet(NativePlayer& player, Creature const& rare)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = rare.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckRare(uint8 race, bool guardian = false)
{
    Map map(BrokenIsles, 500 + race + guardian * 20, 0, DIFFICULTY_NONE);
    map.LoadGrid(Ledge.GetPositionX(), Ledge.GetPositionY());
    auto* const rare = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, Deathwarder, Spawn));
    Require(rare && rare->GetDBTableGUIDLow() == Spawn && rare->GetAreaId() == SlaveEnclave && rare->IsAlive(),
        "Obsidian Deathwarder did not load at the reconstructed Slave Enclave floor");
    auto const floor = map.GetHeight(rare->GetPositionX(), rare->GetPositionY(), rare->GetPositionZ() + 0.5f, true, 3.0f);
    Require(std::abs(floor - rare->GetPositionZ()) < 0.75f && rare->getLevel() == 110 && rare->GetMaxHealth() > 1,
        "The rare has invalid floor placement or level-110 health");

    WorldSession session(0, "Obsidian Deathwarder fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 101, {3034.6f, 4222.1f, 657.2f, 0.0f});
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
    player.setFactionForRace(race);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.SetQuestStatus(Echoes, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, Echoes);
    auto peaceful = [&]
    {
        return !player.IsValidAttackTarget(rare) && rare->GetReactState() == REACT_PASSIVE &&
            rare->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    };
    Require(peaceful(), "The rare started hostile before the challenge");

    auto const approach = player.GetPosition();
    map.PlayerRelocation(&player, approach.GetPositionX() + 20.0f, approach.GetPositionY(), approach.GetPositionZ(), 0.0f);
    Greet(player, *rare);
    Require(!rare->isInCombat() && !player.IsValidAttackTarget(rare), "A distant greeting started the encounter");
    map.PlayerRelocation(&player, approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), 0.0f);
    Greet(player, *rare);
    Require(rare->getVictim() == &player && player.IsValidAttackTarget(rare) &&
        !rare->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP), "A real greeting did not start combat with the challenger");
    Greet(player, *rare);
    Require(rare->getVictim() == &player && !peaceful(), "Repeated greeting changed the active encounter");

    bool castSlagBolt = false;
    for (uint32 step = 0; step < 100; ++step)
    {
        player.Unit::Update(50);
        rare->Update(50);
        if (auto* const spell = rare->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            castSlagBolt |= spell->GetSpellInfo()->Id == 207315;
    }
    Require(castSlagBolt, "The rare did not try its native Slag Bolt in combat");

    if (guardian)
    {
        rare->AI()->EnterEvadeMode();
        for (uint32 step = 0; step < 100 && !peaceful(); ++step)
            rare->Update(50);
        Require(peaceful() && !rare->isInCombat(), "After evade the rare did not return to its initial state");
        Greet(player, *rare);
        Require(rare->getVictim() == &player && !peaceful(), "A second attempt could not start after evade");
        DungeonGuardian helper(player, map);
        helper.*Access(DeathwarderPetControlTag{}) = true;
        helper.DealDamage(rare, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else if (race == RACE_ORC)
    {
        DungeonPet pet(player, map);
        pet.*Access(DeathwarderPetControlTag{}) = true;
        pet.DealDamage(rare, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!rare->IsAlive(), "The pet's last hit did not kill the rare");
    }
    else
        player.DealDamage(rare, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!rare->IsAlive() && !player.GetQuestObjectiveData(Echoes, EarlierDeathwarder),
        "The level-110 rare incorrectly credited the earlier quest objective");
    auto const hasCurio = [](Loot const& loot)
    {
        return std::any_of(loot.items.begin(), loot.items.end(), [](LootItem const& item) { return item.item.ItemID == Curio; });
    };
    auto const personal = player.personalLoot.find(rare->GetGUID());
    if (!hasCurio(rare->loot) && (personal == player.personalLoot.end() || !hasCurio(personal->second)))
        std::cerr << "Curio diagnostic: quest=" << rare->GetTrackingQuestID() << " personal=" << rare->IsPersonal()
            << " rareZone=" << rare->GetCurrentZoneID() << " playerZone=" << player.GetCurrentZoneID()
            << " owner=" << rare->hasLootRecipient() << " damage=" << rare->IsDamageEnoughForLootingAndReward() << '\n';
    Require(hasCurio(rare->loot) || (personal != player.personalLoot.end() && hasCurio(personal->second)),
        "The restored rare did not generate Curio of Neltharion on death");
    player.RemoveActiveQuest(Echoes);
    session.SetPlayer(nullptr);
    std::cout << "PASS placed Deathwarder greeting, combat, Curio and separate bonus objective, "
        << (guardian ? "guardian after evade" : race == RACE_ORC ? "Horde pet" : "Alliance player") << '\n';
}

void LoadEchoesQuest()
{
    auto query = WorldDatabase.Query(
#include "NativeDeathwarderQuest.inc"
    );
    Require(query && query->GetRowCount() == 1, "The original Echoes quest row is missing");
    auto quest = new Quest(query->Fetch());
    Require(quest->GetQuestId() == Echoes, "The native fixture loaded the wrong quest");
    auto objectives = WorldDatabase.PQuery(
        "SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", Echoes);
    Require(bool(objectives), "The original Echoes objectives are missing");
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(44747);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    indexed[Echoes] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(Echoes, quest);
}

void CheckPlacement()
{
    if (std::getenv("DEATHWARDER_BASELINE"))
    {
        auto counts = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM creature_template WHERE entry=125951), "
            "(SELECT COUNT(*) FROM creature WHERE id=125951)");
        Require(counts && !counts->Fetch()[0].GetUInt64() && !counts->Fetch()[1].GetUInt64(),
            "The original data unexpectedly defines or places the rare");
        std::cout << "EXPECTED COUNTERFACTUAL the native cave lacks the Deathwarder placement\n";
        return;
    }

    sObjectMgr->LoadItemTemplates();
    LoadEchoesQuest();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE id=125951");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=125951");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=125951");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=125951");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    sObjectMgr->LoadCreatures();
    LootIdSet loaded;
    Require(LootTemplates_Creature.LoadAndCollectLootIds(loaded) > 0, "The stored Deathwarder loot template was missing");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, Spawn + 1);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{BrokenIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{BrokenIsles, {}}});
    CheckRare(RACE_HUMAN);
    CheckRare(RACE_ORC);
    CheckRare(RACE_HUMAN, true);
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        CheckPlacement();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; result = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return result;
}
