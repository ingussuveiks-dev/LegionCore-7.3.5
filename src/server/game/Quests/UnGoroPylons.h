#ifndef LEGION_UNGORO_PYLONS_H
#define LEGION_UNGORO_PYLONS_H

#include "Define.h"

namespace UnGoroPylons
{
constexpr uint32 MapId = 1;
constexpr uint32 ZoneId = 490;
constexpr uint32 EasternQuest = 24721;

struct Route
{
    uint32 Quest;
    uint32 Pylon;
};

constexpr Route Routes[] = {{EasternQuest, 164957}, {24722, 164955}, {24723, 164956}};

inline uint32 PylonForQuest(uint32 quest)
{
    for (auto const& route : Routes)
        if (route.Quest == quest)
            return route.Pylon;
    return 0;
}
}

#endif
