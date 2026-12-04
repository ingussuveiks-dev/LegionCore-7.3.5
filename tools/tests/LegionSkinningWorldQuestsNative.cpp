#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "WorldStateMgr.h"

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
struct SkinningRoute { uint32 QuestId, Item, Beast, Spawn, Zone, Unlock; };
constexpr SkinningRoute Routes[] = {
    {41333, 134810, 100409, 286880, 7558, 41694},
    {41343, 134817, 107667, 289219, 7541, 45727},
    {41343, 134817, 111387, 146703751, 7541, 45727}
};

void LoadSkinningRoutes(bool baseline)
{
    LoadBarrensQuests(
#include "LegionSkinningWorldQuests.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(286880,289219,146703751)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE skinning_loot_template AS SELECT * FROM legion_world.skinning_loot_template WHERE Entry IN(100409,107667,111387)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update WHERE QuestID IN(41333,41343)");
    if (baseline)
        WorldDatabase.DirectExecute("UPDATE world_quest_update SET AreaID=''");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_skinning_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_skinning_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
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
        Require(player.GetItemCount(route.Item) == before + 1 || player.WorldQuestCompleted(route.QuestId),
            "The native loot request did not store the displayed skinning objective");
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = corpse.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return skin != response.Items.end();
}

void CheckSkinning()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionSkinningWorldQuests.Baseline", false);
    LoadSkinningRoutes(baseline);
    uint32 playerGuid = 0;
    uint32 corpseGuid = 10000;
    for (SkinningRoute const& route : Routes)
    {
        std::cout << "Skinning world quest " << route.QuestId << " from " << route.Beast << std::endl;
        Quest const* quest = sQuestDataStore->GetQuestTemplate(route.QuestId);
        auto task = sQuestV2CliTaskStore.LookupEntry(route.QuestId);
        auto condition = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
        auto data = sObjectMgr->GetCreatureData(route.Spawn);
        Require(quest && quest->IsWorld() && data && data->id == route.Beast && condition && condition->PrevQuestID[0] == route.Unlock &&
            task->FiltMinSkillID == SKILL_SKINNING && task->FiltMinSkillValue == 75,
            "Native skinning task, unlock or creature differs");
        auto registration = (sQuestDataStore->*Access(SkinningUpdateTag{}))(route.QuestId, quest->QuestInfoID, 0);
        Require(registration && registration->Timer == 43200 && !registration->EventID &&
            registration->AreaIDs == (baseline ? std::vector<uint32>{} : std::vector<uint32>{route.Zone}),
            "Skinning rotation timing or area differs");
        auto rotation = (sQuestDataStore->*Access(SkinningGenerateTag{}))(registration, registration->worldQuest);
        Require(rotation && rotation->ResetTime > GameTime::GetGameTime(), "Skinning quest did not rotate in");
        for (uint8 race : {RACE_HUMAN, RACE_ORC})
        {
            Map map(MapId, ++playerGuid, 0, DIFFICULTY_NONE);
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
            player.RefreshWorldQuestAreaTasks();
            if (baseline)
            {
                Require(player.FindQuestSlot(route.QuestId) == MAX_QUEST_LOG_SIZE, "Original broken rotation activated its skinning task");
                continue;
            }
            Require(player.FindQuestSlot(route.QuestId) < MAX_QUEST_LOG_SIZE && player.HasQuestForItem(route.Item),
                "The rotating skinning quest did not recognize the original quest item");
            uint32 gathered = 0;
            for (unsigned attempt = 0; attempt < 220 && !player.WorldQuestCompleted(route.QuestId); ++attempt)
            {
                SkinnableCorpse corpse(player, route.Beast, ++corpseGuid);
                if (Skin(player, corpse, route))
                    ++gathered;
            }
            Require(gathered == 8 && player.WorldQuestCompleted(route.QuestId) && !player.CanRewardWorldQuest(quest) && !player.HasItemCount(route.Item),
                "Real skinning loot did not satisfy and reward the work order once");
        }
        const_cast<WorldQuest*>(rotation)->ResetTime = GameTime::GetGameTime();
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: both rotating skinning tasks lacked an area binding\n" :
        "PASS both Legion skinning rotations reward real skins from all original creature types for both factions\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSkinning, false); }
