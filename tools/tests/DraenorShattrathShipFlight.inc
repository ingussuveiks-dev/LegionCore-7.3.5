#include "ShattrathShipFlightMovement.h"
#include "SpellAuras.h"
#include "SpellPackets.h"

void CheckOuterShipDepartureGeometry(DungeonPlayer& rider, Creature& guide, G3D::Vector3 const& launch)
{
    auto& map = *rider.GetMap();
    Position const origin = rider.GetPosition();
    uint32 visible = 0;
    uint32 obstructed = 0;
    Position obstructedDeparture;
    for (int dx = -12; dx <= 12; ++dx)
        for (int dy = -12; dy <= 12; ++dy)
        {
            float const x = origin.GetPositionX() + 0.5f * dx;
            float const y = origin.GetPositionY() + 0.5f * dy;
            float const z = map.GetHeight(x, y, origin.GetPositionZ());
            if (std::abs(z - origin.GetPositionZ()) > 0.5f)
                continue;

            map.PlayerRelocation(&rider, x, y, z, origin.GetOrientation());
            if (!rider.IsWithinDistInMap(&guide, INTERACTION_DISTANCE))
                continue;

            bool const seesGuide = rider.IsWithinLOSInMap(&guide);
            if (seesGuide)
                ++visible;

            if (!map.isInLineOfSight(x, y, z + 0.5f, launch.x, launch.y, launch.z + 0.5f, rider.GetPhases(),
                VMAP::ModelIgnoreFlags::Nothing, nullptr, &rider))
            {
                Require(!seesGuide, "An admitted outer ship departure crosses the pier model");
                ++obstructed;
                obstructedDeparture = rider.GetPosition();
            }
        }

    Require(visible && obstructed, "The boarding survey did not cover both open and obstructed geometry");
    map.PlayerRelocation(&rider, obstructedDeparture.GetPositionX(), obstructedDeparture.GetPositionY(),
        obstructedDeparture.GetPositionZ(), obstructedDeparture.GetOrientation());
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    rider.GetSession()->HandleGossipHelloOpcode(hello);
    Require(!rider.PlayerTalkClass->GetGossipMenu().GetItem(0) && !rider.HasAura(ShattrathShipFlight::OuterDisplacement),
        "Blocked geometry still offered the ship flight");
    map.PlayerRelocation(&rider, origin.GetPositionX(), origin.GetPositionY(), origin.GetPositionZ(), origin.GetOrientation());
    std::cout << "PASS outer ship geometry checked " << visible << " visible and " << obstructed << " obstructed starts\n";
}

void WaitForShipFlight(DungeonPlayer& rider, InstanceScript& script, Position const& landing, uint32 aura)
{
    Position const origin = rider.GetPosition();
    int32 const duration = rider.movespline->Duration();
    AuraApplication* displacement = rider.GetAuraApplication(aura, rider.GetGUID());
    Require(!rider.HasPendingTeleport() && !rider.movespline->Finalized() &&
        displacement && ShattrathShipFlight::HoldsMovement(rider),
        "Khadgar did not launch the native displacement spline before teleport");
    bool const outer = aura == ShattrathShipFlight::OuterDisplacement;
    if (outer ? (duration < 14000 || duration > 18500) : (duration < 6000 || duration > 8000))
        throw std::runtime_error(std::string(outer ? "Outer ship" : "Flagship") + " flight took " +
            std::to_string(duration) + " ms, outside its observed approach");

    WorldPackets::Spells::AuraUpdate visualPacket;
    visualPacket.UnitGUID = rider.GetGUID();
    auto& auraInfo = visualPacket.Auras.emplace_back();
    displacement->BuildUpdatePacket(auraInfo, false);
    uint32 const expectedLink = outer ? 73546 : 72266;
    Require(auraInfo.AuraData && auraInfo.AuraData->SpellID == aura &&
        auraInfo.AuraData->SpellXSpellVisualID == expectedLink && visualPacket.Write()->size() > 0,
        "The displacement aura packet did not contain its native arcane orb visual link");

    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = rider.GetGUID();
    rider.GetSession()->HandleMoveTeleportAck(ack);
    WorldPackets::Movement::MoveSplineDone early{WorldPacket(CMSG_MOVE_SPLINE_DONE)};
    early.SplineID = rider.movespline->GetId();
    early.movementInfo.Guid = rider.GetGUID();
    early.movementInfo.Pos.Relocate(landing);
    rider.GetSession()->HandleMoveSplineDone(early);
    script.Update(50);
    Require(!rider.HasPendingTeleport() && rider.GetExactDist(&origin) < 1.f && !rider.movespline->Finalized(),
        "An early acknowledgement moved the rider or completed the ship spline");

    for (int32 elapsed = 0; elapsed <= duration && !rider.IsBeingTeleportedNear(); elapsed += 50)
    {
        rider.Unit::Update(50);
        script.Update(50);
        if (elapsed == (duration / 100) * 50)
            Require(!rider.HasPendingTeleport() && rider.GetExactDist(&origin) > 30.f &&
                rider.GetExactDist(&landing) > 30.f && rider.GetPositionZ() > 21.f,
                "The rider did not pass through the middle of the airborne route");
    }

    Require(rider.IsBeingTeleportedNear() && rider.GetExactDist(&landing) < 1.f &&
        rider.movespline->Finalized() && rider.movespline->GetTimePassed() == duration &&
        ShattrathShipFlight::HoldsMovement(rider), "The natural spline finish did not request the real deck arrival");
    ack.MoverGUID.Clear();
    rider.GetSession()->HandleMoveTeleportAck(ack);
    script.Update(50);
    Require(rider.IsBeingTeleportedNear() && ShattrathShipFlight::HoldsMovement(rider),
        "An acknowledgement for the wrong mover unlocked the ship transfer");
    std::cout << "PASS displacement " << aura << " sent visual link " << expectedLink << ", flew for " << duration
        << " ms and waited for its rider's deck ACK\n";
}

void CheckShipFlightReleased(DungeonPlayer& rider, uint32 aura)
{
    Require(!rider.HasPendingTeleport() && !rider.HasAura(aura, rider.GetGUID()) &&
        !rider.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL) && rider.GetUnitBeingMoved() == &rider,
        "The real deck acknowledgement did not release the displacement aura and rider control");
}

void AdvanceShipFlightPartway(DungeonPlayer& rider, InstanceScript& script, Position const& start, uint32 aura)
{
    for (uint32 elapsed = 0; elapsed < 4000; elapsed += 50)
    {
        rider.Unit::Update(50);
        script.Update(50);
    }
    Require(rider.HasAura(aura, rider.GetGUID()) && !rider.HasPendingTeleport() &&
        !rider.movespline->Finalized() && rider.GetExactDist(&start) > 20.f, "The interrupt fixture did not reach midflight");
}

void CheckShipReturnToGuide(DungeonPlayer& rider, InstanceScript& script, Position const& start, uint32 aura)
{
    Require(rider.IsBeingTeleportedNear() && rider.GetTeleportDest().GetExactDist(&start) < 1.f &&
        !rider.HasAura(aura, rider.GetGUID()), "The interrupted transfer did not replace the deck request with a return to the guide");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = rider.GetGUID();
    rider.GetSession()->HandleMoveTeleportAck(ack);
    script.Update(50);
    CheckShipFlightReleased(rider, aura);
    Require(rider.GetExactDist(&start) < 1.f, "The interrupted transfer did not return to the guide");
}

bool FlagshipGossipOffered(DungeonPlayer& rider, Creature& guide)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    rider.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = rider.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == 65014 && menu.GetItem(0);
}

bool CheckCompletedFlagshipOffer(DungeonPlayer& rider, Creature& guide, Scenario const& scenario)
{
    Require(scenario.IsCompleted(false) && rider.HasPendingShattrathReturn() && !rider.isWatchingMovie() &&
        rider.GetExactDist(&guide) < 1.f && !rider.HasPendingTeleport(),
        "The waiting group member did not earn native victory while still with Khadgar");
    bool const offered = FlagshipGossipOffered(rider, guide);
    if (std::getenv("NAZGRIM_GRAVE_BASELINE"))
    {
        Require(!offered, "The old build unexpectedly offered the completed group's second flight");
        std::cout << "EXPECTED COUNTERFACTUAL Khadgar stranded an eligible party member after the group's victory for race "
            << unsigned(rider.getRace()) << '\n';
        return false;
    }
    Require(offered, "Khadgar did not offer the second flight to a waiting member with earned victory");
    return true;
}

void WaitForFlagshipFlightAcrossVictory(DungeonPlayer& rider, InstanceScript& script, Position const& landing)
{
    Require(rider.HasPendingShattrathReturn() && ShattrathShipFlight::HoldsMovement(rider) &&
        !rider.IsBeingTeleportedNear() && !rider.movespline->Finalized() && !rider.isWatchingMovie(),
        "The group victory did not occur during the second flight");
    for (uint32 t = 0; t <= uint32(rider.movespline->Duration()) && !rider.IsBeingTeleportedNear(); t += 50)
    {
        rider.Unit::Update(50);
        script.Update(50);
    }
    Require(rider.IsBeingTeleportedNear() && rider.GetExactDist(&landing) < 1.f &&
        ShattrathShipFlight::HoldsMovement(rider) && !rider.isWatchingMovie(),
        "The flight across victory did not wait for the real deck acknowledgement");
}

bool CheckPierCatchupGuide(DungeonPlayer& rider, Creature* guide, Creature const& deckGuide)
{
    Require(rider.GetExactDist(&deckGuide) > INTERACTION_DISTANCE && !rider.HasPendingTeleport(),
        "The waiting group member was not left on the pier");
    if (std::getenv("NAZGRIM_GRAVE_BASELINE"))
    {
        Require(!guide, "The old build unexpectedly retained the first flight after B'randt died");
        std::cout << "EXPECTED COUNTERFACTUAL the waiting party member lost the pier guide for race "
            << unsigned(rider.getRace()) << '\n';
        return false;
    }
    Require(guide && guide->GetGUID() != deckGuide.GetGUID() && rider.GetExactDist(guide) < 3.f,
        "The pier guide did not remain available for the waiting party member");
    return true;
}
