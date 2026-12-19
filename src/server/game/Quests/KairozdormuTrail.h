#ifndef LEGIONCORE_KAIROZDORMU_TRAIL_H
#define LEGIONCORE_KAIROZDORMU_TRAIL_H

#include "Player.h"

namespace KairozdormuTrail
{
constexpr uint32 MapId = 1116;
constexpr uint32 FugitiveDragon = 36000, DragonsTale = 36206, FirstClue = 86100;
constexpr uint32 Khadgar = 84702, Chromie = 84708;
constexpr float ApproachRange = 80.0f;
constexpr float DepartureRange = 105.0f;
Position const Crossroads{3528.0f, 4931.0f, 99.7583f, 3.13f};

inline bool CanMeet(Player const& player)
{
    if (player.GetMapId() != MapId || !player.IsInWorld() || !player.IsAlive() || player.IsSpectator() ||
        player.HasPendingTeleport())
        return false;

    return player.IsActiveQuest(FugitiveDragon) ||
        (player.GetQuestRewardStatus(FugitiveDragon) && !player.GetQuestRewardStatus(DragonsTale) &&
            player.GetQuestStatus(DragonsTale) != QUEST_STATUS_COMPLETE && !player.GetQuestObjectiveData(DragonsTale, FirstClue));
}
}

#endif
