#ifndef BYPASSING_SECURITY_H
#define BYPASSING_SECURITY_H

#include "Define.h"

namespace BypassingSecurity
{
constexpr uint32 MapId = 1116;
constexpr uint32 MasterScribe = 85440;
constexpr uint64 MasterScribeSpawn = 19616936;

inline bool IsMasterScribe(uint32 map, uint32 entry, uint64 spawn)
{
    return map == MapId && entry == MasterScribe && spawn == MasterScribeSpawn;
}
}

#endif
