#ifndef LEGIONCORE_VASHJIR_FUEL_STATION_H
#define LEGIONCORE_VASHJIR_FUEL_STATION_H

#include "Define.h"
#include <array>
#include <cstddef>

namespace VashjirFuelStation
{
constexpr uint32 AllianceQuest = 26106;
constexpr uint32 HordeQuest = 26126;
constexpr std::array<uint32, 3> Doses{56824, 56825, 56826};
constexpr std::array<uint32, 5> Products{56827, 56828, 56829, 56831, 56833};
constexpr uint32 Promising = Products.back();
constexpr uint32 DoseBits = 3;
constexpr uint32 DoseMask = (1u << DoseBits) - 1;
constexpr uint32 ProductShift = DoseBits * Doses.size();
constexpr uint32 Evaluated = 1u << (ProductShift + 3);

inline bool IsQuest(uint32 quest)
{
    return quest == AllianceQuest || quest == HordeQuest;
}

inline uint32 DoseCount(uint32 state, std::size_t index)
{
    return (state >> (DoseBits * index)) & DoseMask;
}

inline uint32 DoseTotal(uint32 state)
{
    return DoseCount(state, 0) + DoseCount(state, 1) + DoseCount(state, 2);
}

inline uint32 PendingProduct(uint32 state)
{
    uint32 const index = (state >> ProductShift) & 7;
    return index && index <= Products.size() ? Products[index - 1] : 0;
}

inline uint32 ResultIndex(uint32 state)
{
    auto const terrapin = DoseCount(state, 0);
    auto const remora = DoseCount(state, 1);
    if (terrapin >= 2)
        return 0; // Billowing
    if (remora >= 3)
        return 1; // Atomic
    if (remora == 2)
        return terrapin == 1 ? 3 : 4; // Smoky or Promising
    return 2; // Anemic
}
}

#endif
