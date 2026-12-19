#ifndef LEGIONCORE_VASHJIR_CONFINEMENT_H
#define LEGIONCORE_VASHJIR_CONFINEMENT_H

#include "Define.h"

namespace VashjirConfinement
{
constexpr uint32 MapId = 0;
constexpr uint32 Area = 5103;
constexpr uint32 Quest = 26072;
constexpr uint32 Totem = 42054;
constexpr uint32 SummonSpell = 78365;
constexpr uint32 Properties = 2964;
constexpr uint32 Capture = 42027;
constexpr float Radius = 15.f;

inline bool IsDefiler(uint32 entry) { return entry == 41644 || entry == 42051; }
}

#endif
