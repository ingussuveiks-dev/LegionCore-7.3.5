#ifndef DraenorRingInfusion_h__
#define DraenorRingInfusion_h__

#include "Define.h"
#include <optional>

class Item;
class Player;

namespace DraenorRingInfusion
{
constexpr uint32 Crystal = 127785;
constexpr uint32 SpellId = 187958;
constexpr uint32 Archimonde = 91331;
constexpr uint32 ArchimondeSpawn = 504707;
constexpr uint32 FirstRing = 124634;
constexpr uint32 LastRing = 124638;
constexpr uint32 BaseBonus = 621;
constexpr uint32 FinalBonus = 641;
constexpr int32 LevelStep = 3;

struct Upgrade
{
    uint32 Bonus;
    std::optional<uint16> PreviousSlot;
};

std::optional<Upgrade> FindUpgrade(Player const& player, Item const* crystal, Item const* ring);
}

#endif
