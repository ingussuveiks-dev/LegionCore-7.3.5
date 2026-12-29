#define LEGION_FOUNDRY_SHARED_FIXTURE
#include "NativeFoundryHeartLoot.cpp"
#undef LEGION_FOUNDRY_SHARED_FIXTURE

namespace
{
constexpr uint32 TomeQuest = 36010;
constexpr uint32 Flamebender = 76814, FlamebenderSpawn = 501161, FlamebendersTome = 115493;

void LoadFlamebender(char const* update)
{
    auto const* runes = std::getenv("LEGION_FOUNDRY_TOME_RUNES_UPDATE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(36007,36010,36013)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=36010");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,501161)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1205");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE creditEntry=76814");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36010,36013)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(36010,36013)");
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
    if (runes)
    {
        Require(update, "Testing the shared Ka'graz receipt requires the released Tome drop");
        LoadFoundryRunesForBoss(runes, TomeQuest, Flamebender);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, runes ? " WHERE ID IN(36007,36010,36013)" : " WHERE ID IN(36007,36010)");
    LoadBarrensQuests(sql.c_str(), runes ? 3 : 2);
    LoadFoundryCatalog();
}

Creature& DefeatKaGraz(InstanceMap& raid, LootPlayer& traveler, std::span<LootPlayer*> participants, bool petKill)
{
    auto const* placement = sObjectMgr->GetCreatureData(FlamebenderSpawn);
    Require(placement, "Missing original Flamebender placement");
    for (auto* player : participants)
        Visit(*player, raid, Location(*placement));
    auto* boss = traveler.FindNearestCreature(Flamebender, 10.0f);
    Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == FlamebenderSpawn &&
        !ContainsQuestLoot(traveler, *boss, FlamebendersTome), "Ka'graz was missing or gave loot while alive");
    boss->SetLootRecipient(&traveler);
    boss->LowerPlayerDamageReq(boss->GetHealth());
    if (petKill)
    {
        LootPet pet(traveler, raid);
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(boss, false);
    }
    else
        traveler.Kill(boss, false);
    Require(!boss->IsAlive(), "Ka'graz survived the native death handler");
    return *boss;
}

void CheckTomeMode(Map& tower, Creature& khadgar, size_t index, bool fixed, bool lockoutBaseline)
{
    Difficulty const mode = Difficulties[index];
    bool const checkLockout = std::getenv("LEGION_FOUNDRY_TOME_RUNES_UPDATE");
    sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
    uint32 const playerId = 360220 + 4 * index;
    LootPlayer traveler(KeepSession(tower, "Tome recipient"), tower, playerId, khadgar.GetPosition());
    LootPlayer member(KeepSession(tower, "Tome raid member"), tower, playerId + 1, khadgar.GetPosition());
    LootPlayer late(KeepSession(tower, "Tome late quest recipient"), tower, playerId + 2, khadgar.GetPosition());
    LootPlayer outsider(KeepSession(tower, "Tome outsider with quest"), tower, playerId + 3, khadgar.GetPosition());
    std::array<LootPlayer*, 4> players{&traveler, &member, &late, &outsider};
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

    FoundryParty party({&traveler, &member, &late});
    if (checkLockout)
    {
        Accept(traveler, khadgar, FoundryRuneQuest);
        Require(traveler.IsActiveQuest(FoundryRuneQuest), "The shared receipt test requires the original rune quest");
    }

    MapInstanced host(FoundryMap, 325);
    {
        InstanceMap raid(FoundryMap, 325, playerId * 100 + mode, mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
        Require(save, "Missing private Ka'graz raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto& boss = DefeatKaGraz(raid, traveler, std::span{players}.first(3), index % 2);
        Visit(outsider, raid, boss.GetPosition());
        Require(!ContainsQuestLoot(outsider, boss, FlamebendersTome) &&
            !ContainsQuestLoot(late, boss, FlamebendersTome), "An ineligible player got the Tome");
        for (auto* player : {&traveler, &member})
        {
            Require(ContainsQuestLoot(*player, boss, FlamebendersTome, fixed, fixed && player == &member) == fixed,
                "The actual Ka'graz corpse did not match the baseline or repaired quest loot");
            if (fixed)
                Require(player->GetQuestStatus(TomeQuest) == QUEST_STATUS_COMPLETE && !ContainsQuestLoot(*player, boss, FlamebendersTome),
                    "The Tome did not satisfy its objective exactly once");
        }
        if (checkLockout)
        {
            Require(traveler.IsPlayerLootCooldown(Flamebender, TYPE_CREATURE, mode) &&
                late.IsPlayerLootCooldown(Flamebender, TYPE_CREATURE, mode) &&
                !outsider.IsPlayerLootCooldown(Flamebender, TYPE_CREATURE, mode), "The Ka'graz receipt did not follow actual raid eligibility");
            Require(ContainsQuestLoot(traveler, boss, FoundryRuneItem, true), "The Tome and runes did not share the kill's original eligibility");
            Require(traveler.GetItemCount(FoundryRuneItem) == 9 || traveler.GetItemCount(FoundryRuneItem) == 27,
                "The Ka'graz rune drop had an invalid quantity");

            Visit(late, tower, khadgar.GetPosition());
            late.SetRewardedQuest(KirinTor);
            Accept(late, khadgar, TomeQuest);
            Require(late.IsActiveQuest(TomeQuest), "An eligible visitor could not take the quest after the first kill");
            Visit(late, raid, boss.GetPosition());
            Require(!ContainsQuestLoot(late, boss, FlamebendersTome), "A late acceptance reopened the original corpse");
        }
    }

    if (checkLockout)
    {
        ReloadSavedRaidLockouts(late);
        Require(late.IsPlayerLootCooldown(Flamebender, TYPE_CREATURE, mode), "Logging in did not restore the Ka'graz receipt");
        auto const alternate = Difficulties[(index + 1) % Difficulties.size()];
        auto repeat = [&](uint32 instance, Difficulty difficulty, bool drop, bool take)
        {
            InstanceMap raid(FoundryMap, 325, instance, difficulty, &host);
            auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, instance, difficulty, 0, {}, 0, true, true);
            Require(save, "Missing private repeat Ka'graz raid save");
            raid.CreateInstanceData(save);
            FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
            auto& boss = DefeatKaGraz(raid, traveler, std::span{players}.first(3), index % 2);
            Require(ContainsQuestLoot(late, boss, FlamebendersTome, take) == drop,
                "The repeat Ka'graz kill did not respect the original weekly receipt");
            Require(!ContainsQuestLoot(traveler, boss, FoundryRuneItem), "The repeat kill reopened the Ka'graz rune drop");
        };
        repeat(playerId * 100 + 50, mode, lockoutBaseline, false);
        repeat(playerId * 100 + 60, alternate, lockoutBaseline, false);
        if (lockoutBaseline)
        {
            std::cout << "EXPECTED COUNTERFACTUAL the saved weekly Ka'graz receipt blocked runes but allowed a new Tome in both modes\n";
            return;
        }

        sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() - 1;
        late.AddPlayerLootCooldown(Flamebender, 0, TYPE_CREATURE, true, mode);
        sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
        repeat(playerId * 100 + 70, alternate, true, true);
        Require(late.GetQuestStatus(TomeQuest) == QUEST_STATUS_COMPLETE && late.GetItemCount(FlamebendersTome) == 1,
            "The Tome after the elapsed reset did not count exactly once");
    }

    if (fixed)
        for (auto* player : std::span{players}.first(checkLockout ? 3 : 2))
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
    bool const lockoutBaseline = std::getenv("LEGION_FOUNDRY_TOME_LOCKOUT_BASELINE");
    size_t const modeCount = update && !lockoutBaseline ? Difficulties.size() : 1;
    for (size_t index = 0; index < modeCount; ++index)
        CheckTomeMode(tower, *khadgar, index, bool(update), lockoutBaseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFlamebender, false); }
