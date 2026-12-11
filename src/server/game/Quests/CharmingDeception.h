#ifndef CHARMING_DECEPTION_H
#define CHARMING_DECEPTION_H

#include "GameObject.h"
#include "Player.h"

namespace CharmingDeception
{
constexpr uint32 MapId = 1116;
constexpr uint32 Quest = 34756;
constexpr uint32 Charm = 230714;
constexpr uint32 Illusion = 166203;
constexpr uint32 MissingAmbush = 166298;
constexpr uint32 SummonHarrier = 166297;
constexpr uint32 Harrier = 82563;
constexpr uint32 SummonProperties = 64;
constexpr uint32 AdherentFaction = 2720;
constexpr uint32 BreakIllusion = 166212;
constexpr uint32 Shatter = 166211;

inline bool IsCharm(GameObject const& object)
{
    auto const* info = object.GetGOInfo();
    return object.GetEntry() == Charm && object.GetMapId() == MapId && object.GetDBTableGUIDLow() &&
        (object.GetAreaId() == 7110 || object.GetAreaId() == 7111) &&
        info && info->type == GAMEOBJECT_TYPE_GOOBER && info->goober.spell == Illusion;
}

inline bool CanAmbush(Player const* player)
{
    if (!player || !player->IsInWorld() || !player->IsAlive() || player->GetMapId() != MapId ||
        player->HasPendingTeleport() || player->IsSpectator())
        return false;

    auto const status = player->GetQuestStatus(Quest);
    return (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
        player->GetQuestObjectiveData(Quest, Charm) > 0;
}
}

#endif
