#ifndef GOREN_TUNNELS_H
#define GOREN_TUNNELS_H

#include "Define.h"

namespace GorenTunnels
{
constexpr uint32 MapId = 1116;
constexpr uint32 ZoneId = 6721;
constexpr uint32 HordeQuest = 35041;
constexpr uint32 AllianceQuest = 36209;

inline bool IsRide(uint32 map, uint32 properties, uint32 creature, uint32 spell)
{
    return map == MapId && properties == 488 &&
        ((creature == 81493 && spell == 164250) || (creature == 81607 && spell == 164359) ||
         (creature == 81608 && spell == 164360) || (creature == 81609 && spell == 164361));
}
}

#endif
