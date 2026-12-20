#pragma once

#include "Define.h"

namespace HellfireAssault
{
constexpr uint32 MapId = 1448, Encounter = 1778;
constexpr uint32 MarTak = 93023, MarTakSpawn = 503273;
constexpr uint32 Cannon = 90018, EastCannon = 503155, WestCannon = 503158;
constexpr uint32 Gate = 90019, GateSpawn = 503294;
constexpr uint32 Door = 242464, DoorSpawn = 145569;
constexpr uint32 Trophies = 243309, Munitions = 180079;
constexpr uint32 GateVictory = 1000002, VictoryChest = 1000003;
constexpr uint32 PullPlayer = 1000004, PullGroup = 1000005;

constexpr bool IsCannon(uint32 entry, uint64 spawn)
{
    return entry == Cannon && (spawn == EastCannon || spawn == WestCannon);
}
}
