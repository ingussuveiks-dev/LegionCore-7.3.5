#ifndef MARLEY_FLIGHT_H
#define MARLEY_FLIGHT_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace MarleyFlight
{
constexpr uint32 MapId = 1;
constexpr uint32 Quest = 25120;
constexpr uint32 NeedsAle = 25151;
constexpr uint32 BadNews = 25175;
constexpr uint32 Marley = 39155;
constexpr uint64 MarleySpawn = 91087;
constexpr uint32 Controller = 39182;
constexpr uint32 Plane = 39179;
constexpr uint32 Pilot = 39184;
constexpr uint32 Wounded = 39188;
constexpr uint32 ForceLaunch = 73578;
constexpr uint32 Launch = 73577;
constexpr uint32 LaunchProperties = 64;
constexpr uint32 ForceBoard = 73575;
constexpr uint32 Board = 73573;
constexpr uint32 HoldOn = 73580;
constexpr uint32 LeftWing = 73587;
constexpr uint32 RightWing = 73588;
constexpr uint32 CreditSpell = 73591;
constexpr uint32 Tracker = 39187;
constexpr uint32 BurningKeep = 73592;
constexpr uint32 BurningKeepMask = 2;
constexpr uint32 BurningKeepPhase = 170;
constexpr uint32 CrashVictim = 73600;
constexpr uint32 RideTimeout = 85000;
constexpr int8 PassengerSeat = 1;
Position const Start{-4168.55f,-2139.49f,84.4045f,5.44543f};
Position const Landing{-4077.0f,-2294.0f,124.90f,3.32f};

inline bool CanStart(Player const& player, Creature const& marley)
{
    return player.IsInWorld() && player.IsAlive() && player.GetTeam() == ALLIANCE && !player.IsSpectator() &&
        !player.IsBeingTeleported() && !player.GetVehicle() && !player.isInCombat() &&
        player.GetMapId() == MapId && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE &&
        marley.GetEntry() == Marley && marley.GetDBTableGUIDLow() == MarleySpawn && marley.IsAlive() &&
        player.IsWithinDistInMap(&marley, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&marley);
}

inline bool IsFlightPlane(Unit const& unit)
{
    return unit.GetEntry() == Plane && unit.GetMapId() == MapId && unit.HasQuestObjectScope();
}

inline Player* Passenger(Unit* plane)
{
    if (!plane || !IsFlightPlane(*plane) || plane->IsQuestObjectExpired() || !plane->GetVehicleKit())
        return nullptr;
    auto scope = plane->GetQuestObjectScope().lock();
    auto passenger = plane->GetVehicleKit()->GetPassenger(PassengerSeat);
    auto pilot = plane->GetVehicleKit()->GetPassenger(0);
    Player* player = passenger ? passenger->ToPlayer() : nullptr;
    if (!scope || !pilot || pilot->GetEntry() != Pilot || !pilot->IsAlive() || pilot->GetQuestObjectScope().lock() != scope ||
        !player || !player->IsAlive() || player->GetGUID() != scope->Owner || player->GetVehicleBase() != plane)
        return nullptr;
    return player;
}

inline bool CanEnterBurningKeep(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId && player.GetTeam() == ALLIANCE &&
        !player.IsSpectator() && !player.IsBeingTeleported() && !player.GetVehicle() && player.GetExactDist2d(&Landing) <= 160.0f &&
        (player.GetQuestRewardStatus(Quest) || (player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE &&
            player.GetQuestObjectiveData(Quest, Tracker) > 0));
}

inline bool CanSeeWounded(Player const& player)
{
    return CanEnterBurningKeep(player) && player.GetExactDist(&Landing) < 70.0f && !player.GetQuestRewardStatus(BadNews);
}
}

#endif
