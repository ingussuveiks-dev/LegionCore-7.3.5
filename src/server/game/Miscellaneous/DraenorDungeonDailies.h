#ifndef DRAENOR_DUNGEON_DAILIES_H
#define DRAENOR_DUNGEON_DAILIES_H

#include "Common.h"
#include <array>
#include <ctime>

namespace DraenorDungeonDailies
{
struct Dungeon
{
    uint32 Horde;
    uint32 Alliance;
    uint32 Boss;
};

inline constexpr std::array<Dungeon, 8> Rotation{{
    {37780, 37796, 77734}, // Auchindoun
    {37781, 37795, 74790}, // Bloodmaul Slag Mines
    {37782, 37794, 80005}, // Grimrail Depot
    {37783, 37793, 83612}, // Iron Docks
    {37784, 37792, 76407}, // Shadowmoon Burial Grounds
    {37785, 37791, 76266}, // Skyreach
    {37786, 37790, 83846}, // The Everbloom
    {37787, 37789, 77120}  // Upper Blackrock Spire
}};

inline Dungeon const* ForQuest(uint32 questId)
{
    for (auto const& dungeon : Rotation)
        if (questId == dungeon.Horde || questId == dungeon.Alliance)
            return &dungeon;
    return nullptr;
}

inline uint32 CurrentDay(time_t nextReset, time_t now)
{
    return nextReset > now ? uint32(nextReset / DAY) : 0;
}

inline bool IsOffered(uint32 questId, uint32 mapId, uint32 day)
{
    if (!day)
        return false;
    auto const& dungeon = Rotation[day % Rotation.size()];
    return (mapId == 1153 && questId == dungeon.Horde) || (mapId == 1159 && questId == dungeon.Alliance);
}

inline bool CanLoad(uint32 value, time_t nextReset, time_t now)
{
    uint32 const day = CurrentDay(nextReset, now);
    // Older builds stored the last save timestamp for these untimed quests.
    return day && (value == day || (value >= nextReset - DAY && value <= now));
}
}

#endif
