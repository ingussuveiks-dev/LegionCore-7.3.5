#define SHIP_SHAPE_NATIVE_SUPPORT_ONLY
#include "NativeShipShape.cpp"
#undef SHIP_SHAPE_NATIVE_SUPPORT_ONLY

#include "SpellPackets.h"

namespace
{
void CheckDestroyer(bool horde, bool fixed)
{
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    auto const& workshop = horde ? FrostwallWorkshop : LunarfallWorkshop;
    auto const& naval = horde ? HordeNavalTutorial : AllianceNavalTutorial;
    auto const& tutorial = horde ? HordeDestroyerTutorial : AllianceDestroyerTutorial;
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map dock(site.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(site.DockMap), "Destroying the Competition needs an isolated owned dock map");
    maps.at(DraenorMap) = &mainland;
    maps.at(site.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 Dock;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(Dock) = nullptr; }
    } detach{maps, site.DockMap};

    LootPlayer player(KeepSession(mainland, "First destroyer owner"), mainland, 360660 + uint32(horde), TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetSession()->SetServerControlledPlayer();
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, site);
    player.SetRewardedQuest(workshop.Quest);
    auto& garrison = *player.GetGarrison();
    garrison.SetBuildingData(GarrisonConst::Globals::ShipyardBuildingType, BUILDING_DATA_FIRST_TRANSPORT, 1);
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
    Require(foreman && shipwright && table, "The verified foreman, workshop and fleet table must exist");
    PortToDock(player, dock, foremanPosition);
    player.Update(100);
    if (fixed)
    {
        player.PrepareQuestMenu(foreman->GetGUID());
        Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The foreman menu offered the destroyer quest before Naval Commander");
        Accept(player, *foreman, tutorial.Quest);
        Require(!player.IsActiveQuest(tutorial.Quest), "The destroyer quest must require the faction Naval Commander reward");
    }
    player.SetRewardedQuest(naval.Quest);
    if (fixed)
    {
        player.PrepareQuestMenu(foreman->GetGUID());
        Require(player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest) &&
            !player.PlayerTalkClass->GetQuestMenu().HasItem(horde ? AllianceDestroyerTutorial.Quest : HordeDestroyerTutorial.Quest),
            "The foreman menu must offer only the matching destroyer quest after Naval Commander");
    }
    Accept(player, *foreman, tutorial.Quest);
    if (!fixed)
    {
        Require(!foreman->hasQuest(tutorial.Quest) && !player.IsActiveQuest(tutorial.Quest),
            "The stock data should lack the destroyer quest offer after Naval Commander");
        std::cout << "EXPECTED COUNTERFACTUAL the upper foreman does not offer Destroying the Competition " << tutorial.Quest << '\n';
        return;
    }

    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE && !garrison.HasLearnedDestroyerBlueprint(),
        "Native acceptance must give the blueprint without learning it");
    auto const* blueprint = player.GetItemByEntry(DestroyerBlueprint);
    Require(blueprint, "The accepted quest must provide its native blueprint item");
    MoveVisitor(dock, player, workshopPosition);
    player.Update(100);
    player.CastSpell(&player, LearnDestroyerBlueprintSpell, true);
    CreateTransportOrder(player, shipwright->GetGUID());
    Require(!garrison.HasLearnedDestroyerBlueprint() && !garrison.canAddShipmentOrder(shipwright),
        "A cast without the blueprint and the real unfinished quest must not open work orders");

    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = blueprint->GetBagSlot();
    use.slot = blueprint->GetSlot();
    use.itemGUID = blueprint->GetGUID();
    use.Cast.SpellID = LearnDestroyerBlueprintSpell;
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 i = 0; i < 36; ++i)
        player.Update(100);
    std::cout << "POINT " << tutorial.Quest << " blueprint receipt " << garrison.HasLearnedDestroyerBlueprint()
        << " item count " << player.GetItemCount(DestroyerBlueprint)
        << " objective " << player.GetQuestObjectiveData(tutorial.Quest, tutorial.BlueprintTree) << std::endl;
    Require(garrison.HasLearnedDestroyerBlueprint() && !player.GetItemByEntry(DestroyerBlueprint) &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.BlueprintTree), "Native item use must consume the actual blueprint and acknowledge it once");

    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = shipwright->GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == (horde ? 18567 : 18486) && !menu.GetItem(5) && menu.GetItem(6) && menu.GetItem(6)->OptionNpc == GossipOptionNpc::ShipmentCrafter,
        "The shipwright must show only the appropriate destroyer work order");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = shipwright->GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 6;
    player.GetSession()->HandleGossipSelectOption(select);

    GameTime::UpdateGameTimers();
    CreateTransportOrder(player, shipwright->GetGUID());
    Require(!player.FindNearestGameObject(tutorial.Ship, 80.f), "The unaffordable order must not create a ship");
    player.ModifyCurrency(824, 50);
    CreateTransportOrder(player, shipwright->GetGUID());
    Require(player.GetCurrency(824) == 50 && !player.FindNearestGameObject(tutorial.Ship, 80.f), "Resources alone must not fund the ship");
    player.ModifyCurrency(824, -50);
    player.ModifyCurrency(1101, 100);
    CreateTransportOrder(player, shipwright->GetGUID());
    Require(player.GetCurrency(1101) == 100 && !player.FindNearestGameObject(tutorial.Ship, 80.f), "Oil alone must not fund the ship");
    player.ModifyCurrency(824, 50);
    time_t const started = GameTime::GetGameTime();
    CreateTransportOrder(player, shipwright->GetGUID(), 2);
    CreateTransportOrder(player, shipwright->GetGUID());
    std::cout << "POINT " << tutorial.Quest << " paid order Oil " << player.GetCurrency(1101)
        << " Resources " << player.GetCurrency(824) << '\n';
    Require(player.GetCurrency(1101) == 25 && player.GetCurrency(824) == 25, "One native order must pay exactly 75 Oil and 25 Resources");
    auto* ship = player.FindNearestGameObject(tutorial.Ship, 80.f);
    Require(ship && ship->HasQuestObjectScope() && ship->CanCollideWith(&player), "The paid order must publish one private solid ship");
    auto const objectId = ship->GetGUID();
    auto const berth = ship->GetPosition();
    MoveVisitor(dock, player, berth);
    UseTransport(player, objectId);
    Require(!garrison.HasCollectedFirstDestroyer(), "An unfinished order must not deliver the destroyer");

    LootPlayer visitor(KeepSession(mainland, "Another destroyer workshop visitor"), mainland, 360662 + uint32(horde), TrailCamp);
    PrepareVisitor(visitor, horde ? RACE_ORC : RACE_HUMAN);
    visitor.SetLevel(100);
    visitor.GetSession()->SetServerControlledPlayer();
    GiveVerifiedShipyard(visitor, site);
    PortToDock(visitor, dock, berth);
    Require(!visitor.canSeeOrDetect(ship) && !ship->CanCollideWith(&visitor), "A private destroyer must not be visible or solid for another player");

    while (GameTime::GetGameTime() < started + 60)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        GameTime::UpdateGameTimers();
    }
    UseTransport(visitor, objectId);
    Require(!visitor.GetGarrison()->HasCollectedFirstDestroyer() && !garrison.HasCollectedFirstDestroyer(), "Another player must not collect the ship");
    UseTransport(player, objectId);
    UseTransport(player, objectId);
    Require(garrison.HasCollectedFirstDestroyer() && player.GetQuestObjectiveData(tutorial.Quest, tutorial.BuildTree) &&
        garrison.GetFollowers(GARRISON_TYPE_GARRISON).size() == 2, "The owned finished order must recruit one named destroyer and give build credit");
    uint64 destroyerId = 0, transportId = 0;
    for (auto const& [id, follower] : garrison.GetFollowers(GARRISON_TYPE_GARRISON))
    {
        if (follower.PacketInfo.GarrFollowerID == FirstDestroyerFollower)
            destroyerId = id;
        if (follower.PacketInfo.GarrFollowerID == HungryRiverbeast)
            transportId = id;
    }
    Require(destroyerId && transportId, "The fleet must contain the real original transport and destroyer records");

    MoveVisitor(dock, player, tablePosition);
    player.Update(100);
    WorldPackets::Garrison::GarrisonOpenMissionNpcRequest open{WorldPacket(CMSG_OPEN_MISSION_NPC)};
    open.NpcGUID = table->GetGUID();
    open.GarrFollowerTypeID = GarrisonConst::FollowerType::Shipyard;
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    auto* mission = garrison.GetMissionByRecID(tutorial.Mission);
    Require(mission && mission->PacketInfo.State == MISSION_STATE_AVAILABLE, "The owned destroyer must unlock the faction A Little Combat mission");
    WorldPackets::Garrison::GarrisonStartMission start{WorldPacket(CMSG_GARRISON_START_MISSION)};
    start.NpcGUID = table->GetGUID();
    start.MissionRecID = tutorial.Mission;
    start.FollowerDBIDs = {transportId};
    player.GetSession()->HandleGarrisonStartMission(start);
    start.FollowerDBIDs = {destroyerId, destroyerId};
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(!mission->PacketInfo.StartTime && player.GetCurrency(1101) == 25 &&
        !garrison.GetFollower(destroyerId)->PacketInfo.CurrentMissionID && !garrison.GetFollower(transportId)->PacketInfo.CurrentMissionID,
        "A missing or duplicate destroyer must leave the entire roster and Oil balance intact");

    start.FollowerDBIDs = {destroyerId, transportId};
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && mission->PacketInfo.Duration == 60 && player.GetCurrency(1101) == 15,
        "The original two-ship attempt must start once and pay ten Oil");
    WorldPackets::Garrison::GarrisonCompleteMission complete{WorldPacket(CMSG_GARRISON_COMPLETE_MISSION)};
    complete.NpcGUID = table->GetGUID();
    complete.MissionRecID = tutorial.Mission;
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && !player.GetQuestObjectiveData(tutorial.Quest, tutorial.MissionTree),
        "A premature result must not end the battle");
    auto const end = mission->PacketInfo.StartTime + mission->PacketInfo.Duration;
    while (GameTime::GetGameTime() < end)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        GameTime::UpdateGameTimers();
    }
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    for (uint32 i = 0; i < 15; ++i)
        player.Update(100);
    auto const* lost = garrison.GetFollower(destroyerId);
    Require(mission->PacketInfo.State == MISSION_STATE_REWARD_CLAIMED && (!lost || lost->DbState == DB_STATE_REMOVED) &&
        garrison.GetFollower(transportId) && !garrison.GetFollower(transportId)->PacketInfo.CurrentMissionID &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.MissionTree) == 1 && player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_COMPLETE,
        "The authored trap must lose only the first destroyer and count the real elapsed attempt once");

    MoveVisitor(dock, player, foremanPosition);
    player.Update(100);
    AbandonShipShape(player, tutorial.Quest);
    Accept(player, *foreman, tutorial.Quest);
    Require(player.IsActiveQuest(tutorial.Quest) && !player.GetItemByEntry(DestroyerBlueprint),
        "Reacceptance must reuse the genuine blueprint receipt");
    MoveVisitor(dock, player, tablePosition);
    for (uint32 i = 0; i < 15; ++i)
        player.Update(100);
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    for (uint32 i = 0; i < 15; ++i)
        player.Update(100);
    std::cout << "POINT " << tutorial.Quest << " retry status " << unsigned(player.GetQuestStatus(tutorial.Quest))
        << " blueprint " << player.GetQuestObjectiveData(tutorial.Quest, tutorial.BlueprintTree)
        << " build " << player.GetQuestObjectiveData(tutorial.Quest, tutorial.BuildTree)
        << " battle " << player.GetQuestObjectiveData(tutorial.Quest, tutorial.MissionTree) << std::endl;
    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_COMPLETE && player.GetCurrency(1101) == 15 &&
        !garrison.GetFollower(destroyerId) && garrison.GetFollower(transportId),
        "Reacceptance must recover the real built ship and completed defeat without repeating combat or replacing the lost ship");
    Require(player.GetQuestObjectiveData(tutorial.Quest, tutorial.BlueprintTree) == 1 &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.BuildTree) == 1 &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.MissionTree) == 1,
        "The renewed quest must retain exactly one credit for each completed milestone");
    MoveVisitor(dock, player, foremanPosition);
    player.Update(100);
    player.PrepareQuestMenu(foreman->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The foreman menu omitted the finished destroyer quest");
    TurnInCouncil(player, *foreman, tutorial.Quest);
    TurnInCouncil(player, *foreman, tutorial.Quest);
    Require(player.GetQuestRewardStatus(tutorial.Quest) && player.GetCurrency(824) == 75,
        "The original foreman must reward the finished tutorial once");
    std::cout << "PASS Native Destroying the Competition owned blueprint, paid minute order, named destroyer, scripted loss, preserved transport and reward "
        << tutorial.Quest << '\n';
}

void CheckDestroyers()
{
    auto const* shape = std::getenv("LEGION_SHIP_SHAPE_UPDATE");
    auto const* naval = std::getenv("LEGION_NAVAL_COMMANDER_UPDATE");
    auto const* destroyer = std::getenv("LEGION_DESTROYING_COMPETITION_UPDATE");
    Require(shape && naval, "The released transport and Naval Commander prerequisites must be loaded");
    LoadShipShape(shape, ShipyardProbeStage::Destroyer, naval, destroyer);
    CheckDestroyer(false, destroyer != nullptr);
    CheckDestroyer(true, destroyer != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDestroyers, false); }
