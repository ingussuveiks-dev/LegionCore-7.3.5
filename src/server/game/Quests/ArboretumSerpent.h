#ifndef LEGIONCORE_ARBORETUM_SERPENT_H
#define LEGIONCORE_ARBORETUM_SERPENT_H

#include "Define.h"
#include <array>

namespace ArboretumSerpent
{
constexpr uint32 MapId = 870;
constexpr uint32 FeedHatchling = 110455;
constexpr uint32 RingTraining = 30144;
constexpr uint32 SpeedTraining = 30145;
constexpr int8 RingProgressSaveSlot = 127;
constexpr std::array<uint64, 9> FlightPennants{ 226378, 226775, 226777, 226780, 227357, 224526, 227360, 227065, 227048 };
constexpr uint32 AllTrainingRings = (uint32(1) << (FlightPennants.size() - 1)) - 1;

inline bool IsPenCompanion(uint32 entry, uint64 spawn)
{
    return (entry >= 65669 && entry <= 65673 && spawn == 400820 + (entry - 65669)) ||
        (entry == 65674 && spawn == 261578);
}
}

#endif
