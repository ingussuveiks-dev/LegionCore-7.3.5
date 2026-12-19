#ifndef LEGIONCORE_VASHJIR_DISGUISE_H
#define LEGIONCORE_VASHJIR_DISGUISE_H

#include "Define.h"

namespace VashjirDisguise
{
constexpr uint32 AllianceQuest = 25987;
constexpr uint32 HordeQuest = 25988;
constexpr uint32 StoryWatched = 1;

inline bool IsQuest(uint32 quest)
{
    return quest == AllianceQuest || quest == HordeQuest;
}
}

#endif
