#ifndef ISLE_ELSIA_BREADCRUMBS_H
#define ISLE_ELSIA_BREADCRUMBS_H

#include "Define.h"

namespace IsleElsiaBreadcrumbs
{
constexpr uint32 MapId = 1064;
constexpr uint32 Elsia = 67985;
constexpr uint32 BeastPens = 32523;
constexpr uint32 TrollDrums = 32524;
constexpr uint64 BeastPensSpawn = 19616939;
constexpr uint64 TrollDrumsSpawn = 19616940;

inline uint32 QuestForSpawn(uint64 spawn)
{
    if (spawn == BeastPensSpawn)
        return BeastPens;
    if (spawn == TrollDrumsSpawn)
        return TrollDrums;
    return 0;
}
}

#endif
