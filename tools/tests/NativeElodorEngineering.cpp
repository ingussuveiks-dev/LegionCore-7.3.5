#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "ConditionMgr.h"
#include "GameObject.h"
#include "LootPackets.h"

namespace
{
constexpr uint32 Transponder = 36286, Parts = 36287;
constexpr uint32 Tracker = 115278, Pilfered = 115279, Blueprint = 109258, DraenorEngineering = 111921;
constexpr uint32 Chest = 234235, Goggles = 84825;
constexpr uint64 GogglesSpawn = 310881, VoidmancerSpawn = 314183;

void LoadEngineering()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36286,36287)");
    LoadBarrensQuests(query.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(310881,314183)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36286,36287)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36286,36287)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(118938,118939,118940)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=80162 AND Item=115278");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=234235 AND Item=115279");
    // Keep an unrelated original item condition so the baseline loader is not empty.
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=30 AND SourceGroup=1 AND SourceEntry IN(24483,115278)");
    // Make the existing rare starter drop deterministic in this fixture alone.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Entry=80162 AND Item=115278");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 1, "The original creature loot did not load");
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original Pilfered Parts loot did not load");
    sConditionMgr->LoadConditions(false);
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void TakeItem(LootPlayer& player, ObjectGuid source, Loot& body, uint32 itemId)
{
    auto* session = player.GetSession();
    for (Loot* loot : {&body, player.GetPersonalLoot(source)})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, loot == &body ? OWNER_PERMISSION : ALL_PERMISSION);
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
    release.Unit = source;
    session->HandleLootRelease(release);
}

void LootVoidmancer(LootPlayer& player, Map& field, bool withPet)
{
    // This original Shadowmoon Voidmancer is in the 4998 variant of Anguish Fortress.
    player.SetPhaseId({4998}, false);
    Move(player, SpawnPoint(VoidmancerSpawn));
    auto* enemy = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, 80162, VoidmancerSpawn));
    Require(enemy && player.canSeeOrDetect(enemy), "The original phased Shadowmoon Voidmancer is unavailable");
    if (!enemy->IsAlive())
    {
        enemy->Respawn(true, 0);
        enemy->Respawn(false, 0);
    }
    Move(player, enemy->GetPosition());
    auto deliver = [&](Unit& attacker)
    {
        auto const damage = uint32(std::ceil(enemy->GetHealth(&attacker) * enemy->GetHealthMultiplierForTarget(&attacker))) + 1;
        attacker.DealDamage(enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (withPet)
    {
        LootPet pet(player, field);
        pet.m_ControlledByPlayer = true;
        pet.SetPhaseId(player.GetPhases(), false);
        deliver(pet);
    }
    else
        deliver(player);
    Require(!enemy->IsAlive() && enemy->GetLootRecipient() == &player,
        "Native combat did not kill the Voidmancer and establish its loot recipient");
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy->GetGUID();
    player.GetSession()->HandleLootUnit(open);
    TakeItem(player, enemy->GetGUID(), enemy->loot, Tracker);
    player.SetPhaseId({}, false);
}

GameObject& FindParts(LootPlayer& player, Map& field, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "An original Pilfered Parts placement is missing");
    Move(player, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* chest = field.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1116, Chest, spawn));
    Require(chest, "An original Pilfered Parts chest did not publish");
    chest->Update(3000);
    return *chest;
}

void TryParts(LootPlayer& player, GameObject& chest)
{
    player.CastSpell(&chest, 6478, true);
    Tick(player, 1600);
    TakeItem(player, chest.GetGUID(), chest.loot, Pilfered);
}

void CheckEngineering()
{
    LoadEngineering();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    LootPlayer engineer(KeepSession(field, "Elodor engineer"), field, 362861, SpawnPoint(GogglesSpawn));
    LootPlayer untrained(KeepSession(field, "Elodor visitor"), field, 362862, SpawnPoint(GogglesSpawn));
    LootPlayer horde(KeepSession(field, "Horde engineer"), field, 362863, SpawnPoint(GogglesSpawn));
    for (auto* player : {&engineer, &untrained, &horde})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(91);
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player->getLevel()));
    }
    engineer.SetSkill(SKILL_ENGINEERING, 1, 25, 75);
    horde.SetSkill(SKILL_ENGINEERING, 1, 25, 75);
    auto const* tracker = sObjectMgr->GetItemTemplate(Tracker);
    Require(tracker && tracker->GetStartQuestID() == Transponder && tracker->GetRequiredSkill() == SKILL_ENGINEERING,
        "Original transponder metadata is missing");

    LootVoidmancer(untrained, field, false);
    GameObject& first = FindParts(engineer, field, 118938);
    TryParts(engineer, first);
    if (std::getenv("QIANA_RECRUITMENT_BASELINE"))
    {
        Require(untrained.GetQuestStatus(Transponder) == QUEST_STATUS_COMPLETE && first.getLootState() == GO_ACTIVATED,
            "The original data did not reproduce both premature interactions");
        std::cout << "EXPECTED COUNTERFACTUAL untrained loot started Transponder 047-B and premature open activated Pilfered Parts\n";
    }
    else
    {
        LootVoidmancer(horde, field, false);
        Require(untrained.GetQuestStatus(Transponder) == QUEST_STATUS_NONE && !untrained.HasItemCount(Tracker, 1, false) &&
            horde.GetQuestStatus(Transponder) == QUEST_STATUS_NONE && !horde.HasItemCount(Tracker, 1, false),
            "An ineligible looter received the transponder or started its quest");
        Require(first.getLootState() == GO_READY && !engineer.HasItemCount(Pilfered, 1, false),
            "A premature open activated the original Pilfered Parts");

        LootVoidmancer(engineer, field, true);
        Require(engineer.GetQuestStatus(Transponder) == QUEST_STATUS_COMPLETE && !engineer.HasItemCount(Tracker, 1, false),
            "Native pickup did not consume the starter and start Transponder 047-B");
        Move(engineer, SpawnPoint(GogglesSpawn));
        auto& goggles = FindActor(engineer, Goggles, GogglesSpawn);
        Accept(engineer, goggles, Parts);
        Require(engineer.GetQuestStatus(Parts) == QUEST_STATUS_NONE, "Snatch 'n' Grab opened before the transponder turn-in");
        Reward(engineer, goggles, Transponder);
        Require(engineer.GetQuestRewardStatus(Transponder), "Goggles did not accept the recovered transponder");
        Accept(engineer, goggles, Parts);
        Require(engineer.GetQuestStatus(Parts) == QUEST_STATUS_INCOMPLETE, "Goggles did not give Snatch 'n' Grab");

        TryParts(engineer, FindParts(engineer, field, 118938));
        Require(engineer.GetQuestObjectiveData(Parts, Pilfered) == 1 && engineer.HasItemCount(Pilfered, 1, false),
            "The original parts chest did not give the needed quest loot");
        auto& second = FindParts(engineer, field, 118939);
        TryParts(engineer, second);
        Require(second.getLootState() == GO_READY && engineer.GetItemCount(Pilfered, false) == 1,
            "A second chest could be used after the collection objective was complete");
        Move(engineer, SpawnPoint(GogglesSpawn));
        Reward(engineer, goggles, Parts);
        Reward(engineer, goggles, Parts);
        Require(engineer.GetQuestRewardStatus(Parts) && !engineer.HasItemCount(Pilfered, 1, false) &&
            engineer.GetItemCount(Blueprint, false) == 1 && engineer.GetItemCount(DraenorEngineering, false) == 1,
            "Goggles did not consume the parts and award one of each original reward");
        auto& third = FindParts(engineer, field, 118940);
        TryParts(engineer, third);
        Require(third.getLootState() == GO_READY, "A third chest became usable after the quest was rewarded");
        std::cout << "PASS Alliance engineering admission, original transponder, Pilfered Parts and both rewards\n";
    }

    for (auto* player : {&engineer, &untrained, &horde})
        player->GetSession()->SetPlayer(nullptr);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEngineering, false); }
