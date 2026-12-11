#ifndef SILVER_HAND_PARTY_H
#define SILVER_HAND_PARTY_H

#include "Define.h"
#include <array>

class Creature;
class ObjectGuid;
class Player;
class Unit;

namespace SilverHandParty
{
    constexpr uint32 StartEscortParty = 109200;
    constexpr uint32 FirstCompanionGuid = 109201;
    constexpr uint32 CompanionCount = 4;
    constexpr uint32 PartyOwnerGuid = FirstCompanionGuid + CompanionCount;
    constexpr uint32 StandalonePartyGuid = PartyOwnerGuid + 1;
    constexpr uint32 RefreshRitualParty = StandalonePartyGuid + 1;
    constexpr uint64 RitualLyanaeSpawn = 362045;

    std::array<Creature*, CompanionCount> GetCompanions(Player const* player);
    bool IsCompanion(Player const* player, Unit const* unit);
    bool JoinRitualParty(Player* player, Creature* actor);
    bool SendStandaloneRoster(Player* player);
    void ClearStandaloneRoster(Player* player, ObjectGuid const& partyGuid);
}

#endif
