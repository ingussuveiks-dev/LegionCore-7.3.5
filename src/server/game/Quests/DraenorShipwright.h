#ifndef DRAENOR_SHIPWRIGHT_H
#define DRAENOR_SHIPWRIGHT_H

#include "Define.h"

class Player;

namespace DraenorShipwright
{
struct Council
{
    uint32 Map, Area, Leader, Quest, LegacyQuest, Offer, LegacyOffer, ShipwrightQuest;
};

constexpr Council AllianceCouncil{1159, 7086, 92219, 40418, 38253, 197203, 184570, 38257};
constexpr Council HordeCouncil{1153, 7103, 92400, 40417, 38567, 197204, 184577, 38568};

constexpr Council const* CouncilForQuest(uint32 quest)
{
    if (quest == AllianceCouncil.Quest || quest == AllianceCouncil.LegacyQuest)
        return &AllianceCouncil;
    if (quest == HordeCouncil.Quest || quest == HordeCouncil.LegacyQuest)
        return &HordeCouncil;
    return nullptr;
}

constexpr Council const* CouncilForOffer(uint32 spell)
{
    if (spell == AllianceCouncil.Offer || spell == AllianceCouncil.LegacyOffer)
        return &AllianceCouncil;
    if (spell == HordeCouncil.Offer || spell == HordeCouncil.LegacyOffer)
        return &HordeCouncil;
    return nullptr;
}

bool AtOwnCouncil(Player const& player, Council const& council);
bool CanOpenCouncil(Player const& player, Council const& council, uint32 spell);
}

#endif
