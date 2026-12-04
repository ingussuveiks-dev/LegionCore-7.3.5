#ifndef LEGIONCORE_OUR_LAST_HOPE_H
#define LEGIONCORE_OUR_LAST_HOPE_H

#include "Define.h"

namespace OurLastHope
{
constexpr uint32 QuestId = 38669;
constexpr uint32 MapId = 1468;
constexpr uint32 Rack = 241553;
constexpr uint64 RackSpawn = 131121;
constexpr uint32 MainHandItem = 128956, MainHandSpell = 193228;
constexpr uint32 OffHandItem = 132243, OffHandSpell = 193780;

inline bool IsRack(uint32 map, uint32 entry, uint64 spawn)
{
    return map == MapId && entry == Rack && spawn == RackSpawn;
}
}

#endif
