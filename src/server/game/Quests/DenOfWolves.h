#ifndef TRINITY_DEN_OF_WOLVES_H
#define TRINITY_DEN_OF_WOLVES_H

#include "Player.h"
#include "QuestObjectScope.h"
#include <chrono>

namespace DenOfWolves
{
constexpr uint32 Quest = 34379;
constexpr uint32 WorldMap = 1116;
constexpr uint32 ParkedRylak = 78320;
constexpr uint32 FlyingRylak = 78322;
constexpr uint32 RideSpell = 158062;
constexpr uint32 SummonSpell = 158077;
constexpr uint32 SummonProperties = 64;
constexpr uint32 FlightScene = 158513;
constexpr uint32 FlightPath = 4018;
constexpr uint32 WorGolFlightPoint = 1432;

using Clock = std::chrono::steady_clock;

struct Departure
{
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
    Clock::time_point Expires;
    bool Pending = true;
};

inline std::mutex DeparturesLock;
inline std::unordered_map<ObjectGuid, Departure> Departures;

inline bool NeedsRide(Player const& player)
{
    return player.IsAlive() && player.GetTeam() == HORDE && !player.IsSpectator() &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Quest, ParkedRylak);
}

inline bool BeginDeparture(Player& player)
{
    auto receipt = player.GetQuestCancellationReceipt(Quest);
    if (!receipt || receipt->load())
        return false;

    std::lock_guard lock(DeparturesLock);
    auto const now = Clock::now();
    auto const found = Departures.find(player.GetGUID());
    if (found != Departures.end() && found->second.Receipt == receipt && now < found->second.Expires)
        return false;

    Departures.insert_or_assign(player.GetGUID(), Departure{std::move(receipt), now + std::chrono::seconds(20)});
    return true;
}

inline bool HasDeparture(Player const& player)
{
    std::lock_guard lock(DeparturesLock);
    auto const found = Departures.find(player.GetGUID());
    return found != Departures.end() && !found->second.Receipt->load() && Clock::now() < found->second.Expires;
}

inline bool StartRide(Player& player)
{
    std::lock_guard lock(DeparturesLock);
    auto const found = Departures.find(player.GetGUID());
    if (found == Departures.end() || !found->second.Pending)
        return false;

    auto& departure = found->second;
    auto const now = Clock::now();
    if (departure.Receipt->load() || now >= departure.Expires)
    {
        Departures.erase(found);
        return false;
    }

    departure.Pending = false;
    departure.Expires = now + std::chrono::minutes(2);
    return true;
}

inline void EndDeparture(Player const& player)
{
    std::lock_guard lock(DeparturesLock);
    Departures.erase(player.GetGUID());
}
}

#endif
