#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "QuestTaskPrerequisites.h"
#include "WorldStateMgr.h"

struct WorkOrderUpdateTag
{
    using Type = WorldQuestUpdate const* (QuestDataStoreMgr::*)(uint32, uint32, uint32);
    friend Type Access(WorkOrderUpdateTag);
};
template struct FixtureAccess<WorkOrderUpdateTag, &QuestDataStoreMgr::GetWorldQuestUpdate>;

struct WorkOrderGenerateTag
{
    using Type = WorldQuest const* (QuestDataStoreMgr::*)(WorldQuestUpdate const*, WorldQuestTemplate const*);
    friend Type Access(WorkOrderGenerateTag);
};
template struct FixtureAccess<WorkOrderGenerateTag, &QuestDataStoreMgr::GenerateWorldQuest>;

namespace
{
constexpr uint32 MapId = 1220;
struct Delivery { uint32 QuestId, Item, Amount, Receiver, Spawn, Area; };
constexpr Delivery Deliveries[] = {
    {41287, 124101, 40, 107376, 270976, 7355}, {41675, 132510, 1, 107376, 270976, 7355},
    {41292, 124102, 40, 106901, 285087, 7600}, {41316, 123918, 40, 106901, 285087, 7600},
    {41338, 124113, 40, 106901, 285087, 7600}, {41658, 127838, 5, 106901, 285087, 7600},
    {41670, 128546, 1, 106901, 285087, 7600}, {41676, 132511, 1, 106901, 285087, 7600},
    {41297, 124104, 40, 106904, 291273, 7803}, {41317, 123918, 40, 106904, 291273, 7803},
    {41344, 124115, 40, 106904, 291273, 7803}, {41642, 128877, 1, 106904, 291273, 7803},
    {41666, 128988, 1, 106904, 291273, 7803}, {41678, 132513, 1, 106904, 291273, 7803}
};
constexpr Delivery AzsunaEnchanting{41669, 128537, 1, 107376, 270976, 7355};

void LoadDeliveries(bool baseline, bool paired)
{
    LoadBarrensQuests(
#include "LegionProfessionWorkOrders.inc"
        , std::size(Deliveries) + 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(270976,285087,291273)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update "
        "WHERE QuestID IN(41287,41292,41297,41316,41317,41338,41344,41642,41658,41666,41669,41670,41675,41676,41678)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT receiver.* FROM legion_world.creature_questender receiver "
        "WHERE receiver.id IN(107376,106901,106904) AND EXISTS(SELECT 1 FROM world_quest_update rotation WHERE rotation.QuestID=receiver.quest)");
    if (baseline)
        WorldDatabase.DirectExecute(paired ? "UPDATE world_quest_update SET AreaID='' WHERE QuestID=41669 AND VariableID=11312" :
            "UPDATE world_quest_update SET AreaID='' WHERE QuestID<>41669");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_work_order_seed LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_work_order_seed");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadWorldQuestTemplates();
    Require(sQuestDataStore->GetWorldQuestMap()->empty(), "Fixture loaded persisted rotations");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    Require(sWorld->getBoolConfig(CONFIG_WORLD_QUEST), "Native world quest task updates are disabled");
}

void Supply(LootPlayer& player, uint32 item, uint32 count)
{
    ItemPosCountVec position;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, item, count) == EQUIP_ERR_OK &&
        player.StoreNewItem(position, item, true), "Could not store the genuine work order item");
}

uint32 RewardedMaterial(WorldQuest const& rotation, Player const& player, uint32 deliveredItem)
{
    auto factionItem = [&](WorldQuestItem const& reward)
    {
        return player.GetTeamId() == TEAM_HORDE ? reward.ItemIDH : reward.ItemIDA;
    };
    WorldQuestItem const& general = rotation.ItemList[CLASS_NONE];
    WorldQuestItem const& reward = factionItem(general) ? general : rotation.ItemList[player.getClass()];
    uint32 count = factionItem(reward) == deliveredItem ? reward.ItemCount : 0;
    Quest const& quest = *rotation.quest;
    for (uint32 index = 0; index < quest.m_rewItemsCount; ++index)
        if (quest.RewardItemId[index] == deliveredItem)
            count += quest.RewardItemCount[index];
    return count;
}

void CheckDelivery(Delivery const& delivery, bool baseline, uint32 variable = 0)
{
    bool const unboundRotation = baseline && variable != 13413;
    std::cout << "Work order " << delivery.QuestId << " in area " << delivery.Area << std::endl;
    Quest const* quest = sQuestDataStore->GetQuestTemplate(delivery.QuestId);
    auto task = sQuestV2CliTaskStore.LookupEntry(delivery.QuestId);
    Require(quest && quest->IsWorld() && quest->Type == QUEST_TYPE_TASK && !quest->AreaGroupID && task,
        "Native world work order metadata differs");
    Require(quest->GetObjectives().size() == 1 && quest->GetObjectives().front().Type == QUEST_OBJECTIVE_ITEM &&
        quest->GetObjectives().front().ObjectID == delivery.Item && quest->GetObjectives().front().Amount == delivery.Amount,
        "Native work order item or quantity differs");
    auto registration = (sQuestDataStore->*Access(WorkOrderUpdateTag{}))(delivery.QuestId, quest->QuestInfoID, variable);
    Require(registration && registration->Timer == 86400 && !registration->EventID && (!variable || registration->VariableID == variable) &&
        registration->AreaIDs == (unboundRotation ? std::vector<uint32>{} : std::vector<uint32>{delivery.Area}),
        "Original rotation or expected area binding did not load");
    auto rotation = (sQuestDataStore->*Access(WorkOrderGenerateTag{}))(registration, registration->worldQuest);
    Require(rotation && rotation->ResetTime > GameTime::GetGameTime(), "Actual world quest did not rotate in");
    auto areaTasks = sQuestDataStore->GetWorldQuestTask(delivery.Area);
    Require(bool(areaTasks && areaTasks->count(quest)) != baseline, "Work order was published in the wrong area");
    auto receiverSpawn = sObjectMgr->GetCreatureData(delivery.Spawn);
    Require(receiverSpawn && receiverSpawn->id == delivery.Receiver, "Original quartermaster spawn is missing");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, delivery.QuestId * 10 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(receiverSpawn->posX, receiverSpawn->posY);
        auto receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, delivery.Receiver, delivery.Spawn));
        Require(receiver && receiver->hasInvolvedQuest(delivery.QuestId), "Original quartermaster does not receive this work order");
        LootPlayer player(KeepSession(map, "Legion work order crafter"), map, delivery.QuestId * 10 + race, receiver->GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(110);
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        Require(zone == quest->QuestSortID && area == delivery.Area, "Quartermaster terrain area differs from the rotation binding");
        uint32 const unlock = zone == 7541 ? 45727 : 41694;
        auto condition = sPlayerConditionStore.LookupEntry(task->ConditionID);
        uint32 const unlockBit = sDB2Manager.GetQuestUniqueBitFlag(unlock);
        Require(condition && condition->PrevQuestID[0] == unlock && unlockBit &&
            !sConditionMgr->IsPlayerMeetingCondition(&player, task->ConditionID), "Native world quest unlock differs");
        player.SetRewardedQuest(unlock);
        player.SetQuestCompletedBit(unlockBit, true);
        if (task->FiltMinSkillID && task->FiltMinSkillValue)
        {
            player.RefreshWorldQuestAreaTasks();
            Require(player.FindQuestSlot(delivery.QuestId) == MAX_QUEST_LOG_SIZE, "The work order admitted an unskilled visitor");
            player.SetSkill(task->FiltMinSkillID, 0, task->FiltMinSkillValue, 800);
        }
        player.UpdateWorldQuestAreaTasks(zone, zone);
        Require(player.FindQuestSlot(delivery.QuestId) == MAX_QUEST_LOG_SIZE, "The work order started outside the quartermaster's area");
        if (race == RACE_ORC)
            Supply(player, delivery.Item, delivery.Amount);
        Require(sConditionMgr->IsPlayerMeetingCondition(&player, task->ConditionID) && MeetsQuestTaskPrerequisites(player, *task),
            "Fixture did not meet the native player condition and prerequisite expression");
        player.RefreshWorldQuestAreaTasks();
        if (baseline)
        {
            Require(player.FindQuestSlot(delivery.QuestId) == MAX_QUEST_LOG_SIZE, "Original broken rotation accepted the work order");
            continue;
        }
        Require(player.FindQuestSlot(delivery.QuestId) < MAX_QUEST_LOG_SIZE, "The active work order was not added at its real receiver");
        uint32 const expectedMaterial = RewardedMaterial(*rotation, player, delivery.Item);
        if (race == RACE_ORC)
        {
            WorldPackets::Quest::QuestGiverRequestReward request{WorldPacket(CMSG_QUEST_GIVER_REQUEST_REWARD)};
            request.QuestGiverGUID = receiver->GetGUID();
            request.QuestID = delivery.QuestId;
            player.GetSession()->HandleQuestGiverRequestReward(request);
        }
        else
        {
            if (delivery.Amount > 1)
                Supply(player, delivery.Item, delivery.Amount - 1);
            Require(!player.CanCompleteQuest(delivery.QuestId) && !player.WorldQuestCompleted(delivery.QuestId),
                "A partial delivery completed the work order");
            Supply(player, delivery.Item, 1);
        }
        Require(player.WorldQuestCompleted(delivery.QuestId) && player.GetItemCount(delivery.Item) == expectedMaterial &&
            !player.CanRewardWorldQuest(quest), "The full delivery did not consume its items and reward the work order once");
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(delivery.QuestId) == MAX_QUEST_LOG_SIZE, "A rewarded work order was reissued");
    }
    const_cast<WorldQuest*>(rotation)->ResetTime = GameTime::GetGameTime();
}

void CheckDeliveries()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionProfessionWorkOrders.Baseline", false);
    bool const paired = sConfigMgr->GetBoolDefault("LegionProfessionWorkOrders.Paired", false);
    LoadDeliveries(baseline, paired);
    if (paired)
    {
        CheckDelivery(AzsunaEnchanting, baseline, 11312);
        CheckDelivery(AzsunaEnchanting, baseline, 13413);
        std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: unbound default rotation also hid the mapped Azsuna Enchanting rotation\n" :
            "PASS both Azsuna Enchanting rotations activate at Veridis Fallon and reward both factions\n");
        return;
    }
    for (Delivery const& delivery : Deliveries)
        CheckDelivery(delivery, baseline);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: 14 rotating work orders never started at their original receivers\n" :
        "PASS 14 rotating work orders activate and reward correctly at their original receivers for both factions\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDeliveries, false); }
