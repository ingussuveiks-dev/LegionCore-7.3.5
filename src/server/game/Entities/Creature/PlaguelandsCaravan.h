#ifndef PLAGUELANDS_CARAVAN_H
#define PLAGUELANDS_CARAVAN_H

#include "Creature.h"
#include "CreatureAI.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace PlaguelandsCaravan
{
constexpr uint32 Interrogation = 27522;
constexpr uint32 Northdale = 27466;
constexpr uint32 Underlord = 27487;
constexpr uint32 PrayerBook = 27488;
constexpr uint32 Ride = 27489;
constexpr uint32 Eastwall = 2271;
constexpr uint32 Northpass = 2275;
constexpr uint32 ParkedWagon = 45423;
constexpr uint32 EastwallWagonSpawn = 124143;
constexpr uint32 Harness = 45782;
constexpr uint32 Wagon = 45783;
constexpr uint32 Summon = 85393;
constexpr uint32 SummonProperties = 492;
constexpr uint32 Credit = 45400;
constexpr uint32 Lifetime = 135000;
inline Position const Departure = {2534.17f,-4767.91f,104.227f,2.25017f};
inline Position const Arrival = {3156.6f,-4336.5f,132.707f,0.0f};
inline Position const Exit = {3158.0f,-4332.0f,132.685f,0.0f};

inline bool IsStation(Creature const& actor, uint32 area)
{
    auto placement = actor.GetCreatureData();
    return placement && placement->mapid == 0 && placement->zoneId == 139 && placement->areaId == area;
}

inline bool IsQuestActorAtStation(Creature const& actor, uint32 quest, bool turnIn)
{
    switch (quest)
    {
        case Northdale:
        case Underlord:
        case PrayerBook:
            return IsStation(actor, Eastwall);
        case Ride:
            return IsStation(actor, turnIn ? Northpass : Eastwall);
        case Interrogation:
            return IsStation(actor, Northpass);
        default:
            return true;
    }
}

inline bool IsDepartureWagon(Creature const& wagon)
{
    return wagon.GetEntry() == ParkedWagon && wagon.GetDBTableGUIDLow() == EastwallWagonSpawn && IsStation(wagon, Eastwall);
}

inline bool CanBoard(Player const& player, Creature const& source)
{
    return IsDepartureWagon(source) && source.IsAlive() && player.IsInWorld() && player.IsAlive() && !player.isInCombat() && !player.isInFlight() &&
        !player.IsBeingTeleported() && !player.GetVehicle() && !player.GetVehicleKit() &&
        player.GetQuestStatus(Ride) == QUEST_STATUS_INCOMPLETE && source.IsWithinDistInMap(&player, INTERACTION_DISTANCE) &&
        player.IsWithinLOSInMap(&source);
}

inline bool IsArriving(Player& player, Creature const* harness)
{
    if (!harness || harness->GetEntry() != Harness || harness->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Summon ||
        !harness->InSamePhase(&player) || !harness->ToTempSummon() || harness->ToTempSummon()->GetSummonerGUID() != player.GetGUID() ||
        !harness->IsAIEnabled || !harness->AI()->GetData(Ride) || harness->GetExactDist(&Arrival) > 2.0f)
        return false;

    auto scope = harness->GetQuestObjectScope().lock();
    Creature const* wagon = player.GetVehicleCreatureBase();
    return scope && scope->Owner == player.GetGUID() && !harness->IsQuestObjectExpired() &&
        scope->CancellationReceipt() == player.GetQuestCancellationReceipt(Ride) && wagon && wagon->GetEntry() == Wagon &&
        wagon->GetVehicleBase() == harness && wagon->GetVehicleKit() && wagon->GetVehicleKit()->GetPassenger(0) == &player;
}
}

#endif
