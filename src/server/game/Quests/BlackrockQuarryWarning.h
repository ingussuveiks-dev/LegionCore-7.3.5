#ifndef TRINITY_BLACKROCK_QUARRY_WARNING_H
#define TRINITY_BLACKROCK_QUARRY_WARNING_H

#include "Define.h"

namespace BlackrockQuarryWarning
{
    constexpr uint32 AllianceQuest = 35019;
    constexpr uint32 HordeQuest = 35005;
    constexpr int8 SaveSlot = 127;

    inline bool IsQuest(uint32 questId)
    {
        return questId == AllianceQuest || questId == HordeQuest;
    }
}

#endif
