#ifndef TRINITY_HEARTLAND_KITE_H
#define TRINITY_HEARTLAND_KITE_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <array>

namespace HeartlandKite
{
constexpr uint32 MapId = 870, WingNga = 60231, QuestId = 30317, DustySpot = 59574, Needed = 35;
constexpr uint64 WingSpawn = 207209;
constexpr uint32 Friendship = 1283;
constexpr uint32 WaterBucket = 114591, Splash = 114594, Dust = 114584, KiteAura = 114587, Return = 123608;
constexpr uint32 KiteProperties = 488;
constexpr int32 EndFlight = 2;

struct Kite
{
    uint32 Entry;
    uint32 Summon;
    uint32 VehicleId;
    int32 FriendshipRequired;
    float Altitude;
    float Speed;
};

inline constexpr std::array<Kite, 4> Kites{{
    {63274, 123601, 2305, 0,     0.0f, 13.0f},
    {63281, 123611, 2310, 25200, 24.0f, 13.0f},
    {63283, 123614, 2311, 33600, 0.0f, 24.0f},
    {63284, 123617, 2312, 42000, 0.0f, 13.0f}
}};

inline Position const Landing{-221.924f, 461.653f, 185.442f, 1.83272f};

inline Kite const* Find(uint32 entry)
{
    for (auto const& kite : Kites)
        if (kite.Entry == entry)
            return &kite;
    return nullptr;
}

inline bool IsKite(Unit const& unit)
{
    auto const* kite = Find(unit.GetEntry());
    return kite && unit.GetMapId() == MapId && unit.HasQuestObjectScope() &&
        unit.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == kite->Summon;
}

inline Creature* RideOf(Player const& player)
{
    auto* vehicle = player.GetVehicle();
    auto* actor = vehicle ? vehicle->GetBase()->ToTempSummon() : nullptr;
    return actor && IsKite(*actor) && actor->GetSummonerGUID() == player.GetGUID() &&
        vehicle->GetPassenger(0) == &player ? actor : nullptr;
}

inline bool OwnsRoute(Player const& player, Unit const& mover)
{
    return RideOf(player) == &mover;
}
}

#endif
