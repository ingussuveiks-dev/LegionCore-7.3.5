#define LEGION_FOUNDRY_SHARED_FIXTURE
#include "NativeFoundryHeartLoot.cpp"
#undef LEGION_FOUNDRY_SHARED_FIXTURE
#include "FoundryElementalRunes.h"

namespace
{
constexpr uint32 SecretQuest = 36014, SeveredArm = 115523;
constexpr uint32 Might = 36013;
constexpr uint32 Blackhand = 77325, BlackhandSpawn = 501681, OtherBlackhand = 76831, OtherBlackhandSpawn = 501946;
constexpr std::array<uint32, 3> Findings{36009, 36010, 36012};

void LoadBlackhand(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,501681,501946)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1205");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE creditEntry=77325");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=36014");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=36014");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(77325,7732500)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(76831,77325) AND Item<>115523");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(36014,36028) AND "
        "NOT (SourceEntry=36014 AND SourceGroup=0 AND SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=8 AND ConditionValue1 IN(36009,36010,36012))");
    if (update)
    {
        for (auto const* name : {"conditions", "creature_loot_template"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Blackhand candidate requires private tables");
        }
        ApplyHighmaulMigration(update);
        auto row = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Entry=77325 AND Item=115523 AND QuestRequired=1 AND LootMode=23");
        Require(row && row->Fetch()[0].GetUInt64() == 1, "The original Blackhand loot did not load the candidate row");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35947,36007,36009,36010,36012,36013,36014,36022,36028)");
    LoadBarrensQuests(sql.c_str(), 9);
    LoadFoundryCatalog();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360300);
}

void RewardFindings(LootPlayer& player, unsigned received)
{
    for (size_t index = 0; index < Findings.size(); ++index)
        if (received & (1u << index))
            player.SetRewardedQuest(Findings[index]);
}

void CheckBlackhandAdmission(Map& tower, Creature& khadgar, bool fixed)
{
    for (uint32 received = 0; received < 8; ++received)
    {
        LootPlayer visitor(KeepSession(tower, "Blackhand prerequisite cases"), tower, 360280 + received, khadgar.GetPosition());
        PrepareHighmaul(visitor, received % 2 ? RACE_ORC : RACE_HUMAN);
        RewardFindings(visitor, received);
        Accept(visitor, khadgar, SecretQuest);
        Require(visitor.IsActiveQuest(SecretQuest) == (fixed ? received == 7 : bool(received & 1)),
            "The original Blackhand quest offer did not enforce the expected turn-ins");
    }
}

Creature& DefeatBlackhand(InstanceMap& raid, LootPlayer& traveler, std::span<LootPlayer*> players, bool petKiller)
{
    auto const* placement = sObjectMgr->GetCreatureData(BlackhandSpawn);
    Require(placement, "Missing genuine Blackhand placement");
    for (auto* player : players)
        Visit(*player, raid, Location(*placement));
    auto* boss = traveler.FindNearestCreature(Blackhand, 10.0f);
    Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == BlackhandSpawn &&
        !ContainsQuestLoot(traveler, *boss, SeveredArm), "The original Blackhand was missing or gave loot while alive");
    boss->SetLootRecipient(&traveler);
    boss->LowerPlayerDamageReq(boss->GetHealth());
    if (petKiller)
    {
        LootPet pet(traveler, raid);
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(boss, false);
    }
    else
        traveler.Kill(boss, false);
    Require(!boss->IsAlive(), "The real Blackhand did not die through native dispatch");
    return *boss;
}

void CheckArmLockout(Map& tower, Creature& khadgar, LootPlayer& traveler, LootPlayer& late,
    std::span<LootPlayer*> players, Difficulty prior, Difficulty repeat, bool locked)
{
    RewardFindings(late, 7);
    Accept(late, khadgar, SecretQuest);
    late.SetRewardedQuest(KirinTor);
    late.AddQuest(sQuestDataStore->GetQuestTemplate(Might), nullptr);
    Require(late.IsActiveQuest(SecretQuest) && late.IsActiveQuest(Might), "The otherwise eligible raid member did not receive both quests");

    MapInstanced host(FoundryMap, 325);
    for (bool reset : {false, true})
    {
        if (reset)
        {
            if (!locked)
                break;
            sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() - 1;
            late.AddPlayerLootCooldown(Blackhand, 0, TYPE_CREATURE, true, prior);
            sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
        }
        InstanceMap raid(FoundryMap, 325, traveler.GetGUIDLow() * 100 + repeat + (reset ? 80 : 50), repeat, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, raid.GetInstanceId(), repeat, 0, {}, 0, true, true);
        Require(save, "Missing private weekly Blackhand raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto& boss = DefeatBlackhand(raid, traveler, players, reset);
        Require(ContainsQuestLoot(late, boss, SeveredArm, reset) == (!locked || reset),
            "The original arm did not honor the selected first-kill or elapsed-reset behavior");
        Require(ContainsQuestLoot(late, boss, FoundryElementalRunes::Rune, reset) == reset,
            "The genuine rune drop did not share the expected weekly Blackhand eligibility");
        if (reset)
            Require(late.GetItemCount(SeveredArm) == 1 && late.GetItemCount(FoundryElementalRunes::Rune) == 27,
                "The first eligible kill following the reset did not give both actual quest items");
    }
    std::cout << (locked ? "PASS Blackhand's arm and runes share the weekly receipt" :
        "EXPECTED COUNTERFACTUAL saved Blackhand offered his arm after late acceptance and a change of difficulty") << '\n';
}

void CheckBlackhandMode(Map& tower, Creature& khadgar, size_t index, bool fixed)
{
    Difficulty const mode = Difficulties[index];
    uint32 const playerId = 360260 + 4 * index;
    LootPlayer traveler(KeepSession(tower, "Blackhand's Arm recipient"), tower, playerId, khadgar.GetPosition());
    LootPlayer member(KeepSession(tower, "Blackhand's Arm raid member"), tower, playerId + 1, khadgar.GetPosition());
    LootPlayer unquested(KeepSession(tower, "Blackhand raider without quest"), tower, playerId + 2, khadgar.GetPosition());
    LootPlayer outsider(KeepSession(tower, "Blackhand outsider with quest"), tower, playerId + 3, khadgar.GetPosition());
    std::array<LootPlayer*, 4> players{&traveler, &member, &unquested, &outsider};
    for (auto* player : players)
        PrepareHighmaul(*player, index % 2 ? RACE_ORC : RACE_HUMAN);
    for (auto* player : {&traveler, &member, &outsider})
    {
        RewardFindings(*player, 7);
        Accept(*player, khadgar, SecretQuest);
        Require(player->IsActiveQuest(SecretQuest), "Khadgar did not offer Blackhand's Secret after the three findings");
    }

    FoundryParty party({&traveler, &member, &unquested});
    {
        MapInstanced host(FoundryMap, 325);
        InstanceMap raid(FoundryMap, 325, playerId * 100 + mode, mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
        Require(save, "Missing private Blackhand raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto const* other = sObjectMgr->GetCreatureData(OtherBlackhandSpawn);
        Require(other && other->id == OtherBlackhand && sObjectMgr->GetCreatureTemplate(OtherBlackhand)->lootid == 0,
            "The two original Blackhand roles are no longer distinct");
        auto& boss = DefeatBlackhand(raid, traveler, players, index % 2);
        Require(!ContainsQuestLoot(outsider, boss, SeveredArm) && !ContainsQuestLoot(unquested, boss, SeveredArm),
            "An ineligible player found the Arm");
        for (auto* player : {&traveler, &member})
        {
            Require(ContainsQuestLoot(*player, boss, SeveredArm, fixed, fixed && player == &member) == fixed,
                "The original Blackhand corpse did not match the baseline or repaired quest loot");
            if (fixed)
                Require(player->GetQuestStatus(SecretQuest) == QUEST_STATUS_COMPLETE && !ContainsQuestLoot(*player, boss, SeveredArm),
                    "The Arm did not satisfy its objective exactly once");
        }
    }

    if (fixed)
        for (auto* player : {&traveler, &member})
        {
            WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
            reward.QuestGiverGUID = khadgar.GetGUID();
            reward.QuestID = SecretQuest;
            player->GetSession()->HandleQuestGiverChooseReward(reward);
            Require(player->GetQuestRewardStatus(SecretQuest) && !player->GetItemCount(SeveredArm),
                "The original Khadgar turn-in did not consume the Severed Arm");
        }
    if (auto const* weekly = std::getenv("LEGION_FOUNDRY_ARM_WEEKLY"); fixed && weekly)
        CheckArmLockout(tower, khadgar, traveler, unquested, players, mode, Difficulties[(index + 1) % Difficulties.size()], *weekly == '1');
    std::cout << (fixed ? "PASS repaired Blackhand's Secret mode " : "EXPECTED COUNTERFACTUAL missing Arm and early admission mode ") <<
        unsigned(mode) << '\n';
}

void CheckBlackhand()
{
    auto const* update = std::getenv("LEGION_FOUNDRY_BLACKHAND_UPDATE");
    LoadBlackhand(update);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing original Zangarra receiver");
    Map tower(Talador, 325, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "The original Zangarra receiver did not publish");
    CheckBlackhandAdmission(tower, *khadgar, bool(update));
    size_t const modeCount = update ? Difficulties.size() : 1;
    for (size_t index = 0; index < modeCount; ++index)
        CheckBlackhandMode(tower, *khadgar, index, bool(update));
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBlackhand, false); }
