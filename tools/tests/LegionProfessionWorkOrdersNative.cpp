#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "QuestTaskPrerequisites.h"
#include "WorldStateMgr.h"
#include <fstream>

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
struct Delivery { uint32 QuestId, Item, Amount, Receiver, Spawn, Area, Variable = 0, AreaGroup = 0, OldItem = 0, OldAmount = 0; };
constexpr Delivery Deliveries[] = {
    {41287, 124101, 40, 107376, 270976, 7355}, {41675, 132500, 1, 107376, 270976, 7355, 0, 0, 132510},
    {41292, 124102, 40, 106901, 285087, 7600}, {41316, 123918, 40, 106901, 285087, 7600},
    {41338, 124113, 40, 106901, 285087, 7600}, {41658, 127838, 5, 106901, 285087, 7600},
    {41670, 128546, 1, 106901, 285087, 7600}, {41676, 132511, 1, 106901, 285087, 7600},
    {41297, 124104, 40, 106904, 291273, 7803}, {41317, 123918, 40, 106904, 291273, 7803},
    {41344, 124115, 40, 106904, 291273, 7803}, {41642, 128877, 1, 106904, 291273, 7803},
    {41666, 128988, 1, 106904, 291273, 7803}, {41678, 132513, 1, 106904, 291273, 7803}
};
constexpr Delivery AzsunaEnchanting{41669, 128537, 1, 107376, 270976, 7355};
constexpr Delivery MissingDeliveries[] = {
    {41206, 123918, 40, 106902, 283889, 7731, 10880, 4350},
    {41235, 124113, 40, 106902, 283889, 7731, 10898, 4350},
    {41237, 124113, 40, 106902, 283889, 7731, 10899, 4350},
    {41267, 124107, 40, 107376, 270976, 7355, 10933},
    {41272, 124108, 40, 106901, 285087, 7600, 10938},
    {41277, 124110, 40, 106904, 291273, 7803, 10943},
    {41288, 124101, 40, 107376, 270976, 7355, 10958},
    {41298, 124104, 40, 106904, 291273, 7803, 10968},
    {41311, 123918, 40, 107376, 270976, 7355, 10977},
    {41312, 123918, 40, 106901, 285087, 7600, 10978},
    {41313, 123918, 40, 106904, 291273, 7803, 10979},
    {41633, 123895, 1, 107376, 270976, 7355, 11276},
    {41634, 123898, 1, 106901, 285087, 7600, 11277},
    {41635, 123892, 1, 106902, 283889, 7731, 11278, 4350},
    {41636, 123891, 1, 106904, 291273, 7803, 11279},
    {41639, 128897, 1, 107376, 270976, 7355, 11282},
    {41640, 128879, 1, 106901, 285087, 7600, 11283},
    {41645, 126992, 1, 107376, 270976, 7355, 11288, 0, 126993},
    {41646, 126989, 1, 106901, 285087, 7600, 11289},
    {41648, 126994, 1, 106904, 291273, 7803, 11291},
    {41651, 130228, 1, 107376, 270976, 7355, 11294, 0, 130216},
    {41652, 130223, 1, 106901, 285087, 7600, 11295},
    {41654, 136711, 1, 106904, 291273, 7803, 11297, 0, 130218},
    {41657, 127837, 2, 107376, 270976, 7355, 11300, 0, 0, 5},
    {41659, 127839, 5, 106902, 283889, 7731, 11302, 4350},
    {41660, 127840, 5, 106904, 291273, 7803, 11303},
    {41663, 128992, 1, 107376, 270976, 7355, 11306},
    {41664, 128990, 1, 106901, 285087, 7600, 11307},
    {41665, 128987, 1, 106902, 283889, 7731, 11308, 4350}
};

void LoadDeliveries(bool baseline, bool paired, bool missing, std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    if (!migration.empty())
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE work_order_objectives AS SELECT * FROM legion_world.quest_objectives");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives LIKE work_order_objectives");
        WorldDatabase.DirectExecute("INSERT INTO quest_objectives SELECT * FROM work_order_objectives");
        for (unsigned replay = 0; replay < 2; ++replay)
        {
            std::ifstream input(migration);
            Require(input.is_open(), "Cannot open the work order objective migration");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
            Require(input.eof(), "Cannot read the work order objective migration");
        }
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(270976,283889,285087,291273)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update "
        "WHERE QuestID IN(41287,41292,41297,41316,41317,41338,41344,41642,41658,41666,41669,41670,41675,41676,41678,"
        "41206,41235,41237,41267,41272,41277,41288,41298,41311,41312,41313,41633,41634,41635,41636,41639,41640,"
        "41645,41646,41648,41651,41652,41654,41657,41659,41660,41663,41664,41665)");
    if (baseline && missing)
        for (auto const& delivery : MissingDeliveries)
            WorldDatabase.DirectExecute(("DELETE FROM world_quest_update WHERE QuestID=" + std::to_string(delivery.QuestId)).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT receiver.* FROM legion_world.creature_questender receiver "
        "WHERE receiver.id IN(107376,106901,106902,106904) AND EXISTS(SELECT 1 FROM world_quest_update rotation WHERE rotation.QuestID=receiver.quest)");
    if (baseline && !missing)
        WorldDatabase.DirectExecute(paired ? "UPDATE world_quest_update SET AreaID='' WHERE QuestID=41669 AND VariableID=11312" :
            "UPDATE world_quest_update SET AreaID='' WHERE QuestID<>41669");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionProfessionWorkOrders.inc"
        , std::size(Deliveries) + std::size(MissingDeliveries) + 1);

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

void CheckDelivery(Delivery const& delivery, bool baseline, uint32 variable = 0, bool originalObjective = false)
{
    bool const unboundRotation = baseline && variable != 13413;
    std::cout << "Work order " << delivery.QuestId << " in area " << delivery.Area << std::endl;
    Quest const* quest = sQuestDataStore->GetQuestTemplate(delivery.QuestId);
    auto task = sQuestV2CliTaskStore.LookupEntry(delivery.QuestId);
    Require(quest && quest->IsWorld() && quest->Type == QUEST_TYPE_TASK && quest->AreaGroupID == delivery.AreaGroup && task,
        "Native world work order metadata differs");
    uint32 const expectedItem = originalObjective && delivery.OldItem ? delivery.OldItem : delivery.Item;
    uint32 const expectedAmount = originalObjective && delivery.OldAmount ? delivery.OldAmount : delivery.Amount;
    Require(quest->GetObjectives().size() == 1 && quest->GetObjectives().front().Type == QUEST_OBJECTIVE_ITEM &&
        quest->GetObjectives().front().ObjectID == expectedItem && quest->GetObjectives().front().Amount == expectedAmount,
        "Native work order item or quantity differs");
    auto registration = (sQuestDataStore->*Access(WorkOrderUpdateTag{}))(delivery.QuestId, quest->QuestInfoID, variable);
    if (delivery.Variable && baseline)
    {
        Require(!registration, "The original missing work order rotation was not reproduced");
        return;
    }
    Require(registration && registration->Timer == 86400 && !registration->EventID && (!variable || registration->VariableID == variable) &&
        registration->AreaIDs == (unboundRotation ? std::vector<uint32>{} : std::vector<uint32>{delivery.Area}),
        "Original rotation or expected area binding did not load");
    if (originalObjective)
        return;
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
        uint32 const surplus = race == RACE_ORC && delivery.OldAmount ? delivery.OldAmount - delivery.Amount : 0;
        if (race == RACE_ORC)
            Supply(player, delivery.Item, delivery.Amount + surplus);
        Require(sConditionMgr->IsPlayerMeetingCondition(&player, task->ConditionID) && MeetsQuestTaskPrerequisites(player, *task),
            "Fixture did not meet the native player condition and prerequisite expression");
        player.RefreshWorldQuestAreaTasks();
        if (baseline)
        {
            Require(player.FindQuestSlot(delivery.QuestId) == MAX_QUEST_LOG_SIZE, "Original broken rotation accepted the work order");
            continue;
        }
        Require(player.FindQuestSlot(delivery.QuestId) < MAX_QUEST_LOG_SIZE, "The active work order was not added at its real receiver");
        if (race == RACE_HUMAN && delivery.OldItem)
        {
            Supply(player, delivery.OldItem, delivery.Amount);
            Require(!player.CanCompleteQuest(delivery.QuestId) && !player.WorldQuestCompleted(delivery.QuestId),
                "The superseded item still completed a work order");
        }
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
        Require(player.WorldQuestCompleted(delivery.QuestId) && player.GetItemCount(delivery.Item) == expectedMaterial + surplus &&
            !player.CanRewardWorldQuest(quest), "The full delivery did not consume its items and reward the work order once");
        if (race == RACE_HUMAN && delivery.OldItem)
            Require(player.GetItemCount(delivery.OldItem) == delivery.Amount + RewardedMaterial(*rotation, player, delivery.OldItem),
                "The delivery consumed the superseded item");
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(delivery.QuestId) == MAX_QUEST_LOG_SIZE, "A rewarded work order was reissued");
    }
    const_cast<WorldQuest*>(rotation)->ResetTime = GameTime::GetGameTime();
}

void CheckDeliveries()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionProfessionWorkOrders.Baseline", false);
    bool const paired = sConfigMgr->GetBoolDefault("LegionProfessionWorkOrders.Paired", false);
    bool const missing = sConfigMgr->GetBoolDefault("LegionProfessionWorkOrders.Missing", false);
    bool const objectives = sConfigMgr->GetBoolDefault("LegionProfessionWorkOrders.Objectives", false);
    bool const originalObjective = sConfigMgr->GetBoolDefault("LegionProfessionWorkOrders.OriginalObjectives", false);
    LoadDeliveries(baseline, paired, missing, sConfigMgr->GetStringDefault("LegionProfessionWorkOrders.Migration", ""));
    if (objectives || originalObjective)
    {
        for (Delivery const& delivery : Deliveries)
            if (delivery.OldItem || delivery.OldAmount)
                CheckDelivery(delivery, false, delivery.Variable, originalObjective);
        for (Delivery const& delivery : MissingDeliveries)
            if (delivery.OldItem || delivery.OldAmount)
                CheckDelivery(delivery, false, delivery.Variable, originalObjective);
        std::cout << (originalObjective ? "EXPECTED COUNTERFACTUAL: five active work orders use obsolete items or quantities\n" :
            "PASS five work orders consume the released item and quantity at their original receivers for both factions\n");
        return;
    }
    if (missing)
    {
        for (Delivery const& delivery : MissingDeliveries)
            CheckDelivery(delivery, baseline, delivery.Variable);
        std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: 29 world work orders had no rotation\n" :
            "PASS 29 restored work orders activate and reward at their original receivers for both factions\n");
        return;
    }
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
