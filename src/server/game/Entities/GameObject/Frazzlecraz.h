#ifndef FRAZZLECRAZ_H
#define FRAZZLECRAZ_H

#include "GameObject.h"
#include "Player.h"

namespace Frazzlecraz
{
constexpr uint32 Map = 1;
constexpr uint32 Zone = 4709;
constexpr uint32 Explosives = 25183;
constexpr uint32 Deed = 25185;
constexpr uint32 Charge = 202596;
constexpr uint32 Credit = 39315;
constexpr uint32 CaveIn = 202595;
constexpr uint32 SeeCaveIn = 73720;
Position const Entrance{-3616.36f, -1631.54f, 106.092f, 0.0523589f};

inline bool CanSeeCaveIn(Player const& player)
{
    auto const status = player.GetQuestStatus(Deed);
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == Map && player.GetTeam() == ALLIANCE &&
        !player.IsSpectator() && !player.IsBeingTeleported() && player.GetExactDist(&Entrance) <= 85.0f &&
        player.GetQuestRewardStatus(Explosives) && (status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_INCOMPLETE);
}
}

#endif
