#define main ClutchLootProbeMain
#include "NativeClutchAndRavasaurLoot.cpp"
#undef main
#include <fstream>

namespace
{
struct RescueBranch
{
    uint32 LosingGround;
    uint32 DesperatePlan;
    std::array<uint32, 3> Preparations;
    uint32 HonorAndPrivilege;
    uint32 Officer;
    uint64 OfficerSpawn;
    uint32 Engineer;
    uint64 EngineerSpawn;
    uint32 Scout;
    uint64 ScoutSpawn;
};

constexpr RescueBranch Alliance{25892, 25893, {25894, 25895, 25897}, 25898, 40642, 160842, 41535, 160672, 40645, 161004};
constexpr RescueBranch Horde{25967, 25968, {25969, 25970, 25971}, 25972, 40917, 161693, 41770, 160649, 40921, 161184};

void ApplyRescueMigration(char const* migration)
{
    std::ifstream contents(migration);
    Require(bool(contents), "A Vashj'ir rescue migration could not be opened");
    for (std::string statement; std::getline(contents, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadRescueQuests(char const* migration, char const* campsMigration = nullptr, char const* nearbyEntries = nullptr)
{
    std::string const quests = "(25892,25893,25894,25895,25897,25898,25911,25967,25968,25969,25970,25971,25972,25973)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 14);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string spawns = "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(160649,160672,160842,161004,161184,161693)";
    if (nearbyEntries)
        spawns += std::string(" OR (map=0 AND areaId=4966 AND id IN") + nearbyEntries + ")";
    WorldDatabase.DirectExecute(spawns.c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(77292,77741))").c_str());
    if (migration && *migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE conditions");
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The rescue admission probe only writes to its connection-local conditions");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        ApplyRescueMigration(migration);
    }
    if (campsMigration && *campsMigration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_wdb SELECT * FROM legion_world.creature_template_wdb");
        for (char const* table : {"creature_template", "creature_template_wdb", "creature", "creature_queststarter"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The camps probe only writes to connection-local actor and quest tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE creature_template ADD PRIMARY KEY(entry)");
        WorldDatabase.DirectExecute("ALTER TABLE creature_template_wdb ADD PRIMARY KEY(Entry)");
        WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY(guid)");
        WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY(id,quest)");
        ApplyRescueMigration(campsMigration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    if (campsMigration && *campsMigration)
    {
        sObjectMgr->LoadWDBCreatureTemplates();
        sObjectMgr->LoadCreatureTemplates();
    }

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void TryPreparations(LootPlayer& player, RescueBranch const& route, Creature& scout, Creature& engineer, bool expected)
{
    Move(player, scout.GetPosition());
    Accept(player, scout, route.Preparations[0]);
    Move(player, engineer.GetPosition());
    for (auto index : {1u, 2u})
        Accept(player, engineer, route.Preparations[index]);
    for (uint32 quest : route.Preparations)
        Require(player.IsActiveQuest(quest) == expected,
            "An original rescue preparation accepted at the wrong Desperate Plan state");
}

void CheckDesperatePlan()
{
    char const* migration = std::getenv("LEGION_DESPERATE_ADMISSION_MIGRATION");
    LoadRescueQuests(migration);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const& route = horde ? Horde : Alliance;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& officer = Actor(map, route.Officer, route.OfficerSpawn);
    Creature& engineer = Actor(map, route.Engineer, route.EngineerSpawn);
    Creature& scout = Actor(map, route.Scout, route.ScoutSpawn);
    LootPlayer player(KeepSession(map, "Vashj'ir rescue preparation"), map, 6601996, officer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);

    if (!migration || !*migration)
    {
        TryPreparations(player, route, scout, engineer, true);
        Accept(player, engineer, route.HonorAndPrivilege);
        Require(player.IsActiveQuest(route.HonorAndPrivilege) && !player.GetQuestRewardStatus(route.DesperatePlan),
            "The original missing rescue gates did not both reproduce");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL all rescue offers were available before the faction handoff and preparations\n";
        return;
    }

    TryPreparations(player, route, scout, engineer, false);
    Accept(player, engineer, route.HonorAndPrivilege);
    Require(!player.IsActiveQuest(route.HonorAndPrivilege), "Honor and Privilege was offered before any preparation");
    Move(player, officer.GetPosition());
    Accept(player, officer, route.DesperatePlan);
    Require(!player.IsActiveQuest(route.DesperatePlan), "Desperate Plan opened before Losing Ground was rewarded");
    player.SetRewardedQuest(route.LosingGround);
    Accept(player, officer, route.DesperatePlan);
    Require(player.IsActiveQuest(route.DesperatePlan), "The faction officer did not offer Desperate Plan after Losing Ground");
    TryPreparations(player, route, scout, engineer, false);
    Reward(player, engineer, route.DesperatePlan);
    Require(player.GetQuestRewardStatus(route.DesperatePlan), "The real engineer did not accept the unaided Desperate Plan visit");
    TryPreparations(player, route, scout, engineer, true);
    Accept(player, engineer, route.HonorAndPrivilege);
    Require(!player.IsActiveQuest(route.HonorAndPrivilege), "Three active preparations bypassed their reward gates");

    for (uint32 quest : route.Preparations)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(quest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    }
    // Independent saved-character setup for each pair, without simulating combat or gear turn-ins.
    for (uint32 missing : route.Preparations)
    {
        for (uint32 quest : route.Preparations)
        {
            if (quest == missing)
                player.RemoveRewardedQuest(quest);
            else
                player.SetRewardedQuest(quest);
        }
        Accept(player, engineer, route.HonorAndPrivilege);
        Require(!player.IsActiveQuest(route.HonorAndPrivilege), "A missing faction preparation admitted Honor and Privilege");
    }
    for (uint32 quest : route.Preparations)
        player.SetRewardedQuest(quest);
    Accept(player, engineer, route.HonorAndPrivilege);
    Require(player.GetQuestStatus(route.HonorAndPrivilege) == QUEST_STATUS_INCOMPLETE,
        "The three recorded rewards did not admit the original rescue quest without granting its objectives");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS real faction Desperate Plan reward, three independent preparation offers, and all three prerequisites for Honor and Privilege\n";
}
}

#ifndef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDesperatePlan, false); }
#endif
