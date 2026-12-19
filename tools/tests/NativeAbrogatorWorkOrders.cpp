#define main RetainedBlacksmithingWorkOrderMain
#include "NativeBlacksmithingWorkOrder.cpp"
#undef main
#include "LootMgr.h"

namespace
{
constexpr uint32 StoneItem = 115280;
constexpr uint32 LegacyQuest = 35998;
constexpr std::array<uint32, 15> StoneChests{233832,235892,236649,236652,236721,236948,237027,237138,
    237146,237665,238761,239066,239067,239237,239238};

bool LoadWorkOrderStoneLoot(bool forceRoll)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string entries;
    for (uint32 id : StoneChests)
        entries += (entries.empty() ? "" : ",") + std::to_string(id);
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template "
        "WHERE Entry IN(%s)", entries.c_str());
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, "
        "ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3)");
    auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject_loot_template WHERE Item=115280 "
        "AND Chance=0 AND QuestRequired=0 AND GroupId=0 AND MinCount=1 AND MaxCount=1");
    Require(rows && rows->Fetch()[0].GetUInt64() == StoneChests.size(), "The old work-order stone data did not match the live rows");
    char const* migration = std::getenv("LEGION_ABROGATOR_WORK_ORDERS_UPDATE");
    if (migration)
    {
        for (auto const* name : {"gameobject_loot_template", "conditions"})
        {
            auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The candidate requires a private loot or condition table");
        }
        std::ifstream input(migration);
        Require(bool(input), "Could not open the work-order loot update");
        std::vector<std::string> statements;
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                statements.push_back(std::move(statement));
        Require(statements.size() == 2, "Unexpected work-order update scope");
        for (unsigned attempt = 0; attempt < 2; ++attempt)
            for (auto const& statement : statements)
                WorldDatabase.DirectExecute(statement.c_str());
        auto loot = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject_loot_template WHERE Item=115280 "
            "AND Chance=0.5 AND QuestRequired=0 AND GroupId=0 AND MinCount=1 AND MaxCount=1");
        auto conditions = WorldDatabase.Query("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=4 AND SourceEntry=115280 "
            "AND ConditionTypeOrReference=9 AND ConditionValue1=35998 AND NegativeCondition=0");
        Require(loot && loot->Fetch()[0].GetUInt64() == StoneChests.size() && conditions &&
            conditions->Fetch()[0].GetUInt64() == StoneChests.size(), "The work-order update did not install the 15 rare quest drops");
        if (forceRoll)
            WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET Chance=100 WHERE Item=115280");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LootIdSet loaded;
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    for (uint32 entry : StoneChests)
    {
        auto const* chest = sObjectMgr->GetGameObjectTemplate(entry);
        Require(chest && chest->type == GAMEOBJECT_TYPE_GARRISON_SHIPMENT && loaded.contains(entry),
            "An original work-order chest is missing from native loot");
    }
    if (migration)
        sConditionMgr->LoadConditions();
    return migration != nullptr;
}

void CheckWorkOrderStones()
{
    LoadForgeData();
    std::string questQuery =
#include "NativeGarrisonSmoke.inc"
        ;
    questQuery.replace(questQuery.find(" WHERE ID IN"), std::string::npos, " WHERE ID=35998");
    LoadBarrensQuests(questQuery.c_str(), 1);
    bool const forceRoll = std::getenv("LEGION_ABROGATOR_WORK_ORDERS_FORCE_ROLL") != nullptr;
    bool const repaired = LoadWorkOrderStoneLoot(forceRoll);
    auto const& route = HordeForge;
    constexpr uint32 ownerId = 360100;
    MapInstanced parent(route.MapId, 0);
    GarrisonMap home(route.MapId, 0, ownerId, &parent, ObjectGuid::Create<HighGuid::Player>(ownerId));
    Position const arrival{5642.63f, 4507.24f, 119.89f};
    ForgePlayer player(KeepSession(home, "Abrogator work-order owner"), home, ownerId, arrival);
    PrepareVisitor(player, route.Race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    ForgeGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    estate.LoadForge(route);
    sWorld->setRate(RATE_DROP_CURRENCY_AMOUNT, 1.f);

    struct ChestRoute { uint32 Id, Container, Shipment; };
    constexpr ChestRoute chests[]{{233832, 36, 71}, {237027, 66, 138}, {239067, 77, 175}};
    auto const* stone = sObjectMgr->GetItemTemplate(StoneItem);
    Require(stone, "No original Abrogator Stone ItemSparse record");
    std::cout << "POINT Abrogator Stone quality " << unsigned(stone->GetQuality()) << ", loot difficulty "
        << unsigned(home.GetLootDifficulty()) << '\n';
    uint32 withoutQuest = 0;
    uint32 whileActive = 0;
    for (auto const& chestRoute : chests)
    {
        auto* chest = new GameObject;
        Require(chest->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), chestRoute.Id, &home, 1,
            player.GetPosition(), G3D::Quat(), 255, GO_STATE_READY) && home.AddToMap(chest), "Native work-order chest failed to publish");
        auto collectPair = [&]() {
            uint32 const before = player.GetItemCount(StoneItem);
            auto& queue = estate.PrepareCompletedOrders(chestRoute.Shipment, chestRoute.Container);
            estate.Update(120000);
            uint32 const resources = player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES);
            uint32 const seals = player.GetItemCount(113681);
            Collect(player, *chest);
            Require(queue.empty(), "The work-order chest did not collect both completed shipments");
            if (chestRoute.Id == 239067)
                Require(player.GetItemCount(113681) == seals + 2, "Missing War Mill seals");
            else
                Require(player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES) == resources + 60, "Missing two shipments of resources");
            uint32 const stones = player.GetItemCount(StoneItem) - before;
            Collect(player, *chest);
            Require(player.GetItemCount(StoneItem) == before + stones, "An empty chest generated more stones");
            return stones;
        };
        withoutQuest += collectPair();
        player.AddQuest(sQuestDataStore->GetQuestTemplate(LegacyQuest), nullptr);
        Require(player.HasQuestForItem(StoneItem), "The work-order owner is missing the actual active stone objective");
        bool const finish = forceRoll && chestRoute.Id == 239067;
        if (finish)
        {
            player.DestroyItemCount(StoneItem, player.GetItemCount(StoneItem), true);
            Require(player.AddItem(StoneItem, 124) && player.GetQuestStatus(LegacyQuest) == QUEST_STATUS_INCOMPLETE,
                "Could not prepare the last genuine stone of the objective");
        }
        whileActive += collectPair();
        if (finish)
            Require(player.GetQuestStatus(LegacyQuest) == QUEST_STATUS_COMPLETE && !collectPair() &&
                player.GetItemCount(StoneItem) == 125, "A completed objective received an additional shipment stone");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(LegacyQuest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        home.RemoveFromMap(chest, true);
    }
    player.DestroyItemCount(StoneItem, player.GetItemCount(StoneItem), true);
    std::cout << "POINT native work-order stone totals without quest=" << withoutQuest << " active=" << whileActive << '\n';
    Require(!withoutQuest, "Work orders paid a stone without the active quest");
    if (repaired)
    {
        Require(forceRoll ? whileActive == std::size(chests) : whileActive <= std::size(chests),
            "The stone payout did not match the selected rare loot path");
        std::cout << "PASS work-order resources and seals, native active quest admission and one stone per successful collection roll\n";
    }
    else
    {
        Require(!whileActive, "Old work-order stones could be rolled despite the zero legendary chance");
        std::cout << "EXPECTED COUNTERFACTUAL finished work orders paid their main rewards and could not roll the zero-chance legendary stone\n";
    }
}
}

int main(int argc, char** argv)
{
    if (std::getenv("LEGION_ABROGATOR_RETAINED_FORGE"))
        return RetainedBlacksmithingWorkOrderMain(argc, argv);
    return RunBarrensNativeProbe(argc, argv, CheckWorkOrderStones, false);
}
