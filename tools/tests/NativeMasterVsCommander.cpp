#define SHIP_SHAPE_NATIVE_SUPPORT_ONLY
#include "NativeShipShape.cpp"
#undef SHIP_SHAPE_NATIVE_SUPPORT_ONLY

#include "DraenorShipyardUpgrades.h"
#include "Memory.h"

namespace
{
using namespace DraenorLegendaryFleet;
using GarrisonConst::Globals::ShipyardBuildingType;

void OpenFleet(LootPlayer& player, Creature& table)
{
    WorldPackets::Garrison::GarrisonOpenMissionNpcRequest open{WorldPacket(CMSG_OPEN_MISSION_NPC)};
    open.NpcGUID = table.GetGUID();
    open.GarrFollowerTypeID = GarrisonConst::FollowerType::Shipyard;
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
}

void ClaimMission(LootPlayer& player, Creature& table, uint32 record)
{
    WorldPackets::Garrison::GarrisonMissionBonusRoll claim{WorldPacket(CMSG_GARRISON_MISSION_BONUS_ROLL)};
    claim.NpcGUID = table.GetGUID();
    claim.MissionRecID = record;
    player.GetSession()->HandleGarrisonMissionBonusRoll(claim);
}

void RunMission(LootPlayer& player, Creature& table, uint32 record, std::vector<uint64> const& fleet, bool victory)
{
    auto& garrison = *player.GetGarrison();
    auto* mission = garrison.GetMissionByRecID(record);
    auto const* native = sGarrMissionStore.LookupEntry(record);
    Require(mission && mission->PacketInfo.State == MISSION_STATE_AVAILABLE && native && native->MaxFollowers <= fleet.size() &&
        native->MissionCost > 0 && native->MissionCostCurrencyTypesID == 1101, "The original paid mission must be offered");
    Require(!Find(record) || native->MissionCost == 150, "Every legendary fleet mission must cost the original 150 Oil");

    WorldPackets::Garrison::GarrisonStartMission start{WorldPacket(CMSG_GARRISON_START_MISSION)};
    start.NpcGUID = table.GetGUID();
    start.MissionRecID = record;
    start.FollowerDBIDs.assign(fleet.begin(), fleet.begin() + native->MaxFollowers);
    auto const oil = player.GetCurrency(1101);
    auto const dbId = mission->PacketInfo.DbID;
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS &&
        mission->PacketInfo.Duration == (Find(record) ? 172800u : 1800u) &&
        player.GetCurrency(1101) == oil - native->MissionCost, "The native table must charge Oil and start the original duration");
    WorldPackets::Garrison::GarrisonCompleteMission complete{WorldPacket(CMSG_GARRISON_COMPLETE_MISSION)};
    complete.NpcGUID = table.GetGUID();
    complete.MissionRecID = record;
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS, "The native packet must reject completion before the deadline");

    // Exercise the completion boundary without waiting for the private long missions.
    auto const now = GameTime::GetGameTime();
    mission->PacketInfo.StartTime = now - (mission->PacketInfo.Duration - 1);
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS, "The mission must remain active one second before the deadline");
    mission->PacketInfo.StartTime = now - mission->PacketInfo.Duration;
    mission->PacketInfo.SuccesChance = victory ? 100u : 1u;
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    mission = garrison.GetMissionByRecID(record);
    if (victory)
        Require(mission && mission->PacketInfo.State == MISSION_STATE_WAITING_BONUS &&
            mission->PacketInfo.DbID == dbId, "A real victory must retain the successful mission for its original claim packet");
    else
        Require(mission && mission->PacketInfo.DbID != dbId && mission->PacketInfo.State == MISSION_STATE_AVAILABLE,
            "The failed legendary mission must leave only a fresh attempt of the same original record");
}

void CheckLegendaryFleet(bool horde, bool fixed)
{
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    auto const& tutorial = horde ? HordeNavalTutorial : AllianceNavalTutorial;
    Position const tablePosition = horde ? Position{5382.31f, 4935.07f, 35.4765f} : Position{2137.82f, 379.35f, 16.3735f};
    uint32 const character = 360970 + unsigned(horde);
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    ZoneMap dock(site.DockMap, 348, 0, nullptr, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(site.DockMap), "The fleet probe needs isolated map slots");
    maps.at(DraenorMap) = &mainland;
    maps.at(site.DockMap) = &dock;
    auto detach = Trinity::make_unique_ptr_with_deleter(&dock, [&maps, &site](Map*)
    {
        maps.at(DraenorMap) = maps.at(site.DockMap) = nullptr;
    });

    LootPlayer player(KeepSession(mainland, "Draenic Sea Chart"), mainland, character, TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetSession()->SetServerControlledPlayer();
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, site);
    player.SetRewardedQuest(tutorial.Quest);
    player.SetRewardedQuest(BladefuryInfiltration::Quest);
    player.SetRewardedQuest(FinalAssault);
    auto& garrison = *player.GetGarrison();
    player.SetRewardedQuest(DraenorShipyardUpgrades::ForLevel(player, 2).Quest);
    Require(garrison.UpgradeShipyard(2) && garrison.GetShipyardLevel() == 2, "The owned shipyard needs the earlier paid level-two receipt");

    uint32 const spawn = horde ? FrostwallKhadgarSpawn : LunarfallKhadgarSpawn;
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == site.DockMap, "Missing the original faction Khadgar");
    Position const khadgarPosition{placement->posX - 2.f, placement->posY, placement->posZ};
    dock.LoadGrid(placement->posX, placement->posY);
    dock.LoadGrid(tablePosition.GetPositionX(), tablePosition.GetPositionY());
    auto* khadgar = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), DockKhadgar, spawn));
    auto* table = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), tutorial.Table, tutorial.TableSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(MasterVsCommander);
    Require(khadgar && table && quest && khadgar->hasInvolvedQuest(MasterVsCommander), "Missing the original legendary dock offer or table");
    PortToDock(player, dock, khadgarPosition);
    player.PrepareQuestMenu(khadgar->GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(MasterVsCommander), "Khadgar's menu must wait for Command of the Seas");
    Accept(player, *khadgar, MasterVsCommander);
    Require(!player.IsActiveQuest(MasterVsCommander), "The chart hunt must wait for Command of the Seas");
    player.SetRewardedQuest(DraenorShipyardUpgrades::CommandOfTheSeas);
    if (fixed)
    {
        player.PrepareQuestMenu(khadgar->GetGUID());
        Require(player.PlayerTalkClass->GetQuestMenu().HasItem(MasterVsCommander), "The upgraded faction dock must offer the chart quest");
    }
    Accept(player, *khadgar, MasterVsCommander);
    if (!fixed)
    {
        Require(!khadgar->hasQuest(MasterVsCommander) && !player.IsActiveQuest(MasterVsCommander),
            "The stock data must reproduce the missing offer");
        std::cout << "EXPECTED COUNTERFACTUAL missing Master vs. Commander offer for " << (horde ? "Horde" : "Alliance") << std::endl;
        return;
    }

    Require(player.IsActiveQuest(MasterVsCommander), "The true dock Khadgar must admit the legendary route");
    Require(player.AddItem(DraenicSeaChart, 1) && !player.CanRewardQuest(quest, false),
        "A chart with no mission receipt cannot turn in the legendary quest");
    player.DestroyItemCount(DraenicSeaChart, 1, true);
    garrison.AddMission(Missions.back().Record);
    Require(!garrison.GetMissionByRecID(Missions.back().Record), "The final mission cannot be inserted ahead of the actual sequence");

    auto const stage = [&] { return garrison.GetBuildingData(ShipyardBuildingType, BUILDING_DATA_LEGENDARY_FLEET_STAGE); };
    auto const claimStage = [&](std::size_t step)
    {
        auto const record = Missions[step].Record;
        Require(stage() == step, "Winning without claiming must leave the quest at the current mission");
        ClaimMission(player, *table, record);
        ClaimMission(player, *table, record);
        Require(stage() == step + 1, "Each mission claim must advance the sequence exactly once");
        std::cout << "POINT " << (horde ? "Horde" : "Alliance") << " mission " << record << " claimed stage " << stage() << std::endl;
    };
    player.ModifyCurrency(1101, 2000, false, true);
    std::vector<uint64> fleet;
    for (uint32 shipId : {529, 491, 470})
    {
        garrison.AddFollower(shipId);
        auto* ship = garrison.GetFollowerByID(shipId);
        Require(ship && ship->TypeID == GarrisonConst::FollowerType::Shipyard, "The real follower roster must be available");
        ship->PacketInfo.Quality = FOLLOWER_QUALITY_EPIC;
        fleet.push_back(ship->PacketInfo.DbID);
    }
    MoveVisitor(dock, player, tablePosition);
    OpenFleet(player, *table);
    uint32 const barrier = Blockade(BarrierSea, horde), south = Blockade(SouthSea, horde);
    Require(garrison.GetMissionByRecID(barrier) && !garrison.GetMissionByRecID(Missions.front().Record),
        "The original Barrier Sea blockade must gate the first mission");
    RunMission(player, *table, barrier, fleet, true);
    Require(garrison.GetBuildingData(ShipyardBuildingType, BUILDING_DATA_BARRIER_SEA_CLEARED_UNTIL) >= GameTime::GetGameTime() + WEEK - 2 &&
        garrison.GetMissionByRecID(Missions.front().Record), "A genuine blockade victory must open Barrier Sea for one week");
    ClaimMission(player, *table, barrier);
    RunMission(player, *table, Missions.front().Record, fleet, false);
    Require(stage() == 0 && !garrison.GetMissionByRecID(Missions[1].Record),
        "A lost mission cannot advance the legendary sequence");
    RunMission(player, *table, Missions.front().Record, fleet, true);
    claimStage(0);
    Require(stage() == 1 && garrison.GetMissionByRecID(south) && !garrison.GetMissionByRecID(Missions[1].Record),
        "The real first claim must advance once and the next mission must wait for South Sea");
    RunMission(player, *table, south, fleet, true);
    ClaimMission(player, *table, south);
    Require(garrison.GetBuildingData(ShipyardBuildingType, BUILDING_DATA_SOUTH_SEA_CLEARED_UNTIL) >= GameTime::GetGameTime() + WEEK - 2,
        "A genuine South Sea victory must open that sea for one week");
    RunMission(player, *table, Missions[1].Record, fleet, true);
    claimStage(1);

    AbandonShipShape(player, MasterVsCommander);
    OpenFleet(player, *table);
    Require(!garrison.CanStartLegendaryFleetMission(Missions[2].Record), "An abandoned quest cannot launch the saved next mission");
    MoveVisitor(dock, player, khadgarPosition);
    Accept(player, *khadgar, MasterVsCommander);
    Require(stage() == 2, "Reaccepting must preserve actual claimed mission victories");
    MoveVisitor(dock, player, tablePosition);
    RunMission(player, *table, Missions[2].Record, fleet, true);
    garrison.SetBuildingData(ShipyardBuildingType, BUILDING_DATA_BARRIER_SEA_CLEARED_UNTIL, uint32(GameTime::GetGameTime() - 1));
    claimStage(2);
    Require(stage() == 3 && !garrison.CanStartLegendaryFleetMission(Missions[3].Record) && garrison.GetMissionByRecID(barrier),
        "An expired week must make the real Barrier Sea blockade available again");
    RunMission(player, *table, barrier, fleet, true);
    ClaimMission(player, *table, barrier);
    RunMission(player, *table, Missions[3].Record, fleet, true);
    claimStage(3);
    Require(stage() == 4 && !player.HasItemCount(DraenicSeaChart, 1, false), "The four early wins must never grant the final chart");
    RunMission(player, *table, Missions.back().Record, fleet, true);
    FillCoinBags(player);
    ClaimMission(player, *table, Missions.back().Record);
    Require(stage() == 4 && garrison.GetMissionByRecID(Missions.back().Record) && !player.HasItemCount(DraenicSeaChart, 1, false),
        "Full bags must preserve the successful final mission for an actual reward claim");
    player.DestroyItemCount(25, player.GetItemCount(25), true);
    claimStage(4);
    Require(stage() == Missions.size() && player.GetItemCount(DraenicSeaChart, false) == 1 &&
        player.GetQuestStatus(MasterVsCommander) == QUEST_STATUS_COMPLETE && garrison.HasLegendaryFleetChartReceipt(),
        "The final native claim and replay must leave exactly one earned chart and one completed quest");

    player.DestroyItemCount(DraenicSeaChart, 1, true);
    OpenFleet(player, *table);
    Require(stage() == Missions.size() - 1 && garrison.GetMissionByRecID(Missions.back().Record) &&
        !garrison.GetMissionByRecID(Missions.front().Record), "A lost chart must reopen only the final original mission");
    RunMission(player, *table, Missions.back().Record, fleet, true);
    claimStage(4);

    MoveVisitor(dock, player, khadgarPosition);
    player.PrepareQuestMenu(khadgar->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(MasterVsCommander), "Khadgar's menu must show the finished chart quest");
    TurnInCouncil(player, *khadgar, MasterVsCommander);
    auto const money = player.GetMoney();
    TurnInCouncil(player, *khadgar, MasterVsCommander);
    Require(player.GetQuestRewardStatus(MasterVsCommander) && player.GetMoney() == money && !player.HasItemCount(DraenicSeaChart, 1, false),
        "The original dock Khadgar must consume the earned chart at turn-in");
    std::cout << "PASS five timed original missions, two seas, retry, abandonment, full bags and the original chart turn-in for "
        << (horde ? "Horde" : "Alliance") << std::endl;
}

void CheckMasterVsCommander()
{
    auto const* shape = std::getenv("LEGION_SHIP_SHAPE_UPDATE");
    auto const* naval = std::getenv("LEGION_NAVAL_COMMANDER_UPDATE");
    auto const* destroyer = std::getenv("LEGION_DESTROYING_COMPETITION_UPDATE");
    auto const* replacement = std::getenv("LEGION_REPLACEMENT_DESTROYER_UPDATE");
    auto const* equipment = std::getenv("LEGION_EQUIPPING_FLEET_UPDATE");
    auto const* commander = std::getenv("LEGION_TRUE_NAVAL_COMMANDER_UPDATE");
    auto const* upgrade = std::getenv("LEGION_SHIPYARD_UPGRADES_UPDATE");
    auto const* command = std::getenv("LEGION_COMMAND_OF_SEAS_UPDATE");
    auto const* master = std::getenv("LEGION_MASTER_VS_COMMANDER_UPDATE");
    Require(shape && naval && destroyer && replacement && equipment && commander && upgrade && command,
        "The earlier verified shipyard release data is required");
    LoadShipShape(shape, ShipyardProbeStage::LegendaryFleet, naval, destroyer, replacement, equipment, commander, upgrade, command, master);
    CheckLegendaryFleet(std::getenv("LEGION_TRUE_NAVAL_HORDE") != nullptr, master != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMasterVsCommander, false); }
