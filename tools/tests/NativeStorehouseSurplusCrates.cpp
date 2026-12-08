#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AchievementMgr.h"
#include "GameObjectModel.h"
#include "Garrison.h"
#include "GarrisonMap.h"
#include "GarrisonMgr.h"
#include "MapInstanced.h"
#include "QuestPackets.h"

struct StorehouseEstateTag
{
    using Type = Garrison* Player::*;
    friend Type Access(StorehouseEstateTag);
};
template struct FixtureAccess<StorehouseEstateTag, &Player::_garrison>;

namespace
{
constexpr uint32 SurplusMaterials = 118417;
constexpr uint32 OpeningKneeling = 6478;

struct StorehouseRoute
{
    uint32 Quest;
    uint32 Map;
    uint8 Race;
    uint32 Keeper;
    uint32 Crate;
    size_t Count;
};

constexpr StorehouseRoute Routes[] = {
    {37060, 1330, RACE_ORC, 79862, 237257, 16},
    {37087, 1331, RACE_HUMAN, 84857, 237039, 14},
};

class StorehouseEstate final : public Garrison
{
public:
    StorehouseEstate(Player& owner, uint32 map) : Garrison(&owner)
    {
        for (auto const* site : sGarrSiteLevelStore)
            if (site->MapID == map)
                _siteLevel[GARRISON_TYPE_GARRISON] = site;
        Require(_siteLevel[GARRISON_TYPE_GARRISON], "The native garrison site is missing");
        InitializePlots(GARRISON_TYPE_GARRISON);
    }
};

void MoveTo(LootPlayer& player, WorldObject const& target)
{
    Map* map = player.GetMap();
    map->LoadGrid(target.GetPositionX(), target.GetPositionY());
    map->PlayerRelocation(&player, target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
}

void OpenCrate(LootPlayer& player, GameObject& source)
{
    MoveTo(player, source);
    source.Update(5000);
    auto const* lock = sLockStore.LookupEntry(source.GetGOInfo()->GetLockId());
    Require(lock, "The original Storehouse lock is missing");
    bool kneelingLock = false;
    for (size_t i = 0; i < std::size(lock->Type); ++i)
        kneelingLock |= lock->Type[i] == LOCK_KEY_SKILL && lock->Index[i] == LOCKTYPE_OPEN_KNEELING;
    Require(kneelingLock, "The native crate does not use Opening Kneeling");
    SpellCastResult const cast = player.CastSpell(&source, OpeningKneeling, false);
    if (cast != SPELL_CAST_OK)
        throw std::runtime_error("The original chest opening cast failed with result " + std::to_string(cast));
    for (uint32 tick = 0; tick < 40 && player.GetLootGUID() != source.GetGUID(); ++tick)
        Advance(player, 100);
    Require(player.GetLootGUID() == source.GetGUID(), "The original chest did not publish loot");
}

void LootCrate(LootPlayer& player, GameObject& source, uint32 expectedCount)
{
    Require(source.ActivateToQuest(&player), "The original crate did not highlight for the quest");
    OpenCrate(player, source);
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "Missing loot for the original crate");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == SurplusMaterials &&
        response.Items.front().Quantity == 1, "The original crate did not offer exactly one quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(SurplusMaterials) == expectedCount, "The loot packet returned an unexpected number of crates");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckRoute(StorehouseRoute const& route, bool baseline)
{
    uint32 const playerLow = 4200000 + route.Quest;
    MapInstanced parent(route.Map, 300);
    GarrisonMap map(route.Map, 300, playerLow, &parent, ObjectGuid::Create<HighGuid::Player>(playerLow));
    Position const arrival = route.Race == RACE_ORC
        ? Position{5645.29f, 4515.25f, 120.08f} : Position{1820.07f, 231.618f, 72.9347f};
    LootPlayer player(KeepSession(map, "Storehouse quest"), map, playerLow, arrival);
    PrepareVisitor(player, route.Race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(105);
    StorehouseEstate estate(player, route.Map);
    player.*Access(StorehouseEstateTag{}) = &estate;
    struct Detach
    {
        LootPlayer& Player;
        ~Detach() { Player.*Access(StorehouseEstateTag{}) = nullptr; }
    } detach{player};

    auto* plot = estate.GetPlot(18);
    Require(plot, "The original Storehouse plot is missing");
    WorldPackets::Garrison::GarrisonBuildingInfo storehouse{};
    storehouse.GarrBuildingID = 51;
    storehouse.GarrPlotInstanceID = 18;
    storehouse.Active = true;
    plot->BuildingInfo.PacketInfo = storehouse;
    auto* building = plot->CreateGameObject(&map, estate.GetFaction(), &estate);
    Require(building && map.AddToMap(building), "The active Storehouse did not publish");

    Creature* keeper = nullptr;
    std::vector<GameObject*> crates;
    for (ObjectGuid const& guid : plot->BuildingInfo.Spawns)
    {
        if (auto* creature = guid.IsCreature() ? map.GetCreature(guid) : nullptr; creature && creature->GetEntry() == route.Keeper)
            keeper = creature;
        if (auto* object = guid.IsGameObject() ? map.GetGameObject(guid) : nullptr; object && object->GetEntry() == route.Crate)
            crates.push_back(object);
    }
    Require(keeper && crates.size() == route.Count, "The native Storehouse did not publish the exact keeper and crate placements");
    std::sort(crates.begin(), crates.end(), [](auto* first, auto* second) { return first->GetGUID() < second->GetGUID(); });
    Require(!crates.front()->ActivateToQuest(&player), "An unaccepted quest highlighted a surplus crate");
    MoveTo(player, *keeper);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = keeper->GetGUID();
    accept.QuestID = route.Quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The Storehouse keeper did not start the quest");
    if (baseline && route.Race == RACE_ORC)
    {
        Require(!crates.front()->ActivateToQuest(&player) && !crates.front()->GetGOInfo()->GetLootId(),
            "The original data did not reproduce the detached Horde crate");
        std::cout << "BASELINE original Horde crate has no loot for an accepted quest\n";
    }
    else
    {
        for (uint32 i = 0; i < 5; ++i)
        {
            LootCrate(player, *crates[i], i + 1);
            Require(player.GetQuestStatus(route.Quest) == (i == 4 ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE),
                "The quest did not require all five original crates");
        }
        Require(!crates[5]->ActivateToQuest(&player), "A completed quest still highlighted another crate");
        MoveTo(player, *keeper);
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = keeper->GetGUID();
        reward.QuestID = route.Quest;
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(SurplusMaterials),
            "The normal reward did not consume the five materials and complete the quest");
        std::cout << "PASS five original Storehouse crates and normal turn-in " << route.Quest << '\n';
    }
    plot->DeleteGameObject(&map);
    map.RemoveAllObjectsInRemoveList();
}

void CheckStorehouseCrates()
{
    auto const migration = sConfigMgr->GetStringDefault("StorehouseCrates.Migration", "");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    // Keep one native mission link and one quest visual for the corresponding loaders.
    ShadowWorldTable("mission_quest_link", "QuestID=42802");
    for (auto const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowWorldTable(table, "ID IN(30641,37060,37087,42802)");
    ShadowWorldTable("quest_objectives", "QuestID IN(30641,37060,37087,42802)");
    ShadowWorldTable("quest_visual_effect", "ID IN (SELECT ID FROM quest_objectives)");
    ShadowWorldTable("creature_queststarter", "quest IN(37060,37087)");
    ShadowWorldTable("creature_questender", "quest IN(37060,37087)");
    ShadowWorldTable("garrison_building_creature", "id IN(79862,84857) AND plotID=18 AND BuildID=51");
    ShadowWorldTable("garrison_building_gameobject", "id IN(237039,237257) AND plotID=18 AND BuildID=51");
    ShadowWorldTable("gameobject_loot_template", "Entry IN(237039,237257)");
    ShadowWorldTable("gameobject_template", "1=1");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 2, "The original crate loot tables did not load");
    sGarrisonMgr.Initialize();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1330, {}}, {1331, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1330, {}}, {1331, {}}});
    LoadGameObjectModelList(sWorld->GetDataPath());
    for (auto const& route : Routes)
        CheckRoute(route, migration.empty());
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckStorehouseCrates, false); }
