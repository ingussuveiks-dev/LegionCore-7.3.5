#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "WorldStateMgr.h"
#include <fstream>

struct FishingUpdateTag
{
    using Type = WorldQuestUpdate const* (QuestDataStoreMgr::*)(uint32, uint32, uint32);
    friend Type Access(FishingUpdateTag);
};
template struct FixtureAccess<FishingUpdateTag, &QuestDataStoreMgr::GetWorldQuestUpdate>;

struct FishingGenerateTag
{
    using Type = WorldQuest const* (QuestDataStoreMgr::*)(WorldQuestUpdate const*, WorldQuestTemplate const*);
    friend Type Access(FishingGenerateTag);
};
template struct FixtureAccess<FishingGenerateTag, &QuestDataStoreMgr::GenerateWorldQuest>;

namespace
{
constexpr uint32 MapId = 1220;
constexpr uint32 StormrayQuest = 41275, StormrayArea = 8337, StormrayZone = 7541, StormrayItem = 134571, FishingBobber = 35591;
constexpr uint32 StormrayPool = 247587, StormraySpawn = 25300001, StormrayPhase = 5609;
struct FishingVariant
{
    uint32 Quest, Pool, Spawn, Area, Phase, Variable, EmptyLoot;
    uint32 Item = StormrayItem;
    uint32 Unlock = 45727;
    uint32 Zone = StormrayZone;
};
constexpr FishingVariant StormrayVariants[] = {
    {41614, 254055, 25300002, 7847, 5601, 11260, 64270},
    {41615, 254056, 25300003, 7541, 5602, 11261, 64269}
};
constexpr FishingVariant LivelyStormrayVariants[] = {
    {41274, 260006, 25179037, 7542, 5604, 10940, 65097, 134570},
    {41602, 260007, 25179034, 7847, 5603, 11250, 65097, 134570},
    {41603, 247586, 25179042, 7694, 5605, 11251, 65097, 134570}
};
constexpr FishingVariant BrokenIslesVariants[] = {
    {41265, 254058, 25178998, 7352, 5484, 10931, 65092, 134565, 41694, 7334},
    {41269, 247583, 25179050, 7667, 6324, 10935, 65094, 134567, 41694, 7558},
    {41596, 260004, 25179025, 7800, 5975, 11244, 64266, 134400, 41694, 7503},
    {41597, 260005, 25179017, 8050, 5973, 11245, 64266, 134400, 41694, 7503},
    {41599, 259931, 25179004, 7348, 5487, 11247, 64264, 134564, 41694, 7334},
    {41598, 259930, 25179010, 7334, 5489, 11246, 65097, 134564, 41694, 7334}
};
struct FishingRoute { uint32 QuestId, Item, Pool, Spawn, Area, Phase, OldLoot; };
constexpr FishingRoute Routes[] = {
    {41243, 134399, 254054, 25179013, 7731, 5971, 64266},
    {41270, 134568, 247584, 25179046, 7617, 6321, 65095},
    {41609, 134399, 247489, 25179016, 7729, 5972, 64266},
    {41610, 134565, 254057, 25179003, 7352, 5486, 65095},
    {41611, 134565, 247581, 25179000, 7334, 5485, 65095},
    {41612, 134568, 254059, 25179047, 7668, 6322, 65095},
    {41613, 134568, 254060, 25179048, 8332, 6323, 64266}
};

void LoadFishingRoutes(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(25179013,25179046,25179016,25179003,25179000,25179047,25179048,25300001,25300002,25300003) OR (id IN(247586,260006,260007,254058,247583,260004,260005,259930,259931) AND map=1220)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(254054,247584,247489,254057,247581,254059,254060,35591,247587,254055,254056,247586,260006,260007,254058,247583,260004,260005,259930,259931)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(254054,247584,247489,254057,247581,254059,254060,64266,65095,65098,247587,254055,254056,64269,64270,247586,260006,260007,65097,254058,247583,260004,260005,259930,259931,65092,65094,64264)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE fishing_loot_template AS SELECT * FROM legion_world.fishing_loot_template WHERE Entry IN(7541,8337)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE (zoneId=7503 AND entry IN(401,402,403,405)) OR (zoneId=7334 AND entry IN(401,402,403,404,406)) OR (zoneId=7558 AND entry IN(403,404,405,406)) OR (zoneId=7541 AND entry IN(401,402,403,404,405,409))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND ((ConditionTypeOrReference=9 AND ConditionValue1 IN(41243,41270,41609,41610,41611,41612,41613)) OR (SourceGroup=7541 AND SourceEntry IN(401,402,403,404,405,409)) OR (SourceGroup=7503 AND SourceEntry IN(403,405)) OR (SourceGroup=7334 AND SourceEntry IN(401,404,406)) OR (SourceGroup=7558 AND SourceEntry=406))) OR (SourceTypeOrReferenceId=4 AND SourceGroup IN(254055,254056,247586,260006,260007,254058,247583,260004,260005,259930,259931))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update "
        "WHERE QuestID IN(41243,41265,41269,41270,41274,41275,41596,41597,41598,41599,41602,41603,41609,41610,41611,41612,41613,41614,41615)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template AS SELECT * FROM legion_world.quest_template "
        "WHERE ID IN(40960,41166,41243,41265,41269,41270,41274,41275,41596,41597,41598,41599,41602,41603,41609,41610,41611,41612,41613,41614,41615)");
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.BrokenIslesBaseline", false))
    {
        WorldDatabase.DirectExecute("DELETE FROM world_quest_update WHERE QuestID IN(41265,41269,41596,41597,41598,41599)");
        WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=23 AND ConditionTypeOrReference=60 AND ConditionValue1 IN(41265,41269,41596,41597,41598,41599)");
        WorldDatabase.DirectExecute("UPDATE quest_template SET AreaGroupID=4653 WHERE ID=41269");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET Data1=CASE entry WHEN 254058 THEN 65092 WHEN 247583 THEN 65094 WHEN 259930 THEN 65097 WHEN 259931 THEN 64264 ELSE 64266 END WHERE entry IN(254058,247583,260004,260005,259930,259931) AND type=25");
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.LivelyBaseline", false))
    {
        WorldDatabase.DirectExecute("DELETE FROM world_quest_update WHERE QuestID IN(41274,41602,41603)");
        WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=7541 AND SourceEntry IN(403,404,405) AND ConditionTypeOrReference=60");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET Data1=65097 WHERE entry IN(247586,260006,260007) AND type=25");
        WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET QuestRequired=0 WHERE Entry IN(247586,260006,260007) AND Item=134570");
    }
    std::string const migration = sConfigMgr->GetStringDefault("LegionFishingWorldQuests.LivelyMigration", "");
    if (!migration.empty())
    {
        std::ifstream input(migration);
        Require(input.is_open(), "Cannot read the staged Lively Stormrays migration");
        std::string statement;
        while (std::getline(input, statement, ';'))
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
        Require(input.eof(), "Cannot read the full Lively Stormrays migration");
    }
    if (baseline)
    {
        WorldDatabase.DirectExecute("UPDATE world_quest_update SET AreaID=''");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET Data1=IF(entry IN(254054,247489,254060),64266,65095) "
            "WHERE entry IN(254054,247584,247489,254057,247581,254059,254060)");
        WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET QuestRequired=0 WHERE Item IN(134399,134565,134568)");
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.VariantBaseline", false))
    {
        WorldDatabase.DirectExecute("UPDATE world_quest_update SET AreaID='' WHERE QuestID IN(41614,41615)");
        WorldDatabase.DirectExecute("DELETE FROM gameobject WHERE guid IN(25300002,25300003)");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET Data1=IF(entry=254055,64270,64269) WHERE entry IN(254055,254056)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionFishingWorldQuests.inc"
        , std::size(Routes) + std::size(StormrayVariants) + std::size(LivelyStormrayVariants) + std::size(BrokenIslesVariants) + 3);

    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_fishing_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_fishing_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, StormrayVariants[1].Spawn + 1);
    sObjectMgr->LoadGameobjects();
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    (LootTemplates_Fishing.*Access(LoadLootTableTag{}))();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadWorldQuestTemplates();
    Require(sQuestDataStore->GetWorldQuestMap()->empty(), "Fixture loaded persisted fishing rotations");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

bool CatchFish(LootPlayer& player, GameObject& pool, uint32 fish)
{
    pool.Update(1000);
    pool.Use(&player);
    Loot* loot = pool.IsPersonal() ? player.GetPersonalLoot(pool.GetGUID()) : &pool.loot;
    Require(loot, "Native fishing hole did not publish loot state");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    bool caught = false;
    for (auto const& item : response.Items)
    {
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({loot->GetGUID(), item.LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        caught |= item.Loot.ItemID == fish;
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = pool.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return caught;
}

Position FindStormrayWater(Map& map)
{
    for (int dy = -12; dy <= 12; dy += 2)
        for (int dx = -12; dx <= 12; dx += 2)
        {
            float const x = 2780.0f + dx;
            float const y = 2323.0f + dy;
            float const surface = map.GetWaterLevel(x, y);
            uint32 zone, area;
            map.GetZoneAndAreaId(zone, area, x, y, surface);
            if (zone == StormrayZone && area == StormrayArea && map.IsInWater(x, y, surface - 0.3f))
                return {x, y, surface};
        }
    throw std::runtime_error("Original Stormray quest point did not resolve to Stormheim fishing water");
}

void CheckStormray(bool baseline)
{
    auto quest = sQuestDataStore->GetQuestTemplate(StormrayQuest);
    auto task = sQuestV2CliTaskStore.LookupEntry(StormrayQuest);
    auto condition = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
    Require(quest && quest->IsWorld() && quest->QuestSortID == StormrayZone && condition && condition->PrevQuestID[0] == 45727 &&
        task->FiltMinSkillID == SKILL_FISHING && task->FiltMinSkillValue == 75 && LootTemplates_Fishing.GetLootFor(StormrayZone),
        "Original Stormray quest, unlock or fishing loot differs");
    auto registration = (sQuestDataStore->*Access(FishingUpdateTag{}))(StormrayQuest, quest->QuestInfoID, 10941);
    Require(registration && registration->Timer == 43200 && !registration->EventID &&
        registration->AreaIDs == (baseline ? std::vector<uint32>{} : std::vector<uint32>{StormrayArea}),
        "Stormray rotation timing or area differs");
    auto rotation = (sQuestDataStore->*Access(FishingGenerateTag{}))(registration, registration->worldQuest);
    Require(rotation && rotation->ResetTime > GameTime::GetGameTime(), "Stormray quest did not rotate in");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, StormrayQuest * 10 + race, 0, DIFFICULTY_NONE);
        Position const water = FindStormrayWater(map);
        LootPlayer player(KeepSession(map, "Stormray fisher"), map, StormrayQuest * 10 + race, water);
        PrepareVisitor(player, race);
        player.SetLevel(110);
        uint32 const unlockBit = sDB2Manager.GetQuestUniqueBitFlag(45727);
        Require(unlockBit && !sConditionMgr->IsPlayerMeetingCondition(&player, task->ConditionID), "Missing Stormray unlock gate");
        player.SetRewardedQuest(45727);
        player.SetQuestCompletedBit(unlockBit, true);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(StormrayQuest) == MAX_QUEST_LOG_SIZE, "The Stormray task admitted an unskilled visitor");
        player.SetSkill(SKILL_FISHING, 1, 75, 800);
        player.UpdateWorldQuestAreaTasks(StormrayZone, StormrayZone);
        Require(player.FindQuestSlot(StormrayQuest) == MAX_QUEST_LOG_SIZE, "The Stormray task started outside its fishing area");
        player.RefreshWorldQuestAreaTasks();
        Require((player.FindQuestSlot(StormrayQuest) < MAX_QUEST_LOG_SIZE) != baseline, "Stormray task activation differs at the original map point");
        if (baseline)
            continue;

        GameObject bobber;
        Require(bobber.Create(25180000 + race, FishingBobber, &map, 1, water, G3D::Quat(0, 0, 0, 1), 255, GO_STATE_READY),
            "Native Stormray fishing bobber did not load");
        uint32 caught = 0;
        for (unsigned attempt = 0; attempt < 400 && !player.WorldQuestCompleted(StormrayQuest); ++attempt)
        {
            Loot loot;
            bobber.getFishLoot(&loot, &player);
            WorldPackets::Loot::LootResponse response;
            loot.BuildLootResponse(response, &player, ALL_PERMISSION);
            for (auto const& item : response.Items)
                if (item.Loot.ItemID == StormrayItem)
                {
                    player.StoreLootItem(item.LootListID - 1, &loot);
                    caught += item.Quantity;
                }
        }
        Require(caught == 10 && player.WorldQuestCompleted(StormrayQuest) && !player.CanRewardWorldQuest(quest) && !player.HasItemCount(StormrayItem),
            "The ten open-water Stormray catches did not complete and reward the task");
        bobber.ResetMap();
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Huge Stormrays was unavailable at its original map point\n" :
        "PASS Huge Stormrays activates at its original map point and rewards actual open-water catches for both factions\n");
}

void CheckStormrayPool(bool baseline)
{
    auto* quest = sQuestDataStore->GetQuestTemplate(StormrayQuest);
    auto const* poolTemplate = sObjectMgr->GetGameObjectTemplate(StormrayPool);
    Require(quest && poolTemplate && sPhaseStore.LookupEntry(StormrayPhase), "Stormray native quest, pool or phase is missing");
    if (baseline)
    {
        Require(!sObjectMgr->GetGOData(StormraySpawn), "The original Stormray pool was unexpectedly placed");
        Require(poolTemplate->GetLootId() == 65098, "The original school loot ID differs");
        Require(!LootTemplates_Gameobject.GetLootFor(65098), "The original school unexpectedly has loot at its old ID");
        std::cout << "EXPECTED COUNTERFACTUAL: the Stonescar Gorge pool is absent and points to empty loot\n";
        return;
    }

    auto const* rotation = (sQuestDataStore->*Access(FishingUpdateTag{}))(StormrayQuest, quest->QuestInfoID, 10941);
    Require(rotation && rotation->AreaIDs == std::vector<uint32>{StormrayArea} && poolTemplate->GetLootId() == StormrayPool,
        "The existing rotation area or the restored school loot link differs");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, StormrayQuest * 10 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(2780.0f, 2323.0f);
        auto* pool = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, StormrayPool, StormraySpawn));
        Require(pool && map.IsInWater(pool->GetPositionX(), pool->GetPositionY(), pool->GetPositionZ() - 0.3f),
            "The Stonescar Gorge pool did not load at fishing water");

        LootPlayer player(KeepSession(map, "Stonescar Gorge fisher"), map, StormrayQuest * 10 + race, pool->GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.GetPhaseMgr().NotifyStoresReloaded();
        player.SetRewardedQuest(45727);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(45727), true);
        player.RefreshWorldQuestAreaTasks();
        Require(!player.InSamePhase(pool), "The unskilled visitor can see the Stormray school");
        player.SetSkill(SKILL_FISHING, 1, 75, 800);
        if (race == RACE_HUMAN)
        {
            Require(!sQuestDataStore->GetWorldQuest(quest) && !player.InSamePhase(pool), "The school appeared before rotation");
            Require((sQuestDataStore->*Access(FishingGenerateTag{}))(rotation, rotation->worldQuest), "Stormray rotation did not start");
        }
        player.RefreshWorldQuestAreaTasks();
        Advance(player, 400);
        Require(player.GetQuestStatus(StormrayQuest) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(pool),
            "An eligible visitor cannot reach the school in the active rotation");
        for (unsigned attempt = 0; attempt < 10 && !player.WorldQuestCompleted(StormrayQuest); ++attempt)
        {
            pool->SetLootState(GO_READY);
            Require(CatchFish(player, *pool, StormrayItem), "The original fishing hole yielded no objective fish");
        }
        Advance(player, 400);
        Require(player.WorldQuestCompleted(StormrayQuest) && !player.CanRewardWorldQuest(quest) && !player.InSamePhase(pool),
            "The school did not finish, award once and leave the fisher's active quest phase");
        std::cout << "PASS Stonescar Gorge pool loot, reward and personal phase for race " << unsigned(race) << '\n';
    }
}

template <std::size_t N>
void CheckFishingVariants(FishingVariant const (&variants)[N], bool baseline, bool missingRotation = false)
{
    for (FishingVariant const& route : variants)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
        auto const* object = sObjectMgr->GetGameObjectTemplate(route.Pool);
        auto const* spawn = sObjectMgr->GetGOData(route.Spawn);
        auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
        auto const* unlock = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
        std::cout << "Fishing route " << route.Quest << ", condition " << (task ? task->ConditionID : 0)
            << ", fishing skill " << (task ? task->FiltMinSkillValue : 0) << '\n';
        Require(quest && quest->IsWorld(), "Missing fishing world quest");
        Require(object && object->type == GAMEOBJECT_TYPE_FISHINGHOLE, "Missing fishing hole");
        Require(unlock && unlock->PrevQuestID[0] == route.Unlock && task->FiltMinSkillID == SKILL_FISHING && task->FiltMinSkillValue == 75,
            "Unexpected fishing quest admission record");
        auto const* rotation = (sQuestDataStore->*Access(FishingUpdateTag{}))(route.Quest, quest->QuestInfoID, route.Variable);
        if (baseline)
        {
            Require(object->GetLootId() == route.EmptyLoot && !LootTemplates_Gameobject.GetLootFor(route.EmptyLoot),
                "The original broken fishing pool loot link was not reproduced");
            Require(missingRotation ? spawn && !rotation : !spawn && rotation && rotation->AreaIDs.empty(),
                "The original missing fishing rotation or pool was not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL: original fishing route unavailable for " << route.Quest << '\n';
            continue;
        }

        Require(spawn && object->GetLootId() == route.Pool && sPhaseStore.LookupEntry(route.Phase) && rotation && rotation->Timer == 43200 &&
            std::find(rotation->AreaIDs.begin(), rotation->AreaIDs.end(), route.Area) != rotation->AreaIDs.end(),
            "The alternate Stormray pool, loot or rotation area has not been restored");
        for (uint8 race : {RACE_HUMAN, RACE_ORC})
        {
            Map map(MapId, route.Quest * 10 + race, 0, DIFFICULTY_NONE);
            map.LoadGrid(spawn->posX, spawn->posY);
            auto* pool = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, route.Pool, route.Spawn));
            Require(pool && map.IsInWater(pool->GetPositionX(), pool->GetPositionY(), pool->GetPositionZ() - 0.3f),
                "The alternate Stormray school did not load at fishing water");
            LootPlayer player(KeepSession(map, "Alternate Stormray fisher"), map, route.Quest * 10 + race, pool->GetPosition());
            PrepareVisitor(player, race);
            player.SetLevel(110);
            player.SetSkill(SKILL_FISHING, 1, 74, 800);
            player.GetPhaseMgr().NotifyStoresReloaded();
            uint32 zone, area;
            player.GetZoneAndAreaId(zone, area);
            if (zone != route.Zone || area != route.Area)
                std::cout << "Actual fishing zone and area " << zone << ' ' << area << '\n';
            Require(zone == route.Zone && area == route.Area && !player.InSamePhase(pool), "The alternate school has the wrong launch area or phase");
            if (race == RACE_HUMAN)
                Require((sQuestDataStore->*Access(FishingGenerateTag{}))(rotation, rotation->worldQuest), "The alternate Stormray rotation did not start");
            player.RefreshWorldQuestAreaTasks();
            Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The alternate school admitted a locked visitor");
            player.SetRewardedQuest(route.Unlock);
            player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(route.Unlock), true);
            player.RefreshWorldQuestAreaTasks();
            Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The alternate school ignored the fishing skill threshold");
            player.SetSkill(SKILL_FISHING, 1, 75, 800);
            player.RefreshWorldQuestAreaTasks();
            Advance(player, 400);
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(pool) &&
                std::none_of(std::begin(variants), std::end(variants), [&player, &route](FishingVariant const& other)
                {
                    return other.Quest != route.Quest && player.HasPhaseId(other.Phase);
                }), "The alternate rotation did not expose its own school exclusively");
            for (unsigned attempt = 0; attempt < 10 && !player.WorldQuestCompleted(route.Quest); ++attempt)
            {
                pool->SetLootState(GO_READY);
                Require(CatchFish(player, *pool, route.Item), "The alternate fishing school did not yield a quest fish");
            }
            Advance(player, 400);
            Require(player.WorldQuestCompleted(route.Quest) && !player.CanRewardWorldQuest(quest) && !player.InSamePhase(pool),
                "The alternate school did not reward once and remove the active phase");
            std::cout << "PASS fishing school " << route.Quest << " for race " << unsigned(race) << '\n';
        }
        const_cast<WorldQuest*>(sQuestDataStore->GetWorldQuest(quest))->ResetTime = GameTime::GetGameTime();
    }
}

void CheckFishingRoutes()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.Baseline", false);
    LoadFishingRoutes(baseline);
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.BrokenIslesVariants", false))
    {
        CheckFishingVariants(BrokenIslesVariants, sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.BrokenIslesBaseline", false), true);
        return;
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.LivelyVariants", false))
    {
        CheckFishingVariants(LivelyStormrayVariants, sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.LivelyBaseline", false), true);
        return;
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.VariantBaseline", false))
    {
        CheckFishingVariants(StormrayVariants, true);
        return;
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.StormrayVariants", false))
    {
        CheckFishingVariants(StormrayVariants, false);
        return;
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.StormrayPool", false))
    {
        CheckStormrayPool(baseline);
        return;
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.Stormray", false))
    {
        CheckStormray(baseline);
        return;
    }
    for (FishingRoute const& route : Routes)
    {
        std::cout << "Fishing world quest " << route.QuestId << " in area " << route.Area << std::endl;
        Quest const* quest = sQuestDataStore->GetQuestTemplate(route.QuestId);
        auto task = sQuestV2CliTaskStore.LookupEntry(route.QuestId);
        auto data = sObjectMgr->GetGOData(route.Spawn);
        auto object = sObjectMgr->GetGameObjectTemplate(route.Pool);
        Require(quest && quest->IsWorld() && task && task->FiltMinSkillID == SKILL_FISHING && task->FiltMinSkillValue == 75 && data && object &&
            object->type == GAMEOBJECT_TYPE_FISHINGHOLE && object->GetLootId() == (baseline ? route.OldLoot : route.Pool),
            "Native fishing quest or original fishing-hole data differs");
        Require(LootTemplates_Gameobject.GetLootFor(route.Pool) && !LootTemplates_Gameobject.GetLootFor(route.OldLoot),
            "The objective fish template or original empty reference differs");
        auto registration = (sQuestDataStore->*Access(FishingUpdateTag{}))(route.QuestId, quest->QuestInfoID, 0);
        Require(registration && registration->Timer == 43200 && !registration->EventID &&
            registration->AreaIDs == (baseline ? std::vector<uint32>{} : std::vector<uint32>{route.Area}),
            "Native fishing rotation or area differs");
        auto rotation = (sQuestDataStore->*Access(FishingGenerateTag{}))(registration, registration->worldQuest);
        Require(rotation && rotation->ResetTime > GameTime::GetGameTime(), "Fishing quest did not rotate in");
        for (uint8 race : {RACE_HUMAN, RACE_ORC})
        {
            Map map(MapId, route.QuestId * 10 + race, 0, DIFFICULTY_NONE);
            map.LoadGrid(data->posX, data->posY);
            auto pool = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, route.Pool, route.Spawn));
            Require(pool && pool->isSpawned(), "The original fishing hole did not load");
            LootPlayer player(KeepSession(map, "Legion fisher"), map, route.QuestId * 10 + race, pool->GetPosition());
            PrepareVisitor(player, race);
            player.SetLevel(110);
            player.GetPhaseMgr().NotifyStoresReloaded();
            uint32 zone, area;
            player.GetZoneAndAreaId(zone, area);
            Require(zone == quest->QuestSortID && area == route.Area && !player.InSamePhase(pool),
                "Original terrain or inactive fishing phase differs");
            uint32 const unlockBit = sDB2Manager.GetQuestUniqueBitFlag(41694);
            Require(unlockBit && !sConditionMgr->IsPlayerMeetingCondition(&player, task->ConditionID), "Missing native unlock gate");
            player.SetRewardedQuest(41694);
            player.SetQuestCompletedBit(unlockBit, true);
            player.RefreshWorldQuestAreaTasks();
            Require(player.FindQuestSlot(route.QuestId) == MAX_QUEST_LOG_SIZE, "The fishing task admitted an unskilled visitor");
            player.SetSkill(SKILL_FISHING, 1, 75, 800);
            player.RefreshWorldQuestAreaTasks();
            Advance(player, 500);
            if (baseline)
            {
                Require(player.FindQuestSlot(route.QuestId) == MAX_QUEST_LOG_SIZE && !player.InSamePhase(pool),
                    "Original broken rotation activated its fishing task or phase");
                continue;
            }
            Require(player.FindQuestSlot(route.QuestId) < MAX_QUEST_LOG_SIZE && player.HasPhaseId(route.Phase) && player.InSamePhase(pool),
                "The rotating fishing task did not activate its original pool phase");
            uint32 catches = 0;
            while (!player.WorldQuestCompleted(route.QuestId) && catches < 10)
            {
                // Repeated visits to an available pool exercise each catch through native fishing-hole loot.
                pool->SetLootState(GO_READY);
                Require(CatchFish(player, *pool, route.Item), "The original fishing hole did not award its objective fish");
                ++catches;
            }
            Advance(player, 500);
            Require(catches >= 4 && player.WorldQuestCompleted(route.QuestId) && !player.CanRewardWorldQuest(quest) &&
                !player.HasPhaseId(route.Phase), "Full catches did not consume the objective and exit the pool phase exactly once");
        }
        const_cast<WorldQuest*>(rotation)->ResetTime = GameTime::GetGameTime();
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: all seven rotations had neither a start area nor linked pool loot\n" :
        "PASS seven Legion fishing world quests activate their own pools and reward actual catches for both factions\n");
    if (!baseline)
        CheckFishingVariants(StormrayVariants, false);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFishingRoutes, false); }
