#ifndef LEGIONCORE_BADLANDS_COMPANIONS_H
#define LEGIONCORE_BADLANDS_COMPANIONS_H

#include "Player.h"

namespace BadlandsCompanions
{
constexpr uint32 MapId = 0, ZoneId = 3;
constexpr uint32 LeadProperties = 3039, FollowerProperties = 2341;

struct Member
{
    uint32 Quest;
    uint32 Giver;
    uint32 Actor;
    uint32 Summon;
};

struct Route
{
    uint32 Intro;
    uint32 Clutch;
    uint32 Marker;
    Member Members[3];
};

inline constexpr Route Alliance = {27827, 27832, 87265, {
    {27828, 46852, 46855, 87262}, {27834, 46853, 46856, 87263}, {27835, 46854, 46857, 87264}
}};
inline constexpr Route Horde = {27890, 27897, 87592, {
    {27891, 47011, 47021, 87589}, {27892, 47018, 47024, 87591}, {27893, 47013, 47022, 87590}
}};

inline Route const& GetRoute(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? Alliance : Horde;
}

inline bool CanAccompany(Player const& player, Route const& route)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        player.GetZoneId() == ZoneId && player.GetQuestRewardStatus(route.Intro) && !player.GetQuestRewardStatus(route.Clutch);
}

inline Member const* FindMember(Route const& route, uint32 entry, uint32 spell)
{
    for (auto const& member : route.Members)
        if (member.Actor == entry && member.Summon == spell)
            return &member;
    return nullptr;
}
}

#endif
