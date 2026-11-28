#ifndef RUNAWAY_SHREDDER_H
#define RUNAWAY_SHREDDER_H

#include "Define.h"

class Creature;
class Player;
class TempSummon;
class Unit;

namespace RunawayShredder
{
    constexpr uint32 Map = 1;
    constexpr uint32 Zone = 16;
    constexpr uint32 Quest = 14129;
    constexpr uint32 Source = 35111;
    constexpr uint32 Vehicle = 35129;
    constexpr uint32 Reprogram = 66778;
    constexpr uint32 Properties = 1162;
    constexpr int8 Driver = 0;

    bool IsReprogrammed(Unit const& unit);
    bool CanReprogram(Player* player, Creature* source);
    bool CanBoard(Unit* passenger, TempSummon* vehicle, int8 seat);
    void Board(Player& player, Creature& source, TempSummon& vehicle);
    void AcknowledgeBoarding(Unit* passenger, TempSummon* vehicle, int8 seat);
}

#endif
