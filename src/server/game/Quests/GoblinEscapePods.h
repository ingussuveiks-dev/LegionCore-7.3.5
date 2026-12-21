#ifndef LEGIONCORE_GOBLIN_ESCAPE_PODS_H
#define LEGIONCORE_GOBLIN_ESCAPE_PODS_H

#include "Define.h"

namespace GoblinEscapePods
{
constexpr uint32 MapId = 648;
constexpr uint32 Pod = 195188;
constexpr uint32 MaleQuest = 14001;
constexpr uint32 FemaleQuest = 14474;

constexpr bool IsShorePod(uint32 map, uint32 entry, uint64 spawn)
{
    return map == MapId && entry == Pod && spawn >= 63337 && spawn <= 63352;
}
}

#endif
