#ifndef STORMWIND_IMPOSTER_SNIPER_H
#define STORMWIND_IMPOSTER_SNIPER_H

#include "StormwindImposterHay.h"

namespace StormwindImposterSniper
{
constexpr uint32 UnderCover = 37494;
constexpr uint32 TaoshiDeparture = 111033;
constexpr uint32 Sniper = 111248;
constexpr uint32 Summon = 221448;
constexpr uint32 Shot = 221479;
constexpr uint32 Grounded = 221480;
constexpr uint32 Properties = 2401;
constexpr float ShotDistance = 35.0f;

inline uint32 ActiveQuest(Player const& player)
{
    using namespace StormwindImposterHay;
    if (!player.IsAlive() || !player.IsInWorld() || player.IsSpectator() || player.HasPendingTeleport() ||
        player.isGameMaster() || player.getClass() != CLASS_ROGUE || player.GetMapId() != 0 ||
        player.GetCurrentZoneID() != StormwindZone)
        return 0;

    if (IsWantedByStormwind(player))
        return QuestId;
    QuestStatus const travel = player.GetQuestStatus(UnderCover);
    if ((travel == QUEST_STATUS_INCOMPLETE || travel == QUEST_STATUS_COMPLETE) && player.GetQuestObjectiveData(UnderCover, TaoshiDeparture))
        return UnderCover;
    return 0;
}

inline bool IsAirborne(Player const& player)
{
    return player.IsMounted() && player.IsFlying() && !player.isInFlight() && !player.GetVehicle() && !player.HasAura(Grounded);
}
}

#endif
