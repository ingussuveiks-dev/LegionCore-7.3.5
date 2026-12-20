#ifndef LEGIONCORE_MULGORE_CLEANSING_H
#define LEGIONCORE_MULGORE_CLEANSING_H

#include <cstdint>

class GameObject;
class Player;

namespace MulgoreCleansing
{
struct Well
{
    std::uint32_t Spell;
    std::uint32_t Quest;
    std::uint32_t Totem;
    std::uint32_t FocusEntry;
    std::uint32_t FocusSpawn;
    std::uint32_t FocusType;
};

inline Well const* ForSpell(std::uint32_t spell)
{
    static constexpr Well wells[] = {
        {4975, 24440, 5411, 2913, 32659, 6},
        {4977, 24456, 5415, 2911, 32604, 7},
        {4978, 24524, 5416, 2909, 139488, 8},
    };

    for (Well const& well : wells)
        if (well.Spell == spell)
            return &well;
    return nullptr;
}

bool IsWellInRange(Well const& well, GameObject* focus, Player const& player);
}

#endif
