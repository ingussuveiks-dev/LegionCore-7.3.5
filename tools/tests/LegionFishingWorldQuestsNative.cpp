#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "EventObjectData.h"
#include "MovementPackets.h"
#include "SmartScriptMgr.h"
#include "WorldStateMgr.h"
#include <fstream>

void AddSC_SmartScripts();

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
constexpr FishingVariant HerbalismVariants[] = {
    {41299, 247607, 137202, 7608, 6781, 10969, 62227, 140958, 45727, 7541},
    {41529, 248022, 137310, 7571, 6208, 11176, 65104, 140951, 41694, 7334}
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
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(25179013,25179046,25179016,25179003,25179000,25179047,25179048,25300001,25300002,25300003) OR (id IN(247586,260006,260007,254058,247583,260004,260005,259930,259931,247607,248022) AND map=1220)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(254054,247584,247489,254057,247581,254059,254060,35591,247587,254055,254056,247586,260006,260007,254058,247583,260004,260005,259930,259931,247607,248022,247388)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(254054,247584,247489,254057,247581,254059,254060,64266,65095,65098,247587,254055,254056,64269,64270,247586,260006,260007,65097,254058,247583,260004,260005,259930,259931,65092,65094,64264,62227,65104,247607,248022)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE fishing_loot_template AS SELECT * FROM legion_world.fishing_loot_template WHERE Entry IN(7541,8337)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=371919 AND id=103846");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=103846");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE original_cluster_scripts LIKE legion_world.smart_scripts");
    WorldDatabase.DirectExecute("INSERT INTO original_cluster_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=103846 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts LIKE original_cluster_scripts");
    WorldDatabase.DirectExecute("INSERT INTO smart_scripts SELECT * FROM original_cluster_scripts");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE (zoneId=7503 AND entry IN(401,402,403,405)) OR (zoneId=7334 AND entry IN(110,401,402,403,404,406)) OR (zoneId=7558 AND entry IN(403,404,405,406)) OR (zoneId=7541 AND entry IN(128,129,401,402,403,404,405,409))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND ((ConditionTypeOrReference=9 AND ConditionValue1 IN(41243,41270,41609,41610,41611,41612,41613)) OR (SourceGroup=7541 AND SourceEntry IN(128,129,401,402,403,404,405,409)) OR (SourceGroup=7503 AND SourceEntry IN(403,405)) OR (SourceGroup=7334 AND SourceEntry IN(110,401,404,406)) OR (SourceGroup=7558 AND SourceEntry=406))) OR (SourceTypeOrReferenceId=4 AND SourceGroup IN(254055,254056,247586,260006,260007,254058,247583,260004,260005,259930,259931,62227,65104,247607,248022)) OR (SourceTypeOrReferenceId=18 AND SourceGroup=103846) OR (SourceTypeOrReferenceId=22 AND SourceEntry=103846)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update "
        "WHERE QuestID IN(41243,41265,41269,41270,41274,41275,41296,41299,41529,41596,41597,41598,41599,41602,41603,41609,41610,41611,41612,41613,41614,41615)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template AS SELECT * FROM legion_world.quest_template "
        "WHERE ID IN(40960,41166,41243,41265,41269,41270,41274,41275,41296,41299,41529,41596,41597,41598,41599,41602,41603,41609,41610,41611,41612,41613,41614,41615)");
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.ClusterBaseline", false))
    {
        WorldDatabase.DirectExecute("DELETE FROM world_quest_update WHERE QuestID=41296");
        WorldDatabase.DirectExecute("DELETE FROM conditions WHERE (SourceTypeOrReferenceId=23 AND ConditionTypeOrReference=60 AND ConditionValue1=41296) OR (SourceTypeOrReferenceId=18 AND SourceGroup=103846) OR (SourceTypeOrReferenceId=22 AND SourceEntry=103846)");
        WorldDatabase.DirectExecute("DELETE FROM smart_scripts WHERE entryorguid=103846 AND source_type=0 AND id=0");
        WorldDatabase.DirectExecute("DELETE FROM npc_spellclick_spells WHERE npc_entry=103846 AND spell_id=205682");
        WorldDatabase.DirectExecute("INSERT INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type,add_npc_flag) VALUES (103846,205682,1,0,1)");
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.HerbalismBaseline", false))
    {
        WorldDatabase.DirectExecute("DELETE FROM world_quest_update WHERE QuestID IN(41299,41529)");
        WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=23 AND ConditionTypeOrReference=60 AND ConditionValue1 IN(41299,41529)");
        WorldDatabase.DirectExecute("UPDATE quest_template SET AreaGroupID=4674 WHERE ID=41529");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET Data1=IF(entry=247607,62227,65104) WHERE entry IN(247607,248022) AND type=50");
    }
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
        , std::size(Routes) + std::size(StormrayVariants) + std::size(LivelyStormrayVariants) +
            std::size(BrokenIslesVariants) + std::size(HerbalismVariants) + 4);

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
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 371920);
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadCreatures();
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.Cluster", false) &&
        !sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.ClusterBaseline", false))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
        sSmartScriptMgr->LoadSmartAIFromDB();
    }
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    (LootTemplates_Fishing.*Access(LoadLootTableTag{}))();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadWorldQuestTemplates();
    Require(sQuestDataStore->GetWorldQuestMap()->empty(), "Fixture loaded persisted fishing rotations");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

bool TakeObjectiveLoot(LootPlayer& player, GameObject& object, uint32 objectiveItem)
{
    Loot* loot = object.IsPersonal() ? player.GetPersonalLoot(object.GetGUID()) : &object.loot;
    Require(loot, "Native gathering object did not publish loot state");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    bool caught = false;
    for (auto const& item : response.Items)
    {
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({loot->GetGUID(), item.LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        caught |= item.Loot.ItemID == objectiveItem;
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = object.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return caught;
}

bool CatchFish(LootPlayer& player, GameObject& pool, uint32 fish)
{
    pool.Update(1000);
    pool.Use(&player);
    return TakeObjectiveLoot(player, pool, fish);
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

void CheckHerbalismVariants(bool baseline)
{
    constexpr uint32 Herbalism = 195114;
    auto const* opener = sSpellMgr->GetSpellInfo(Herbalism);
    Require(opener && opener->HasEffect(SPELL_EFFECT_OPEN_LOCK), "The native Legion Herbalism spell is missing");
    auto const* foxflower = sObjectMgr->GetGameObjectTemplate(247388);
    Require(foxflower && foxflower->GetLootId() == 62227 &&
        LootTemplates_Gameobject.HaveQuestLootFor(62227), "The shared Flourishing Foxflower receipt changed");

    for (FishingVariant const& route : HerbalismVariants)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
        auto const* object = sObjectMgr->GetGameObjectTemplate(route.Pool);
        auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
        auto const* unlock = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
        Require(quest && quest->IsWorld() && object && object->type == GAMEOBJECT_TYPE_GATHERING_NODE && object->GetLockId() == 29 &&
            unlock && unlock->PrevQuestID[0] == route.Unlock && task->FiltMinSkillID == SKILL_HERBALISM && task->FiltMinSkillValue == 75,
            "The herbalism quest or its original node data differs");
        auto const* rotation = (sQuestDataStore->*Access(FishingUpdateTag{}))(route.Quest, quest->QuestInfoID, route.Variable);
        if (baseline)
        {
            Require(!rotation && object->GetLootId() == route.EmptyLoot, "The missing herbalism schedule and wrong loot were not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL: unregistered herbalism quest " << route.Quest << '\n';
            continue;
        }
        Require(rotation && rotation->Timer == 43200 && !rotation->EventID && object->GetLootId() == route.Pool &&
            LootTemplates_Gameobject.HaveQuestLootFor(route.Pool), "The herbalism schedule or objective loot is missing");

        for (uint8 race : {RACE_HUMAN, RACE_ORC})
        {
            auto const* start = sObjectMgr->GetGOData(route.Spawn);
            Require(start, "The quest plant start position did not load");
            auto const spawns = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=%u AND map=1220 AND areaId=%u ORDER BY guid", route.Pool, route.Area);
            Require(spawns && spawns->GetRowCount() >= 10, "The herbalism route has fewer than ten placed plants");
            Map map(MapId, route.Quest * 10 + race, 0, DIFFICULTY_NONE);
            LootPlayer player(KeepSession(map, "Herbalism world quest"), map, route.Quest * 10 + race,
                Position(start->posX, start->posY, start->posZ, start->orientation));
            PrepareVisitor(player, race);
            player.SetLevel(110);
            player.GetPhaseMgr().NotifyStoresReloaded();
            player.SetSkill(SKILL_HERBALISM, 1, 74, 800);
            if (race == RACE_HUMAN)
                Require((sQuestDataStore->*Access(FishingGenerateTag{}))(rotation, rotation->worldQuest), "Herbalism rotation did not start");
            player.RefreshWorldQuestAreaTasks();
            Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The herbalism quest admitted a locked visitor");
            player.SetRewardedQuest(route.Unlock);
            player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(route.Unlock), true);
            player.RefreshWorldQuestAreaTasks();
            Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The quest ignored its herbalism threshold");
            player.SetSkill(SKILL_HERBALISM, 1, 75, 800);
            player.RefreshWorldQuestAreaTasks();
            Advance(player, 400);
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasPhaseId(route.Phase),
                "The herbalist cannot enter the active quest phase");

            unsigned collected = 0;
            do
            {
                uint32 const guid = spawns->Fetch()[0].GetUInt32();
                auto const* spawn = sObjectMgr->GetGOData(guid);
                Require(spawn, "A placed quest plant was not loaded");
                map.LoadGrid(spawn->posX, spawn->posY);
                auto* plant = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, route.Pool, guid));
                Require(plant && player.InSamePhase(plant), "The real plant is missing in the active herbalism phase");
                map.PlayerRelocation(&player, plant->GetPositionX(), plant->GetPositionY(), plant->GetPositionZ(), plant->GetOrientation());
                plant->Update(10000);
                Require(plant->getLootState() == GO_READY, "The placed plant has not reached native loot readiness");
                Require(player.CastSpell(plant, Herbalism, false) == SPELL_CAST_OK, "Native Legion Herbalism did not start");
                Tick(player, 5000);
                Require(player.GetLootGUID() == plant->GetGUID() && TakeObjectiveLoot(player, *plant, route.Item),
                    "Herbalism did not open the native quest loot");
                ++collected;
            } while (collected < 10 && spawns->NextRow());
            Advance(player, 400);
            Require(collected == 10 && player.WorldQuestCompleted(route.Quest) && !player.CanRewardWorldQuest(quest) && !player.HasPhaseId(route.Phase),
                "Ten gathered herbs must award once and close their quest phase");
            std::cout << "PASS gathering quest " << route.Quest << " for race " << unsigned(race) << '\n';
        }
    }
}

void CheckFjarnskagglCluster(bool baseline)
{
    constexpr uint32 QuestId = 41296, Cluster = 103846, Guid = 371919, Phase = 6780, Unlock = 45727;
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto const* placement = sObjectMgr->GetCreatureData(Guid);
    auto const* task = sQuestV2CliTaskStore.LookupEntry(QuestId);
    Require(quest && quest->IsWorld() && placement && task && task->FiltMinSkillID == SKILL_HERBALISM &&
        task->FiltMinSkillValue == 75 && quest->GetObjectives().size() == 1 &&
        quest->GetObjectives().front().ObjectID == 103847 && quest->GetObjectives().front().Amount == 1,
        "The 7.3.5 cluster objective or placement differs");
    auto const* rotation = (sQuestDataStore->*Access(FishingUpdateTag{}))(QuestId, quest->QuestInfoID, 10966);
    if (baseline)
    {
        Require(!rotation, "The original missing Fjarnskaggl Cluster schedule was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: unregistered Fjarnskaggl Cluster world quest\n";
        return;
    }
    Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == std::vector<uint32>{StormrayZone},
        "The cluster rotation or area is missing");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, QuestId * 10 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(placement->posX, placement->posY);
        auto* cluster = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Cluster, Guid));
        Require(cluster && cluster->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "The placed cluster has no native spellclick");
        LootPlayer player(KeepSession(map, "Fjarnskaggl Cluster"), map, QuestId * 10 + race, cluster->GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.GetPhaseMgr().NotifyStoresReloaded();
        player.SetSkill(SKILL_HERBALISM, 1, 75, 800);
        if (race == RACE_HUMAN)
            Require((sQuestDataStore->*Access(FishingGenerateTag{}))(rotation, rotation->worldQuest), "Cluster rotation did not start");
        player.RefreshWorldQuestAreaTasks();
        Require(!player.HasPhaseId(Phase) && !cluster->HandleSpellClick(&player), "An unqualified herbalist could gather the cluster");
        player.SetRewardedQuest(Unlock);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
        player.RefreshWorldQuestAreaTasks();
        Advance(player, 400);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(cluster), "The active cluster is hidden");

        auto const pos = cluster->GetPosition();
        map.PlayerRelocation(&player, pos.GetPositionX() + 30.0f, pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        Require(!cluster->HandleSpellClick(&player), "A distant gatherer could interact with the cluster");
        map.PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        Require(cluster->HandleSpellClick(&player), "The qualified herbalist could not interact with the cluster");
        Tick(player, 400);
        Require(player.GetQuestObjectiveData(QuestId, 103847) == 0 && !player.WorldQuestCompleted(QuestId),
            "The click granted progress before the gathering spell landed");
        Tick(player, 6000);
        Advance(player, 400);
        if (!player.WorldQuestCompleted(QuestId))
            std::cout << "Cluster status " << player.GetQuestStatus(QuestId) << ", progress "
                << player.GetQuestObjectiveData(QuestId, 103847) << '\n';
        Require(player.WorldQuestCompleted(QuestId) && !player.CanRewardWorldQuest(quest) && !player.HasPhaseId(Phase) &&
            !cluster->HandleSpellClick(&player), "Native spellclick failed to reward the cluster once and remove its phase");
        std::cout << "PASS gathering cluster 41296 for race " << unsigned(race) << '\n';
    }
}

void LoadWhirlpoolRoute()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template AS SELECT * FROM legion_world.quest_template WHERE ID IN(40960,41166,41271,41694)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid BETWEEN 25310151 AND 25310155");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(246318,251950,35591)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=251950");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE fishing_loot_template AS SELECT * FROM legion_world.fishing_loot_template WHERE Entry=7558");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject AS SELECT * FROM legion_world.eventobject WHERE guid IN(410400,410401)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject_template AS SELECT * FROM legion_world.eventobject_template WHERE entry IN(2610,2611)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=13 AND entryorguid IN(2610,2611)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=7558 AND entry=1703");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=7558 AND SourceEntry=1703) OR (SourceTypeOrReferenceId=3 AND SourceGroup=7558 AND SourceEntry=139279) OR (SourceTypeOrReferenceId=4 AND SourceGroup=251950) OR (SourceTypeOrReferenceId=22 AND SourceId=13 AND SourceEntry=2610)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update WHERE QuestID=41271");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionWhirlpoolQuest.inc"
        , 4);

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadFishingBaseSkillLevel();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25310156);
    ObjectAccessor::SetGuidSize(HighGuid::EventObject, 410402);
    sObjectMgr->LoadGameobjects();
    sEventObjectDataStore->LoadEventObjectTemplates();
    sEventObjectDataStore->LoadEventObjects();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    (LootTemplates_Fishing.*Access(LoadLootTableTag{}))();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadWorldQuestTemplates();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    HashMapHolder<GameObject>::SetSize(500);
    HashMapHolder<EventObject>::SetSize(500);
}

void AcknowledgeWhirlpool(LootPlayer& player, Position const& destination, uint32 area)
{
    Require(player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(destination) < 0.1f,
        "The whirlpool failed to request its actual near teleport");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.IsBeingTeleported() && player.GetPosition().GetExactDist(destination) < 0.1f &&
        player.GetCurrentAreaID() == area, "The native transfer acknowledgement did not arrive in the expected area");
}

bool ReelWhirlpoolLine(LootPlayer& player, GameObject& school, GameObject& bobber, uint32 fish)
{
    auto& map = *player.GetMap();
    // Advance the bite window with the original float update and owner packet.
    bobber.SetRespawnTime(1);
    for (unsigned step = 0; step < 20 && bobber.getLootState() == GO_NOT_READY; ++step)
        bobber.Update(500);
    Require(bobber.getLootState() == GO_READY && bobber.GetOwnerGUID() == player.GetGUID() && bobber.GetPhases().empty(),
        "The owned, unphased float did not reach its bite window");
    WorldPackets::GameObject::GameObjectUse hook{WorldPacket(CMSG_GAME_OBJ_USE)};
    hook.Guid = bobber.GetGUID();
    player.GetSession()->HandleGameObjectUse(hook);
    bool caught = false;
    if (player.GetLootGUID() == school.GetGUID())
        caught = TakeObjectiveLoot(player, school, fish);
    else if (player.GetLootGUID() == bobber.GetGUID())
    {
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = bobber.GetGUID();
        player.GetSession()->HandleLootRelease(close);
    }
    bobber.Delete();
    map.RemoveAllObjectsInRemoveList();
    return caught;
}

bool HookWhirlpoolSchool(LootPlayer& player, GameObject& school, uint32 fish)
{
    auto& map = *player.GetMap();
    auto bobber = new GameObject;
    Require(bobber->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), FishingBobber, &map, player.GetPhaseMask(),
        school.GetPosition(), G3D::Quat(0, 0, 0, 1), 255, GO_STATE_READY), "The original fishing float could not be created");
    player.AddGameObject(bobber);
    Require(map.AddToMap(bobber), "The original fishing float could not be published");
    return ReelWhirlpoolLine(player, school, *bobber, fish);
}

bool CastWhirlpoolLine(LootPlayer& player, GameObject& school, uint32 fish)
{
    constexpr uint32 Fishing = 131476; // The ordinary cast selected by the fishing action.
    auto& map = *player.GetMap();
    Position const bank{2923.0f, 8233.0f, -71.8f, 1.72f};
    Require(!map.IsInWater(bank.GetPositionX(), bank.GetPositionY(), bank.GetPositionZ()), "The fisher's ledge is submerged");
    Move(player, bank);
    player.SetInWater(false);
    unsigned floated = 0;
    SpellCastResult result = SPELL_CAST_OK;
    for (unsigned attempt = 0; attempt < 50; ++attempt)
    {
        result = player.CastSpell(&player, Fishing, true);
        Advance(player, 200);
        if (auto* bobber = player.GetGameObject(Fishing))
        {
            ++floated;
            if (bobber->GetEntry() == FishingBobber && bobber->IsWithinDist(&school, 3.9f))
                return ReelWhirlpoolLine(player, school, *bobber, fish);
            bobber->Delete();
            map.RemoveAllObjectsInRemoveList();
        }
        player.CastStop();
    }
    std::cerr << "Whirlpool casting state: floats=" << floated << " last cast=" << unsigned(result) << '\n';
    return false;
}

struct WhirlpoolSession
{
    explicit WhirlpoolSession(WorldSession* session) : Account(session->GetAccountId())
    {
        Require(Sessions.try_emplace(Account, WorldSessionPtr(session, [](WorldSession*) {})).second,
            "The fishing fixture already contains this account");
    }

    ~WhirlpoolSession() { Sessions.erase(Account); }

private:
    SessionMap& Sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    uint32 Account;
};

void RefreshWhirlpoolForOnlineAngler(LootPlayer& player)
{
    WhirlpoolSession session(player.GetSession());
    sQuestDataStore->QueueWorldQuestTaskRefreshes();
}

void CheckWhirlpool(std::string const& mode)
{
    constexpr uint32 QuestId = 41271, SkillUnlock = 41694, Zone = 7558, Cove = 8331, Phase = 6331;
    constexpr uint32 Albino = 139279, Ordinary = 124112, School = 251950, Vortex = 246318;
    Position const ocean{2672.0f, 7927.0f, -1.7f}, arrival{2936.0f, 8228.0f, -71.7f}, shoreline{2672.0f, 7918.0f, 0.0f};
    if (mode == "OriginalData")
    {
        auto original = WorldDatabase.Query("SELECT ObjectID,Amount,(SELECT COUNT(*) FROM world_quest_update WHERE QuestID=41271),"
            "(SELECT COUNT(*) FROM gameobject WHERE id=251950),(SELECT Data1 FROM gameobject_template WHERE entry=251950) "
            "FROM quest_objectives WHERE ID=282151 AND QuestID=41271");
        Require(original && original->Fetch()[0].GetUInt32() == 134569 && original->Fetch()[1].GetUInt32() == 10 &&
            !original->Fetch()[2].GetUInt64() && !original->Fetch()[3].GetUInt64() && original->Fetch()[4].GetUInt32() == 65093,
            "Original data no longer reproduces the stale item, absent rotation and unplaced schools");
        std::cout << "EXPECTED COUNTERFACTUAL original task had the beta item, no rotation and no fishing schools\n";
        return;
    }

    LoadWhirlpoolRoute();
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto const* task = sQuestV2CliTaskStore.LookupEntry(QuestId);
    auto const* unlock = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
    Require(quest && quest->IsWorld() && quest->GetObjectives().size() == 1 && quest->GetObjectives().front().ObjectID == Albino &&
        quest->GetObjectives().front().Amount == 8 && unlock && unlock->PrevQuestID[0] == SkillUnlock &&
        task->FiltMinSkillID == SKILL_FISHING && task->FiltMinSkillValue == 75,
        "The original Whirlpool quest conditions or corrected objective differ");
    auto const* rotation = (sQuestDataStore->*Access(FishingUpdateTag{}))(QuestId, quest->QuestInfoID, 10937);
    Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == std::vector<uint32>{Cove}, "The Whirlpool rotation has the wrong timing or start area");

    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, QuestId * 10 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(ocean.GetPositionX(), ocean.GetPositionY());
        map.LoadGrid(arrival.GetPositionX(), arrival.GetPositionY());
        auto* entrance = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(MapId, 2610, 410400));
        auto* exit = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(MapId, 2611, 410401));
        auto* visual = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Vortex, 25310151));
        Require(entrance && exit && visual && std::abs(map.GetHeight(arrival.GetPositionX(), arrival.GetPositionY(),
            arrival.GetPositionZ() + 0.2f, true, 3.0f) - arrival.GetPositionZ()) < 0.5f,
            "The original cave geometry or its placed vortexes could not load");
        Require(map.IsInWater(entrance->GetPositionX(), entrance->GetPositionY(), entrance->GetPositionZ()) &&
            map.IsInWater(exit->GetPositionX(), exit->GetPositionY(), exit->GetPositionZ()), "A whirlpool trigger lies outside its water");

        LootPlayer player(KeepSession(map, "Whirlpool visitor"), map, QuestId * 10 + race, ocean);
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.SetClientControl(&player, true);
        player.SetInWater(true);
        player.GetPhaseMgr().NotifyStoresReloaded();
        Advance(player, 400);
        entrance->Update(10);
        if (mode == "DispatcherBaseline")
        {
            Require(entrance->ActivatedForPlayer(&player) && !player.IsBeingTeleported(),
                "The old dispatcher no longer consumes the inactive entrance");
            std::cout << "EXPECTED COUNTERFACTUAL the old dispatcher consumed an inactive entrance\n";
            return;
        }
        bool const fishingBaseline = mode == "FishingBaseline";
        if (!fishingBaseline)
        {
            if (entrance->ActivatedForPlayer(&player) || player.IsBeingTeleported() || player.InSamePhase(visual))
                std::cerr << "Initial whirlpool state: triggered=" << entrance->ActivatedForPlayer(&player)
                    << " transfer=" << player.IsBeingTeleported() << " visible=" << player.InSamePhase(visual)
                    << " own phase=" << player.HasPhaseId(Phase) << " visual phase=" << visual->HasPhaseId(Phase)
                    << " rotation=" << bool(sQuestDataStore->GetWorldQuest(quest))
                    << " condition=" << sScriptMgr->IsEOMeetConditions(&player, entrance) << '\n';
            Require(!entrance->ActivatedForPlayer(&player) && !player.IsBeingTeleported() && !player.InSamePhase(visual),
                "An inactive exterior whirlpool consumed admission or showed a visual");
        }
        Require((sQuestDataStore->*Access(FishingGenerateTag{}))(rotation, rotation->worldQuest), "The Whirlpool rotation failed to start");
        if (fishingBaseline)
            player.GetPhaseMgr().NotifyStoresReloaded();
        else
            RefreshWhirlpoolForOnlineAngler(player);
        Advance(player, 400);
        if (mode == "PhaseRefreshBaseline")
        {
            Require(!player.InSamePhase(visual) && player.FindQuestSlot(QuestId) == MAX_QUEST_LOG_SIZE,
                "The old rotation dispatcher already refreshed the idle exterior visitor");
            std::cout << "EXPECTED COUNTERFACTUAL the former rotation did not show the whirlpool to an idle exterior visitor\n";
            return;
        }
        Require(player.InSamePhase(visual), "The active rotation did not show the exterior whirlpool");
        Require(player.FindQuestSlot(QuestId) == MAX_QUEST_LOG_SIZE, "The exterior phase admitted the cave task");
        if (fishingBaseline)
            Move(player, arrival);
        else
        {
            player.SetInWater(false);
            entrance->Update(10);
            Require(!entrance->ActivatedForPlayer(&player) && !player.IsBeingTeleported(), "A dry visitor consumed the active whirlpool");
            player.SetInWater(true);
            entrance->Update(10);
            AcknowledgeWhirlpool(player, arrival, Cove);
            entrance->Update(10);
            Require(!entrance->ActivatedForPlayer(&player), "A relocated visitor retained the exterior whirlpool receipt");
        }

        player.SetSkill(SKILL_FISHING, 1, 75, 800);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(QuestId) == MAX_QUEST_LOG_SIZE, "The locked visitor received the native fishing task");
        player.SetRewardedQuest(SkillUnlock);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(SkillUnlock), true);
        player.SetSkill(SKILL_FISHING, 1, 74, 800);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(QuestId) == MAX_QUEST_LOG_SIZE, "The fishing skill threshold was skipped");
        player.SetSkill(SKILL_FISHING, 1, 75, 800);
        player.RefreshWorldQuestAreaTasks();
        Advance(player, 400);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The qualified fisher did not receive the cave task");

        std::vector<GameObject*> schools;
        for (auto spawn : {25310153, 25310154, 25310155})
        {
            auto* pool = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, School, spawn));
            Require(pool && player.InSamePhase(pool) && map.IsInWater(pool->GetPositionX(), pool->GetPositionY(), pool->GetPositionZ() - 0.3f),
                "The placed Albino Barracuda school is not in visible cave water");
            auto const* info = pool->GetGOInfo();
            Require(info->GetLootId() == School && info->fishingHole.minRestock == 3 && info->fishingHole.maxRestock == 5,
                "The original school's loot route or restock changed");
            for (unsigned step = 0; step < 20 && pool->getLootState() == GO_NOT_READY; ++step)
                pool->Update(500);
            Require(pool->getLootState() == GO_READY, "A loaded school did not finish its native ready update");
            Move(player, pool->GetPosition());
            if (fishingBaseline)
            {
                Require(!HookWhirlpoolSchool(player, *pool, Albino) && !pool->GetUseCount(),
                    "The former unphased float unexpectedly selected its owner's phased school");
                std::cout << "EXPECTED COUNTERFACTUAL the former float could not select its owner's phased school\n";
                return;
            }
            if (schools.empty())
            {
                auto const phases = player.GetPhases();
                player.SetPhaseId({}, false);
                Require(!HookWhirlpoolSchool(player, *pool, Albino) && !pool->GetUseCount(),
                    "The float selected a school hidden from its owner");
                player.SetPhaseId(phases, false);
                Require(CastWhirlpoolLine(player, *pool, Albino), "A legitimate cast from the cave bank did not reach the Albino Barracuda school");
                Move(player, pool->GetPosition());
            }
            for (unsigned attempt = pool->GetUseCount(); attempt < 3 && !player.WorldQuestCompleted(QuestId); ++attempt)
            {
                auto const ready = pool->getLootState();
                auto const count = player.GetItemCount(Albino);
                bool const needed = player.HasQuestForItem(Albino);
                bool const caught = HookWhirlpoolSchool(player, *pool, Albino);
                if (!caught)
                    std::cerr << "Catch state: spawn=" << spawn << " attempt=" << attempt << " prior=" << unsigned(ready)
                        << " after=" << unsigned(pool->getLootState()) << " required=" << needed << " stored=" << count
                        << " used=" << pool->GetUseCount() << " quest=" << player.GetQuestStatus(QuestId) << '\n';
                Require(caught, "A ready school yielded no Albino Barracuda");
            }
            schools.push_back(pool);
        }
        Advance(player, 400);
        if (!player.WorldQuestCompleted(QuestId) || player.HasItemCount(Albino))
            std::cerr << "Whirlpool reward state: rewarded=" << player.WorldQuestCompleted(QuestId) << " stored=" << player.GetItemCount(Albino)
                << " quest=" << player.GetQuestStatus(QuestId) << '\n';
        Require(player.WorldQuestCompleted(QuestId) && !player.HasItemCount(Albino) && !player.CanRewardWorldQuest(quest),
            "Eight real fish did not yield one native reward");
        auto ordinarySchool = std::find_if(schools.begin(), schools.end(), [](GameObject const* pool)
        {
            return pool->getLootState() == GO_READY;
        });
        Require(ordinarySchool != schools.end(), "No ready school remains for ordinary catches");
        Move(player, (*ordinarySchool)->GetPosition());
        Require(HookWhirlpoolSchool(player, **ordinarySchool, Ordinary) && !player.HasItemCount(Albino),
            "A completed fisher could not catch ordinary fish, or received another objective item");

        Move(player, ocean);
        player.UpdateZone(Zone, Zone);
        sQuestDataStore->ResetWorldQuest(QuestId);
        RefreshWhirlpoolForOnlineAngler(player);
        Advance(player, 400);
        Require(!player.HasPhaseId(Phase) && !player.InSamePhase(visual) && !player.InSamePhase(*ordinarySchool),
            "Expired rotation left the vortex or the schools visible for an idle visitor");
        Move(player, exit->GetPosition());
        exit->Update(10);
        AcknowledgeWhirlpool(player, shoreline, Zone);
        entrance->Update(10);
        Require(!player.IsBeingTeleported() && !entrance->ActivatedForPlayer(&player), "The return bounced the fisher back into the cave");
        std::cout << "PASS Whirlpool entry, school loot, one reward, ordinary catches and exit after expiry, race " << unsigned(race) << '\n';
    }
}

void CheckFishingRoutes()
{
    auto const whirlpool = sConfigMgr->GetStringDefault("LegionFishingWorldQuests.Whirlpool", "");
    if (!whirlpool.empty())
    {
        CheckWhirlpool(whirlpool);
        return;
    }
    bool const baseline = sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.Baseline", false);
    LoadFishingRoutes(baseline);
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.Cluster", false))
    {
        CheckFjarnskagglCluster(sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.ClusterBaseline", false));
        return;
    }
    if (sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.HerbalismVariants", false))
    {
        CheckHerbalismVariants(sConfigMgr->GetBoolDefault("LegionFishingWorldQuests.HerbalismBaseline", false));
        return;
    }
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
