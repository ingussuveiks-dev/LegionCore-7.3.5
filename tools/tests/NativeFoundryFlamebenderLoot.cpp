#define LEGION_FOUNDRY_SHARED_FIXTURE
#include "NativeFoundryHeartLoot.cpp"
#undef LEGION_FOUNDRY_SHARED_FIXTURE

namespace
{
constexpr uint32 TomeQuest = 36010;
constexpr uint32 Flamebender = 76814, FlamebenderSpawn = 501161, FlamebendersTome = 115493;

void LoadFlamebender(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(36007,36010)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=36010");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,501161)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1205");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE creditEntry=76814");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=36010");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=36010");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(76814,7681400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry=76814 AND Item<>115493");
    if (update)
    {
        for (auto const* name : {"quest_template_addon", "creature_loot_template"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Tome candidate requires private tables");
        }
        ApplyHighmaulMigration(update);
        auto row = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Entry=76814 AND Item=115493 AND QuestRequired=1 AND LootMode=23");
        Require(row && row->Fetch()[0].GetUInt64() == 1, "The original Ka'graz loot did not load the candidate row");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36007,36010)");
    LoadBarrensQuests(sql.c_str(), 2);
    LoadFoundryCatalog();
}

void CheckTomeMode(Map& tower, Creature& khadgar, size_t index, bool fixed)
{
    Difficulty const mode = Difficulties[index];
    uint32 const playerId = 360220 + 4 * index;
    LootPlayer traveler(KeepSession(tower, "Tome recipient"), tower, playerId, khadgar.GetPosition());
    LootPlayer member(KeepSession(tower, "Tome raid member"), tower, playerId + 1, khadgar.GetPosition());
    LootPlayer unquested(KeepSession(tower, "Tome raid member without quest"), tower, playerId + 2, khadgar.GetPosition());
    LootPlayer outsider(KeepSession(tower, "Tome outsider with quest"), tower, playerId + 3, khadgar.GetPosition());
    std::array<LootPlayer*, 4> players{&traveler, &member, &unquested, &outsider};
    for (auto* player : players)
        PrepareHighmaul(*player, index % 2 ? RACE_ORC : RACE_HUMAN);

    for (auto* player : {&traveler, &member, &outsider})
    {
        Accept(*player, khadgar, TomeQuest);
        Require(player->IsActiveQuest(TomeQuest) != fixed, "Unexpected Tome admission before the Kirin Tor reward");
        if (fixed)
        {
            player->SetRewardedQuest(KirinTor);
            Accept(*player, khadgar, TomeQuest);
            Require(player->IsActiveQuest(TomeQuest), "Khadgar did not offer the Tome after the Kirin Tor upgrade");
        }
    }

    FoundryParty party({&traveler, &member, &unquested});
    {
        MapInstanced host(FoundryMap, 325);
        InstanceMap raid(FoundryMap, 325, playerId * 100 + mode, mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
        Require(save, "Missing private Ka'graz raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto const* placement = sObjectMgr->GetCreatureData(FlamebenderSpawn);
        Require(placement, "Missing original Flamebender placement");
        for (auto* player : players)
            Visit(*player, raid, Location(*placement));
        auto* boss = traveler.FindNearestCreature(Flamebender, 10.0f);
        Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == FlamebenderSpawn &&
            !ContainsQuestLoot(traveler, *boss, FlamebendersTome), "Ka'graz was missing or gave loot while alive");
        boss->SetLootRecipient(&traveler);
        boss->LowerPlayerDamageReq(boss->GetHealth());
        if (index % 2)
        {
            LootPet pet(traveler, raid);
            pet.*Access(CoinPetOwner{}) = true;
            pet.Kill(boss, false);
        }
        else
            traveler.Kill(boss, false);
        Require(!boss->IsAlive() && !ContainsQuestLoot(outsider, *boss, FlamebendersTome) &&
            !ContainsQuestLoot(unquested, *boss, FlamebendersTome), "Ka'graz survived or an ineligible player got the Tome");
        for (auto* player : {&traveler, &member})
        {
            Require(ContainsQuestLoot(*player, *boss, FlamebendersTome, fixed, fixed && player == &member) == fixed,
                "The actual Ka'graz corpse did not match the baseline or repaired quest loot");
            if (fixed)
                Require(player->GetQuestStatus(TomeQuest) == QUEST_STATUS_COMPLETE && !ContainsQuestLoot(*player, *boss, FlamebendersTome),
                    "The Tome did not satisfy its objective exactly once");
        }
    }

    if (fixed)
        for (auto* player : {&traveler, &member})
        {
            WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
            reward.QuestGiverGUID = khadgar.GetGUID();
            reward.QuestID = TomeQuest;
            player->GetSession()->HandleQuestGiverChooseReward(reward);
            Require(player->GetQuestRewardStatus(TomeQuest) && !player->GetItemCount(FlamebendersTome),
                "The actual Khadgar turn-in did not consume the Tome");
        }
    std::cout << (fixed ? "PASS repaired Flamebender's Tome mode " : "EXPECTED COUNTERFACTUAL missing Tome and early admission mode ") <<
        unsigned(mode) << '\n';
}

void CheckFlamebender()
{
    auto const* update = std::getenv("LEGION_FOUNDRY_TOME_UPDATE");
    LoadFlamebender(update);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing original Zangarra receiver");
    Map tower(Talador, 325, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "The original Zangarra receiver did not publish");
    size_t const modeCount = update ? Difficulties.size() : 1;
    for (size_t index = 0; index < modeCount; ++index)
        CheckTomeMode(tower, *khadgar, index, bool(update));
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFlamebender, false); }
