#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "ConditionMgr.h"
#include "LootPackets.h"

namespace
{
constexpr uint32 SatchelQuest = 36239, HerbsQuest = 36240, InkQuest = 36241;
constexpr uint32 Satchel = 114984, Herbs = 114986, Ink = 114987, Blueprint = 111815, DraenorInscription = 111923;
constexpr uint64 ShaLaSpawn = 310454, ArduleSpawn = 310764, VoidaxeSpawn = 307501;

void LoadInscription()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36239,36240,36241)");
    LoadBarrensQuests(query.c_str(), 3);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(307501,310454,310764,310263,310255,310257,310259,310260,310267)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36239,36240,36241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36239,36240,36241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE (Entry=74373 AND Item=114984) OR (Entry IN(82318,82323) AND Item=114986)");
    // Keep an unrelated original item condition so the baseline loader is not empty.
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=30 AND SourceGroup=1 AND SourceEntry IN(24483,114984)");
    // Make existing rolls deterministic in this fixture alone.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 3, "Original inscription materials did not load");
    sConditionMgr->LoadConditions(false);

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void Collect(LootPlayer& player, Map& field, uint32 entry, uint64 spawn, uint32 itemId, bool withPet)
{
    Move(player, SpawnPoint(spawn));
    auto* enemy = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, entry, spawn));
    Require(enemy && player.canSeeOrDetect(enemy), "The original inscription loot actor is unavailable");
    if (!enemy->IsAlive())
    {
        enemy->Respawn(true, 0);
        enemy->Respawn(false, 0);
    }
    Move(player, enemy->GetPosition());
    auto strike = [&](Unit& attacker)
    {
        auto const damage = uint32(std::ceil(enemy->GetHealth(&attacker) * enemy->GetHealthMultiplierForTarget(&attacker))) + 1;
        attacker.DealDamage(enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (withPet)
    {
        LootPet pet(player, field);
        pet.m_ControlledByPlayer = true;
        pet.SetPhaseId(player.GetPhases(), false);
        strike(pet);
    }
    else
        strike(player);
    Require(!enemy->IsAlive() && enemy->GetLootRecipient() == &player, "Inscription combat did not establish the loot recipient");
    auto* session = player.GetSession();
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy->GetGUID();
    session->HandleLootUnit(open);
    for (Loot* loot : {&enemy->loot, player.GetPersonalLoot(enemy->GetGUID())})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, loot == &enemy->loot ? OWNER_PERMISSION : ALL_PERMISSION);
        for (auto const& item : response.Items)
        {
            if (item.Loot.ItemID != itemId)
                continue;
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), item.LootListID});
            session->HandleAutostoreLootItemOpcode(take);
            uint32 const after = player.GetItemCount(itemId, false);
            session->HandleAutostoreLootItemOpcode(take);
            Require(player.GetItemCount(itemId, false) == after, "The same loot request awarded an extra item");
        }
    }
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = enemy->GetGUID();
    session->HandleLootRelease(release);
}

void CheckInscription()
{
    LoadInscription();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    LootPlayer scribe(KeepSession(field, "Elodor scribe"), field, 362391, SpawnPoint(ShaLaSpawn));
    LootPlayer untrained(KeepSession(field, "Elodor visitor"), field, 362392, SpawnPoint(ShaLaSpawn));
    LootPlayer horde(KeepSession(field, "Horde scribe"), field, 362393, SpawnPoint(ShaLaSpawn));
    for (auto* player : {&scribe, &untrained, &horde})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(91);
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player->getLevel()));
    }
    scribe.SetSkill(SKILL_INSCRIPTION, 1, 25, 75);
    horde.SetSkill(SKILL_INSCRIPTION, 1, 25, 75);
    auto const* satchel = sObjectMgr->GetItemTemplate(Satchel);
    Require(satchel && satchel->GetStartQuestID() == SatchelQuest && satchel->GetRequiredSkill() == SKILL_INSCRIPTION,
        "Original Mysterious Satchel metadata is missing");

    Collect(untrained, field, 74373, VoidaxeSpawn, Satchel, false);
    if (std::getenv("QIANA_RECRUITMENT_BASELINE"))
    {
        Require(untrained.GetQuestStatus(SatchelQuest) == QUEST_STATUS_COMPLETE,
            "The original satchel did not reproduce untrained admission");
        std::cout << "EXPECTED COUNTERFACTUAL Mysterious Satchel started the Inscription route for an untrained player\n";
    }
    else
    {
        Collect(horde, field, 74373, VoidaxeSpawn, Satchel, false);
        Require(untrained.GetQuestStatus(SatchelQuest) == QUEST_STATUS_NONE && !untrained.HasItemCount(Satchel, 1, false) &&
            horde.GetQuestStatus(SatchelQuest) == QUEST_STATUS_NONE && !horde.HasItemCount(Satchel, 1, false),
            "An ineligible looter received the satchel or started its quest");

        Collect(scribe, field, 74373, VoidaxeSpawn, Satchel, true);
        Require(scribe.GetQuestStatus(SatchelQuest) == QUEST_STATUS_COMPLETE, "The original satchel did not start its quest");
        Move(scribe, SpawnPoint(ShaLaSpawn));
        auto& shala = FindActor(scribe, 84724, ShaLaSpawn);
        Accept(scribe, shala, HerbsQuest);
        Require(scribe.GetQuestStatus(HerbsQuest) == QUEST_STATUS_NONE, "Slow and Steady opened before the satchel turn-in");
        Reward(scribe, shala, SatchelQuest);
        Require(scribe.GetQuestRewardStatus(SatchelQuest), "Sha'la did not accept the recovered satchel");
        Accept(scribe, shala, HerbsQuest);
        Require(scribe.GetQuestStatus(HerbsQuest) == QUEST_STATUS_INCOMPLETE, "Sha'la did not give Slow and Steady");

        Collect(scribe, field, 82318, 310263, Herbs, true);
        for (uint64 spawn : {310255, 310257, 310259, 310260})
            Collect(scribe, field, 82323, spawn, Herbs, false);
        Require(scribe.GetQuestObjectiveData(HerbsQuest, Herbs) == 5 && scribe.GetItemCount(Herbs, false) == 5,
            "Native loot did not provide five herbs from the giants and sporebats");
        Move(scribe, SpawnPoint(ShaLaSpawn));
        Reward(scribe, shala, HerbsQuest);
        Require(scribe.GetQuestRewardStatus(HerbsQuest) && !scribe.HasItemCount(Herbs, 1, false), "Sha'la did not consume the herbs");
        Accept(scribe, shala, InkQuest);
        Require(scribe.GetQuestStatus(InkQuest) == QUEST_STATUS_COMPLETE && scribe.HasItemCount(Ink, 1, false),
            "Sha'la did not give real ink before the delivery");
        Move(scribe, SpawnPoint(ArduleSpawn));
        auto& ardule = FindActor(scribe, 84728, ArduleSpawn);
        Reward(scribe, ardule, InkQuest);
        Reward(scribe, ardule, InkQuest);
        Require(scribe.GetQuestRewardStatus(InkQuest) && !scribe.HasItemCount(Ink, 1, false) &&
            scribe.GetItemCount(Blueprint, false) == 1 && scribe.GetItemCount(DraenorInscription, false) == 1,
            "Master Ardule did not consume the ink and provide one of each original reward");
        std::cout << "PASS Alliance Inscription admission, original satchel, five herbs, ink and rewards\n";
    }

    for (auto* player : {&scribe, &untrained, &horde})
        player->GetSession()->SetPlayer(nullptr);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckInscription, false); }
