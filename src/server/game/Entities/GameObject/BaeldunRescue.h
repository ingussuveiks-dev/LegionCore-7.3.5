#ifndef BAELDUN_RESCUE_H
#define BAELDUN_RESCUE_H

#include "GameObject.h"
#include "MarleyFlight.h"

namespace BaeldunRescue
{
constexpr uint32 Quest = 25153;
constexpr uint32 Credit = 39219;
constexpr uint32 Survivor = 39218;
constexpr uint32 Debris = 39238;
constexpr uint32 DebrisVisual = 73677;
constexpr uint32 Dig = 73679;
constexpr uint32 FireMedium = 39207;
constexpr uint32 FireLarge = 39213;
constexpr uint32 FireSystem = 39227;
constexpr uint32 Valve = 202562;
constexpr uint32 ValveTrap = 202561;
constexpr uint32 Opening = 6477;
constexpr uint32 FireCue = 73664;
constexpr uint32 FireWard = 73668;
constexpr uint32 Burnination = 73671;
constexpr uint32 Interior = 4872;

inline bool InBurningKeep(Player const& player)
{
    return MarleyFlight::CanEnterBurningKeep(player) && player.HasAura(MarleyFlight::BurningKeep) &&
        (player.GetPhaseMask() & MarleyFlight::BurningKeepMask) && player.GetPhases().count(MarleyFlight::BurningKeepPhase);
}

inline bool IsValve(GameObject const& valve)
{
    return valve.GetEntry() == Valve && valve.GetMapId() == MarleyFlight::MapId && valve.GetAreaId() == Interior &&
        valve.GetDBTableGUIDLow() && valve.GetGoType() == GAMEOBJECT_TYPE_BUTTON && valve.GetGOInfo()->button.linkedTrap == ValveTrap;
}

inline bool CanOpenValve(GameObject const& valve, Player const& player)
{
    return IsValve(valve) && valve.isSpawned() && valve.getLootState() == GO_READY && InBurningKeep(player) &&
        valve.IsWithinDistInMap(&player, valve.GetInteractionDistance()) && player.IsWithinLOSInMap(&valve);
}
}

#endif
