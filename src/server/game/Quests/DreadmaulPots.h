#ifndef LEGIONCORE_DREADMAUL_POTS_H
#define LEGIONCORE_DREADMAUL_POTS_H

#include "Define.h"

namespace DreadmaulPots
{
constexpr uint32 Entry = 232625, AllianceQuest = 35496, HordeQuest = 35764, OldTimeline = 176111;
constexpr uint32 Okrilla = 76609;
constexpr uint64 OkrillaSpawn = 400825;

inline uint32 PositionBit(uint32 map, uint32 entry, uint64 spawn)
{
    if (map != 0 || entry != Entry)
        return 0;
    switch (spawn)
    {
        case 104906: return 1;
        case 104907:
        case 105029: return 2;
        case 104919:
        case 105039: return 4;
        default: return 0;
    }
}
}

#endif
