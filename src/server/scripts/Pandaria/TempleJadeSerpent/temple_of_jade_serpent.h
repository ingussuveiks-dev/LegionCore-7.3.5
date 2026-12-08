#ifndef DEF_TEMPLEOFJADESERPENT_H
#define DEF_TEMPLEOFJADESERPENT_H

#include "DB2Stores.h"
#include "InstanceScript.h"

#define DataHeader "TJS"

namespace LinFamilyScrollQuest
{
constexpr uint32 MapId = 960;
constexpr uint32 ShaOfDoubtEncounter = 1439;
constexpr uint32 Scroll = 221413;
constexpr uint64 ScrollSpawn = 106595;

inline bool HasShaVictory(InstanceScript const* instance)
{
    auto const* sha = sDungeonEncounterStore.LookupEntry(ShaOfDoubtEncounter);
    return instance && sha && sha->MapID == MapId && sha->Bit < 32 &&
        (instance->GetCompletedEncounterMask() & (1u << sha->Bit));
}
}

#endif
