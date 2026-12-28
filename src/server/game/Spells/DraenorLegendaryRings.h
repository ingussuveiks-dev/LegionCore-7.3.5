#ifndef DraenorLegendaryRings_h__
#define DraenorLegendaryRings_h__

#include "Define.h"
#include <array>

class SpellInfo;
class Unit;

namespace DraenorLegendaryRings
{
struct Ring
{
    uint32 Item;
    uint32 Activate;
    uint32 Empower;
    uint32 Burst;
};

constexpr std::array<Ring, 3> DamageRings{{
    {124634, 187614, 187619, 187624},
    {124635, 187611, 187616, 187625},
    {124636, 187615, 187620, 187626}
}};

constexpr std::array<Ring, 1> HealingRings{{{124638, 187612, 187618, 187805}}};
constexpr std::array<Ring, 1> TankRings{{{124637, 187613, 187617, 187720}}};
constexpr auto Etheralus = HealingRings.front();
constexpr auto Sanctus = TankRings.front();

constexpr uint32 PrismaticCrystal = 76933;
constexpr uint32 RecordDamage = 1;
constexpr uint32 RecordHealing = 2;

constexpr bool IsActivation(uint32 spellId)
{
    for (auto const& ring : DamageRings)
        if (ring.Activate == spellId)
            return true;
    return spellId == Etheralus.Activate || spellId == Sanctus.Activate;
}

uint64 ShareSanctusHealing(Unit& healer, Unit& target, uint64 amount, SpellInfo const* spell);
}

#endif
