#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "QuestLootChest.h"

namespace
{
struct Collection
{
    uint32 Quest, Item, Count, Previous;
    uint32 Giver, GiverSpawn, Receiver, ReceiverSpawn;
    uint8 Race;
    uint32 OpenSpell;
    char const* Sources;
};

constexpr Collection Collections[] = {
    {27515, 61319, 8, 27514, 45172, 154498, 45172, 154498, RACE_HUMAN, 6478, "(205538)"},
    {27586, 61634, 8, 0, 45983, 152904, 45983, 152904, RACE_ORC, 6478, "(205823)"},
    {27647, 62317, 1, 27644, 46175, 153372, 46583, 153373, RACE_HUMAN, 3365, "(206203)"},
    {27649, 62327, 6, 27647, 46583, 153373, 46585, 153371, RACE_HUMAN, 3365, "(206199,206292)"},
    {27742, 62331, 6, 27720, 46513, 910936, 46513, 910936, RACE_HUMAN, 6478, "(206295,206297,206298,206299)"},
    {27814, 62511, 8, 0, 46806, 153265, 46806, 153265, RACE_HUMAN, 3365, "(206389,206672,206673)"}
};

void LoadTwilightCollections(char const* migration)
{
    std::string const quests = "(27514,27515,27586,27644,27647,27649,27720,27742,27814,28885,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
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
    shadow("creature", "guid IN(154498,152904,153372,153373,153371,154275,910936,153265)");
    std::string const objects = "(205538,205823,206199,206203,206292,206295,206297,206298,206299,206389,206672,206673)";
    shadow("gameobject", "map=0 AND zoneId=4922 AND id IN" + objects);
    shadow("gameobject_template", "entry IN" + objects);
    shadow("gameobject_loot_template", "Entry IN(205538,205823,35326,35331,35335,35358)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ")");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    if (migration)
    {
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Twilight collection migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }

    auto loot = WorldDatabase.Query(
        "SELECT COUNT(*) FROM gameobject_loot_template WHERE QuestRequired=1 AND Chance=100 "
        "AND ((Entry=205823 AND Item=61634) OR (Entry=35331 AND Item=62327))");
    Require(loot && loot->Fetch()[0].GetUInt64() == (migration ? 2u : 0u), "The original shell and cask odds must match the test variant");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 21, 50242);
    LoadMulgoreActors();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 911000);
    HashMapHolder<GameObject>::SetSize(302000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    Require(used.size() == 6, "All six original Twilight loot templates must load");
    if (!migration)
        for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
            sWorld->setRate(rate, 1.1f);
}

GameObject& CollectionSource(Map& map, uint32 guid)
{
    auto const* placement = sObjectMgr->GetGOData(guid);
    Require(placement, "The original collection source must have a real placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), placement->id, guid));
    Require(source && source->GetZoneId() == 4922, "The original Twilight collection source must load in its own zone");
    source->Update(10000);
    Require(source->isSpawned() && source->getLootState() == GO_READY, "The original source must be ready");
    return *source;
}

bool OpenCollection(LootPlayer& player, GameObject& source, Collection const& route)
{
    VisitMulgore(player, source);
    if (player.CastSpell(&source, route.OpenSpell, false) != SPELL_CAST_OK)
        return false;
    Advance(player, 6000);
    return player.GetLootGUID() == source.GetGUID();
}

void TakeCollection(LootPlayer& player, GameObject& source, Collection const& route)
{
    uint32 const before = player.GetItemCount(route.Item);
    Require(OpenCollection(player, source, route), "The active quest must be able to open its placed source");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "The real source must open a loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto found = std::find_if(response.Items.begin(), response.Items.end(),
        [&](auto const& entry) { return entry.Loot.ItemID == route.Item; });
    Require(found != response.Items.end() && found->Quantity == 1, "The original source must provide one quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), found->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(route.Item) == before + 1, "Replayed loot must not store another item");
    player.GetSession()->DoLootRelease(source.GetGUID());
    source.Update(10000);
}

void CheckCollection(Map& map, Collection const& route, bool fixed, uint32 playerGuid)
{
    std::cout << "SITE " << route.Quest << " prior=" << route.Previous << " receiver=" << route.Receiver << std::endl;
    auto* giver = Spawn(map, route.Giver, route.GiverSpawn);
    auto* receiver = route.GiverSpawn == route.ReceiverSpawn ? giver : Spawn(map, route.Receiver, route.ReceiverSpawn);
    LootPlayer player(KeepSession(map, "Twilight collection"), map, playerGuid, giver->GetPosition());
    PrepareVisitor(player, route.Race);
    player.SetLevel(85);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();

    auto placements = WorldDatabase.Query(("SELECT guid FROM gameobject WHERE id IN" + std::string(route.Sources) + " ORDER BY guid").c_str());
    Require(placements && placements->GetRowCount() > route.Count, "Enough distinct original spawns must exist for collection and retry");
    std::vector<uint32> spawns;
    do
        spawns.push_back(placements->Fetch()[0].GetUInt32());
    while (placements->NextRow());

    if (route.Previous)
    {
        VisitMulgore(player, *giver);
        Accept(player, *giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The original prerequisite must still gate acceptance");
        const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(route.Previous);
    }
    auto& first = CollectionSource(map, spawns.front());
    Require(QuestLootChest::IsUnavailable(first, &player) == fixed, "Inactive players must match the expected source admission");
    if (fixed)
        Require(!OpenCollection(player, first, route) && first.getLootState() == GO_READY, "An inactive player must leave the source ready");

    VisitMulgore(player, *giver);
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original giver must accept the player");
    TakeCollection(player, first, route);
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Item) == (fixed ? 0u : 1u), "The item must match the expected abandonment behavior");
    if (!fixed)
        player.DestroyItemCount(route.Item, 1, true);

    auto& second = CollectionSource(map, spawns[1]);
    if (fixed)
        Require(!OpenCollection(player, second, route) && second.getLootState() == GO_READY, "Abandonment must revoke source admission");
    VisitMulgore(player, *giver);
    Accept(player, *giver, route.Quest);
    for (uint32 index = 1; index <= route.Count; ++index)
        TakeCollection(player, CollectionSource(map, spawns[index]), route);
    Require(player.GetItemCount(route.Item) == route.Count && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The original quantity must complete the quest");
    if (fixed)
        Require(QuestLootChest::IsUnavailable(second, &player), "A completed delivery must revoke source admission");
    VisitMulgore(player, *receiver);
    Reward(player, *receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(route.Item), "The original receiver must take the quest items");
    std::cout << (fixed ? "PASS repaired " : "PASS expected counterfactual ") << route.Quest
        << " prior=" << route.Previous << " receiver=" << route.Receiver << std::endl;
}

void CheckTwilightCollections()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadTwilightCollections(migration);
    uint32 playerGuid = 361413;
    for (auto const& route : Collections)
    {
        Map map(0, 320, 0, DIFFICULTY_NONE);
        CheckCollection(map, route, migration != nullptr, playerGuid++);
    }
    if (migration)
    {
        auto alternateCasks = Collections[3];
        alternateCasks.Receiver = 46627;
        alternateCasks.ReceiverSpawn = 154275;
        {
            Map map(0, 320, 0, DIFFICULTY_NONE);
            CheckCollection(map, alternateCasks, true, playerGuid++);
        }
        auto alternateKegs = Collections[4];
        alternateKegs.Previous = 28885;
        alternateKegs.Race = RACE_ORC;
        Map map(0, 320, 0, DIFFICULTY_NONE);
        CheckCollection(map, alternateKegs, true, playerGuid);
    }
}
}

#ifndef TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTwilightCollections, false); }
#endif
