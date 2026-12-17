#ifndef LEGION_LEADER_HOZEN_H
#define LEGION_LEADER_HOZEN_H

#include "Creature.h"

namespace LeaderHozen
{
constexpr uint32 MapId = 870;
constexpr uint32 QuestId = 30612;
constexpr uint32 Rabbitsfoot = 59452;
constexpr uint32 OfferSpawn = 243211;
constexpr uint32 RewardSpawn = 243210;
constexpr uint32 Chomp = 59419;
constexpr uint32 ChompSpawn = 212482;
constexpr uint32 Boss = 60188;
constexpr uint32 Exposition = 116104;

inline bool IsQuestActorAtStation(Creature const& actor, uint32 quest, bool turnIn)
{
    return quest != QuestId || actor.GetEntry() != Rabbitsfoot || actor.GetMapId() != MapId ||
        actor.GetDBTableGUIDLow() == (turnIn ? RewardSpawn : OfferSpawn);
}

inline bool IsPersonalBoss(Creature const& actor)
{
    return actor.GetMapId() == MapId && actor.GetEntry() == Boss && actor.HasQuestObjectScope() &&
        actor.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Exposition;
}
}

#endif
