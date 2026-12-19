#ifndef LEGIONCORE_VASHJIR_WILHAI_H
#define LEGIONCORE_VASHJIR_WILHAI_H

#include "Define.h"
#include <array>
#include <cstddef>

namespace VashjirWilhai
{
constexpr uint32 MapId = 0;
constexpr uint32 Area = 5102;
constexpr uint32 QuestId = 26065;
constexpr uint32 Objective = 264937;
constexpr uint32 Wilhai = 41642;
constexpr uint64 WilhaiSpawn = 158999;
constexpr uint32 Tentacle = 41641;
constexpr uint32 Shrunken = 42395;
constexpr std::array<uint64, 3> TentacleSpawns{158993, 158994, 158997};
constexpr uint32 AllTentacles = (1u << TentacleSpawns.size()) - 1;
constexpr uint32 Released = 1u << TentacleSpawns.size();
constexpr uint32 ReleaseRequest = 1;
constexpr float ReleaseRange = 155.f;

inline uint32 TentacleBit(uint64 spawn)
{
    for (std::size_t index = 0; index < TentacleSpawns.size(); ++index)
        if (TentacleSpawns[index] == spawn)
            return 1u << index;
    return 0;
}
}

#endif
