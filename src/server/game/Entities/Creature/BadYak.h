#ifndef LEGION_BAD_YAK_H
#define LEGION_BAD_YAK_H

#include "Creature.h"

namespace BadYak
{
constexpr uint32 MapId = 870;
constexpr uint32 QuestId = 30929;
constexpr uint32 PickAYak = 30930;
constexpr uint32 Bluesaddle = 61161;
constexpr uint32 Ruthers = 61163;
constexpr uint32 Approach = 119918;
constexpr uint32 Board = 119940;
constexpr uint32 TempleSpawn = 379711;
constexpr uint32 LakesideSpawn = 379710;

inline bool IsQuestGiver(Creature const& creature, uint32 quest)
{
    if (creature.GetEntry() != Bluesaddle || (quest != QuestId && quest != PickAYak))
        return true;

    return creature.GetMapId() == MapId &&
        creature.GetDBTableGUIDLow() == (quest == QuestId ? TempleSpawn : LakesideSpawn);
}
}

#endif
