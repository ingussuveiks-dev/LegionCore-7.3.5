#ifndef SILVER_HAND_PARTY_H
#define SILVER_HAND_PARTY_H

#include "Define.h"
#include <array>

class Creature;
class Player;
class Unit;

namespace SilverHandParty
{
    constexpr uint32 StartEscortParty = 109200;
    constexpr uint32 FirstCompanionGuid = 109201;
    constexpr uint32 CompanionCount = 3;
    constexpr uint32 PartyOwnerGuid = FirstCompanionGuid + CompanionCount;

    std::array<Creature*, CompanionCount> GetCompanions(Player const* player);
    bool IsCompanion(Player const* player, Unit const* unit);
}

#endif
