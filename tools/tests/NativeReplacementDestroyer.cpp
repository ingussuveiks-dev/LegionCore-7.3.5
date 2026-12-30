#define SHIP_SHAPE_NATIVE_SUPPORT_ONLY
#include "NativeShipShape.cpp"
#undef SHIP_SHAPE_NATIVE_SUPPORT_ONLY

namespace
{
void CheckReplacement(bool horde, bool fixed, bool exerciseLoss = false)
{
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    auto const& workshop = horde ? FrostwallWorkshop : LunarfallWorkshop;
    auto const& naval = horde ? HordeNavalTutorial : AllianceNavalTutorial;
    auto const& first = horde ? HordeDestroyerTutorial : AllianceDestroyerTutorial;
    auto const& tutorial = horde ? HordeReplacementDestroyer : AllianceReplacementDestroyer;
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map dock(site.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(site.DockMap), "Replacement needs an isolated owned dock map");
    maps.at(DraenorMap) = &mainland;
    maps.at(site.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 Dock;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(Dock) = nullptr; }
    } detach{maps, site.DockMap};

    uint32 const character = (exerciseLoss ? 360714 : 360710) + uint32(horde);
    LootPlayer player(KeepSession(mainland, "Replacement destroyer owner"), mainland, character, TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetSession()->SetServerControlledPlayer();
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, site);
    player.SetRewardedQuest(workshop.Quest);
    player.SetRewardedQuest(naval.Quest);
    auto& garrison = *player.GetGarrison();
    garrison.SetBuildingData(GarrisonConst::Globals::ShipyardBuildingType, BUILDING_DATA_FIRST_TRANSPORT, 1);
    garrison.SetBuildingData(GarrisonConst::Globals::ShipyardBuildingType, BUILDING_DATA_DESTROYER_BLUEPRINT, 1);
    garrison.SetBuildingData(GarrisonConst::Globals::ShipyardBuildingType, BUILDING_DATA_FIRST_DESTROYER, 1);
    garrison.AddFollower(HungryRiverbeast);

    Position const tablePosition = horde ? Position{5382.31f, 4935.07f, 35.4765f} : Position{2137.82f, 379.35f, 16.3735f};
    Position const foremanPosition = horde ? Position{5379.05f, 4933.24f, 35.411f} : Position{2135.82f, 381.35f, 16.3503f};
    Position const workshopPosition = horde ? RoarkDock : YanasDock;
    auto getActor = [&dock](uint32 entry, uint32 spawn, Position const& position)
    {
        dock.LoadGrid(position.GetPositionX(), position.GetPositionY());
        return dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), entry, spawn));
    };
    auto* foreman = getActor(naval.Foreman, naval.ForemanSpawn, foremanPosition);
    auto* shipwright = getActor(workshop.Starter, workshop.Spawn, workshopPosition);
    auto* table = getActor(naval.Table, naval.TableSpawn, tablePosition);
    Require(foreman && shipwright && table, "Missing original foreman, workshop or fleet table");
    PortToDock(player, dock, foremanPosition);
    player.Update(100);
    player.PrepareQuestMenu(foreman->GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The foreman menu must wait for the first destroyer reward");
    Accept(player, *foreman, tutorial.Quest);
    Require(!player.IsActiveQuest(tutorial.Quest), "The first destroyer battle must be rewarded before the replacement is offered");
    player.SetRewardedQuest(first.Quest);
    if (fixed)
    {
        player.PrepareQuestMenu(foreman->GetGUID());
        Require(player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest) &&
            !player.PlayerTalkClass->GetQuestMenu().HasItem(horde ? AllianceReplacementDestroyer.Quest : HordeReplacementDestroyer.Quest),
            "The foreman menu must offer only the matching replacement quest after the first destroyer reward");
    }
    Accept(player, *foreman, tutorial.Quest);
    if (!fixed)
    {
        Require(!foreman->hasQuest(tutorial.Quest) && !player.IsActiveQuest(tutorial.Quest), "Stock data should lack the replacement quest offer");
        std::cout << "EXPECTED COUNTERFACTUAL the upper foreman does not offer a replacement " << tutorial.Quest << std::endl;
        return;
    }

    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE && !garrison.GetFollowerByID(tutorial.Follower),
        "Real acceptance must require the replacement build and battle");
    MoveVisitor(dock, player, workshopPosition);
    player.Update(100);
    player.CastSpell(&player, tutorial.RecruitSpell, true);
    player.CastSpell(&player, tutorial.PickupSpell, true);
    for (uint32 i = 0; i < 15; ++i)
        player.Update(100);
    Require(!garrison.GetFollowerByID(tutorial.Follower) && !player.GetQuestObjectiveData(tutorial.Quest, tutorial.BuildTree),
        "Casting the native recruitment or presentation spells without the finished order must not deliver the ship");

    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = shipwright->GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(!menu.GetItem(5) && !menu.GetItem(6) && menu.GetItem(7) && menu.GetItem(7)->OptionNpc == GossipOptionNpc::ShipmentCrafter,
        "Only the replacement work order belongs in the active quest's workshop menu");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = shipwright->GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 7;
    player.GetSession()->HandleGossipSelectOption(select);
    player.ModifyCurrency(1101, 100);
    CreateTransportOrder(player, shipwright->GetGUID());
    Require(player.GetCurrency(1101) == 100 && !player.FindNearestGameObject(tutorial.Ship, 80.f), "Oil alone must not create the replacement");
    player.ModifyCurrency(824, 50);
    GameTime::UpdateGameTimers();
    auto const started = GameTime::GetGameTime();
    CreateTransportOrder(player, shipwright->GetGUID(), 2);
    CreateTransportOrder(player, shipwright->GetGUID());
    Require(player.GetCurrency(1101) == 25 && player.GetCurrency(824) == 25, "One replacement must pay both native reagents exactly once");
    auto* ship = player.FindNearestGameObject(tutorial.Ship, 80.f);
    Require(ship && ship->HasQuestObjectScope() && ship->CanCollideWith(&player), "The replacement must be a personal solid shipment");
    auto const shipId = ship->GetGUID();
    auto const berth = ship->GetPosition();
    MoveVisitor(dock, player, berth);
    UseTransport(player, shipId);
    Require(!garrison.HasCollectedDestroyer(tutorial), "An unfinished replacement order must not deliver a ship");
    while (GameTime::GetGameTime() < started + 60)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        GameTime::UpdateGameTimers();
    }
    UseTransport(player, shipId);
    UseTransport(player, shipId);
    for (uint32 i = 0; i < 15; ++i)
        player.Update(100);
    auto* replacement = garrison.GetFollowerByID(tutorial.Follower);
    auto const* transport = garrison.GetFollowerByID(HungryRiverbeast);
    Require(garrison.HasCollectedDestroyer(tutorial) && player.GetQuestObjectiveData(tutorial.Quest, tutorial.BuildTree) == 1 &&
        transport && replacement && replacement->PacketInfo.Quality == FOLLOWER_QUALITY_RARE &&
        std::find(replacement->PacketInfo.AbilityID.begin(), replacement->PacketInfo.AbilityID.end(), FelsmokeLauncher) != replacement->PacketInfo.AbilityID.end(),
        "The owned finished order must recruit the named Rare ship with its native Felsmoke Launcher");
    uint64 const replacementId = replacement->PacketInfo.DbID, transportId = transport->PacketInfo.DbID;
    std::cout << "POINT " << tutorial.Quest << " replacement receipt and Rare Felsmoke ship " << tutorial.Follower << std::endl;

    MoveVisitor(dock, player, tablePosition);
    player.Update(100);
    WorldPackets::Garrison::GarrisonOpenMissionNpcRequest open{WorldPacket(CMSG_OPEN_MISSION_NPC)};
    open.NpcGUID = table->GetGUID();
    open.GarrFollowerTypeID = GarrisonConst::FollowerType::Shipyard;
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    auto* mission = garrison.GetMissionByRecID(tutorial.Mission);
    Require(mission && mission->PacketInfo.State == MISSION_STATE_AVAILABLE, "Only the received replacement opens The Second Time is the Charm");
    WorldPackets::Garrison::GarrisonStartMission start{WorldPacket(CMSG_GARRISON_START_MISSION)};
    start.NpcGUID = table->GetGUID();
    start.MissionRecID = tutorial.Mission;
    start.FollowerDBIDs = {transportId};
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(!mission->PacketInfo.StartTime && player.GetCurrency(1101) == 25, "The original transport alone cannot start the replacement mission");

    WorldPackets::Garrison::GarrisonCompleteMission complete{WorldPacket(CMSG_GARRISON_COMPLETE_MISSION)};
    complete.NpcGUID = table->GetGUID();
    complete.MissionRecID = tutorial.Mission;
    auto awaitBattle = [&]()
    {
        player.GetSession()->HandleGarrisonCompleteMission(complete);
        Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS, "The replacement mission cannot complete early");
        auto const end = mission->PacketInfo.StartTime + mission->PacketInfo.Duration;
        while (GameTime::GetGameTime() < end)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            GameTime::UpdateGameTimers();
        }
        player.GetSession()->HandleGarrisonCompleteMission(complete);
        for (uint32 i = 0; i < 15; ++i)
            player.Update(100);
    };

    if (exerciseLoss)
    {
        auto const level = replacement->PacketInfo.FollowerLevel;
        auto const abilities = replacement->PacketInfo.AbilityID;
        replacement->PacketInfo.FollowerLevel = 96;
        replacement->PacketInfo.AbilityID.clear();
        start.FollowerDBIDs = {replacementId};
        player.GetSession()->HandleGarrisonStartMission(start);
        std::cout << "POINT " << tutorial.Quest << " low-level loadout chance " << mission->PacketInfo.SuccesChance << std::endl;
        Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && mission->PacketInfo.SuccesChance == 0,
            "The controlled low-level loadout must produce a guaranteed native failure");
        awaitBattle();
        Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE &&
            !player.GetQuestObjectiveData(tutorial.Quest, tutorial.MissionTree) &&
            !garrison.GetMissionByRecID(tutorial.Mission) && garrison.GetFollower(replacementId) &&
            !replacement->PacketInfo.CurrentMissionID && player.GetCurrency(1101) == 20,
            "A failed real battle must preserve the ship and avoid progress, XP-lock or refund");
        replacement->PacketInfo.FollowerLevel = level;
        replacement->PacketInfo.AbilityID = abilities;
        player.GetSession()->HandleGarrisonOpenMissionNpc(open);
        mission = garrison.GetMissionByRecID(tutorial.Mission);
        Require(mission && mission->PacketInfo.State == MISSION_STATE_AVAILABLE, "The same fleet table must offer a new attempt");
        std::cout << "PASS native elapsed 0% replacement battle fails without credit and reopens for the same ship" << std::endl;
    }

    start.FollowerDBIDs = {replacementId, transportId};
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && mission->PacketInfo.Duration == 60 &&
        player.GetCurrency(1101) == (exerciseLoss ? 15 : 20) && !player.GetQuestObjectiveData(tutorial.Quest, tutorial.MissionTree),
        "A real start must debit five Oil and leave the actual completion outstanding");
    std::cout << "POINT " << tutorial.Quest << " original replacement mission " << tutorial.Mission
        << " chance " << mission->PacketInfo.SuccesChance << std::endl;
    awaitBattle();
    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(tutorial.Quest, tutorial.MissionTree) == 1,
        "The successful elapsed battle must complete the original objective once");
    WorldPackets::Garrison::GarrisonMissionBonusRoll bonus{WorldPacket(CMSG_GARRISON_MISSION_BONUS_ROLL)};
    bonus.NpcGUID = table->GetGUID();
    bonus.MissionRecID = tutorial.Mission;
    player.GetSession()->HandleGarrisonMissionBonusRoll(bonus);
    auto const oil = player.GetCurrency(1101);
    player.GetSession()->HandleGarrisonMissionBonusRoll(bonus);
    Require(player.GetCurrency(1101) == oil && garrison.GetFollower(replacementId) && garrison.GetFollower(transportId) &&
        !garrison.GetFollower(replacementId)->PacketInfo.CurrentMissionID && !garrison.GetFollower(transportId)->PacketInfo.CurrentMissionID,
        "The one native claim must return both surviving ships");

    MoveVisitor(dock, player, foremanPosition);
    player.Update(100);
    AbandonShipShape(player, tutorial.Quest);
    Accept(player, *foreman, tutorial.Quest);
    MoveVisitor(dock, player, tablePosition);
    player.Update(100);
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    for (uint32 i = 0; i < 15; ++i)
        player.Update(100);
    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_COMPLETE && player.GetCurrency(1101) == oil &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.BuildTree) == 1 &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.MissionTree) == 1 && garrison.GetFollower(replacementId),
        "A fresh quest attempt must recover exactly one credit from each real receipt and retain the same replacement");
    MoveVisitor(dock, player, foremanPosition);
    player.Update(100);
    player.PrepareQuestMenu(foreman->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The foreman menu must show the finished replacement quest");
    TurnInCouncil(player, *foreman, tutorial.Quest);
    TurnInCouncil(player, *foreman, tutorial.Quest);
    Require(player.GetQuestRewardStatus(tutorial.Quest) && player.GetCurrency(1101) == oil + 50,
        "The original foreman must pay the quest reward once");
    std::cout << "PASS native paid replacement, original rare equipped ship, successful mission, retry recovery and reward " << tutorial.Quest << std::endl;
}

void CheckReplacements()
{
    auto const* shape = std::getenv("LEGION_SHIP_SHAPE_UPDATE");
    auto const* naval = std::getenv("LEGION_NAVAL_COMMANDER_UPDATE");
    auto const* destroyer = std::getenv("LEGION_DESTROYING_COMPETITION_UPDATE");
    auto const* replacement = std::getenv("LEGION_REPLACEMENT_DESTROYER_UPDATE");
    Require(shape && naval && destroyer, "The released naval prerequisites are required");
    LoadShipShape(shape, ShipyardProbeStage::Replacement, naval, destroyer, replacement);
    if (std::getenv("LEGION_REPLACEMENT_DESTROYER_FAILURE"))
    {
        Require(replacement, "Failure and retry require the replacement quest data");
        CheckReplacement(false, true, true);
        CheckReplacement(true, true, true);
        return;
    }
    CheckReplacement(false, replacement != nullptr);
    CheckReplacement(true, replacement != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckReplacements, false); }
