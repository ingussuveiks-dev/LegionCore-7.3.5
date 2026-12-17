#ifndef LEGION_HOSTILE_SKIES_H
#define LEGION_HOSTILE_SKIES_H

#include "Creature.h"

namespace HostileSkies
{
constexpr uint32 MapId = 870;
constexpr uint32 Gallery = 30978;
constexpr uint32 Canyon = 30979;
constexpr uint32 Nurong = 61020;
constexpr uint32 GroundNurong = 62786;
constexpr uint32 Pickup = 62747;
constexpr uint32 PickupSpawn = 238948;
constexpr uint32 Cannon = 62302;
constexpr uint32 Swarmer = 62300;
constexpr uint32 FlyingBoss = 62269;
constexpr uint32 GroundBoss = 62270;
constexpr uint32 SummonCannon = 121307;
constexpr uint32 MountCannon = 121302;
constexpr uint32 Shot = 121298;
constexpr uint32 Impact = 121299;
constexpr uint32 SummonFlyingBoss = 122526;
constexpr uint32 SummonNurong = 122563;

inline bool IsPrivateKill(Creature const& creature)
{
    if (creature.GetMapId() != MapId || !creature.HasQuestObjectScope())
        return false;

    uint32 const source = creature.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL);
    return (creature.GetEntry() == Swarmer && source == Impact) ||
        (creature.GetEntry() == GroundBoss && source == SummonNurong);
}
}

#endif
