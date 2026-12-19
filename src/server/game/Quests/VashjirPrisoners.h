#ifndef LEGION_VASHJIR_PRISONERS_H
#define LEGION_VASHJIR_PRISONERS_H

#include "Define.h"

namespace VashjirPrisoners
{
constexpr uint32 AllianceQuest = 26144, HordeQuest = 26149;
constexpr uint32 AllianceKey = 57102, HordeKey = 57118;
constexpr uint32 AllianceCage = 203705, HordeCage = 203709;
constexpr uint32 AlliancePrisoner = 42225, HordePrisoner = 42234;

inline bool IsQuestKey(uint32 quest, uint32 item)
{
    return (quest == AllianceQuest && item == AllianceKey) || (quest == HordeQuest && item == HordeKey);
}
}

#endif
