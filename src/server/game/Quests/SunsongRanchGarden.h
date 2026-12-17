#ifndef TRINITY_SUNSONG_RANCH_GARDEN_H
#define TRINITY_SUNSONG_RANCH_GARDEN_H

#include "SunsongRanchTutorial.h"

namespace SunsongRanch
{
struct Vegetable
{
    uint32 Seed;
    uint32 SeedBag;
    uint32 PlantSpell;
    uint32 BagSpell;
    uint32 HarvestSpell;
    uint32 Produce;
    uint32 PlantCredit;
    uint32 HarvestCredit;
    std::array<Crop, 3> Plants;
};

inline constexpr std::array<Vegetable, 9> Vegetables{{
    {79102, 80809, 111102, 116356, 111123, 74840, 65479, 66908, {{{58565, 110965}, {58566, 110967}, {58567, 110970}}}},
    {80590, 84782, 123361, 123362, 123353, 74841, 65480, 66907, {{{63144, 123335}, {63153, 123350}, {63154, 123354}}}},
    {80592, 85153, 123485, 123486, 123445, 74842, 65482, 70192, {{{63183, 123450}, {63181, 123448}, {63185, 123453}}}},
    {80593, 85158, 123535, 123537, 123524, 74844, 65483, 70180, {{{63227, 123521}, {63224, 123518}, {63229, 123525}}}},
    {80594, 85162, 123565, 123566, 123548, 74849, 65484, 0,     {{{63248, 123554}, {63246, 123552}, {63250, 123556}}}},
    {80595, 85163, 123568, 123567, 123570, 74850, 65485, 70190, {{{63263, 123576}, {63261, 123574}, {63265, 123578}}}},
    {89326, 89847, 129974, 131093, 129983, 74846, 66737, 66909, {{{66083, 129997}, {66081, 129995}, {66085, 130000}}}},
    {89328, 89848, 129976, 131094, 130025, 74847, 66735, 0,     {{{66111, 130032}, {66109, 130030}, {66113, 130034}}}},
    {89329, 89849, 129978, 131095, 130042, 74848, 66736, 66910, {{{66127, 130049}, {66124, 130047}, {66129, 130051}}}}
}};

inline Vegetable const* FindVegetable(uint32 seed)
{
    for (auto const& vegetable : Vegetables)
        if (vegetable.Seed == seed)
            return &vegetable;
    return nullptr;
}

// Each quartet comes from the original field markers. The first two beds
// also host the existing tutorial and Scallion quests.
inline std::array<Position, 16> const GardenPlots{{
    Plots[0], Plots[1], {-171.727f, 642.276f, 165.493f}, {-166.521f, 641.210f, 165.493f},
    {-172.071f, 646.583f, 165.493f}, {-166.536f, 645.502f, 165.493f}, {-172.089f, 650.839f, 165.493f}, {-166.623f, 649.691f, 165.493f},
    {-156.000f, 638.984f, 165.493f}, {-150.700f, 638.340f, 165.493f}, {-156.382f, 643.403f, 165.493f}, {-151.130f, 642.566f, 165.493f},
    {-156.767f, 647.411f, 165.493f}, {-151.193f, 646.580f, 165.493f}, {-156.983f, 651.663f, 165.493f}, {-151.464f, 650.762f, 165.493f}
}};

struct GardenBed
{
    uint32 Seed = 0;
    uint64 ReadyAt = 0;
    bool Tilled = false;
};

inline Crop GardenActor(GardenBed const& bed)
{
    if (auto const* vegetable = FindVegetable(bed.Seed))
        return vegetable->Plants[!bed.ReadyAt ? 0 : bed.ReadyAt > uint64(GameTime::GetGameTime()) ? 1 : 2];
    return ScallionCrops[bed.Tilled ? ScallionTilled : ScallionSoil];
}

inline std::size_t GardenSize(Player const& player)
{
    if (!player.GetQuestRewardStatus(Harvesting))
        return 0;
    if (player.GetQuestRewardStatus(30574))
        return 16;
    if (player.GetQuestRewardStatus(30533))
        return 12;
    if (player.GetQuestRewardStatus(30531))
        return 8;
    return 4;
}
}

#endif
