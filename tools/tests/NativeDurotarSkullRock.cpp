#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Fizzled = 25260, Report = 25261, SkullRock = 25262, EarlierSkullRock = 827;
constexpr uint32 NeeruReport = 25263, ExampleCollar = 6658, AkZelothReport = 25264;
constexpr Material SearingCollar{3196, 79483, 4871, 6};

void LoadSkullRock()
{
    std::string const quests = "(827,828,829,25196,25260,25261,25262,25263,25264,25648,38307,39690,39698,40518,40522,40605,40607,40976,40983,42449,42484,43926,44663,46089,47835,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(79163,79315,79483,264091,85434)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=14) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(25261,25262,25263,25264)) OR (SourceTypeOrReferenceId=1 AND SourceEntry=4871)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=14");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 29);
    LoadMulgoreActors();
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 2.f);
}

void PrepareDurotar(LootPlayer& player)
{
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void CheckSkullRockChain()
{
    LoadSkullRock();
    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* gor = Spawn(map, 39379, 79163);
    auto* margoz = Spawn(map, 3208, 79315);
    auto* neeru = Spawn(map, 3216, 264091);
    auto* akzeloth = Spawn(map, 3521, 85434);
    char const* baseline = std::getenv("LEGION_SKULL_ROCK_BASELINE");
    bool const expectedBaseline = baseline && std::string_view(baseline) == "1";

    LootPlayer premature(KeepSession(map, "Durotar report receiver check"), map, 361410, gor->GetPosition());
    PrepareDurotar(premature);
    VisitMulgore(premature, *gor);
    Accept(premature, *gor, Report);
    Require(!premature.IsActiveQuest(Report), "The original report must wait for Gor's Fizzled reward");
    premature.SetRewardedQuest(Fizzled);
    Accept(premature, *gor, Report);
    Require(premature.GetQuestStatus(Report) == QUEST_STATUS_COMPLETE, "Gor must offer his original report after Fizzled");
    Reward(premature, *gor, Report);
    Require(!premature.GetQuestRewardStatus(Report), "Gor offers the report and only Margoz receives it");
    std::cout << "PASS Gor offers the report and leaves its reward for Margoz" << std::endl;

    LootPlayer player(KeepSession(map, "Durotar Skull Rock route"), map, 361411, gor->GetPosition());
    PrepareDurotar(player);
    player.SetRewardedQuest(Fizzled);
    VisitMulgore(player, *gor);
    Accept(player, *gor, Report);
    VisitMulgore(player, *margoz);
    Accept(player, *margoz, SkullRock);
    Require(!player.IsActiveQuest(SkullRock), "The Skull Rock objective must wait for the real report at Margoz");
    Reward(player, *margoz, Report);
    Require(player.GetQuestRewardStatus(Report), "Margoz must accept the report himself");
    Accept(player, *margoz, SkullRock);
    Require(player.IsActiveQuest(SkullRock), "The genuine report must unlock Skull Rock at Margoz");

    LootMaterial(player, map, SearingCollar, 1);
    Abandon(player, SkullRock);
    Require(player.GetItemCount(SearingCollar.Item) == (expectedBaseline ? 1u : 0u), "The Searing Collar must follow the expected abandonment policy");
    if (expectedBaseline)
        player.DestroyItemCount(SearingCollar.Item, 1, true);
    VisitMulgore(player, *margoz);
    Accept(player, *margoz, SkullRock);
    LootMaterial(player, map, SearingCollar, SearingCollar.Count);
    VisitMulgore(player, *margoz);
    Reward(player, *margoz, SkullRock);
    Require(player.GetQuestRewardStatus(SkullRock) && !player.GetItemCount(SearingCollar.Item), "Margoz must take all six real Searing Collars");
    std::cout << (expectedBaseline ? "EXPECTED COUNTERFACTUAL Skull Rock retains the collar when abandoned"
        : "PASS Skull Rock clears abandoned collars and rewards a new collection") << std::endl;

    Accept(player, *margoz, NeeruReport);
    Require(player.GetQuestStatus(NeeruReport) == QUEST_STATUS_COMPLETE && player.GetItemCount(ExampleCollar) == 1,
        "Margoz must provide the original Example Collar after Skull Rock");
    Abandon(player, NeeruReport);
    Require(!player.GetItemCount(ExampleCollar), "Abandonment must return the provided Example Collar");
    Accept(player, *margoz, NeeruReport);
    Require(player.GetItemCount(ExampleCollar) == 1, "The new accepted delivery must provide exactly one collar");
    VisitMulgore(player, *neeru);
    Reward(player, *neeru, NeeruReport);
    Require(player.GetQuestRewardStatus(NeeruReport) && !player.GetItemCount(ExampleCollar), "Neeru must consume the actual Example Collar");
    Accept(player, *neeru, AkZelothReport);
    Require(player.GetQuestStatus(AkZelothReport) == QUEST_STATUS_COMPLETE, "Neeru must open the original travel to Ak’Zeloth");
    VisitMulgore(player, *akzeloth);
    Reward(player, *akzeloth, AkZelothReport);
    Require(player.GetQuestRewardStatus(AkZelothReport), "Ak’Zeloth must receive Neeru's report at Far Watch Post");
    std::cout << "PASS Margoz's six collars through Neeru's example and Ak’Zeloth's reward" << std::endl;

    if (!expectedBaseline)
    {
        LootPlayer previous(KeepSession(map, "Saved Skull Rock overlap"), map, 361412, margoz->GetPosition());
        PrepareDurotar(previous);
        previous.SetRewardedQuest(Report);
        VisitMulgore(previous, *margoz);
        Accept(previous, *margoz, SkullRock);
        previous.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(EarlierSkullRock), nullptr);
        Require(previous.IsActiveQuest(SkullRock) && previous.IsActiveQuest(EarlierSkullRock), "The original Skull Rock variant must overlap through a saved log");
        LootMaterial(previous, map, SearingCollar, SearingCollar.Count);
        Abandon(previous, SkullRock);
        Require(previous.GetItemCount(SearingCollar.Item) == SearingCollar.Count, "An active earlier Skull Rock log must retain the shared collars");
        Abandon(previous, EarlierSkullRock);
        Require(!previous.GetItemCount(SearingCollar.Item), "The last Skull Rock variant must clear its collars");

        VisitMulgore(previous, *margoz);
        Accept(previous, *margoz, SkullRock);
        previous.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(EarlierSkullRock), nullptr);
        LootMaterial(previous, map, SearingCollar, SearingCollar.Count);
        Abandon(previous, EarlierSkullRock);
        Require(previous.GetItemCount(SearingCollar.Item) == SearingCollar.Count, "The current Skull Rock log must retain the shared collars");
        Abandon(previous, SkullRock);
        Require(!previous.GetItemCount(SearingCollar.Item), "The completed current variant must clear its collars on abandon");
        std::cout << "PASS both abandonment orders preserve the collars until the last Skull Rock log is removed" << std::endl;
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSkullRockChain, false); }
