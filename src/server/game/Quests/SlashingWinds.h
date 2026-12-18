#ifndef SLASHING_WINDS_H
#define SLASHING_WINDS_H

#include "Define.h"

namespace SlashingWinds
{
constexpr uint32 MapId = 1;
constexpr uint32 Cyclonas = 53524;
constexpr uint64 CyclonasSpawn = 19616937;
constexpr uint32 BluffAggra = 53519;
constexpr uint64 BluffAggraSpawn = 19616938;

inline bool IsBluffActor(uint32 map, uint32 entry, uint64 spawn)
{
    return map == MapId && ((entry == Cyclonas && spawn == CyclonasSpawn) ||
        (entry == BluffAggra && spawn == BluffAggraSpawn));
}
}

#endif
