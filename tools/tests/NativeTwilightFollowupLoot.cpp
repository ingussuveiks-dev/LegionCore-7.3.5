#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#undef TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Food = 62324, Muck = 60337;
constexpr Collection FoodAlliance{27753, Food, 10, 28369, 48013, 153388, 48013, 153388, RACE_HUMAN, 6478, "(206289,206290,206291)"};
constexpr Collection FoodAllianceDaily{28862, Food, 10, 0, 48010, 153778, 48010, 153778, RACE_HUMAN, 6478, "(206289,206290,206291)"};
constexpr Collection FoodHorde{27750, Food, 10, 0, 46319, 153100, 46319, 153100, RACE_ORC, 6478, "(206289,206290,206291)"};
constexpr Collection FoodHordeDaily{28873, Food, 10, 0, 46319, 153100, 46319, 153100, RACE_ORC, 6478, "(206289,206290,206291)"};

constexpr Collection OtherCollections[] = {
    {26788, Muck, 10, 0, 44042, 153091, 44042, 153091, RACE_ORC, 6478, "(204880)"},
    {27177, 60857, 8, 0, 45170, 152869, 45170, 152869, RACE_HUMAN, 6478, "(205250)"},
    {27538, Muck, 10, 0, 45172, 154072, 45173, 152960, RACE_HUMAN, 6478, "(204880)"},
    {28597, 64585, 10, 0, 49252, 153390, 49020, 153389, RACE_HUMAN, 3365, "(2404120)"}
};

std::vector<uint32> FollowupSpawns(char const* entries)
{
    auto placements = WorldDatabase.Query(("SELECT guid FROM gameobject WHERE id IN" + std::string(entries) + " ORDER BY guid").c_str());
    Require(bool(placements), "The original Twilight quest object placements must load");
    std::vector<uint32> spawns;
    do
        spawns.push_back(placements->Fetch()[0].GetUInt32());
    while (placements->NextRow());
    return spawns;
}

void LoadFollowupLoot(char const* migration)
{
    std::string const quests =
        "(26788,27177,27538,27750,27753,27805,28149,28166,28170,28369,28597,28598,28862,28873,"
        "38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Twilight checks must use private table shadows");
    };

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(153091,152869,154072,152960,153100,153388,153267,152819,153389,153390,153778,153966)");
    std::string const objects = "(204880,205250,206289,206290,206291,206408,206410,206411,206786,206839,2404120)";
    shadow("gameobject", "map=0 AND zoneId=4922 AND id IN" + objects);
    shadow("gameobject_template", "entry IN" + objects);
    shadow("gameobject_loot_template", "Entry IN(31293,205250,35330,35467,35468,35469,206786,206839,2404120)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ")");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=47728");
    // Keep the native kill and loot path deterministic in the temporary fixture.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Entry=47728 AND Item=63089 "
        "AND Currency=0 AND Reference=0 AND QuestRequired=1 AND Chance>0");
    if (migration)
    {
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Twilight loot migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto loot = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject_loot_template WHERE QuestRequired=1 AND Chance=100 "
        "AND Item IN(60337,60857,62324,62543,62545,62546,63085)");
    Require(loot && loot->Fetch()[0].GetUInt64() == (migration ? 7u : 0u), "The shared food and guaranteed drops must match the test variant");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 25, 50242);
    LoadMulgoreActors();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    Require(used.size() == 9, "The original Twilight loot templates must load");
    if (!migration)
        for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
            sWorld->setRate(rate, 1.1f);
}

void PrepareFollowupPlayer(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(85);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void AcceptFollowup(LootPlayer& player, Creature& giver, uint32 quest)
{
    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    Require(player.IsActiveQuest(quest), "The original giver must accept the player");
}

void RewardFollowup(LootPlayer& player, Creature& receiver, uint32 quest)
{
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The real loot must complete the original quest");
    VisitMulgore(player, receiver);
    Reward(player, receiver, quest);
    Require(!player.IsActiveQuest(quest), "The original receiver must accept the completed quest");
}

void CheckInactiveSource(LootPlayer& player, GameObject& source, Collection const& route, bool fixed)
{
    Require(QuestLootChest::IsUnavailable(source, &player) == fixed, "Inactive players must match the expected source admission");
    if (fixed)
        Require(!OpenCollection(player, source, route) && source.getLootState() == GO_READY, "An inactive player must leave this source ready");
}

void CheckFollowupCollection(Collection const& route, bool fixed, uint32 guid)
{
    std::cout << "SITE collection " << route.Quest << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* giver = Spawn(map, route.Giver, route.GiverSpawn);
    auto* receiver = route.GiverSpawn == route.ReceiverSpawn ? giver : Spawn(map, route.Receiver, route.ReceiverSpawn);
    LootPlayer player(KeepSession(map, "Twilight loot"), map, guid, giver->GetPosition());
    PrepareFollowupPlayer(player, route.Race);
    auto spawns = FollowupSpawns(route.Sources);
    Require(spawns.size() > route.Count, "Enough original placements must survive collection and reacceptance");
    auto& first = CollectionSource(map, spawns.front());
    CheckInactiveSource(player, first, route, fixed);
    AcceptFollowup(player, *giver, route.Quest);
    TakeCollection(player, first, route);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Item) == (fixed ? 0u : 1u), "The abandoned quest must match the expected cleanup");
    if (!fixed)
        player.DestroyItemCount(route.Item, 1, true);
    CheckInactiveSource(player, CollectionSource(map, spawns[1]), route, fixed);
    AcceptFollowup(player, *giver, route.Quest);
    for (uint32 i = 1; i <= route.Count; ++i)
        TakeCollection(player, CollectionSource(map, spawns[i]), route);
    RewardFollowup(player, *receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(route.Item), "Real delivery must consume the required quantity");
    if (route.Quest == 28597)
        AcceptFollowup(player, *receiver, 28598);
    std::cout << (fixed ? "PASS repaired " : "PASS expected counterfactual ") << route.Quest << std::endl;
}

void CheckFood(Collection const& story, Collection const& repeat, bool fixed, uint32 guid)
{
    std::cout << "SITE shared food " << story.Quest << " and " << repeat.Quest << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* giver = Spawn(map, story.Giver, story.GiverSpawn);
    auto* other = story.GiverSpawn == repeat.GiverSpawn ? giver : Spawn(map, repeat.Giver, repeat.GiverSpawn);
    LootPlayer player(KeepSession(map, "Twilight food"), map, guid, giver->GetPosition());
    PrepareFollowupPlayer(player, story.Race);
    auto spawns = FollowupSpawns(story.Sources);
    auto& first = CollectionSource(map, spawns.front());
    CheckInactiveSource(player, first, story, fixed);
    if (!fixed)
    {
        TakeCollection(player, first, story);
        Require(player.GetItemCount(Food) == 1, "The counterfactual must reproduce food looting without a quest");
        player.DestroyItemCount(Food, 1, true);
    }
    if (story.Previous)
        const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(story.Previous);
    AcceptFollowup(player, *giver, story.Quest);
    AcceptFollowup(player, *other, repeat.Quest);
    TakeCollection(player, CollectionSource(map, spawns[1]), repeat);
    Abandon(player, story.Quest);
    Require(player.GetItemCount(Food) == 1, "Abandoning either variant must retain food for the active variant");
    Abandon(player, repeat.Quest);
    Require(player.GetItemCount(Food) == (fixed ? 0u : 1u), "Leaving the final food quest must match the expected cleanup");
    if (!fixed)
        player.DestroyItemCount(Food, 1, true);
    CheckInactiveSource(player, CollectionSource(map, spawns[2]), repeat, fixed);

    LootPlayer visitor(KeepSession(map, "Twilight food visitor"), map, guid + 20, giver->GetPosition());
    PrepareFollowupPlayer(visitor, story.Race == RACE_ORC ? RACE_HUMAN : RACE_ORC);
    VisitMulgore(visitor, *giver);
    Accept(visitor, *giver, story.Quest);
    Require(!visitor.IsActiveQuest(story.Quest), "The opposite faction must not be offered the story quest");
    CheckInactiveSource(visitor, CollectionSource(map, spawns[2]), story, fixed);

    AcceptFollowup(player, *giver, story.Quest);
    AcceptFollowup(player, *other, repeat.Quest);
    for (uint32 index = 2; index < 12; ++index)
        TakeCollection(player, CollectionSource(map, spawns[index]), repeat);
    Require(player.GetQuestStatus(repeat.Quest) == QUEST_STATUS_COMPLETE, "The original repeatable route must recognize the carried stack");
    Abandon(player, story.Quest);
    Require(player.GetItemCount(Food) == 10, "A completed alternate route must retain its stack");
    RewardFollowup(player, *other, repeat.Quest);
    Require(!player.GetItemCount(Food), "The repeatable delivery must consume its ten food items");

    AcceptFollowup(player, *giver, story.Quest);
    for (uint32 index = 12; index < 22; ++index)
        TakeCollection(player, CollectionSource(map, spawns[index]), story);
    RewardFollowup(player, *giver, story.Quest);
    Require(player.GetQuestRewardStatus(story.Quest) && !player.GetItemCount(Food), "The story delivery must consume its ten food items");
    std::cout << (fixed ? "PASS repaired shared food " : "PASS expected counterfactual shared food ") << story.Quest << " and " << repeat.Quest << std::endl;
}

void CheckSmallComforts(bool fixed)
{
    std::cout << "SITE keepsakes 27805" << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* giver = Spawn(map, 46814, 153267);
    LootPlayer player(KeepSession(map, "Dunwald keepsakes"), map, 361431, giver->GetPosition());
    PrepareFollowupPlayer(player, RACE_HUMAN);
    constexpr Collection keepsakes[] = {
        {27805, 62545, 1, 0, 46814, 153267, 46814, 153267, RACE_HUMAN, 3365, "(206408)"},
        {27805, 62543, 1, 0, 46814, 153267, 46814, 153267, RACE_HUMAN, 3365, "(206410)"},
        {27805, 62546, 1, 0, 46814, 153267, 46814, 153267, RACE_HUMAN, 3365, "(206411)"}
    };
    for (auto const& route : keepsakes)
        CheckInactiveSource(player, CollectionSource(map, FollowupSpawns(route.Sources).front()), route, fixed);
    AcceptFollowup(player, *giver, 27805);
    for (auto const& route : keepsakes)
        TakeCollection(player, CollectionSource(map, FollowupSpawns(route.Sources).front()), route);
    Abandon(player, 27805);
    AcceptFollowup(player, *giver, 27805);
    for (auto const& route : keepsakes)
    {
        Require(player.GetItemCount(route.Item) == (fixed ? 0u : 1u), "Abandonment must independently clear each keepsake");
        if (fixed)
        {
            auto const guid = FollowupSpawns(route.Sources).front();
            auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), sObjectMgr->GetGOData(guid)->id, guid));
            Require(source, "The original keepsake must remain available for normal respawn");
            source->Respawn();
            TakeCollection(player, CollectionSource(map, guid), route);
        }
    }
    RewardFollowup(player, *giver, 27805);
    for (auto const& route : keepsakes)
        Require(!player.GetItemCount(route.Item), "Delivery must consume all three keepsakes");
    std::cout << (fixed ? "PASS repaired keepsakes" : "PASS expected counterfactual keepsakes") << std::endl;
}

void CheckThog(bool fixed)
{
    std::cout << "SITE Thog 28149 then 28166" << std::endl;
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* thog = Spawn(map, 47751, 152819);
    LootPlayer player(KeepSession(map, "Thog collection"), map, 361432, thog->GetPosition());
    PrepareFollowupPlayer(player, RACE_ORC);
    constexpr Collection charm{28149, 63085, 1, 0, 47751, 152819, 47751, 152819, RACE_ORC, 6478, "(206786)"};
    constexpr Collection lamp{28166, 63107, 1, 28149, 47751, 152819, 47751, 152819, RACE_ORC, 6478, "(206839)"};
    constexpr Material breath{47728, 153966, 63089, 5};
    auto& charmSource = CollectionSource(map, 103600);
    auto& lampSource = CollectionSource(map, 103601);
    CheckInactiveSource(player, charmSource, charm, fixed);
    CheckInactiveSource(player, lampSource, lamp, fixed);
    VisitMulgore(player, *thog);
    Accept(player, *thog, lamp.Quest);
    Require(!player.IsActiveQuest(lamp.Quest), "The lamp must wait for the real charm and breath reward");
    AcceptFollowup(player, *thog, charm.Quest);
    TakeCollection(player, charmSource, charm);
    LootMaterial(player, map, breath, 1);
    Abandon(player, charm.Quest);
    Require(player.GetItemCount(charm.Item) == (fixed ? 0u : 1u) && player.GetItemCount(breath.Item) == (fixed ? 0u : 1u),
        "Quest removal must match the expected treatment of both source types");
    AcceptFollowup(player, *thog, charm.Quest);
    if (fixed)
    {
        charmSource.Respawn();
        TakeCollection(player, CollectionSource(map, 103600), charm);
    }
    LootMaterial(player, map, breath, breath.Count);
    RewardFollowup(player, *thog, charm.Quest);
    AcceptFollowup(player, *thog, lamp.Quest);
    TakeCollection(player, lampSource, lamp);
    Abandon(player, lamp.Quest);
    Require(player.GetItemCount(lamp.Item) == (fixed ? 0u : 1u), "Lamp cleanup must match the expected variant");
    AcceptFollowup(player, *thog, lamp.Quest);
    if (fixed)
    {
        lampSource.Respawn();
        TakeCollection(player, CollectionSource(map, 103601), lamp);
    }
    RewardFollowup(player, *thog, lamp.Quest);
    Require(!player.GetItemCount(charm.Item) && !player.GetItemCount(breath.Item) && !player.GetItemCount(lamp.Item),
        "Thog must receive the original items");
    AcceptFollowup(player, *thog, 28170);
    std::cout << (fixed ? "PASS repaired Thog handoff" : "PASS expected counterfactual Thog handoff") << std::endl;
}

void CheckTwilightFollowupLoot()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadFollowupLoot(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = 361423;
    for (auto const& route : OtherCollections)
        CheckFollowupCollection(route, fixed, guid++);
    CheckFood(FoodAlliance, FoodAllianceDaily, fixed, guid++);
    CheckFood(FoodHorde, FoodHordeDaily, fixed, guid);
    CheckSmallComforts(fixed);
    CheckThog(fixed);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTwilightFollowupLoot, false); }
