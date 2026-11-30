#ifndef PLAGUEWOOD_RESCUE_H
#define PLAGUEWOOD_RESCUE_H

#include "Player.h"

namespace PlaguewoodRescue
{
constexpr uint32 Quest = 27526;
constexpr uint32 Journey = 27527;
constexpr uint32 Chapel = 2268;
constexpr uint32 Trigger = 6300;
constexpr uint32 Camera = 45965;
constexpr uint32 SummonCamera = 85663;
constexpr uint32 CameraProperties = 3035;
constexpr uint32 Credit = 45940;
constexpr uint32 Lifetime = 90000;

inline bool IsAtChapel(WorldObject const& actor)
{
    return actor.GetMapId() == 0 && actor.GetAreaId() == Chapel;
}

inline bool CanEnter(Player const* player)
{
    return player && player->IsInWorld() && player->IsAlive() && player->GetMapId() == 0 &&
        player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player->GetVehicle() &&
        !player->isInCombat() && !player->IsBeingTeleported() && !player->GetViewpoint() &&
        player->IsInAreaTriggerRadius(Trigger);
}
}

#endif
