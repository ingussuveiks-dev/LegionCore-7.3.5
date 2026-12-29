#define TANAAN_COUNCIL_NATIVE_SUPPORT_ONLY
#include "NativeTanaanCouncil.cpp"
#undef TANAAN_COUNCIL_NATIVE_SUPPORT_ONLY

#include "FlightPathMovementGenerator.h"
#include "MapManager.h"
#include "MovementPackets.h"

struct ShipwrightMapsTag
{
    using Type = std::vector<Map*> MapManager::*;
    friend Type Access(ShipwrightMapsTag);
};
template struct FixtureAccess<ShipwrightMapsTag, &MapManager::i_maps>;

namespace
{
constexpr uint32 Draenor = 1116, ShipwrightOption = 5;

struct Flight
{
    Council const& CouncilRoute;
    uint32 Master, Menu, TaxiPath, Receiver, ReceiverSpawn;
    Position Launch, Landing;
};

Flight const AllianceFlight{AllianceCouncil, 81103, 16597, 4965, 90180, 301378,
    {1864.33f, 217.811f, 76.745f}, {9068.44f, 744.57f, 6.91f}};
Flight const HordeFlight{HordeCouncil, 79407, 42010, 4958, 89937, 301077,
    {5575.77f, 4563.67f, 136.307f}, {9224.72f, 491.68f, 7.94f}};

class ShipwrightMaps
{
public:
    ShipwrightMaps(Map& world, MapInstanced& parent, GarrisonMap& home)
        : _maps(sMapMgr->*Access(ShipwrightMapsTag{})), _parent(parent), _home(home)
    {
        Require(!_maps.at(Draenor) && !_maps.at(home.GetId()), "The test needs two private map slots");
        _maps.at(Draenor) = &world;
        _maps.at(home.GetId()) = &parent;
        _parent.m_GarrisonedMaps.emplace(home.GetInstanceId(), &home);
    }

    ~ShipwrightMaps()
    {
        _parent.m_GarrisonedMaps.erase(_home.GetInstanceId());
        _maps.at(Draenor) = nullptr;
        _maps.at(_home.GetId()) = nullptr;
    }

private:
    std::vector<Map*>& _maps;
    MapInstanced& _parent;
    GarrisonMap& _home;
};

void FollowNativeTaxi(LootPlayer& player, Map& world, Flight const& route)
{
    auto* active = dynamic_cast<FlightPathMovementGenerator*>(player.GetMotionMaster()->top());
    Require(active && player.isInFlight() && !active->GetPath().empty() && active->GetPath().back()->PathID == route.TaxiPath,
        "The genuine flight master did not start the authored flight");
    bool crossed = false;
    for (uint32 elapsed = 0; elapsed < 300000 && player.isInFlight(); elapsed += 100)
    {
        GameTime::UpdateGameTimers();
        player.Update(100);
        if (player.IsBeingTeleportedSeamlessly())
        {
            WorldPackets::Movement::SuspendTokenResponse response{WorldPacket(CMSG_SUSPEND_TOKEN_RESPONSE)};
            player.GetSession()->HandleSuspendTokenResponse(response);
            crossed = player.GetMap() == &world;
        }
    }
    Require(crossed && player.GetMap() == &world && !player.isInFlight() && !player.HasPendingTeleport() &&
        player.GetExactDist(&route.Landing) < 15.f, "The native taxi failed to cross the garrison boundary or arrive at the actual Iron Docks endpoint");
}

void SelectIronDocksFlight(LootPlayer& player, Creature& master, Flight const& route)
{
    Open(player, master);
    Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() == route.Menu &&
        player.PlayerTalkClass->GetGossipMenu().GetItem(ShipwrightOption), "An eligible player was not offered the original flight");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = master.GetGUID();
    select.GossipID = route.Menu;
    select.GossipIndex = ShipwrightOption;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckFlight(Flight const& route, bool checkAbandonment, bool expectStaleDeparture)
{
    bool const horde = route.CouncilRoute.Map == HordeCouncil.Map;
    uint32 const ownerId = horde ? 360451 : 360450;
    Map world(Draenor, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(route.CouncilRoute.Map, 300);
    GarrisonMap home(route.CouncilRoute.Map, 300, ownerId, &parent, ObjectGuid::Create<HighGuid::Player>(ownerId));
    ShipwrightMaps registered(world, parent, home);
    LootPlayer owner(KeepSession(home, "Shipwright flight owner"), home, ownerId, route.Launch);
    LootPlayer visitor(KeepSession(home, "Unqualified shipwright visitor"), home, ownerId + 10, route.Launch);
    for (auto* player : {&owner, &visitor})
    {
        PrepareVisitor(*player, horde ? RACE_ORC : RACE_HUMAN);
        OwnSite(*player, route.CouncilRoute.Map);
        player->SetLevel(100);
        player->GetSession()->SetServerControlledPlayer();
        player->GetSession()->SetMap(&home);
    }
    auto* master = owner.FindNearestCreature(route.Master, 6.0f);
    Require(master, "The native flight master must be at the correct faction garrison");
    Open(visitor, *master);
    Require(!visitor.PlayerTalkClass->GetGossipMenu().GetItem(ShipwrightOption), "A visitor saw the shipwright flight without the quest");
    auto const travelQuest = route.CouncilRoute.ShipwrightQuest;
    auto const* quest = sQuestDataStore->GetQuestTemplate(travelQuest);
    Require(quest, "The original travel quest is missing");
    owner.SetRewardedQuest(horde == checkAbandonment ? route.CouncilRoute.Quest : route.CouncilRoute.LegacyQuest);
    Position const table = CouncilTable(route.CouncilRoute);
    auto acceptTravel = [&]
    {
        home.PlayerRelocation(&owner, table.GetPositionX(), table.GetPositionY(), table.GetPositionZ(), table.GetOrientation());
        auto* leader = owner.FindNearestCreature(route.CouncilRoute.Leader, 6.f);
        Require(leader && leader->hasQuest(travelQuest), "The actual council leader did not offer the travel quest");
        Accept(owner, *leader, travelQuest);
        Require(owner.GetQuestStatus(travelQuest) == QUEST_STATUS_COMPLETE, "The native travel quest was not ready for the flight");
        home.PlayerRelocation(&owner, route.Launch.GetPositionX(), route.Launch.GetPositionY(), route.Launch.GetPositionZ(), route.Launch.GetOrientation());
    };
    acceptTravel();

    SelectIronDocksFlight(owner, *master, route);
    if (checkAbandonment)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = owner.FindQuestSlot(travelQuest);
        owner.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(!owner.IsActiveQuest(travelQuest), "The normal abandon packet did not remove the travel quest");
        if (!expectStaleDeparture)
            acceptTravel();
    }
    else
    {
        Tick(owner, 100);
        Require(!owner.isInFlight(), "The flight started before the authored departure delay");
        home.PlayerRelocation(&owner, table.GetPositionX(), table.GetPositionY(), table.GetPositionZ(), table.GetOrientation());
        Require(!owner.GetNPCIfCanInteractWith(master->GetGUID(), UNIT_NPC_FLAG_FLIGHTMASTER), "The player must move out of the master's range to cancel the flight");
        Tick(owner, 200);
        Require(!owner.isInFlight() && !owner.HasPendingTeleport(), "The delayed flight departed after the player moved away");
        home.PlayerRelocation(&owner, route.Launch.GetPositionX(), route.Launch.GetPositionY(), route.Launch.GetPositionZ(), route.Launch.GetOrientation());
        SelectIronDocksFlight(owner, *master, route);
    }
    Tick(owner, 300);
    if (checkAbandonment)
    {
        Require(owner.isInFlight() == expectStaleDeparture,
            "The queued flight did not match the expected behavior after the quest was abandoned");
        if (expectStaleDeparture)
            std::cout << "EXPECTED COUNTERFACTUAL the previously selected flight departed after its quest was abandoned\n";
        else
            std::cout << "PASS abandonment and native reacceptance canceled the delayed departure for flight " << route.TaxiPath << '\n';
        return;
    }
    auto const* nativePath = sTaxiPathStore.LookupEntry(route.TaxiPath);
    uint32 path = 0, cost = 0;
    sObjectMgr->GetTaxiPath(nativePath->FromTaxiNode, nativePath->ToTaxiNode, path, cost);
    std::cout << "POINT selected flight=" << path << " moving=" << owner.isInFlight()
        << " generator=" << unsigned(owner.GetMotionMaster()->GetCurrentMovementGeneratorType())
        << " taxi count=" << owner.m_taxi.GetPath().size() << " pending map=" << owner.HasPendingTeleport() << '\n';
    FollowNativeTaxi(owner, world, route);
    auto const* spawn = sObjectMgr->GetCreatureData(route.ReceiverSpawn);
    Require(spawn && spawn->id == route.Receiver && spawn->areaId == 7520, "The original Iron Docks receiver is missing");
    Position const contact{spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
    Require(owner.GetExactDist(&contact) < 50.f, "The flight did not arrive within walking distance of the original receiver");
    MoveVisitor(world, owner, contact);
    auto* receiver = world.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, route.Receiver, route.ReceiverSpawn));
    uint32 const derailment = horde ? DraenorShipwright::HordeDerailment : DraenorShipwright::AllianceDerailment;
    Require(receiver && receiver->hasInvolvedQuest(travelQuest) && receiver->hasQuest(derailment), "The real Iron Docks turn-in or next quest is missing");
    Accept(owner, *receiver, derailment);
    Require(!owner.IsActiveQuest(derailment), "Derailment opened before the travel quest was rewarded");
    TurnInCouncil(owner, *receiver, travelQuest);
    Require(owner.GetQuestRewardStatus(travelQuest), "The original Iron Docks leader did not accept the handoff");
    Accept(owner, *receiver, derailment);
    Require(owner.GetQuestStatus(derailment) == QUEST_STATUS_INCOMPLETE, "The actual flight handoff did not open the faction's Derailment");
    std::cout << "PASS faction flight " << route.TaxiPath << " after moving away and retrying, through turn-in and Derailment acceptance\n";
}

void CheckShipwrightFlights()
{
    auto const* update = std::getenv("LEGION_TANAAN_COUNCIL_UPDATE");
    auto const* flight = std::getenv("LEGION_SHIPWRIGHT_FLIGHT_UPDATE");
    bool const expectStaleDeparture = std::getenv("LEGION_SHIPWRIGHT_ABANDON_BASELINE") != nullptr;
    Require(update, "The released Tanaan council data is required");
    LoadCouncil(update, flight, true);
    if (expectStaleDeparture || flight)
    {
        CheckFlight(AllianceFlight, true, expectStaleDeparture);
        CheckFlight(HordeFlight, true, expectStaleDeparture);
    }
    if (!expectStaleDeparture)
    {
        CheckFlight(AllianceFlight, false, false);
        CheckFlight(HordeFlight, false, false);
    }
}
}

int main(int argc, char** argv)
{
    auto* trace = AddVectoredExceptionHandler(1, [](EXCEPTION_POINTERS* error) -> LONG
    {
        auto const* record = error->ExceptionRecord;
        if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
            std::cerr << "Flight probe fault RVA " << std::hex
                << (reinterpret_cast<uintptr_t>(record->ExceptionAddress) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)))
                << " address " << record->ExceptionInformation[1] << std::dec << '\n';
        return EXCEPTION_CONTINUE_SEARCH;
    });
    int const status = RunBarrensNativeProbe(argc, argv, CheckShipwrightFlights, false);
    if (trace)
        RemoveVectoredExceptionHandler(trace);
    return status;
}
