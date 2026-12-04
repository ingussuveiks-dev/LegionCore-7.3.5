#ifndef DOMINATION_POINT_SIEGE_H
#define DOMINATION_POINT_SIEGE_H

#include "Define.h"
#include <array>

namespace DominationPointSiege
{
constexpr uint32 Quest = 32143, Map = 870, Zone = 6134;

struct Operation
{
    uint32 Scout;
    uint64 Spawn;
    uint32 Scene;
    uint32 CreditSpell;
    uint8 Events;
};

// The client packages contain two demolisher and five wolf receipts. The goblin
// stockpile package ends with the explosion and sends only the playback result.
constexpr std::array<Operation, 3> Operations{{
    {67544, 910930, 117, 133245, 2},
    {67546, 910931, 118, 133257, 5},
    {67547, 910932, 123, 133337, 0},
}};

inline Operation const* ForScene(uint32 scene)
{
    for (Operation const& operation : Operations)
        if (operation.Scene == scene)
            return &operation;
    return nullptr;
}
}

#endif
