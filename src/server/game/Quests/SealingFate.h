#pragma once

#include "Player.h"

namespace SealingFate
{
constexpr uint32 Seal = 1129;
constexpr uint32 ArmoryTracker = 36058;
constexpr uint32 ArmoryBuilding = 10;
constexpr uint32 ArmoryOptionText = 87548;
constexpr uint32 WeeklyLimit = 3;
constexpr std::array<uint32, 9> PaidQuests{36054, 37454, 37455, 36055, 37452, 37453, 36056, 37456, 37457};

inline bool IsPaidQuest(uint32 id)
{
    return (id == 36054 || id == 36055 || id == 36056 || (id >= 37452 && id <= 37457));
}

inline bool CanAcquire(Player& player)
{
    uint32 acquired = player.IsQuestWeekRewarded(ArmoryTracker);
    for (auto id : PaidQuests)
        acquired += player.IsQuestWeekRewarded(id);
    uint32 const cap = player.GetTotalCurrencyCap(Seal);
    return acquired < WeeklyLimit && (!cap || player.GetCurrency(Seal) < cap);
}

bool CanClaimArmory(Player& player, Creature& quartermaster, Quest const* tracker);
}
