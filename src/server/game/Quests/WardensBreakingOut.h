#ifndef WARDENS_BREAKING_OUT_H
#define WARDENS_BREAKING_OUT_H

#include "Player.h"
#include <array>

namespace WardensBreakingOut
{
constexpr uint32 QuestId = 38672;
constexpr std::array<uint32, 6> Milestones{92848, 92849, 112276, 112277, 99326, 112287};

inline bool HasAllMilestones(Player const& player)
{
    for (uint32 milestone : Milestones)
        if (!player.GetQuestObjectiveData(QuestId, milestone))
            return false;
    return true;
}
}

#endif
