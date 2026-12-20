#pragma once

#include "Define.h"
#include <array>

namespace HellfireHighCouncil
{
constexpr uint32 Encounter = 1798;
constexpr uint32 MapId = 1448;
constexpr uint32 Gurtogg = 92146, GurtoggSpawn = 503821;
constexpr uint32 Dia = 92144, Jubeithos = 92142;
constexpr uint32 Controller = 93294;
constexpr uint32 Entrance = 242457;
constexpr uint32 Evade = 1000001, VictorySource = 1000002;
constexpr std::array<uint32, 3> Members{Gurtogg, Dia, Jubeithos};

constexpr bool IsMember(uint32 entry)
{
    return entry == Gurtogg || entry == Dia || entry == Jubeithos;
}

constexpr uint32 LootTable(uint32 entry)
{
    switch (entry)
    {
        case Gurtogg: return Gurtogg;
        case Dia: return 921440;
        case Jubeithos: return 921420;
        default: return 0;
    }
}
}
