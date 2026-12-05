#ifndef LEGION_FELSOUL_HUNT_RIDE_H
#define LEGION_FELSOUL_HUNT_RIDE_H

#include "Player.h"

namespace FelsoulHuntRide
{
constexpr uint32 Map = 1498;
constexpr uint32 Area = 7768;
constexpr uint32 Quest = 39247;
constexpr uint32 AlternateQuest = 41119;
constexpr uint32 Summon = 186671;
constexpr uint32 Bat = 94324;
constexpr uint32 Properties = 2061;
constexpr uint32 Board = 46598;
constexpr uint32 Credit = 94321;

inline uint32 GetQuest(Player const& player)
{
    if (player.getClass() != CLASS_DEMON_HUNTER)
        return 0;
    if (player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE)
        return Quest;
    if (player.GetQuestStatus(AlternateQuest) == QUEST_STATUS_INCOMPLETE)
        return AlternateQuest;
    return 0;
}
}

#endif
