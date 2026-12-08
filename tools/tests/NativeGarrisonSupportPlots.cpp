#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AchievementMgr.h"
#include "GameObjectModel.h"
#include "Garrison.h"
#include "GarrisonMap.h"
#include "GarrisonMgr.h"
#include "MapInstanced.h"
#include "QuestPackets.h"

struct SupportEstateTag
{
    using Type = Garrison* Player::*;
    friend Type Access(SupportEstateTag);
};
template struct FixtureAccess<SupportEstateTag, &Player::_garrison>;

struct SupportPetControlTag
{
    using Type = bool Unit::*;
    friend Type Access(SupportPetControlTag);
};
template struct FixtureAccess<SupportPetControlTag, &Unit::m_ControlledByPlayer>;

namespace
{
constexpr uint32 Stonetooth = 81396;

struct Route
{
    uint32 Quest;
    uint32 Map;
    uint8 Race;
    uint32 PlotId;
    uint32 BuildingId;
    uint32 Giver;
    uint32 GiverSpawn;
    uint32 MainMob;
    uint32 Alias;
    uint32 DirectCount;
    uint32 AliasCount;
};

constexpr std::array<Route, 4> Routes{{
    {35154, 1153, RACE_ORC, 59, 61, 81688, 261336, 81362, 81398, 8, 13},
    {34192, 1159, RACE_HUMAN, 59, 61, 77730, 261433, 83628, 83629, 6, 6},
    {34193, 1330, RACE_ORC, 63, 29, 81981, 347884, 81967, 0, 17, 0},
    {36404, 1331, RACE_HUMAN, 63, 29, 85344, 261105, 85341, 0, 16, 0},
}};

class Estate final : public Garrison
{
public:
    Estate(Player& owner, uint32 map) : Garrison(&owner)
    {
        for (auto const* site : sGarrSiteLevelStore)
            if (site->MapID == map)
                _siteLevel[GARRISON_TYPE_GARRISON] = site;
        Require(_siteLevel[GARRISON_TYPE_GARRISON], "The native garrison site for this map is absent");
        InitializePlots(GARRISON_TYPE_GARRISON);
    }
};

void CheckRoute(Route const& route)
{
    uint32 const playerLow = 3500000 + route.Quest;
    MapInstanced parent(route.Map, 300);
    GarrisonMap map(route.Map, 300, playerLow, &parent, ObjectGuid::Create<HighGuid::Player>(playerLow));
    auto* giverSpawn = sObjectMgr->GetCreatureData(route.GiverSpawn);
    Require(map.IsGarrison() && giverSpawn && giverSpawn->id == route.Giver,
        "The original garrison site or its questgiver is missing");
    Position const giverPosition{giverSpawn->posX, giverSpawn->posY, giverSpawn->posZ, giverSpawn->orientation};
    LootPlayer player(KeepSession(map, "Garrison support"), map, playerLow, giverPosition);
    std::list<Creature*> givers;
    player.GetCreatureListWithEntryInGrid(givers, route.Giver, 15.f);
    auto const original = std::find_if(givers.begin(), givers.end(), [&](Creature const* actor)
    { return actor->GetDBTableGUIDLow() == route.GiverSpawn; });
    Require(original != givers.end(), "The original garrison questgiver did not enter the grid");
    auto* giver = *original;
    PrepareVisitor(player, route.Race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(110);
    Estate estate(player, route.Map);
    player.*Access(SupportEstateTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(SupportEstateTag{}) = nullptr; }
    } detach{player};

    auto* plot = estate.GetPlot(route.PlotId);
    Require(plot && !plot->BuildingInfo.PacketInfo, "The original pre-unlock plot is absent");
    auto* building = plot->CreateGameObject(&map, estate.GetFaction(), &estate);
    Require(building && map.AddToMap(building), "The original pre-unlock building did not publish");

    std::vector<Creature*> targets;
    Creature* leader = nullptr;
    uint32 directCount = 0, aliasCount = 0;
    for (auto guid : plot->BuildingInfo.Spawns)
    {
        auto* actor = guid.IsCreature() ? map.GetCreature(guid) : nullptr;
        if (!actor)
            continue;
        if (actor->GetEntry() == Stonetooth)
            leader = actor;
        if (actor->GetEntry() == route.MainMob)
        {
            ++directCount;
            targets.push_back(actor);
        }
        else if (actor->GetEntry() == route.Alias)
        {
            ++aliasCount;
            targets.insert(targets.begin(), actor);
        }
    }
    Require(directCount == route.DirectCount && aliasCount == route.AliasCount && (leader != nullptr) == (route.PlotId == 59),
        "The original empty garrison plot did not publish the matching actors");

    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest && quest->MinLevel >= 92, "The original minimum level of the support quest is missing");
    player.SetLevel(quest->MinLevel - 1);
    Require(!player.CanTakeQuest(quest, false), "The support quest admitted a low-level player");
    player.SetLevel(110);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver->GetGUID();
    accept.QuestID = route.Quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The native support quest did not start");
    auto kill = [&](Creature& actor, bool petKill)
    {
        player.Relocate(actor.GetPosition());
        actor.SetLootRecipient(&player);
        actor.LowerPlayerDamageReq(uint32(actor.GetMaxHealth()));
        if (petKill)
        {
            LootPet pet(player, map);
            pet.*Access(SupportPetControlTag{}) = true;
            pet.Kill(&actor, false);
        }
        else
            player.Kill(&actor, false);
        Advance(player, 150);
    };
    for (uint32 count = 0; count < 8; ++count)
    {
        kill(*targets[count], count == 0);
        Require(player.GetQuestObjectiveData(route.Quest, route.MainMob) == count + 1,
            "The original creature or hatchling did not give exactly one kill credit");
    }
    if (leader)
    {
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Eight goren skipped Stonetooth");
        kill(*leader, false);
    }
    Advance(player, 1200);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !plot->BuildingInfo.PacketInfo,
        "The actual combat objectives did not leave the plot ready for turn-in");
    player.Relocate(giver->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver->GetGUID();
    reward.QuestID = route.Quest;
    reward.ItemChoiceID = 0;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && plot->BuildingInfo.PacketInfo &&
        plot->BuildingInfo.PacketInfo->Active && plot->BuildingInfo.PacketInfo->GarrBuildingID == route.BuildingId,
        "The actual turn-in did not activate its original garrison building");
    std::cout << "PASS native garrison actors, pet credit and building activation " << route.Quest << '\n';

    plot->DeleteGameObject(&map);
    map.RemoveAllObjectsInRemoveList();
}

void CheckSupportPlots()
{
    auto count = WorldDatabase.Query("SELECT COUNT(*) FROM quest_template WHERE ID IN(34192,34193,35154,36404) "
        "OR ID IN (SELECT QuestID FROM mission_quest_link)");
    Require(count && count->Fetch()[0].GetUInt32() >= Routes.size(), "Missing original support quest data");
    LoadBarrensQuests(
#include "NativeGarrisonSupportPlots.inc"
        , count->Fetch()[0].GetUInt32(), 55000);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("garrison_building_creature", "plotID IN(59,63)");
    ShadowWorldTable("garrison_building_gameobject", "plotID IN(59,63)");
    ShadowWorldTable("creature", "guid IN(261336,261433,347884,261105)");
    ShadowWorldTable("creature_loot_template", "Entry IN(81362,81396,81398,83628,83629)");
    ShadowWorldTable("creature_queststarter", "quest IN(34192,34193,35154,36404)");
    ShadowWorldTable("creature_questender", "quest IN(34192,34193,35154,36404)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    for (auto const* sql : {"SET SESSION TRANSACTION READ WRITE", "CREATE TEMPORARY TABLE support_character_seed LIKE characters",
        "CREATE TEMPORARY TABLE characters LIKE support_character_seed"})
    {
        CharacterDatabase.DirectExecute(sql);
        CharacterDatabase.Execute(sql);
    }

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
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    LootIdSet loaded;
    Require(LootTemplates_Creature.LoadAndCollectLootIds(loaded) > 0, "Original garrison creature loot is missing");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    sGarrisonMgr.Initialize();
    std::unordered_map<uint32, std::vector<uint32>> maps;
    for (auto const& route : Routes)
        maps.emplace(route.Map, std::vector<uint32>{});
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    LoadGameObjectModelList(sWorld->GetDataPath());
    for (auto const& route : Routes)
        CheckRoute(route);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSupportPlots, false); }
