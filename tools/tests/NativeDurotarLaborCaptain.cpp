#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Emissary = 25266, Message = 25267, LaborCaptain = 25275, RunawayShredder = 14129;
constexpr uint32 Emblem = 52581;

void LoadLaborCaptain(char const* migration)
{
    std::string const quests = "(14129,25265,25266,25267,25275,38307,39690,39698,40518,40522,40605,40607,"
        "40976,40983,42449,42484,43926,44663,46089,47835,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(79300,264165,96918)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=14");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=14");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    if (migration && *migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE creature_queststarter");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The offer migration requires an isolated table");
        WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY (id,quest)");
        std::ifstream input(migration);
        Require(bool(input), "The staged Labor Captain migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 24);
    LoadMulgoreActors();
}

void PrepareVisitorAtDocks(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void CheckLaborCaptain()
{
    LoadLaborCaptain(std::getenv("LEGION_LABOR_CAPTAIN_MIGRATION"));
    Map map(1, 321, 0, DIFFICULTY_NONE);
    auto& loyalist = *Spawn(map, 39609, 79300);
    auto& saurfang = *Spawn(map, 14720, 264165);
    auto& grabbit = *Spawn(map, 35086, 96918);
    char const* baseline = std::getenv("LEGION_LABOR_CAPTAIN_BASELINE");
    bool const expectedBaseline = baseline && std::string_view(baseline) == "1";

    LootPlayer goblin(KeepSession(map, "Grommash Hold goblin"), map, 361410, loyalist.GetPosition());
    PrepareVisitorAtDocks(goblin, RACE_GOBLIN);
    VisitMulgore(goblin, loyalist);
    Accept(goblin, loyalist, Message);
    Require(!goblin.IsActiveQuest(Message), "The Loyalist must wait for the Warchief's Emissary reward");
    goblin.SetRewardedQuest(Emissary);
    Accept(goblin, loyalist, Message);
    Require(goblin.GetQuestStatus(Message) == QUEST_STATUS_COMPLETE && goblin.GetItemCount(Emblem) == 1,
        "The existing dockside Loyalist must provide one SI:7 Emblem");
    Abandon(goblin, Message);
    Require(!goblin.GetItemCount(Emblem), "Abandonment must return the actual Emblem");
    Accept(goblin, loyalist, Message);
    Require(goblin.GetItemCount(Emblem) == 1, "The new accepted delivery must provide exactly one Emblem");

    VisitMulgore(goblin, saurfang);
    Accept(goblin, saurfang, LaborCaptain);
    Require(!goblin.IsActiveQuest(LaborCaptain), "Saurfang must wait for his actual Message reward");
    Reward(goblin, saurfang, Message);
    Require(goblin.GetQuestRewardStatus(Message) && !goblin.GetItemCount(Emblem), "Saurfang must consume the actual Emblem");
    Accept(goblin, saurfang, LaborCaptain);
    if (expectedBaseline)
    {
        Require(!goblin.IsActiveQuest(LaborCaptain), "The old relations omitted the Labor Captain offer from the actual receiver");
        std::cout << "EXPECTED COUNTERFACTUAL Saurfang receives the Emblem but cannot offer the Labor Captain report" << std::endl;
        return;
    }
    Require(goblin.GetQuestStatus(LaborCaptain) == QUEST_STATUS_COMPLETE, "Saurfang must offer the original Labor Captain report");
    Abandon(goblin, LaborCaptain);
    Accept(goblin, saurfang, LaborCaptain);
    Require(goblin.GetQuestStatus(LaborCaptain) == QUEST_STATUS_COMPLETE, "The report must be repeatable after abandonment");

    LootPlayer orc(KeepSession(map, "Grommash Hold orc"), map, 361411, saurfang.GetPosition());
    PrepareVisitorAtDocks(orc, RACE_ORC);
    orc.SetRewardedQuest(Message);
    VisitMulgore(orc, saurfang);
    Accept(orc, saurfang, LaborCaptain);
    Require(!orc.IsActiveQuest(LaborCaptain), "The Goblin report must remain unavailable to other Horde races");

    VisitMulgore(goblin, grabbit);
    Reward(goblin, grabbit, LaborCaptain);
    Require(goblin.GetQuestRewardStatus(LaborCaptain), "Labor Captain Grabbit must actually receive the report");
    Accept(goblin, grabbit, RunawayShredder);
    Require(goblin.IsActiveQuest(RunawayShredder), "Grabbit must open Runaway Shredder after the report");
    std::cout << "PASS real Emblem delivery, Goblin-only offer, abandonment retry and Grabbit handoff" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLaborCaptain, false); }
