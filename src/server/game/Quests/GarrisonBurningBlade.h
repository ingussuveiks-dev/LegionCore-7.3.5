#ifndef GARRISON_BURNING_BLADE_H
#define GARRISON_BURNING_BLADE_H

#include "Creature.h"
#include "Player.h"

namespace GarrisonBurningBlade
{
inline constexpr uint32 LunarfallSmoke = 36161;
inline constexpr uint32 FrostwallSmoke = 36242;

inline uint32 GetBattleQuest(uint32 map)
{
    switch (map)
    {
        case 1158:
        case 1159:
        case 1331:
            return LunarfallSmoke;
        case 1152:
        case 1153:
        case 1330:
            return FrostwallSmoke;
        default:
            return 0;
    }
}

inline bool OwnsGarrison(Player const& player)
{
    uint32 const quest = GetBattleQuest(player.GetMapId());
    return quest && player.IsInWorld() && player.GetInstanceId() == player.GetGUIDLow() &&
        player.GetTeam() == (quest == LunarfallSmoke ? ALLIANCE : HORDE);
}

inline uint32 GetGuardQuest(Creature const& guard)
{
    uint32 const quest = GetBattleQuest(guard.GetMapId());
    switch (guard.GetEntry())
    {
        case 84352:
        case 84354:
        case 84355:
            return quest == LunarfallSmoke ? quest : 0;
        case 84738:
        case 84741:
        case 84742:
            return quest == FrostwallSmoke ? quest : 0;
        default:
            return 0;
    }
}
}

#endif
