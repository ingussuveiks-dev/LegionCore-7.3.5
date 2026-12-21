#ifndef LEGIONCORE_KEZAN_FOOTBOMB_H
#define LEGIONCORE_KEZAN_FOOTBOMB_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"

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

inline bool CanLaunchRoughness(Player const* player, Creature const* source)
{
    return player && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() && !player->GetVehicle() &&
        player->GetMapId() == MapId && player->GetAreaId() == Field && player->GetQuestStatus(Roughness) == QUEST_STATUS_INCOMPLETE &&
        source && source->GetEntry() == Launcher && source->GetDBTableGUIDLow() == LauncherSpawn && source->IsAlive() &&
        source->InSamePhase(player) && source->IsWithinDistInMap(player, INTERACTION_DISTANCE) && source->IsWithinLOSInMap(player);
}
}

#endif
