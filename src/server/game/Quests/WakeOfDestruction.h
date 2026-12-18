#ifndef LEGIONCORE_WAKE_OF_DESTRUCTION_H
#define LEGIONCORE_WAKE_OF_DESTRUCTION_H

#include "Define.h"

namespace WakeOfDestruction
{
constexpr uint32 QuestId = 25887;
constexpr uint32 MapId = 0;
constexpr uint32 ZoneId = 4815;
constexpr uint32 ClutchArea = 5059;
constexpr uint32 Orb = 56576;
constexpr uint32 Dominate = 78287;
constexpr uint32 SummonShark = 78288;
constexpr uint32 SharkProperties = 2999;
constexpr uint32 Shark = 42013;
constexpr uint32 Board = 78290;
constexpr uint32 Eat = 78296;
constexpr uint32 Return = 78297;
constexpr uint32 EatHit = 78303;
constexpr uint32 EatCredit = 78304;
constexpr uint32 EnableReturn = 78308;
constexpr uint32 ZinjatarGuardian = 41996;
constexpr uint32 Grotto = 5058;

constexpr bool IsWildShark(uint32 entry)
{
    return entry == 41997 || entry == 41998;
}
}

#endif
