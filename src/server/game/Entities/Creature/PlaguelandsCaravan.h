#ifndef PLAGUELANDS_CARAVAN_H
#define PLAGUELANDS_CARAVAN_H

#include "Creature.h"

namespace PlaguelandsCaravan
{
constexpr uint32 Interrogation = 27522;
constexpr uint32 Northpass = 2275;

inline bool IsStation(Creature const& actor, uint32 area)
{
    auto placement = actor.GetCreatureData();
    return placement && placement->mapid == 0 && placement->zoneId == 139 && placement->areaId == area;
}
}

#endif
