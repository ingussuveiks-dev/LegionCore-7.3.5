#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr Material Windfury[] = {{2962, 93913, 4751, 8}};
constexpr Material Ceremony[] = {{2964, 376646, 4752, 6}, {2965, 376668, 4753, 6}};
constexpr Material Swoops[] = {{2969, 93385, 4769, 8}};
constexpr Material Prowlers[] = {{3566, 376724, 5203, 4}};
constexpr Material Cougars[] = {{3035, 93370, 4805, 1}};

void CheckSavedMazzranache(Map& map, Creature& maur)
{
    constexpr uint32 oldMazzranache = 766;
    LootPlayer visitor(KeepSession(map, "Mulgore saved Mazzranache"), map, 361414, maur.GetPosition());
    PrepareVisitor(visitor, RACE_TAUREN);
    visitor.SetLevel(10);
    visitor.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    visitor.GetSession()->SetServerControlledPlayer();
    VisitMulgore(visitor, maur);
    Accept(visitor, maur, 26188);
    visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(oldMazzranache), nullptr);
    Require(visitor.IsActiveQuest(26188) && visitor.IsActiveQuest(oldMazzranache), "The fixture requires a saved original and a current Mazzranache quest");
    LootMaterial(visitor, map, Cougars[0], 1);
    Abandon(visitor, 26188);
    Require(visitor.GetItemCount(4805) == 1, "The femur must stay in the bag while the saved quest still needs it");
    Abandon(visitor, oldMazzranache);
    Require(!visitor.GetItemCount(4805), "Abandoning the final valid Mazzranache log must remove the quest-only femur");
    std::cout << "PASS shared femur is preserved until the last Mazzranache log is abandoned" << std::endl;
}

void CheckNorthernGathering()
{
    std::string const quests = "(743,744,761,766,861,26188,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(93756,258053,93759,258055,93430,93913,376646,376668,93385,376724,93370)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(743,744,761,861,26188))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(2962,2964,2965,2969,3566,3035)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 11);
    LoadMulgoreActors();

    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* ruul = Spawn(map, 2985, 93756);
    auto* eyahn = Spawn(map, 2987, 258053);
    auto* harken = Spawn(map, 2947, 93759);
    auto* skorn = Spawn(map, 3052, 258055);
    auto* maur = Spawn(map, 3055, 93430);
    LootPlayer player(KeepSession(map, "Mulgore gathering after the rites"), map, 361411, harken->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();

    bool const fixed = std::getenv("LEGION_MULGORE_NORTHERN_GATHERING_FIXED") != nullptr;
    GatherAndReward(player, map, *ruul, 743, Windfury, fixed);
    GatherAndReward(player, map, *eyahn, 744, Ceremony, fixed);
    GatherAndReward(player, map, *harken, 761, Swoops, fixed);
    GatherAndReward(player, map, *skorn, 861, Prowlers, fixed);
    GatherAndReward(player, map, *maur, 26188, Cougars, fixed);
    if (fixed)
        CheckSavedMazzranache(map, *maur);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckNorthernGathering, false); }
