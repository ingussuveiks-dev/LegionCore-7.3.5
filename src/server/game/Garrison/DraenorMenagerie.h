#ifndef DRAENOR_MENAGERIE_H
#define DRAENOR_MENAGERIE_H

#include "Define.h"
#include <array>

namespace DraenorMenagerie
{
constexpr uint32 Mark = 116378;
constexpr uint32 AllianceUnlock = 36423, HordeUnlock = 36469;
constexpr uint32 AllianceDaily = 36483, HordeDaily = 36662;
constexpr uint32 AllianceMastery = 37644, HordeMastery = 37645;

struct Challenge
{
    uint32 Actor;
    std::array<uint32, 3> Species;
};

// Original Menagerie reset order. Multi-pet fights use a challenge post.
constexpr std::array<Challenge, 15> Rotation{{
    {85685, {1507}},                         // Stitches Jr.
    {85627, {1508, 1509, 1510}},             // Manos, Hanos, Fatos
    {85627, {1400, 1401, 1402}},             // Deebs, Tyri, Puzzle
    {85622, {1479, 1482}},                   // Brutus, Rukus
    {85517, {1483, 1484, 1485}},             // Mr. Terrible, Carroteye, Sloppus
    {85659, {1486}},                         // The Beakinator
    {85627, {1488, 1487}},                   // Queen and King Floret
    {85627, {1489, 1490}},                   // Kromli, Gromli
    {85627, {1492, 1494, 1493}},             // Grubbles, Scrags, Stings
    {85627, {1496, 1497, 1498}},             // Jahan, Samm, Archimedes
    {79751, {1409}},                         // Eleanor
    {85627, {1500, 1499}},                   // Tirs, Fiero
    {85627, {1501, 1502, 1503}},             // Rockbiter, Stonechewer, Acidtooth
    {85652, {1480}},                         // Quintessence of Light
    {85627, {1504, 1506, 1505}},             // Blingtron and both Protectrons
}};

constexpr std::array<Challenge, 3> AlliancePests{{{85419, {1472}}, {85420, {1473}}, {85463, {1474}}}};
constexpr std::array<Challenge, 3> HordePests{{{89131, {1609}}, {89129, {1608}}, {89130, {1607}}}};
}

#endif
