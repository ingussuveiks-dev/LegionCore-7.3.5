#ifndef TRINITY_SUNSONG_RANCH_TUTORIAL_H
#define TRINITY_SUNSONG_RANCH_TUTORIAL_H

#include "Player.h"
#include "GameTime.h"
#include <algorithm>
#include <array>

namespace SunsongRanch
{
constexpr uint32 MapId = 870, Area = 6039;
constexpr uint32 Tilling = 30254, Tending = 30255, Harvesting = 30256;
constexpr uint32 Seeds = 80302, WateringCan = 79104, Cabbage = 80314;
constexpr uint32 Till = 115344, Plant = 115347, Water = 111108, Harvest = 115063;
constexpr uint32 SummonProperties = 719;
constexpr uint32 Lifetime = 60000;
constexpr uint32 HalfhillMarket = 30257, MarshLily = 79269, DarkSoil = 210582, SummonMarshLily = 131461;
constexpr uint32 GinasVote = 31945, ScallionSeeds = 80591, ScallionSeedBag = 84783, ScallionSeedPouch = 95441, Scallions = 74843;
constexpr uint32 WhyNotScallions = 31671;
constexpr std::size_t GinaBed = 0, DailyScallionBed = 1;
constexpr uint32 TillScallionBed = 111003, PlantScallions = 123388, ThrowScallionSeeds = 123389, HarvestScallions = 123375;
constexpr uint32 ScallionPlanted = 65481, ScallionHarvested = 66906;
constexpr int8 ScallionBedSaveSlot = 127;
constexpr uint32 ScallionHarvestAmount = 5;
inline Position const DarkSoilPosition = {-160.0f, 606.0f, 168.06f, 0.0f};

enum Stage : uint8 { Untilled, Tilled, Parched, Ripe, NoCrop };

struct Crop
{
    uint32 Entry;
    uint32 Summon;
};

constexpr std::array<Crop, NoCrop> Crops = {{{59985, 115327}, {59990, 115331}, {59987, 115329}, {59833, 115061}}};

enum ScallionStage : uint8 { ScallionSoil, ScallionTilled, ScallionParched, ScallionGrowing, ScallionRipe, NoScallionBed };
constexpr uint32 HarvestedBed = 3;
constexpr uint32 FirstGrowthMinute = 4;
constexpr std::array<Crop, NoScallionBed> ScallionCrops = {{{58562, 110964}, {58563, 110962},
    {63163, 123379}, {63161, 123377}, {63165, 123382}}};

// Reuse two existing plot anchors near Farmer Yoon. Their original DB spawn
// GUIDs are 207174 and 207155, on the same row of the Sunsong Ranch field.
inline std::array<Position, 2> const Plots = {{
    {-171.543f, 637.844f, 165.493f, 0.0f}, {-166.279f, 636.965f, 165.493f, 0.0f}
}};

inline uint32 ActiveQuest(Player const& player)
{
    for (uint32 quest : {Harvesting, Tending, Tilling})
        if (QuestStatus status = player.GetQuestStatus(quest); status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
            return quest;
    return 0;
}

inline Stage FindStage(uint32 entry)
{
    for (uint8 stage = 0; stage < NoCrop; ++stage)
        if (Crops[stage].Entry == entry)
            return Stage(stage);
    return NoCrop;
}

inline bool CanPublish(Stage stage, uint32 quest)
{
    return (quest == Tilling && stage <= Parched) ||
        (quest == Tending && (stage == Parched || stage == Ripe)) || (quest == Harvesting && stage == Ripe);
}

inline std::size_t PlotIndex(Position const& position)
{
    for (std::size_t i = 0; i < Plots.size(); ++i)
        if (position.GetExactDist(Plots[i]) < 0.5f)
            return i;
    return Plots.size();
}

inline bool AtRanch(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId && player.GetAreaId() == Area &&
        (player.GetExactDist(Plots[0]) < 30.0f || player.GetExactDist(Plots[1]) < 30.0f);
}

inline bool HasScallionBed(Player const& player, std::size_t plot)
{
    if (!AtRanch(player) || ActiveQuest(player))
        return false;
    if (plot == GinaBed)
        return player.GetQuestStatus(GinasVote) == QUEST_STATUS_INCOMPLETE;
    if (plot == DailyScallionBed)
    {
        QuestStatus const daily = player.GetQuestStatus(WhyNotScallions);
        return daily == QUEST_STATUS_INCOMPLETE || daily == QUEST_STATUS_COMPLETE || player.GetDailyScallionBedProgress() >= ScallionParched;
    }
    return false;
}

inline ScallionStage FindScallionStage(uint32 entry)
{
    for (uint8 stage = 0; stage < NoScallionBed; ++stage)
        if (ScallionCrops[stage].Entry == entry)
            return ScallionStage(stage);
    return NoScallionBed;
}

inline ScallionStage ScallionBedStage(Player const& player, std::size_t plot)
{
    if (plot == GinaBed && player.GetQuestObjectiveData(GinasVote, ScallionHarvested))
        return NoScallionBed;

    uint32 const progress = plot == GinaBed ? player.GetScallionBedProgress() : player.GetDailyScallionBedProgress();
    if (progress < HarvestedBed)
        return ScallionStage(progress);
    if (progress == HarvestedBed)
        return NoScallionBed;
    return uint64(progress - FirstGrowthMinute) * MINUTE <= uint64(GameTime::GetGameTime()) ? ScallionRipe : ScallionGrowing;
}

inline bool NeedsMarshLily(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId && player.GetAreaId() == Area &&
        player.GetExactDist(DarkSoilPosition) < 40.0f &&
        player.GetQuestStatus(HalfhillMarket) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(MarshLily);
}

inline std::array<uint8, NoCrop> DesiredCrops(uint32 quest, uint32 tilled, uint32 planted, uint32 watered, uint32 harvested)
{
    tilled = std::min<uint32>(tilled, Plots.size());
    planted = std::min(planted, tilled);
    watered = std::min<uint32>(watered, Plots.size());
    harvested = std::min<uint32>(harvested, Plots.size());
    switch (quest)
    {
        case Tilling: return {uint8(Plots.size() - tilled), uint8(tilled - planted), uint8(planted), 0};
        case Tending: return {0, 0, uint8(Plots.size() - watered), uint8(watered)};
        case Harvesting: return {0, 0, 0, uint8(Plots.size() - harvested)};
        default: return {};
    }
}
}

#endif
