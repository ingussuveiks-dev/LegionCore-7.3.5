#ifndef TRINITY_VERMILLION_BATTLE_H
#define TRINITY_VERMILLION_BATTLE_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace VermillionBattle
{
constexpr uint32 QuestId = 28758;
constexpr uint32 Zone = 4922;
constexpr uint32 Vanguard = 49914;
constexpr uint32 BoardingDrake = 49910;
constexpr uint32 Shadowdrake = 49873;
constexpr uint32 SummonVanguard = 92932;
constexpr uint64 FirstEnemySpawn = 14622210;
constexpr uint64 LastEnemySpawn = 14622228;

inline bool IsBattleEnemy(Creature const* actor)
{
    return actor && actor->GetEntry() == Shadowdrake && actor->GetMapId() == 0 &&
        actor->GetDBTableGUIDLow() >= FirstEnemySpawn && actor->GetDBTableGUIDLow() <= LastEnemySpawn;
}

inline bool HasActiveQuest(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == 0 && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

inline Creature* RideOf(Player const& player, bool requireCurrentQuest = true)
{
    auto* vehicle = player.GetVehicle();
    auto* ride = vehicle ? vehicle->GetBase()->ToTempSummon() : nullptr;
    return ride && ride->GetEntry() == Vanguard && ride->GetSummonerGUID() == player.GetGUID() &&
        vehicle->GetPassenger(0) == &player && ride->HasQuestObjectScope() && (!requireCurrentQuest || !ride->IsQuestObjectExpired()) &&
        ride->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonVanguard ? ride : nullptr;
}
}

#endif
