#ifndef TRINITY_SKULLCRUSHER_THE_MOUNTAIN_H
#define TRINITY_SKULLCRUSHER_THE_MOUNTAIN_H

#include "Define.h"

namespace SkullcrusherTheMountain
{
constexpr uint32 AllianceQuest = 27787;
constexpr uint32 HordeQuest = 27788;
constexpr uint32 BackhandCredit = 46967;
constexpr uint32 Boss = 46732;
constexpr uint32 Camera = 46904;
constexpr uint32 CameraSummon = 87363;
constexpr uint32 IntroGronn = 46899;
constexpr uint32 GronnSummon = 87357;
constexpr uint32 Mirror = 46905;
constexpr uint32 MirrorSummon = 87362;
constexpr uint32 Backhand = 87448;
constexpr uint32 Fade = 94425;
constexpr uint32 RallyAcknowledged = 93801;

inline bool IsQuest(uint32 quest)
{
    return quest == AllianceQuest || quest == HordeQuest;
}
}

#endif
