#ifndef VOLDRUNE_FLAMEBRINGER_H
#define VOLDRUNE_FLAMEBRINGER_H

#include "Define.h"

class Creature;
class Player;
class Unit;

namespace VoldruneFlamebringer
{
    constexpr uint32 MapId = 571;
    constexpr uint32 Source = 27292;
    constexpr uint32 SourceSpawn = 55133;
    constexpr uint32 Ride = 56914;
    constexpr uint32 Menu = 9512;
    constexpr uint32 Unchain = 48606;
    constexpr uint32 Summon = 48595;
    constexpr uint32 SummonProperties = 64;
    constexpr uint32 RideCue = 48598;
    constexpr uint32 Control = 48600;
    constexpr uint32 Flight = 48602;
    constexpr int8 DriverSeat = 0;

    uint32 ActiveQuest(Player const& player);
    bool CanUnchain(Player* player, Creature const* source);
    bool IsQuestRide(Unit const& ride);
    bool CanBoard(Player const* player, Creature const* ride);
}

#endif
