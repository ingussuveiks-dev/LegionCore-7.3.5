#ifndef LEGION_ILLIDARI_STAND_H
#define LEGION_ILLIDARI_STAND_H

#include "Creature.h"

namespace IllidariStand
{
constexpr uint32 Map = 1220;
constexpr uint32 Kayn = 89362, Altruis = 101927;
constexpr uint64 KaynSpawn = 271100, AltruisSpawn = 11039840;
constexpr uint32 AltruisIntro = 44137;

inline bool IsLeader(Creature const& creature)
{
    return creature.GetMapId() == Map &&
        ((creature.GetEntry() == Kayn && creature.GetDBTableGUIDLow() == KaynSpawn) ||
         (creature.GetEntry() == Altruis && creature.GetDBTableGUIDLow() == AltruisSpawn));
}
}

#endif
