#ifndef VASHJIR_BATTLEMAIDEN_H
#define VASHJIR_BATTLEMAIDEN_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace VashjirBattlemaiden
{
constexpr uint32 MapId = 0, Zone = 5144;
constexpr uint32 AllianceInvasion = 25760, HordeInvasion = 25957;
constexpr uint32 FirstBattlemaiden = 39584, SummonFirst = 73974;
constexpr uint32 Reoccupation = 25619, FathomLordsCall = 25637, WardQuest = 25658, NotSoonForgotten = 25659;
constexpr uint32 NarsholaWard = 203185, Varkul = 41115;

inline uint32 InvasionQuest(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceInvasion : HordeInvasion;
}

inline bool HasActiveInvasion(Player const& player)
{
    uint32 const quest = InvasionQuest(player);
    return player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
}

inline Creature* GetFirstBattlemaiden(Player const& player)
{
    Unit* base = player.GetVehicleBase();
    auto maiden = base && base->GetEntry() == FirstBattlemaiden ? base->ToTempSummon() : nullptr;
    return maiden && !maiden->IsQuestObjectExpired() && maiden->HasQuestObjectScope() &&
        maiden->GetSummonerGUID() == player.GetGUID() && maiden->GetVehicleKit()->GetPassenger(0) == &player &&
        maiden->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonFirst ? maiden : nullptr;
}

inline uint32 FirstVisionKillQuest(Creature const& victim)
{
    CreatureData const* placement = victim.GetCreatureData();
    if (!placement || victim.GetMapId() != MapId || placement->zoneId != Zone)
        return 0;

    switch (victim.GetEntry())
    {
        case 39602: return placement->phaseMask == 2 ? Reoccupation : 0;
        case 41108: return placement->phaseMask == 1024 ? FathomLordsCall : 0;
        case Varkul: return victim.GetDBTableGUIDLow() == 161315 ? NotSoonForgotten : 0;
        default: return 0;
    }
}
}

#endif
