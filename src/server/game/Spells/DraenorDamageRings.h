#ifndef DraenorDamageRings_h__
#define DraenorDamageRings_h__

#include "Define.h"
#include <array>

namespace DraenorDamageRings
{
struct Ring
{
    uint32 Item;
    uint32 Activate;
    uint32 Empower;
    uint32 Burst;
};

constexpr std::array<Ring, 3> Rings{{
    {124634, 187614, 187619, 187624},
    {124635, 187611, 187616, 187625},
    {124636, 187615, 187620, 187626}
}};

constexpr uint32 PrismaticCrystal = 76933;
constexpr uint32 RecordDamage = 1;

constexpr bool IsActivation(uint32 spellId)
{
    for (auto const& ring : Rings)
        if (ring.Activate == spellId)
            return true;
    return false;
}
}

#endif
