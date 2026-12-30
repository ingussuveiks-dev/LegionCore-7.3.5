#define SHIP_SHAPE_NATIVE_SUPPORT_ONLY
#include "NativeShipShape.cpp"
#undef SHIP_SHAPE_NATIVE_SUPPORT_ONLY

#include "DraenorShipyardUpgrades.h"

namespace
{
using DraenorShipyardUpgrades::ForLevel;
constexpr uint32 NavalBattle = 526, TreasureBattle = 538;

LONG WINAPI TraceFleetFailure(EXCEPTION_POINTERS* error)
{
    auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
    auto const base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    std::cerr << "Native fleet failure RVA " << std::hex << address - base << std::dec << std::endl;
    return CrashTrace(error);
}

uint32 CriterionCount(LootPlayer& player, uint32 root)
{
    auto const* tree = sAchievementMgr->GetCriteriaTree(root);
    Require(tree && tree->Children.size() == 1, "The original shipyard criterion must have a single child");
    auto const* progress = player.GetAchievementMgr()->GetCriteriaProgressMap();
    auto const child = progress->find(tree->Children.front()->ID);
    return child == progress->end() ? 0u : child->second.Counter;
}

bool Fight(LootPlayer& player, Creature& table, uint32 record, std::vector<uint64> const& ships)
{
    auto& garrison = *player.GetGarrison();
    auto const* catalog = sGarrMissionStore.LookupEntry(record);
    Require(catalog && catalog->GarrFollowerTypeID == GarrisonConst::FollowerType::Shipyard &&
        catalog->MissionDuration && catalog->MissionCost, "Expected an original paid naval mission");
    garrison.AddMission(record);
    auto* mission = garrison.GetMissionByRecID(record);
    Require(mission && mission->PacketInfo.State == MISSION_STATE_AVAILABLE, "Original naval mission must be offered");
    auto const initialVictories = garrison.GetShipyardVictories(2);
    auto const initialTreasures = garrison.GetShipyardVictories(3);
    auto const oil = player.GetCurrency(1101);
    WorldPackets::Garrison::GarrisonStartMission start{WorldPacket(CMSG_GARRISON_START_MISSION)};
    start.NpcGUID = table.GetGUID();
    start.MissionRecID = record;
    start.FollowerDBIDs = ships;
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && mission->PacketInfo.Duration &&
        player.GetCurrency(1101) == oil - catalog->MissionCost, "The original packet must dispatch a paid naval mission");

    WorldPackets::Garrison::GarrisonCompleteMission complete{WorldPacket(CMSG_GARRISON_COMPLETE_MISSION)};
    complete.NpcGUID = table.GetGUID();
    complete.MissionRecID = record;
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS, "A packet before the actual deadline cannot complete a mission");
    mission->PacketInfo.StartTime = GameTime::GetGameTime() - mission->PacketInfo.Duration;
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    mission = garrison.GetMissionByRecID(record);
    if (!mission)
    {
        Require(garrison.GetShipyardVictories(2) == initialVictories && garrison.GetShipyardVictories(3) == initialTreasures,
            "A naval loss must leave both upgrade counters unchanged");
        return false;
    }
    Require(mission->PacketInfo.State == MISSION_STATE_WAITING_BONUS || mission->PacketInfo.State == MISSION_STATE_WAITING_OWERMAX_BONUS,
        "A completed naval mission must either be a genuine loss or await its reward");
    uint32 const victories = garrison.GetShipyardVictories(2), treasures = garrison.GetShipyardVictories(3);
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    WorldPackets::Garrison::GarrisonMissionBonusRoll reward{WorldPacket(CMSG_GARRISON_MISSION_BONUS_ROLL)};
    reward.NpcGUID = table.GetGUID();
    reward.MissionRecID = record;
    player.GetSession()->HandleGarrisonMissionBonusRoll(reward);
    Require(garrison.GetShipyardVictories(2) == victories && garrison.GetShipyardVictories(3) == treasures &&
        !garrison.GetMissionByRecID(record), "Replays and reward claims cannot count a single victory twice");
    return true;
}

void EarnVictories(LootPlayer& player, Creature& table, uint32 record, uint8 level, uint32 count, std::vector<uint64> const& ships)
{
    auto& garrison = *player.GetGarrison();
    for (uint32 attempt = 0; garrison.GetShipyardVictories(level) < count && attempt < count * 5 + 10; ++attempt)
    {
        auto const before = garrison.GetShipyardVictories(level);
        bool const won = Fight(player, table, record, ships);
        Require(garrison.GetShipyardVictories(level) == before + unsigned(won), "Only a genuine successful naval mission advances the required count");
    }
    Require(garrison.GetShipyardVictories(level) == count, "The successful missions must reach the requested threshold");
}

void CheckFleet(bool horde, bool fixed, bool commandProbe, bool commandFixed)
{
    using DraenorShipyardUpgrades::CommandOfTheSeas;
    using DraenorShipyardUpgrades::DocksUpgraded;
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    auto const& fleet = horde ? HordeNavalTutorial : AllianceNavalTutorial;
    auto const& destroyer = horde ? HordeReplacementDestroyer : AllianceReplacementDestroyer;
    uint32 const shipOrder = horde ? 226 : 206;
    Position const tablePosition = horde ? Position{5382.31f, 4935.07f, 35.4765f} : Position{2137.82f, 379.35f, 16.3735f};
    Position const foremanPosition = horde ? Position{5379.05f, 4933.24f, 35.411f} : Position{2135.82f, 381.35f, 16.3503f};
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    ZoneMap dock(site.DockMap, 348, 0, nullptr, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(site.DockMap), "Shipyard upgrades require isolated maps");
    maps.at(DraenorMap) = &mainland;
    maps.at(site.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 DockMap;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(DockMap) = nullptr; }
    } detach{maps, site.DockMap};

    uint32 const character = (commandProbe ? 360930 : 360910) + unsigned(horde);
    LootPlayer player(KeepSession(mainland, "Shipyard building upgrades"), mainland, character, TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetSession()->SetServerControlledPlayer();
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, site);
    player.SetRewardedQuest(fleet.Quest);
    auto& garrison = *player.GetGarrison();
    auto const& first = ForLevel(player, 2);
    auto const& second = ForLevel(player, 3);
    auto const* firstQuest = sQuestDataStore->GetQuestTemplate(first.Quest);
    auto const* secondQuest = sQuestDataStore->GetQuestTemplate(second.Quest);
    Require(firstQuest && secondQuest && garrison.GetShipyardLevel() == 1 && garrison.GetShipyardCapacity() == 6,
        "The original fleet has a level-one six-ship dock");

    dock.LoadGrid(foremanPosition.GetPositionX(), foremanPosition.GetPositionY());
    auto* foreman = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), fleet.Foreman, fleet.ForemanSpawn));
    auto* table = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), fleet.Table, fleet.TableSpawn));
    Require(foreman && table, "Missing the original upper-dock foreman or command table");
    Creature* khadgar = nullptr;
    Position khadgarPosition;
    auto const* commandQuest = sQuestDataStore->GetQuestTemplate(CommandOfTheSeas);
    if (commandProbe)
    {
        uint32 const spawn = horde ? FrostwallKhadgarSpawn : LunarfallKhadgarSpawn;
        auto const* placement = sObjectMgr->GetCreatureData(spawn);
        Require(placement && placement->mapid == site.DockMap && commandQuest && commandQuest->GetObjectives().size() == 1 &&
            commandQuest->GetObjectives().front().ObjectID == DocksUpgraded, "Missing original Khadgar or Command of the Seas objective");
        dock.LoadGrid(placement->posX, placement->posY);
        khadgar = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), DockKhadgar, spawn));
        Require(khadgar && khadgar->hasInvolvedQuest(CommandOfTheSeas), "The original dock Khadgar must be able to receive the quest");
        khadgarPosition.Relocate(placement->posX - 2.f, placement->posY, placement->posZ, placement->orientation);
        PortToDock(player, dock, khadgarPosition);
        player.PrepareQuestMenu(khadgar->GetGUID());
        Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(CommandOfTheSeas), "Khadgar's menu must wait for The Final Assault reward");
        Accept(player, *khadgar, CommandOfTheSeas);
        Require(!player.IsActiveQuest(CommandOfTheSeas), "The legendary fleet branch must wait for The Final Assault");
        player.SetRewardedQuest(BladefuryInfiltration::Quest);
        player.SetRewardedQuest(FinalAssault);
        if (commandFixed)
        {
            player.PrepareQuestMenu(khadgar->GetGUID());
            Require(player.PlayerTalkClass->GetQuestMenu().HasItem(CommandOfTheSeas), "The faction dock Khadgar must offer the quest after The Final Assault");
        }
        std::cout << "POINT Khadgar start " << khadgar->hasQuest(CommandOfTheSeas)
            << " source admission " << player.CanStartQuestAt(*khadgar, CommandOfTheSeas)
            << " eligible " << player.CanTakeQuest(commandQuest, false)
            << " contact " << player.CanInteractWithQuestGiver(khadgar)
            << " areas " << player.GetAreaId() << ' ' << khadgar->GetAreaId() << ' ' << site.DockArea
            << " LOS " << player.IsWithinLOSInMap(khadgar) << " owned " << OwnsShipyard(player, site)
            << " prior " << player.GetQuestRewardStatus(FinalAssault) << ' ' << player.GetQuestRewardStatus(BladefuryInfiltration::Quest)
            << std::endl;
        Accept(player, *khadgar, CommandOfTheSeas);
        if (!commandFixed)
        {
            Require(!khadgar->hasQuest(CommandOfTheSeas) && !player.IsActiveQuest(CommandOfTheSeas),
                "The old data must reproduce the missing offer after The Final Assault");
            std::cout << "EXPECTED COUNTERFACTUAL missing Command of the Seas offer for " << (horde ? "Horde" : "Alliance") << std::endl;
            return;
        }
        Require(player.IsActiveQuest(CommandOfTheSeas) && !player.CanStartQuestAt(*foreman, CommandOfTheSeas),
            "The original dock Khadgar alone must start the legendary fleet branch");
        player.KilledMonsterCredit(DocksUpgraded);
        player.SetQuestStatus(CommandOfTheSeas, QUEST_STATUS_COMPLETE);
        TurnInCouncil(player, *khadgar, CommandOfTheSeas);
        Require(!player.GetQuestObjectiveData(CommandOfTheSeas, DocksUpgraded) && !player.GetQuestRewardStatus(CommandOfTheSeas),
            "A level-one dock cannot earn the upgrade objective or reward, including an old complete log");
        player.IncompleteQuest(CommandOfTheSeas);
    }
    if (khadgar)
        MoveVisitor(dock, player, foremanPosition);
    else
        PortToDock(player, dock, foremanPosition);
    player.PrepareQuestMenu(foreman->GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(first.Quest) && !player.PlayerTalkClass->GetQuestMenu().HasItem(second.Quest),
        "The foreman menu must wait for the faction blockade reward");
    Accept(player, *foreman, first.Quest);
    Require(!player.IsActiveQuest(first.Quest), "The first upgrade requires the actual previous quest receipt");
    player.SetRewardedQuest(first.PreviousQuest);
    if (!fixed)
    {
        Accept(player, *foreman, first.Quest);
        Require(!foreman->hasQuest(first.Quest) && !foreman->hasQuest(second.Quest) && !player.IsActiveQuest(first.Quest),
            "The previous tables must reproduce the missing original offers");
        std::cout << "EXPECTED COUNTERFACTUAL missing fleet upgrade offers " << first.Quest << ' ' << second.Quest << std::endl;
        return;
    }

    player.PrepareQuestMenu(foreman->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(first.Quest) && !player.PlayerTalkClass->GetQuestMenu().HasItem(second.Quest),
        "The blockade reward must open only the first upgrade in the foreman menu");
    Accept(player, *foreman, second.Quest);
    Require(!player.IsActiveQuest(second.Quest), "Naval Domination must wait for the real level-two reward");
    auto const* opposite = sQuestDataStore->GetQuestTemplate(horde ? DraenorShipyardUpgrades::AllianceFleet.Quest : DraenorShipyardUpgrades::HordeFleet.Quest);
    Require(opposite && !player.CanTakeQuest(opposite, false), "The opposite faction upgrade cannot start");

    player.SetMoney(40000000);
    player.ModifyCurrency(824, 3500, false, true);
    player.ModifyCurrency(1101, 18000, false, true);
    garrison.AddFollower(HungryRiverbeast);
    garrison.AddFollower(destroyer.Follower);
    auto* transport = garrison.GetFollowerByID(HungryRiverbeast);
    auto* strike = garrison.GetFollowerByID(destroyer.Follower);
    Require(transport && strike, "The original transport and destroyer are required");
    for (auto* ship : {transport, strike})
        ship->PacketInfo.Quality = FOLLOWER_QUALITY_EPIC;
    std::vector<uint64> const battleFleet{strike->PacketInfo.DbID};
    std::vector<uint64> const treasureFleet{transport->PacketInfo.DbID, strike->PacketInfo.DbID};
    MoveVisitor(dock, player, tablePosition);
    EarnVictories(player, *table, NavalBattle, 2, 14, battleFleet);
    Require(!garrison.GetShipyardVictories(3), "These non-Treasure naval victories cannot count as Treasure");
    MoveVisitor(dock, player, foremanPosition);
    Accept(player, *foreman, first.Quest);
    Require(player.IsActiveQuest(first.Quest) && CriterionCount(player, first.CriteriaTree) == 14 &&
        !player.CanCompleteQuest(first.Quest), "Fourteen wins before acceptance must display fourteen and leave the objective incomplete");
    player.UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_GARRISON_MISSION_COUNT, 2);
    Require(CriterionCount(player, first.CriteriaTree) == 14 && !player.CanCompleteQuest(first.Quest),
        "A land mission notification cannot increase the actual naval criterion");
    MoveVisitor(dock, player, tablePosition);
    EarnVictories(player, *table, NavalBattle, 2, 15, battleFleet);
    for (uint32 tick = 0; tick < 15; ++tick)
        player.Update(100);
    std::cout << "POINT reached fifteen real victories for " << first.Quest << std::endl;
    MoveVisitor(dock, player, foremanPosition);
    Require(player.GetQuestStatus(first.Quest) == QUEST_STATUS_COMPLETE, "The fifteenth actual victory must complete the original quest");
    AbandonShipShape(player, first.Quest);
    Accept(player, *foreman, first.Quest);
    Require(player.CanRewardQuest(firstQuest, false), "Reacceptance must restore earned victories and native reward admission");
    Require(garrison.CanQueueShipyardOrder(shipOrder, 4) && !garrison.CanQueueShipyardOrder(shipOrder, 5),
        "The level-one native order cap must include the two owned ships");
    auto const firstMoney = player.GetMoney();
    auto const firstResources = player.GetCurrency(824);
    if (khadgar)
    {
        player.ModifyCurrency(824, 999 - int32(firstResources), false, true);
        TurnInCouncil(player, *foreman, first.Quest);
        Require(garrison.GetShipyardLevel() == 1 && player.GetMoney() == firstMoney && player.GetCurrency(824) == 999 &&
            !player.GetQuestRewardStatus(first.Quest) && !player.GetQuestObjectiveData(CommandOfTheSeas, DocksUpgraded),
            "An unpaid upgrade must leave Khadgar's objective outstanding");
        player.ModifyCurrency(824, int32(firstResources) - 999, false, true);
    }
    TurnInCouncil(player, *foreman, first.Quest);
    TurnInCouncil(player, *foreman, first.Quest);
    Require(player.GetQuestRewardStatus(first.Quest) && garrison.GetShipyardLevel() == 2 && garrison.GetShipyardCapacity() == 8 &&
        player.GetMoney() == firstMoney - 10000000 && player.GetCurrency(824) == firstResources - 1000 &&
        player.GetItemCount(127270, false) == 1 && garrison.CanQueueShipyardOrder(shipOrder, 6) && !garrison.CanQueueShipyardOrder(shipOrder, 7),
        "The original paid level-two reward must deliver exactly one Submarine blueprint and eight fleet slots");
    std::cout << "POINT received the original level-two upgrade and blueprint for " << first.Quest << std::endl;
    if (khadgar)
    {
        Require(player.GetQuestStatus(CommandOfTheSeas) == QUEST_STATUS_COMPLETE &&
            player.GetQuestObjectiveData(CommandOfTheSeas, DocksUpgraded) == 1,
            "The original upgrade reward spell must immediately credit the active legendary quest");
        player.RewardQuest(commandQuest, 0, foreman, false);
        Require(!player.GetQuestRewardStatus(CommandOfTheSeas), "The foreman cannot reward Khadgar's legendary quest");
        AbandonShipShape(player, CommandOfTheSeas);
        MoveVisitor(dock, player, khadgarPosition);
        Accept(player, *khadgar, CommandOfTheSeas);
        Require(player.GetQuestObjectiveData(CommandOfTheSeas, DocksUpgraded) == 1 && player.CanRewardQuest(commandQuest, false),
            "Reaccepting after a real paid upgrade must recover the earned dock objective");
        player.SetQuestObjectiveData(commandQuest, &commandQuest->GetObjectives().front(), 0);
        PortToDock(player, mainland, TrailCamp);
        PortToDock(player, dock, khadgarPosition);
        player.Update(100);
        Require(player.GetQuestObjectiveData(CommandOfTheSeas, DocksUpgraded) == 1,
            "Returning to the dock must recover a missing quest objective from the paid upgrade");
        player.PrepareQuestMenu(khadgar->GetGUID());
        Require(player.PlayerTalkClass->GetQuestMenu().HasItem(CommandOfTheSeas) && player.CanRewardQuest(commandQuest, false),
            "Khadgar's menu must show the finished upgrade quest");
        TurnInCouncil(player, *khadgar, CommandOfTheSeas);
        auto const rewardedMoney = player.GetMoney();
        TurnInCouncil(player, *khadgar, CommandOfTheSeas);
        Require(player.GetQuestRewardStatus(CommandOfTheSeas) && player.GetMoney() == rewardedMoney && garrison.GetShipyardLevel() == 2,
            "Khadgar must reward the legendary quest once without repeating the dock purchase");
        std::cout << "PASS Command of the Seas offer, real paid dock credit, abandon recovery and Khadgar reward for "
            << (horde ? "Horde" : "Alliance") << std::endl;
        MoveVisitor(dock, player, foremanPosition);
    }
    player.PrepareQuestMenu(foreman->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(second.Quest), "The paid second-tier dock must open Naval Domination in the foreman menu");
    Accept(player, *foreman, second.Quest);
    Require(player.IsActiveQuest(second.Quest) && !player.CanCompleteQuest(second.Quest), "The second native quest must start after the real upgrade");
    MoveVisitor(dock, player, tablePosition);
    EarnVictories(player, *table, TreasureBattle, 3, 24, treasureFleet);
    std::cout << "POINT reached twenty-four true Treasure victories for " << second.Quest << std::endl;
    Require(CriterionCount(player, second.CriteriaTree) == 24 && !player.CanCompleteQuest(second.Quest),
        "Twenty-four real Treasure victories must leave the later upgrade incomplete");
    EarnVictories(player, *table, TreasureBattle, 3, 25, treasureFleet);
    for (uint32 tick = 0; tick < 15; ++tick)
        player.Update(100);
    std::cout << "POINT reached twenty-five true Treasure victories for " << second.Quest << std::endl;
    MoveVisitor(dock, player, foremanPosition);
    Require(player.CanRewardQuest(secondQuest, false), "Twenty-five real Treasure victories must admit the original turn-in");
    AbandonShipShape(player, second.Quest);
    Accept(player, *foreman, second.Quest);
    Require(CriterionCount(player, second.CriteriaTree) == 25 && player.CanRewardQuest(secondQuest, false),
        "Reacceptance must restore all twenty-five earned Treasure victories");
    auto const secondMoney = player.GetMoney();
    player.ModifyCurrency(824, 2499 - int32(player.GetCurrency(824)), false, true);
    TurnInCouncil(player, *foreman, second.Quest);
    Require(garrison.GetShipyardLevel() == 2 && !player.GetQuestRewardStatus(second.Quest) && player.GetMoney() == secondMoney,
        "A one-resource shortfall must leave the gold and pending upgrade untouched");
    player.ModifyCurrency(824, 1, false, true);
    TurnInCouncil(player, *foreman, second.Quest);
    TurnInCouncil(player, *foreman, second.Quest);
    Require(player.GetQuestRewardStatus(second.Quest) && garrison.GetShipyardLevel() == 3 && garrison.GetShipyardCapacity() == 10 &&
        player.GetMoney() == secondMoney - 25000000 && !player.GetCurrency(824) && player.GetItemCount(127267, false) == 1 &&
        garrison.CanQueueShipyardOrder(shipOrder, 8) && !garrison.CanQueueShipyardOrder(shipOrder, 9),
        "The paid level-three reward must deliver the original Carrier blueprint and ten fleet slots");
    std::cout << "PASS both paid shipyard upgrades, native victories, prior credit, replay rejection and capacities "
        << first.Quest << ' ' << second.Quest << std::endl;
}

void CheckShipyardUpgrades()
{
    SetUnhandledExceptionFilter(TraceFleetFailure);
    auto const* shape = std::getenv("LEGION_SHIP_SHAPE_UPDATE");
    auto const* naval = std::getenv("LEGION_NAVAL_COMMANDER_UPDATE");
    auto const* destroyer = std::getenv("LEGION_DESTROYING_COMPETITION_UPDATE");
    auto const* replacement = std::getenv("LEGION_REPLACEMENT_DESTROYER_UPDATE");
    auto const* equipment = std::getenv("LEGION_EQUIPPING_FLEET_UPDATE");
    auto const* commander = std::getenv("LEGION_TRUE_NAVAL_COMMANDER_UPDATE");
    auto const* upgrades = std::getenv("LEGION_SHIPYARD_UPGRADES_UPDATE");
    auto const* command = std::getenv("LEGION_COMMAND_OF_SEAS_UPDATE");
    bool const commandProbe = std::getenv("LEGION_COMMAND_OF_SEAS_PROBE") != nullptr;
    Require(shape && naval && destroyer && replacement && equipment && commander, "The previous shipyard releases are required");
    LoadShipShape(shape, commandProbe ? ShipyardProbeStage::CommandOfTheSeas : ShipyardProbeStage::FleetUpgrades,
        naval, destroyer, replacement, equipment, commander, upgrades, command);
    CheckFleet(std::getenv("LEGION_TRUE_NAVAL_HORDE") != nullptr, upgrades != nullptr, commandProbe, command != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShipyardUpgrades, false); }
