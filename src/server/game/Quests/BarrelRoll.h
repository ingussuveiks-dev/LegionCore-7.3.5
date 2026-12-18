#ifndef LEGIONCORE_BARREL_ROLL_H
#define LEGIONCORE_BARREL_ROLL_H

#include "Creature.h"

namespace BarrelRoll
{
constexpr uint32 MapId = 870;
constexpr uint32 QuestId = 30991;
constexpr uint32 LaoChin = 61820;
constexpr uint64 GateLaoChin = 900912050;
constexpr uint32 KegSource = 60553;
constexpr uint64 GateKeg = 900912051;
constexpr uint32 KegVehicle = 60552;
constexpr uint32 SummonKeg = 116913;
constexpr uint32 Invader = 60455;
constexpr uint32 Treelauncher = 60483;
constexpr uint32 FireTrail = 120841;
constexpr uint32 Detonation = 120843;

inline bool IsBattleUnit(Creature const& creature)
{
    return creature.GetMapId() == MapId && creature.GetDBTableGUIDLow() && creature.GetZoneId() == 5841 &&
        (creature.GetEntry() == Invader || creature.GetEntry() == Treelauncher);
}

inline bool IsQuestActorAtStation(Creature const& actor, uint32 quest)
{
    if (actor.GetEntry() != LaoChin || actor.GetMapId() != MapId)
        return true;

    bool const gate = actor.GetDBTableGUIDLow() == GateLaoChin;
    switch (quest)
    {
        case 30994:
        case QuestId:
        case 30992:
            return gate;
        default:
            return !gate;
    }
}
}

#endif
