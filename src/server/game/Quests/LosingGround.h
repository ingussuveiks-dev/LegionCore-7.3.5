#ifndef LEGION_LOSING_GROUND_H
#define LEGION_LOSING_GROUND_H

#include "Creature.h"
#include "Player.h"

namespace LosingGround
{
constexpr uint32 AllianceQuest = 25892, HordeQuest = 25967;
constexpr uint32 AllianceLookout = 41562, HordeLookout = 41779;
constexpr uint32 AllianceLookoutSpawn = 161002, HordeLookoutSpawn = 161003;
constexpr uint32 Departure = 48901, DepartureSpawn = 163836;
constexpr uint32 Seahorse = 48908, SummonSeahorse = 91200, SummonProperties = 161;

inline uint32 QuestFor(Player const& player) { return player.GetTeam() == HORDE ? HordeQuest : AllianceQuest; }
inline uint32 LookoutFor(Player const& player) { return player.GetTeam() == HORDE ? HordeLookout : AllianceLookout; }
inline uint32 LookoutSpawnFor(Player const& player) { return player.GetTeam() == HORDE ? HordeLookoutSpawn : AllianceLookoutSpawn; }

inline bool HasRideQuest(Player const& player)
{
    uint32 const quest = QuestFor(player);
    auto const status = player.GetQuestStatus(quest);
    return (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
}

inline bool CanDepart(Player const& player, Creature const* source)
{
    return source && source->GetEntry() == Departure && source->GetDBTableGUIDLow() == DepartureSpawn &&
        source->GetMapId() == 0 && source->IsAlive() && player.IsAlive() && !player.GetVehicle() && !player.isInFlight() &&
        !player.IsBeingTeleported() && HasRideQuest(player) && source->InSamePhase(&player) &&
        source->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && source->IsWithinLOSInMap(&player);
}
}

#endif
