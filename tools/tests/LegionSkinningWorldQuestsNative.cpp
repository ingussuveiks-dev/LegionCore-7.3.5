#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "WorldStateMgr.h"
#include <fstream>

struct SkinningUpdateTag
{
    using Type = WorldQuestUpdate const* (QuestDataStoreMgr::*)(uint32, uint32, uint32);
    friend Type Access(SkinningUpdateTag);
};
template struct FixtureAccess<SkinningUpdateTag, &QuestDataStoreMgr::GetWorldQuestUpdate>;

struct SkinningGenerateTag
{
    using Type = WorldQuest const* (QuestDataStoreMgr::*)(WorldQuestUpdate const*, WorldQuestTemplate const*);
    friend Type Access(SkinningGenerateTag);
};
template struct FixtureAccess<SkinningGenerateTag, &QuestDataStoreMgr::GenerateWorldQuest>;

namespace
{
constexpr uint32 MapId = 1220, Skinning = 8613;
struct SkinningRoute { uint32 QuestId, Item, Beast, Spawn, Zone, Unlock, AreaGroup, Variable; bool RestoredRotation = false; };
constexpr SkinningRoute Routes[] = {
    {41233, 134131, 96146, 14553749, 7503, 41694, 4341, 10896},
    {41323, 134807, 89013, 268815, 7334, 41694, 4168, 10987},
    {41324, 134808, 90313, 267500, 7334, 41694, 4168, 10988},
    {41333, 134810, 100409, 286880, 7558, 41694, 0, 10992},
    {41340, 134814, 110667, 284770, 7541, 45727, 4276, 10998},
    {41343, 134817, 107667, 289219, 7541, 45727, 0, 11001},
    {41343, 134817, 111387, 146703751, 7541, 45727, 0, 11001},
    {41238, 134132, 94687, 284291, 7503, 41694, 4341, 10900, true},
    {41238, 134132, 94691, 283742, 7503, 41694, 4341, 10900, true},
    {41322, 134806, 89386, 266311, 7334, 41694, 4168, 10986, true},
    {41322, 134806, 90480, 266178, 7334, 41694, 4168, 10986, true},
    {41334, 134811, 106467, 281338, 7558, 41694, 4273, 10993, true},
    {41336, 134812, 107803, 291301, 7541, 45727, 4276, 10994, true},
    {41337, 134813, 93313, 285126, 7558, 41694, 4273, 10995, true},
    {41337, 134813, 93314, 12924713, 7558, 41694, 4273, 10995, true},
    {41342, 134816, 93095, 291652, 7541, 45727, 4276, 11000, true},
    {41342, 134816, 91569, 288897, 7541, 45727, 4276, 11000, true}
};

void ShadowSkinningTable(std::string const& table, std::string const& filter)
{
    auto const staging = "native_skinning_" + table;
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + staging + " LIKE legion_world." + table).c_str());
    WorldDatabase.DirectExecute(("INSERT INTO " + staging + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " LIKE " + staging).c_str());
    WorldDatabase.DirectExecute(("INSERT INTO " + table + " SELECT * FROM " + staging).c_str());
}

void ApplySkinningMigration(std::string const& migration)
{
    for (unsigned replay = 0; replay < 2; ++replay)
    {
        std::ifstream input(migration);
        Require(input.is_open(), "Cannot open the skinning migration");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
        Require(input.eof(), "Cannot read the skinning migration");
    }
}

void LoadSkinningRoutes(bool baseline, std::string const& objectiveMigration, std::string const& rotationMigration)
{
    std::string const quests = "(41233,41238,41322,41323,41324,41333,41334,41336,41337,41340,41342,41343)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowSkinningTable("world_quest_update", "QuestID IN" + quests);
    if (!objectiveMigration.empty())
    {
        ShadowSkinningTable("quest_objectives", "QuestID IN" + quests);
        ApplySkinningMigration(objectiveMigration);
    }
    if (!rotationMigration.empty())
    {
        ShadowSkinningTable("quest_template", "ID IN" + quests);
        ApplySkinningMigration(rotationMigration);
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(14553749,268815,267500,286880,284770,289219,146703751,284291,283742,266311,266178,281338,291301,"
        "285126,12924713,291652,288897)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE skinning_loot_template AS SELECT * FROM legion_world.skinning_loot_template "
        "WHERE Entry IN(96146,89013,90313,100409,110667,107667,111387,94687,94691,89386,90480,106467,107803,93313,93314,93095,91569)");
    if (baseline)
        WorldDatabase.DirectExecute("UPDATE world_quest_update SET AreaID='' WHERE QuestID IN(41333,41343)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionSkinningWorldQuests.inc"
        , 12);

    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_skinning_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_skinning_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sDB2Manager.LoadHotfixData();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146704000);
    sObjectMgr->LoadCreatures();
    Require((LootTemplates_Skinning.*Access(LoadLootTableTag{}))(), "The original skinning loot did not load");
    sQuestDataStore->LoadWorldQuestTemplates();
    Require(sQuestDataStore->GetWorldQuestMap()->empty(), "Fixture loaded persisted skinning rotations");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    auto spell = sSpellMgr->GetSpellInfo(Skinning);
    Require(spell && spell->HasEffect(SPELL_EFFECT_SKINNING), "Legion native skinning spell differs");
}

class SkinnableCorpse : public Creature
{
public:
    SkinnableCorpse(LootPlayer& player, uint32 entry, uint32 guid) : Creature(false)
    {
        Map* map = player.GetMap();
        Require(Create(guid, map, 1, entry, 0, ALLIANCE, player.GetPositionX(), player.GetPositionY(), player.GetPositionZ(), 0) &&
            map->AddToMap(static_cast<Creature*>(this)), "Could not publish the real skinning beast");
        SetLootRecipient(&player);
        Require(GetLootRecipient() == &player, "Native corpse loot could not resolve the skinner");
        SetHealth(0);
        setDeathState(JUST_DIED);
        Require(HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE) && loot.isLooted(), "The real creature did not become a skinnable empty corpse");
    }

    ~SkinnableCorpse()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

bool Skin(LootPlayer& player, SkinnableCorpse& corpse, SkinningRoute const& route)
{
    Require(player.CastSpell(&corpse, Skinning, false) == SPELL_CAST_OK, "The native spell rejected an eligible corpse");
    Advance(player, 4000);
    Require(!corpse.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE), "Native spell did not skin the corpse");
    Require(player.GetLootGUID() == corpse.GetGUID() && corpse.loot.GetGUID(), "Native skinning did not open the player's corpse loot");
    WorldPackets::Loot::LootResponse response;
    corpse.loot.BuildLootResponse(response, &player, OWNER_PERMISSION);
    auto skin = std::find_if(response.Items.begin(), response.Items.end(), [&](auto const& item) { return item.Loot.ItemID == route.Item; });
    if (skin != response.Items.end())
    {
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        uint32 const before = player.GetItemCount(route.Item);
        take.Loot.push_back({corpse.loot.GetGUID(), skin->LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        uint32 const after = player.GetItemCount(route.Item);
        if (after != before + 1 && !player.WorldQuestCompleted(route.QuestId))
        {
            ItemPosCountVec position;
            auto const storage = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, route.Item, skin->Quantity);
            auto const* item = sObjectMgr->GetItemTemplate(route.Item);
            std::cerr << "Skinning loot item " << route.Item << " quantity=" << skin->Quantity << " before=" << before
                << " after=" << after << " storage=" << unsigned(storage) << " carry-limit=" << (item ? item->GetMaxCount() : -1)
                << " stack=" << (item ? item->GetMaxStackSize() : 0) << '\n';
            Require(false, "The native loot request did not store the displayed skinning objective");
        }
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = corpse.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return skin != response.Items.end();
}

void CheckObjective(uint32 questId, uint32 item, uint32 amount)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    Require(quest && quest->GetObjectives().size() == 1, "Missing skinning objective");
    auto const& objective = quest->GetObjectives().front();
    Require(objective.Type == QUEST_OBJECTIVE_ITEM && objective.ObjectID == int32(item) && objective.Amount == int32(amount),
        "Wrong skinning objective or amount");
}

void CheckSkinning()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionSkinningWorldQuests.Baseline", false);
    bool const originalObjectives = sConfigMgr->GetBoolDefault("LegionSkinningWorldQuests.OriginalObjectives", false);
    bool const originalCarryLimit = sConfigMgr->GetBoolDefault("LegionSkinningWorldQuests.OriginalCarryLimit", false);
    bool const originalRotations = sConfigMgr->GetBoolDefault("LegionSkinningWorldQuests.OriginalRotations", false);
    LoadSkinningRoutes(baseline, sConfigMgr->GetStringDefault("LegionSkinningWorldQuests.Migration", ""),
        sConfigMgr->GetStringDefault("LegionSkinningWorldQuests.RotationMigration", ""));
    uint32 const amount = originalObjectives ? 8 : 12;
    for (auto const& route : Routes)
        CheckObjective(route.QuestId, route.Item, amount);
    if (originalObjectives)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: twelve skinning tasks request eight items each\n";
        return;
    }

    auto const* scale = sObjectMgr->GetItemTemplate(134814);
    auto const& hotfixes = sDB2Manager.GetHotfixData();
    bool const publishedScale = std::any_of(hotfixes.begin(), hotfixes.end(), [](auto const& hotfix)
    {
        return PAIR64_HIPART(hotfix.first) == sItemSparseStore.GetTableHash() && hotfix.second == 134814;
    });
    Require(scale && scale->GetMaxCount() == (originalCarryLimit ? 1 : 12) && scale->GetMaxStackSize() == 1 &&
        !scale->GetLimitCategory() && publishedScale != originalCarryLimit, "Storm Drake Scale inventory and client hotfix do not match");

    uint32 attemptIndex = 0;
    uint32 corpseGuid = 10000;
    for (SkinningRoute const& route : Routes)
    {
        if (baseline && route.AreaGroup)
            continue;
        if (originalCarryLimit && route.Item != 134814)
            continue;
        if (originalRotations && !route.RestoredRotation)
            continue;
        std::cout << "Skinning world quest " << route.QuestId << " from " << route.Beast << std::endl;
        Quest const* quest = sQuestDataStore->GetQuestTemplate(route.QuestId);
        auto task = sQuestV2CliTaskStore.LookupEntry(route.QuestId);
        auto condition = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
        auto data = sObjectMgr->GetCreatureData(route.Spawn);
        Require(quest && quest->IsWorld() && quest->AreaGroupID == route.AreaGroup && data && data->id == route.Beast &&
            condition && condition->PrevQuestID[0] == route.Unlock &&
            task->FiltMinSkillID == SKILL_SKINNING && task->FiltMinSkillValue == 75,
            "Native skinning task, unlock or creature differs");
        if (route.AreaGroup)
            Require(sDB2Manager.GetAreasForGroup(route.AreaGroup) == std::vector<uint32>{route.Zone}, "Incorrect native skinning area group");
        auto registration = (sQuestDataStore->*Access(SkinningUpdateTag{}))(route.QuestId, quest->QuestInfoID, route.Variable);
        if (originalRotations)
        {
            Require(!registration && quest->QuestSortID == (route.QuestId == 41336 ? 7558 : route.Zone),
                "Original missing skinning rotation or Musken zone mismatch was not reproduced");
            continue;
        }
        Require(quest->QuestSortID == route.Zone, "The skinning task was assigned to the wrong zone");
        auto const expectedAreas = baseline || (route.AreaGroup && !route.RestoredRotation) ?
            std::vector<uint32>{} : std::vector<uint32>{route.Zone};
        Require(registration && registration->VariableID == route.Variable && registration->Timer == 43200 && !registration->EventID &&
            registration->AreaIDs == expectedAreas,
            "Skinning rotation timing or area differs");
        auto rotation = (sQuestDataStore->*Access(SkinningGenerateTag{}))(registration, registration->worldQuest);
        Require(rotation && rotation->ResetTime > GameTime::GetGameTime(), "Skinning quest did not rotate in");
        for (uint8 race : {RACE_HUMAN, RACE_ORC})
        {
            uint32 const playerGuid = route.QuestId * 100 + ++attemptIndex;
            Map map(MapId, playerGuid, 0, DIFFICULTY_NONE);
            map.LoadGrid(data->posX, data->posY);
            LootPlayer player(KeepSession(map, "Legion skinner"), map, playerGuid, Position(data->posX, data->posY, data->posZ));
            PrepareVisitor(player, race);
            player.SetLevel(110);
            uint32 zone, area;
            player.GetZoneAndAreaId(zone, area);
            Require(zone == route.Zone, "The original skinnable creature is outside its task zone");
            uint32 const unlockBit = sDB2Manager.GetQuestUniqueBitFlag(route.Unlock);
            Require(unlockBit && !sConditionMgr->IsPlayerMeetingCondition(&player, task->ConditionID), "Missing native unlock gate");
            player.SetRewardedQuest(route.Unlock);
            player.SetQuestCompletedBit(unlockBit, true);
            player.RefreshWorldQuestAreaTasks();
            Require(player.FindQuestSlot(route.QuestId) == MAX_QUEST_LOG_SIZE, "The skinning task admitted an unskilled visitor");
            player.SetSkill(SKILL_SKINNING, 1, 800, 800);
            if (route.RestoredRotation)
            {
                uint32 const unrelated = route.Zone == 7503 ? 7541 : 7503;
                player.UpdateWorldQuestAreaTasks(unrelated, unrelated);
                Require(player.FindQuestSlot(route.QuestId) == MAX_QUEST_LOG_SIZE, "The restored task activated in another zone");
            }
            player.RefreshWorldQuestAreaTasks();
            if (baseline)
            {
                Require(player.FindQuestSlot(route.QuestId) == MAX_QUEST_LOG_SIZE, "Original broken rotation activated its skinning task");
                continue;
            }
            Require(player.FindQuestSlot(route.QuestId) < MAX_QUEST_LOG_SIZE && player.HasQuestForItem(route.Item),
                "The rotating skinning quest did not recognize the original quest item");
            if (route.Item == 134814 && !originalCarryLimit)
            {
                ItemPosCountVec position;
                Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, route.Item, amount) == EQUIP_ERR_OK &&
                    player.CanTakeMoreSimilarItems(route.Item, amount + 1) == EQUIP_ERR_ITEM_MAX_COUNT,
                    "Twelve scales must fit and the thirteenth must hit the ordinary carry limit");
            }
            uint32 gathered = 0;
            for (unsigned attempt = 0; attempt < 1200 && !player.WorldQuestCompleted(route.QuestId); ++attempt)
            {
                SkinnableCorpse corpse(player, route.Beast, ++corpseGuid);
                if (Skin(player, corpse, route))
                {
                    ++gathered;
                    if (gathered < amount)
                        Require(!player.WorldQuestCompleted(route.QuestId), "Skinning task granted its reward before the last item");
                }
            }
            Require(gathered == amount && player.WorldQuestCompleted(route.QuestId) && !player.CanRewardWorldQuest(quest) && !player.HasItemCount(route.Item),
                "Real skinning loot did not satisfy and reward the task once");
        }
        const_cast<WorldQuest*>(rotation)->ResetTime = GameTime::GetGameTime();
    }
    if (originalRotations)
        std::cout << "EXPECTED COUNTERFACTUAL: six skinning tasks had no rotation and Musken was indexed under the wrong zone\n";
    else if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL: both rotating skinning tasks lacked an area binding\n";
    else
        std::cout << "PASS all twelve Legion skinning rotations reward at twelve skins from native sources for both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSkinning, false); }
