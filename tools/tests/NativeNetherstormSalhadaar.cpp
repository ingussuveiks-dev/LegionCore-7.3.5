#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

#include "NetherstormSalhadaar.h"

void AddSC_netherstorm();

namespace
{
using NetherstormSalhadaar::Disruptor;
using NetherstormSalhadaar::DisruptorObject;
using NetherstormSalhadaar::PlaceDisruptor;
constexpr uint32 King = 20454, Conduit = 20769, Mirror = 21425;
constexpr uint32 KingSpawn = 26090;
constexpr std::array<uint32, 3> ConduitSpawns{260451, 260452, 260453};
constexpr std::array<uint32, 3> FocusSpawns{42786, 42785, 42787};
constexpr uint32 EncounterQuest = NetherstormSalhadaar::Quest;
constexpr uint32 Ameer = 20482, AmeerSpawn = 26133, Predecessor = 10406;

void LoadEncounter(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10339,10384,10385,10405,10406,10408,30052)";
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("creature", "guid IN(26090,260451,260452,260453,26133)");
    ShadowQuestLootTable("creature_template", "entry IN(20454,20769,21425,20482,20802)");
    ShadowQuestLootTable("creature_template_addon", "entry IN(20454,20769,21425,20482)");
    ShadowQuestLootTable("creature_text", "CreatureID=20454");
    ShadowQuestLootTable("creature_loot_template", "Entry=20454");
    ShadowQuestLootTable("gameobject_template", "entry IN(184561,300097)");
    ShadowQuestLootTable("gameobject", "guid IN(42785,42786,42787)");
    ShadowQuestLootTable("spell_script_names", "spell_id IN(34520,35683)");
    ShadowQuestLootTable("smart_scripts", "(source_type=0 AND entryorguid IN(20454,20769,21425,-26090,-260451,-260452,-260453))"
        " OR (source_type=1 AND entryorguid=184561) OR (source_type=9 AND entryorguid=2045400)");
    ShadowQuestLootTable("conditions", "(SourceTypeOrReferenceId=13 AND SourceEntry IN(35515,35683))"
        " OR (SourceTypeOrReferenceId=22 AND SourceEntry=20454)");
    if (migration)
    {
        // The fixture snapshot predates these neighboring registrations in AddSC_netherstorm.
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_protectorate_demolitionist' WHERE entry=20802 AND ScriptName=''");
        WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES(34520,'spell_elemental_power_extractor')");
        ApplyQuestLootMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    sCreatureTextMgr->LoadCreatureTexts();
    sScriptDataStore->LoadSpellScriptNames();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration)
    {
        Require(sObjectMgr->GetScriptId("npc_nexus_king_salhadaar") &&
            sObjectMgr->GetScriptId("go_protectorate_disruptor") &&
            sObjectMgr->GetScriptId("spell_protectorate_disruptor"),
            "The tested migration must bind all three real script names");
        AddSC_netherstorm();
    }
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    Require(sSpellMgr->GetSpellInfo(PlaceDisruptor)->CastingReq.RequiresSpellFocus == 1418,
        "The original Disruptor must still require the local power-conduit focus");
}

void MoveToConduit(LootPlayer& player, Creature const& conduit)
{
    // Keep the caster beside the actual stationary Ball rather than inside its center.
    player.GetMap()->PlayerRelocation(&player, conduit.GetPositionX() + 2.0f,
        conduit.GetPositionY(), conduit.GetPositionZ(), conduit.GetOrientation());
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

GameObject* Place(LootPlayer& player, Creature const& conduit, bool eligible, bool withItem = true)
{
    MoveToConduit(player, conduit);
    auto* item = withItem ? player.GetItemByEntry(Disruptor) : nullptr;
    SpellCastTargets targets;
    targets.SetCaster(&player);
    auto const result = player.CastSpell(targets, sSpellMgr->GetSpellInfo(PlaceDisruptor),
        nullptr, TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DONT_REPORT_CAST_ERROR), item);
    if ((result == SPELL_CAST_OK) != eligible)
    {
        auto* king = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, King, KingSpawn));
        throw std::runtime_error("Unexpected Disruptor cast result " + std::to_string(result) +
            " at conduit " + std::to_string(conduit.GetDBTableGUIDLow()) +
            ", expected success=" + std::to_string(eligible) + ", item=" + std::to_string(bool(item)) +
            ", player=" + std::to_string(player.GetGUIDLow()) + ", quest=" + std::to_string(player.GetQuestStatus(EncounterQuest)) +
            ", in world=" + std::to_string(player.IsInWorld()) + ", alive=" + std::to_string(player.IsAlive()) +
            ", teleport=" + std::to_string(player.IsBeingTeleported()) + ", Ball=" + std::to_string(conduit.IsAlive()) +
            ", Ball LOS=" + std::to_string(player.IsWithinLOSInMap(&conduit)) +
            ", Ball phase=" + std::to_string(player.InSamePhase(&conduit)) +
            ", king phase=" + std::to_string(king && player.InSamePhase(king)) +
            ", instance=" + std::to_string(player.GetInstanceId()));
    }
    if (!eligible)
        return nullptr;

    Tick(player, 500);
    std::list<GameObject*> objects;
    player.GetGameObjectListWithEntryInGrid(objects, DisruptorObject, 5.0f);
    for (GameObject* object : objects)
        if (object->GetSummonerGUID() == player.GetGUID() && object->GetSpellId() == PlaceDisruptor)
            return object;
    throw std::runtime_error("Successful cast did not publish its actual owned Disruptor");
}

bool Closed(Creature const& king)
{
    return king.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && king.getFaction() == 35;
}

void AcceptDisruptor(LootPlayer& player, Creature& giver)
{
    MovePlayer(player, giver);
    Accept(player, giver, EncounterQuest);
    Require(player.GetQuestStatus(EncounterQuest) == QUEST_STATUS_INCOMPLETE &&
        player.GetItemCount(Disruptor) == 1, "The actual acceptance must supply the original item");
}

void CheckEncounter(bool baseline, bool petFinisher)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, Ameer, AmeerSpawn);
    auto& king = PlacedCreature(map, King, KingSpawn);
    std::array<Creature*, 3> conduits;
    for (std::size_t index = 0; index < conduits.size(); ++index)
    {
        conduits[index] = &PlacedCreature(map, Conduit, ConduitSpawns[index]);
        Require(PlacedObject(map, FocusSpawns[index]).GetEntry() == 300097,
            "The original encounter needs a real spell-focus spawn at each Ball");
    }

    Group group;
    uint32 const seed = petFinisher ? 10408010 : 10408000;
    LootPlayer owner(Session(), map, seed + 1, giver.GetPosition());
    LootPlayer member(Session(), map, seed + 2, giver.GetPosition());
    LootPlayer visitor(Session(), map, seed + 3, giver.GetPosition());
    for (auto* player : {&owner, &member, &visitor})
    {
        InitializePlayer(*player, petFinisher ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(70);
        player->SetMaxHealth(100000);
        player->SetHealth(100000);
        Accept(*player, giver, EncounterQuest);
        Require(player->GetQuestStatus(EncounterQuest) == QUEST_STATUS_NONE, "The original escort reward must gate admission");
        player->SetRewardedQuest(Predecessor);
    }
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(seed, 0);
    for (LootPlayer* player : {&owner, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        player->SetGroup(&group, 0);
    }
    struct GroupCleanup
    {
        LootPlayer& Owner;
        LootPlayer& Member;
        ~GroupCleanup()
        {
            Owner.SetGroup(nullptr);
            Member.SetGroup(nullptr);
        }
    } groupCleanup{owner, member};

    AcceptDisruptor(owner, giver);
    MoveToConduit(owner, *conduits.front());
    if (baseline)
    {
        // Execute the current ad hoc Disruptor action on the three original spawns.
        for (Creature* conduit : conduits)
        {
            GameObject* object = Place(owner, *conduit, true);
            for (unsigned tick = 0; tick < 25 && conduit->IsAlive(); ++tick)
                object->Update(100);
            Require(!conduit->IsAlive(), "The baseline Disruptor must terminate an original conduit");
            object->Delete();
            map.RemoveAllObjectsInRemoveList();
        }
        for (uint32 elapsed = 0; elapsed < 20000; elapsed += 100)
            king.Update(100);
        Require(king.getFaction() == 35 && !king.HasAura(45537), "The original timer must stall despite three disabled conduits");
        std::cout << "COUNTERFACTUAL original Salhadaar stays neutral after three authentic Disruptors clear the conduits\n";
        return;
    }

    king.AI()->UpdateAI(100);
    Require(Closed(king), "The repaired boss must start protected before any visual aura");
    MovePlayer(owner, king);
    Require(!owner.IsValidAttackTarget(&king), "An early player attack cannot bypass the actual barrier");
    MoveToConduit(owner, *conduits[0]);
    Place(owner, *conduits[0], false, false);
    Place(visitor, *conduits[0], false);
    GameObject* abandoned = Place(owner, *conduits[0], true);
    Abandon(owner, EncounterQuest);
    abandoned->Update(100);
    map.RemoveAllObjectsInRemoveList();
    Require(conduits[0]->IsAlive(), "An abandoned cast's already-published object must not destroy a conduit");
    AcceptDisruptor(owner, giver);
    AcceptDisruptor(member, giver);
    AcceptDisruptor(visitor, giver);

    auto fire = [&](LootPlayer& player, Creature& conduit)
    {
        GameObject* object = Place(player, conduit, true);
        object->Update(100);
        Require(!conduit.IsAlive(), "A successfully published object must extinguish its exact Ball");
        object->Update(100);
        object->Delete();
        map.RemoveAllObjectsInRemoveList();
    };

    fire(owner, *conduits[0]);
    Require(Closed(king), "The first conduit must not open the encounter");
    Place(owner, *conduits[0], false);
    Place(visitor, *conduits[1], false);
    fire(member, *conduits[1]);
    Require(Closed(king), "Two distinct conduits must leave the boss protected");

    king.AI()->UpdateAI(121000);
    king.AI()->UpdateAI(100);
    Require(Closed(king) && conduits[0]->IsAlive() && conduits[1]->IsAlive(), "An unfinished attempt must expire and restore its conduits");
    fire(member, *conduits[2]);
    fire(owner, *conduits[0]);
    fire(owner, *conduits[1]);
    Require(!Closed(king) && king.getFaction() == 1796, "Three actual conduits must open the original boss");
    MovePlayer(owner, king);
    MovePlayer(member, king);
    MovePlayer(visitor, king);
    king.AI()->EnterEvadeMode();
    for (unsigned tick = 0; tick < 100 && king.IsInEvadeMode(); ++tick)
    {
        king.Update(100);
        (map.*Access(ManaforgeMoveQueueTag{}))();
    }
    king.AI()->UpdateAI(100);
    Require(Closed(king) && std::all_of(conduits.begin(), conduits.end(),
        [](Creature* conduit) { return conduit->IsAlive(); }), "Native evade must restore all three conduits");

    for (auto* conduit : conduits)
        fire(owner, *conduit);
    for (auto* player : {&owner, &member, &visitor})
        MovePlayer(*player, king);
    Require(king.IsAlive() && owner.IsValidAttackTarget(&king), "A new three-conduit attempt must admit the actual fight");
    if (!petFinisher)
    {
        auto const damage = uint32(std::ceil(double(king.GetHealth(&owner)) * 0.8 *
            std::max(1.0f, king.GetHealthMultiplierForTarget(&owner))));
        owner.DealDamage(&king, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(king.IsAlive() && king.HealthBelowPct(25), "The real hit must reach the mirror phase without killing the king");
        for (unsigned tick = 0; tick < 70; ++tick)
        {
            king.Update(100);
            Tick(owner, 100);
        }
        std::list<Creature*> mirrors;
        king.GetCreatureListWithEntryInGrid(mirrors, Mirror, 30.0f);
        Require(mirrors.size() == 2, "Both native Mirror Image spells must publish their real summons");
        for (Creature* mirror : mirrors)
            Require(mirror->ToTempSummon() && mirror->ToTempSummon()->GetSummonerGUID() == king.GetGUID() &&
                mirror->getVictim() == &owner, "Both mirrors must belong to this king and fight his victim");
    }
    if (petFinisher)
    {
        ResearchPet pet(owner, map);
        pet.setFaction(owner.getFaction());
        Defeat(king, owner, pet);
    }
    else
        Defeat(king, owner, owner);
    Tick(member, 500);
    map.RemoveAllObjectsInRemoveList();
    std::list<Creature*> surviving;
    owner.GetCreatureListWithEntryInGrid(surviving, Mirror, 45.0f);
    std::cout << "Death state: owner=" << owner.GetQuestStatus(EncounterQuest)
        << " member=" << member.GetQuestStatus(EncounterQuest) << " visitor=" << visitor.GetQuestStatus(EncounterQuest)
        << " remaining mirrors=" << surviving.size() << '\n';
    Require(surviving.empty() && owner.GetQuestStatus(EncounterQuest) == QUEST_STATUS_COMPLETE &&
        member.GetQuestStatus(EncounterQuest) == QUEST_STATUS_COMPLETE && visitor.GetQuestStatus(EncounterQuest) == QUEST_STATUS_INCOMPLETE,
        "Native death must credit the eligible party and remove only the king's mirrors");
    MovePlayer(owner, giver);
    Reward(owner, giver, EncounterQuest);
    Require(!owner.HasItemCount(Disruptor), "The original turn-in must consume the provided item");
    Respawn(king);
    king.AI()->UpdateAI(100);
    Require(Closed(king) && std::all_of(conduits.begin(), conduits.end(),
        [](Creature* conduit) { return conduit->IsAlive(); }), "A new boss spawn must restore all three conduits");
    std::cout << "PASS Salhadaar actual item, canceled placement, group, three distinct conduits, timeout, evade, "
        << (petFinisher ? "pet one-hit death" : "native mirrors and player death") << ", and original reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = EXIT_SUCCESS;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        Require(sObjectMgr->LoadTrinityStrings(), "Native strings did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Salhadaar databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto migration = std::getenv("LEGION_SALHADAAR_MIGRATION");
        LoadEncounter(migration);
        CheckEncounter(!migration, false);
        if (migration)
            CheckEncounter(false, true);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
