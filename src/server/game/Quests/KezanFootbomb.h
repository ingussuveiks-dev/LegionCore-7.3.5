#ifndef LEGIONCORE_KEZAN_FOOTBOMB_H
#define LEGIONCORE_KEZAN_FOOTBOMB_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace KezanFootbomb
{
constexpr uint32 MapId = 648;
constexpr uint32 Field = 4822;
constexpr uint32 Roughness = 24502;
constexpr uint32 BoardingCredit = 48271;
constexpr uint32 Shark = 37114;
constexpr uint32 SharkCount = 8;
constexpr uint32 Launcher = 48526;
constexpr uint32 LauncherSpawn = 240083;
constexpr uint32 Buccaneer = 37179;
constexpr uint32 SummonBuccaneer = 70015;
constexpr uint32 BuccaneerProperties = 3090;
constexpr uint32 BoardBuccaneer = 70016;
constexpr uint32 ThrowFootbomb = 69992;
constexpr uint32 FootbombImpact = 69993;
constexpr uint32 FourthAndGoal = 28414;
constexpr uint32 LegacyFourthAndGoal = 24503;
constexpr uint32 GoalBuccaneer = 37213;
constexpr uint32 SummonGoalBuccaneer = 70075;
constexpr uint32 GoalBuccaneerProperties = 3110;
constexpr uint32 BoardGoalBuccaneer = 70065;
constexpr uint32 KickFootbomb = 70051;
constexpr uint32 GoalImpact = 70052;
constexpr uint32 GoalTarget = 37203;
constexpr uint32 GoalTargetSpawn = 338297;
constexpr uint32 GoalScene = 423070;
constexpr uint32 GoalSight = 76651;

inline bool HasRoughnessObjectives(Player const& player)
{
    return player.GetQuestObjectiveData(Roughness, BoardingCredit) >= 1 &&
        player.GetQuestObjectiveData(Roughness, Shark) >= SharkCount;
}

inline bool IsRoughnessBuccaneer(Creature const* actor)
{
    return actor && actor->GetEntry() == Buccaneer && actor->GetMapId() == MapId &&
        actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonBuccaneer &&
        actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && !actor->IsDespawn();
}

inline bool IsFootbombShark(Creature const* shark, Creature const* vehicle)
{
    auto const* summon = shark ? shark->ToTempSummon() : nullptr;
    return IsRoughnessBuccaneer(vehicle) && summon && shark->GetEntry() == Shark && shark->IsAlive() &&
        !shark->IsDespawn() && !shark->IsQuestObjectExpired() &&
        shark->GetQuestObjectScope().lock() == vehicle->GetQuestObjectScope().lock() && summon->GetSummonerGUID() == vehicle->GetGUID();
}

inline bool CanUseLauncher(Player const* player, Creature const* source)
{
    return player && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() && !player->GetVehicle() &&
        player->GetMapId() == MapId && player->GetAreaId() == Field &&
        source && source->GetEntry() == Launcher && source->GetDBTableGUIDLow() == LauncherSpawn && source->IsAlive() &&
        source->InSamePhase(player) && source->IsWithinDistInMap(player, INTERACTION_DISTANCE) && source->IsWithinLOSInMap(player);
}

inline bool CanLaunchRoughness(Player const* player, Creature const* source)
{
    return CanUseLauncher(player, source) && player->GetQuestStatus(Roughness) == QUEST_STATUS_INCOMPLETE;
}

inline bool IsGoalQuest(uint32 quest)
{
    return quest == FourthAndGoal || quest == LegacyFourthAndGoal;
}

inline uint32 GetGoalQuest(Player const& player)
{
    for (uint32 quest : {FourthAndGoal, LegacyFourthAndGoal})
        if (player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            return quest;

    return 0;
}

inline bool IsGoalBuccaneer(Creature const* actor)
{
    return actor && actor->GetEntry() == GoalBuccaneer && actor->GetMapId() == MapId && actor->IsAlive() &&
        actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonGoalBuccaneer &&
        actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && !actor->IsDespawn();
}

inline bool IsGoalTarget(Creature const* target)
{
    return target && target->GetEntry() == GoalTarget && target->GetDBTableGUIDLow() == GoalTargetSpawn &&
        target->GetMapId() == MapId && target->IsAlive() && !target->IsDespawn();
}

inline bool IsGoalRideOwner(Creature const* actor, Player const* player)
{
    auto const* ride = actor ? actor->ToTempSummon() : nullptr;
    return player && player->IsAlive() && !player->HasPendingTeleport() && IsGoalBuccaneer(ride) &&
        ride->GetSummonerGUID() == player->GetGUID() && ride->IsInMap(player) && ride->InSamePhase(player);
}

inline bool IsGoalDriver(Creature const* actor, Player const* player)
{
    return IsGoalRideOwner(actor, player) && actor->GetVehicleKit() && actor->GetVehicleKit()->GetPassenger(0) == player;
}

inline bool IsGoalScene(Creature const* actor)
{
    return actor && actor->GetMapId() == MapId && actor->GetEntry() == GoalScene && actor->HasQuestObjectScope();
}
}

#endif
