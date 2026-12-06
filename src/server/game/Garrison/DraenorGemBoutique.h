#ifndef DRAENOR_GEM_BOUTIQUE_H
#define DRAENOR_GEM_BOUTIQUE_H

#include "Define.h"
#include <array>

namespace DraenorGemBoutique
{
constexpr uint32 AllianceWorker = 88545;
constexpr uint32 HordeWorker = 88546;
constexpr uint32 Trait = 59;
constexpr std::array<uint32, 6> Orders{37319, 37320, 37321, 37323, 37324, 37325};

inline bool IsWorkroom(uint32 building)
{
    return building == 131 || building == 132;
}
}

#endif
