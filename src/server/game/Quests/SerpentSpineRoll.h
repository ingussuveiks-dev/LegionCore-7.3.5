#ifndef TRINITY_SERPENT_SPINE_ROLL_H
#define TRINITY_SERPENT_SPINE_ROLL_H

#include "Position.h"
#include <array>

namespace SerpentSpineRoll
{
constexpr uint32 MapId = 870, QuestId = 30261, Kelari = 58704, FinishedCredit = 64897;
constexpr uint64 KelariSpawn = 233559;
constexpr uint32 Roller = 65315, VehicleKit = 2411, Summon = 127817, SummonProperties = 3021;
constexpr uint32 Board = 127827, Boost = 126870, BoostRune = 64898;
constexpr uint32 OilMarker = 64271, OilPool = 125418, OilSlow = 125421;
constexpr uint32 StartBlackout = 127971, EndBlackout = 128020, FinishAchievement = 128012;
constexpr uint32 StartMenu = 54049;
constexpr uint32 Gap = 8343, Finish = 8350;
inline Position const Home{873.7f, 2024.1f, 316.243f, 5.3f};

// Deck positions from the 26972 collision mesh. The gap occurs between
// indices 13 and 14, and the final waypoint is inside native trigger 8350.
inline std::array<Position, 25> const Checkpoints{{
    {500,2165,364.178f,3.14f}, {450,2165,350.436f}, {400,2170,331.179f}, {350,2170,310.215f},
    {300,2175,290.069f}, {250,2185,274.490f}, {200,2205,267.568f}, {150,2220,269.940f},
    {50,2265,264.602f}, {0,2295,253.829f}, {-100,2370,247.536f}, {-150,2425,233.193f},
    {-250,2445,217.534f}, {-322,2435,214.2f}, {-383,2404,217.7f,3.57f}, {-450,2390,223.643f},
    {-550,2390,241.225f}, {-650,2390,242.704f}, {-750,2405,237.510f}, {-850,2430,229.058f},
    {-950,2480,219.918f}, {-1050,2520,201.101f}, {-1150,2565,165.112f}, {-1300,2655,146.985f},
    {-1401.14f,2691.22f,146.617f},
}};
constexpr std::size_t LaunchPoint = 13;
}

#endif
