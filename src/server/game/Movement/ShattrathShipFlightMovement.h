#pragma once

#include "Player.h"

namespace ShattrathShipFlight
{
    constexpr uint32 MapId = 1207;
    constexpr uint32 OuterDisplacement = 167541;
    constexpr uint32 FlagshipDisplacement = 167582;

    inline bool HoldsMovement(Player const& player)
    {
        return player.GetMapId() == MapId && player.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL) &&
            (player.HasAura(OuterDisplacement, player.GetGUID()) || player.HasAura(FlagshipDisplacement, player.GetGUID()));
    }
}
