#ifndef LEGIONCORE_HIGHMAUL_RING_LOOT_H
#define LEGIONCORE_HIGHMAUL_RING_LOOT_H

#include "Define.h"
#include <array>

namespace HighmaulRingLoot
{
constexpr uint32 MapId = 1228;
constexpr uint32 AbrogatorStone = 115280;
constexpr uint32 AbrogatorCluster = 115981;
constexpr uint32 OpenAbrogatorCluster = 170648;
constexpr uint32 AbrogatorClusterStones = 5;

struct Source
{
    uint32 Entry;
    uint32 Spawn;
    uint32 ItemId;
};

constexpr Source KoRagh{79015, 500739, 115288};
constexpr Source ImperatorMarGok{77428, 500871, 115289};
constexpr Source Pol{78238, 500722, 0};
constexpr Source Phemos{78237, 500723, 0};
constexpr std::array Sources{
    Source{78714, 500080, 0}, // Kargath Bladefist
    Source{77404, 500338, 0}, // The Butcher
    Source{78491, 500367, 0}, // Brackenspore
    Source{78948, 500642, 0}, // Tectus
    Pol, Phemos, KoRagh, ImperatorMarGok
};

inline Source const* FindSource(uint32 entry)
{
    for (auto const& source : Sources)
        if (source.Entry == entry)
            return &source;
    return nullptr;
}
}

#endif
