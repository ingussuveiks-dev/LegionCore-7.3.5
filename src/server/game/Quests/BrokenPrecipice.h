#ifndef LEGIONCORE_BROKEN_PRECIPICE_H
#define LEGIONCORE_BROKEN_PRECIPICE_H

#include "Define.h"

namespace BrokenPrecipice
{
constexpr uint32 MapId = 1116;
constexpr uint32 Rescue = 35945;
constexpr uint32 HangingGreblin = 83686;
constexpr uint32 FallingGreblin = 83695;
constexpr uint32 RescuedGreblin = 83734;
constexpr uint64 HangingSpawn = 322259;
constexpr uint64 RescuedSpawn = 25310670;
constexpr uint32 Glider = 232568;
constexpr uint64 GliderSpawn = 121900;
constexpr uint32 ForceUnhook = 167546;
constexpr uint32 Unhook = 167545;
constexpr uint32 UnhookSummon = 3276;

inline bool IsRescueGlider(uint32 map, uint32 entry, uint64 spawn)
{
    return map == MapId && entry == Glider && spawn == GliderSpawn;
}
}

#endif
