#ifndef LEGIONCORE_KAIROZDORMU_TRAIL_H
#define LEGIONCORE_KAIROZDORMU_TRAIL_H

#include "Player.h"
#include <algorithm>
#include <array>

namespace KairozdormuTrail
{
constexpr uint32 MapId = 1116;
constexpr uint32 FugitiveDragon = 36000, DragonsTale = 36206, FirstClue = 86100;
constexpr uint32 TarnishedBronze = 35995, PowerUnleashed = 36004;
constexpr uint32 Khadgar = 84702, Chromie = 84708;
constexpr uint32 BodyCredit = 84605;
constexpr std::array<uint32, 5> ClueCredits{FirstClue, 86101, 88585, 86102, 86103};
constexpr float ApproachRange = 80.0f;
constexpr float DepartureRange = 105.0f;
Position const Crossroads{3528.0f, 4931.0f, 99.7583f, 3.13f};
Position const Glade{3734.0f, 4068.0f, 216.742f, 3.29f};

inline bool IsPresent(Player const& player)
{
    return player.GetMapId() == MapId && player.IsInWorld() && player.IsAlive() && !player.IsSpectator() &&
        !player.HasPendingTeleport();
}

inline bool CanMeet(Player const& player)
{
    return IsPresent(player) && (player.IsActiveQuest(FugitiveDragon) ||
        (player.GetQuestRewardStatus(FugitiveDragon) && !player.GetQuestRewardStatus(DragonsTale) &&
            player.GetQuestStatus(DragonsTale) != QUEST_STATUS_COMPLETE && !player.GetQuestObjectiveData(DragonsTale, FirstClue)));
}

inline bool FoundEveryClue(Player const& player)
{
    return std::ranges::all_of(ClueCredits, [&player](uint32 clue) { return player.GetQuestObjectiveData(DragonsTale, clue) > 0; });
}

inline bool FoundKairozdormu(Player const& player)
{
    return player.GetQuestObjectiveData(DragonsTale, BodyCredit) > 0 && FoundEveryClue(player);
}

inline bool CanMeetInGlade(Player const& player)
{
    return IsPresent(player) && ((player.IsActiveQuest(DragonsTale) && FoundEveryClue(player)) ||
        (player.GetQuestRewardStatus(DragonsTale) && !player.GetQuestRewardStatus(PowerUnleashed)));
}
}

#endif
