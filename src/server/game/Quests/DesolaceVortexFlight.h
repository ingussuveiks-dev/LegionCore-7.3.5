#ifndef DESOLACE_VORTEX_FLIGHT_H
#define DESOLACE_VORTEX_FLIGHT_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace DesolaceVortexFlight
{
constexpr uint32 Quest = 14198;
constexpr uint32 Gem = 48249;
constexpr uint32 MapId = 1;
constexpr uint32 Zone = 405;
constexpr uint32 NijelsPoint = 608;
constexpr uint32 Starter = 35464;
constexpr uint64 StarterSpawn = 173518;
constexpr uint32 Vortex = 35393;
constexpr uint32 Summon = 67504;
constexpr uint32 SummonProperties = 1162;
constexpr uint32 Defender = 35506;
constexpr uint32 Merchant = 35510;
constexpr uint32 Knockback = 67605;
constexpr uint32 Flashfire = 67523;
inline Position const Ruin{-55.9497f, 1189.28f, 92.1742f, 0.0f};

inline bool CanStart(Player const* player)
{
    return player && player->IsAlive() && player->GetMapId() == MapId && player->GetZoneId() == Zone &&
        player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player->GetVehicle() &&
        !player->IsBeingTeleported() && !player->isInFlight() && !player->isInCombat() &&
        player->HasItemCount(Gem, 1, false) && player->IsWithinDist3d(&Ruin, 16.0f);
}

inline bool IsTarget(Creature const* target, uint32 entry)
{
    if (!target || target->GetEntry() != entry || target->GetMapId() != MapId)
        return false;
    CreatureData const* spawn = target->GetCreatureData();
    return spawn && spawn->id == entry && spawn->zoneId == Zone && spawn->areaId == NijelsPoint;
}

inline Player* GetRider(Unit const* vehicle)
{
    Creature const* vortex = vehicle ? vehicle->ToCreature() : nullptr;
    TempSummon const* summon = vortex ? vortex->ToTempSummon() : nullptr;
    if (!summon || summon->GetEntry() != Vortex || summon->GetMapId() != MapId ||
        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Summon || !summon->HasQuestObjectScope() ||
        summon->IsQuestObjectExpired() || !summon->GetVehicleKit())
        return nullptr;

    Unit* passenger = summon->GetVehicleKit()->GetPassenger(0);
    Player* rider = passenger ? passenger->ToPlayer() : nullptr;
    return rider && rider->GetGUID() == summon->GetSummonerGUID() && rider->GetVehicleBase() == vehicle ? rider : nullptr;
}
}

#endif
