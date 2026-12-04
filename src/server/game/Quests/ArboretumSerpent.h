#ifndef LEGIONCORE_ARBORETUM_SERPENT_H
#define LEGIONCORE_ARBORETUM_SERPENT_H

#include "Define.h"

namespace ArboretumSerpent
{
constexpr uint32 MapId = 870;
constexpr uint32 FeedHatchling = 110455;

inline bool IsPenCompanion(uint32 entry, uint64 spawn)
{
    return (entry >= 65669 && entry <= 65673 && spawn == 400820 + (entry - 65669)) ||
        (entry == 65674 && spawn == 261578);
}
}

#endif
