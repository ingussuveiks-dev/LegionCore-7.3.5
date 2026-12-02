#ifndef LEGIONCORE_FRENZYHEART_CAMP_H
#define LEGIONCORE_FRENZYHEART_CAMP_H

#include "Player.h"

namespace FrenzyheartCamp
{
constexpr uint32 Map = 571, Area = 4287, Shaman = 28106, Faction = 1104, ReturnOfTheLichHunter = 12692;
constexpr uint32 SeeInvisibility = 52217;

inline bool HasAccess(Player const& player)
{
    return player.GetQuestRewardStatus(ReturnOfTheLichHunter) && player.GetReputationRank(Faction) >= REP_FRIENDLY;
}
}

#endif
