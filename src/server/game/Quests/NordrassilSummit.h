#ifndef LEGIONCORE_NORDRASSIL_SUMMIT_H
#define LEGIONCORE_NORDRASSIL_SUMMIT_H

#include "Define.h"

namespace NordrassilSummit
{
constexpr uint32 MapId = 1;
constexpr uint32 ZoneId = 616;
constexpr uint32 QuestId = 29326;
constexpr uint32 Thrall = 54313;
constexpr uint64 ThrallSpawn = 77381;
constexpr uint32 Aggra = 54312;
constexpr uint64 AggraSpawn = 146894661;
constexpr uint32 Camera = 54309;
constexpr uint32 WitnessCredit = 54306;

inline bool IsQuestgiver(uint32 entry, uint64 spawn)
{
    return (entry == Thrall && spawn == ThrallSpawn) || (entry == Aggra && spawn == AggraSpawn);
}
}

#endif
