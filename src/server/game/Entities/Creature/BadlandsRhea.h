#ifndef LEGIONCORE_BADLANDS_RHEA_H
#define LEGIONCORE_BADLANDS_RHEA_H

#include "Player.h"

namespace BadlandsRhea
{
constexpr uint32 MapId = 0, ZoneId = 3, ClutchArea = 5592;
constexpr uint32 Rhea = 46654, ClutchRhea = 260265, AllianceGift = 27858, HordeGift = 27898, Devastation = 27930;
constexpr uint32 Camera = 46958, PhaseAura = 87436, Note = 206504, SummonNote = 87456;

inline bool IsGift(uint32 quest)
{
    return quest == AllianceGift || quest == HordeGift;
}

inline uint32 GiftFor(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceGift : HordeGift;
}

inline bool CanWatch(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() &&
        player.GetMapId() == MapId && player.GetZoneId() == ZoneId &&
        player.GetQuestStatus(GiftFor(player)) == QUEST_STATUS_INCOMPLETE;
}
}

#endif
