#ifndef DRAENOR_RAID_WEEKLIES_H
#define DRAENOR_RAID_WEEKLIES_H

#include "Define.h"
#include <array>

namespace DraenorRaidWeeklies
{
struct QuestPair
{
    uint32 Horde;
    uint32 Alliance;
};

inline constexpr std::array<QuestPair, 12> Rotation{{
    {37756, 37766}, {37757, 37767}, {37758, 37768}, // Highmaul
    {37762, 37769}, {37763, 37770}, {37764, 37771}, {37765, 37772}, // Blackrock Foundry
    {39221, 39250}, {39225, 39253}, {39228, 39256}, {39231, 39259}, {39232, 39260} // Hellfire Citadel
}};

inline bool IsOffered(uint32 questId, uint32 mapId, uint64 nextReset)
{
    if (!nextReset)
        return false;

    constexpr uint64 SecondsPerWeek = 7 * 24 * 60 * 60;
    QuestPair const& week = Rotation[(nextReset / SecondsPerWeek) % Rotation.size()];
    return (mapId == 1153 && questId == week.Horde) || (mapId == 1159 && questId == week.Alliance);
}
}

#endif
