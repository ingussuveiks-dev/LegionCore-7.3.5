#ifndef LEGIONCORE_OVERPOWERED_H
#define LEGIONCORE_OVERPOWERED_H

#include "SharedDefines.h"

class GameObject;
class Player;

namespace Overpowered
{
struct Objective
{
    uint32 Spell;
    uint32 Quest;
    uint32 Crystal;
    uint32 Device;
    uint32 Credit;
    Team Faction;
};

inline Objective const* ForSpell(uint32 spell)
{
    static constexpr Objective objectives[] =
    {
        {139603, 32637, 95360, 216299, 70272, ALLIANCE},
        {139736, 32305, 95352, 216316, 70273, HORDE}
    };
    for (Objective const& objective : objectives)
        if (objective.Spell == spell)
            return &objective;
    return nullptr;
}

bool CanDestroy(Player const& player, GameObject const& device, Objective const& objective, float range);
}

#endif
