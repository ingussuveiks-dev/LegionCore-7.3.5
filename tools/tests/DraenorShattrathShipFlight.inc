#include "ShattrathShipFlightMovement.h"

void WaitForShipFlight(DungeonPlayer& rider, InstanceScript& script, Position const& landing, uint32 aura)
{
    Position const origin = rider.GetPosition();
    int32 const duration = rider.movespline->Duration();
    Require(!rider.HasPendingTeleport() && !rider.movespline->Finalized() &&
        rider.HasAura(aura, rider.GetGUID()) && ShattrathShipFlight::HoldsMovement(rider),
        "Khadgar did not launch the native displacement spline before teleport");
    Require(duration >= 8000 && duration < 25000, "The ship flight duration was outside the observed sequence");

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
    std::cout << "PASS displacement " << aura << " flew for " << duration << " ms and waited for its rider's deck ACK\n";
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
