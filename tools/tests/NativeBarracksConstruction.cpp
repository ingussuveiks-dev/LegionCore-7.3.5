#define BARRACKS_BLUEPRINT_NATIVE_SUPPORT_ONLY
#include "NativeBarracksBlueprint.cpp"
#include "CreatureTextMgr.h"
#include "GarrisonMgr.h"
#include "GarrisonPackets.h"
#include "MapManager.h"
#include "MotionMaster.h"

void AddSC_garrison_instance();

struct BarracksMapsTag { using Type = std::vector<Map*> MapManager::*; friend Type Access(BarracksMapsTag); };
template struct FixtureAccess<BarracksMapsTag, &MapManager::i_maps>;
struct BarracksPlacementTag
{
    using Type = GarrisonError (Garrison::*)(uint32, uint32, bool) const;
    friend Type Access(BarracksPlacementTag);
};
template struct FixtureAccess<BarracksPlacementTag, &Garrison::CheckBuildingPlacement>;
struct BarracksTierTag
{
    using Type = GarrSiteLevelEntry const* (Garrison::*)[GARRISON_TYPE_MAX];
    friend Type Access(BarracksTierTag);
};
template struct FixtureAccess<BarracksTierTag, &Garrison::_siteLevel>;
struct BarracksPlotsTag
{
    using Type = void (Garrison::*)(uint8);
    friend Type Access(BarracksPlotsTag);
};
template struct FixtureAccess<BarracksPlotsTag, &Garrison::InitializePlots>;

namespace
{
constexpr uint32 BarracksBuilding = 26, BarracksPlot = 23;
struct ConstructionRoute
{
    BlueprintRoute const& BlueprintData;
    uint32 Site, Tier, Architect, PlaceTree, FinalizeTree, Receiver;
    uint64 ArchitectSpawn, ReceiverSpawn;
};
constexpr std::array<ConstructionRoute, 4> ConstructionRoutes{{
    {BlueprintRoutes[0],SITE_ID_GARRISON_HORDE,1,80600,36167,35753,78466,344883,344918},
    {BlueprintRoutes[2],SITE_ID_GARRISON_HORDE,2,86016,36167,35753,78466,347857,347863},
    {BlueprintRoutes[1],SITE_ID_GARRISON_HORDE,3,85806,36167,35753,78466,261234,261233},
    {BlueprintRoutes[3],SITE_ID_GARRISON_ALLIANCE,1,81369,36175,36173,79457,351736,351768}
}};

void CheckConstruction(ConstructionRoute const& construction, bool baseline)
{
    auto const& route = construction.BlueprintData;
    uint32 const playerId = 344610 + route.MapId;
    MapInstanced parent(route.MapId, 0);
    GarrisonMap home(route.MapId, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    auto& registered = (sMapMgr->*Access(BarracksMapsTag{})).at(route.MapId);
    Require(!registered, "The native actor fixture already has a base map");
    registered = &parent;
    parent.m_GarrisonedMaps.emplace(playerId, &home);
    struct Unregister
    {
        Map*& registration;
        MapInstanced& parent;
        uint32 playerId;
        ~Unregister() { parent.m_GarrisonedMaps.erase(playerId); registration = nullptr; }
    } unregister{registered, parent, playerId};
    home.CreateInstanceData(nullptr);
    Require(home.GetInstanceScript(), "The actual first garrison instance script was not registered");

    LootPlayer player(KeepSession(home, "Barracks owner"), home, playerId, SpawnPoint(route.GiverSpawn));
    PrepareVisitor(player, route.Race);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    if (construction.Tier == 1)
        Require(estate.Create(construction.Site, true), "The player's actual level-one garrison was not built");
    else
    {
        (estate.*Access(BarracksTierTag{}))[GARRISON_TYPE_GARRISON] = sGarrisonMgr.GetGarrSiteLevelEntry(construction.Site, construction.Tier);
        (estate.*Access(BarracksPlotsTag{}))(GARRISON_TYPE_GARRISON);
    }
    Require(estate.GetGarrisonMapID() == int32(route.MapId), "The loaded garrison is not the selected native tier");

    auto& giver = FindActor(player, route.Giver, route.GiverSpawn);
    if (route.Previous)
        player.SetRewardedQuest(route.Previous);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The Barracks quest offer did not start");
    auto const* placement = sObjectMgr->GetGOData(route.ChestSpawn);
    Require(placement, "The original blueprint location was not loaded");
    Move(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    if (!placement->PhaseID.empty())
        player.SetPhaseId({*placement->PhaseID.begin()}, false);
    auto* blueprint = player.FindNearestGameObject(route.Chest, 7.f);
    Require(blueprint, "The blueprint object did not publish");
    blueprint->Update(5000);
    TakeBlueprint(player, *blueprint);
    UseBlueprint(player);
    Require(estate.GetCountOfBluePrints() == 1, "The player did not acquire the actual blueprint");

    Move(player, SpawnPoint(construction.ArchitectSpawn));
    auto& architect = FindActor(player, construction.Architect, construction.ArchitectSpawn);
    Require(player.GetNPCIfCanInteractWith(architect.GetGUID(), UNIT_NPC_FLAG_NONE, UNIT_NPC_FLAG2_GARRISON_ARCHITECT) == &architect,
        "The original architect denied interaction");
    WorldPackets::Garrison::GarrisonPurchaseBuilding buy{WorldPacket(CMSG_GARRISON_PURCHASE_BUILDING)};
    buy.NpcGUID = architect.GetGUID();
    buy.BuildingID = BarracksBuilding;
    auto const* building = sGarrBuildingStore.AssertEntry(BarracksBuilding);
    player.SetMoney(uint64(building->GoldCost) * GOLD);
    player.ModifyCurrency(building->CurrencyTypeID, building->CurrencyQty);
    buy.PlotInstanceID = BarracksPlot;
    if (construction.Tier > 1)
    {
        uint32 candidate = std::numeric_limits<uint32>::max();
        for (auto* empty : estate.GetPlots())
        {
            uint32 const id = empty->PacketInfo.GarrPlotInstanceID;
            if ((estate.*Access(BarracksPlacementTag{}))(id, BarracksBuilding, false) == GARRISON_SUCCESS &&
                sGarrisonMgr.GetPlotFinalizeGOInfo(id))
                candidate = std::min(candidate, id);
        }
        buy.PlotInstanceID = candidate;
    }
    auto* plot = estate.GetPlot(buy.PlotInstanceID);
    Require(plot && !plot->BuildingInfo.PacketInfo, "The empty large plot is missing");
    player.SetMoney(0);
    player.GetSession()->HandleGarrisonPurchaseBuilding(buy);
    Require(!plot->BuildingInfo.PacketInfo, "The Barracks could be built without the required money");
    player.SetMoney(uint64(building->GoldCost) * GOLD);
    player.GetSession()->HandleGarrisonPurchaseBuilding(buy);
    Tick(player, 200);
    std::cout << "CASE Barracks placed on map " << route.MapId << " exists=" << bool(plot->BuildingInfo.PacketInfo)
        << " place=" << player.GetQuestObjectiveData(route.Quest, construction.PlaceTree)
        << " plot=" << buy.PlotInstanceID << std::endl;
    Require(plot->BuildingInfo.PacketInfo && !plot->BuildingInfo.PacketInfo->Active &&
        player.GetQuestObjectiveData(route.Quest, construction.PlaceTree) == 1 &&
        !player.GetQuestObjectiveData(route.Quest, construction.FinalizeTree), "The architect did not start an unfinished Barracks");
    if (!baseline && route.MapId == 1152)
    {
        home.GetInstanceScript()->Update(500);
        Require(giver.GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE,
            "The original Gazlowe did not start the first walk");
        WorldPackets::Garrison::GarrisonCancelConstruction cancel{WorldPacket(CMSG_GARRISON_CANCEL_CONSTRUCTION)};
        cancel.NpcGUID = architect.GetGUID();
        cancel.PlotInstanceID = buy.PlotInstanceID;
        player.GetSession()->HandleGarrisonCancelConstruction(cancel);
        home.GetInstanceScript()->Update(500);
        Require(!plot->BuildingInfo.PacketInfo && !player.GetQuestObjectiveData(route.Quest, route.Giver) &&
            player.GetMoney() == uint64(building->GoldCost) * GOLD, "Cancellation granted follow credit or failed to refund the native price");
        player.GetSession()->HandleGarrisonPurchaseBuilding(buy);
        Require(plot->BuildingInfo.PacketInfo && !plot->BuildingInfo.PacketInfo->Active &&
            !player.GetQuestObjectiveData(route.Quest, route.Giver), "The same plot could not be rebuilt safely");
        std::cout << "PASS cancellation and repeat purchase at the architect's table\n";
    }

    // Let the same native update process a construction time that has elapsed.
    plot->BuildingInfo.PacketInfo->TimeBuilt -= HOUR;
    estate.Update(120000);
    auto* finalizer = home.GetGameObject(plot->BuildingInfo.FinalizerGuid);
    auto* source = sGarrisonMgr.GetPlotFinalizeGOInfo(buy.PlotInstanceID);
    Require(finalizer && source && finalizer->GetEntry() == source->FactionInfo[estate.GetFaction()].GameObjectId,
        "The original plot finalization object did not appear");
    if (construction.Site == SITE_ID_GARRISON_HORDE)
    {
        if (baseline)
        {
            Require(player.GetQuestObjectiveData(route.Quest, route.Giver) == 1 &&
                giver.GetPosition().GetExactDist(SpawnPoint(route.GiverSpawn)) < 1.f,
                "The old version must reproduce credit at the architect's table");
            std::cout << "EXPECTED COUNTERFACTUAL Gazlowe awarded follow credit at his table without moving\n";
        }
        else
        {
            Require(!player.GetQuestObjectiveData(route.Quest, route.Giver), "The architect gave premature follow credit");
            home.GetInstanceScript()->Update(500);
            Require(giver.GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE,
                "Gazlowe did not start walking to the constructed plot");
            for (unsigned tick = 0; tick < 480 && giver.GetDistance(finalizer) > 3.f; ++tick)
            {
                giver.Update(250);
                home.MoveAllCreaturesInMoveList();
                home.GetInstanceScript()->Update(250);
            }
            Require(giver.GetDistance(finalizer) <= 3.f, "Gazlowe did not reach the native finalization site");
            Require(!player.GetQuestObjectiveData(route.Quest, route.Giver), "An owner who stayed at the table was credited");
            Move(player, finalizer->GetPosition());
            for (unsigned tick = 0; tick < 8; ++tick)
            {
                giver.Update(250);
                home.MoveAllCreaturesInMoveList();
                home.GetInstanceScript()->Update(250);
                Tick(player, 250);
            }
            Require(player.GetQuestObjectiveData(route.Quest, route.Giver) == 1, "The owner was not credited once on actual arrival");
            std::cout << "PASS native Gazlowe movement and owner arrival credit\n";
        }
    }
    Move(player, finalizer->GetPosition());
    finalizer->Update(5000);
    WorldPackets::GameObject::GameObjectUse finish{WorldPacket(CMSG_GAME_OBJ_USE)};
    finish.Guid = finalizer->GetGUID();
    player.GetSession()->HandleGameObjectUse(finish);
    Tick(player, 2500);
    Require(plot->BuildingInfo.PacketInfo->Active && player.GetQuestObjectiveData(route.Quest, construction.FinalizeTree) == 1,
        "The native Finalize Garrison Plot interaction did not activate and credit the building");
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The completed building did not make the quest returnable");
    if (construction.Receiver != route.Giver || baseline)
        Move(player, SpawnPoint(construction.ReceiverSpawn));
    auto& receiver = construction.Receiver == route.Giver ? giver : FindActor(player, construction.Receiver, construction.ReceiverSpawn);
    Reward(player, receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(Blueprint, false),
        "The real Barracks turn-in did not remove the blueprint and reward the quest");
    std::cout << "PASS Barracks architecture, plot finalization and native turn-in on map " << route.MapId << '\n';
}

void CheckBarracksConstruction()
{
    LoadBlueprintRoutes(true);
    sObjectMgr->LoadInstanceTemplate();
    sCreatureTextMgr->LoadCreatureTexts();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_instance();
    sScriptMgr->SwapScriptContext(true);
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGarrisonMgr.Initialize();
    bool const baseline = std::getenv("BARRACKS_CONSTRUCTION_BASELINE") != nullptr;
    for (auto const& route : ConstructionRoutes)
        if (!baseline || route.Tier == 1)
            CheckConstruction(route, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBarracksConstruction, false); }
