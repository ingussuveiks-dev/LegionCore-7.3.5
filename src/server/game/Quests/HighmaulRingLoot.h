#ifndef LEGIONCORE_HIGHMAUL_RING_LOOT_H
#define LEGIONCORE_HIGHMAUL_RING_LOOT_H

#include "Define.h"

namespace HighmaulRingLoot
{
constexpr uint32 MapId = 1228;

struct Source
{
    uint32 Entry;
    uint32 Spawn;
    uint32 ItemId;
};

constexpr Source KoRagh{79015, 500739, 115288};
constexpr Source ImperatorMarGok{77428, 500871, 115289};

inline Source const* FindSource(uint32 entry)
{
    switch (entry)
    {
        case KoRagh.Entry:
            return &KoRagh;
        case ImperatorMarGok.Entry:
            return &ImperatorMarGok;
        default:
            return nullptr;
    }
}
}

#endif
