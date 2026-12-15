#pragma once

#include "Position.h"
#include "SharedDefines.h"

namespace ShattrathReturnRoute
{
    constexpr uint32 Talador = 1116;
    inline Position const HordeExit{3252.60f, 1577.10f, 162.30f, 0.f};
    inline Position const AllianceExit{3590.36f, 1676.60f, 173.27f, 3.14f};

    inline Position const& Destination(uint32 team)
    {
        return team == HORDE ? HordeExit : AllianceExit;
    }
}
