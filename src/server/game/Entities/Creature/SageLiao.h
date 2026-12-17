#ifndef LEGIONCORE_SAGE_LIAO_H
#define LEGIONCORE_SAGE_LIAO_H

#include "Define.h"

namespace SageLiao
{
constexpr uint32 Map = 870;
constexpr uint32 Quest = 30794;
constexpr uint32 Injured = 60694;
constexpr uint32 Recovered = 60785;
constexpr uint32 Draught = 81177;
constexpr uint32 ApplyDraught = 117472;
constexpr uint32 HealCredit = 117534;
constexpr uint64 InjuredSpawn = 146704447;
constexpr uint64 RecoveredSpawn = 14620014;

inline bool IsQuestActor(uint32 map, uint32 entry, uint64 spawn)
{
    return map == Map && ((entry == Injured && spawn == InjuredSpawn) || (entry == Recovered && spawn == RecoveredSpawn));
}
}

#endif
