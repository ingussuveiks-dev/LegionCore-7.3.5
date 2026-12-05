#ifndef DREADSCAR_RITUAL_LOOT_H
#define DREADSCAR_RITUAL_LOOT_H

#include "Creature.h"

namespace DreadscarRitualLoot
{
constexpr uint32 MapId = 1107;
constexpr uint32 DailyQuest = 42481;

inline bool IsEncounterDemon(Creature const& creature)
{
    return creature.GetMapId() == MapId && creature.ToTempSummon() && creature.GetCustomData() == DailyQuest;
}
}

#endif
