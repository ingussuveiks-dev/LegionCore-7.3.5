#ifndef LEGIONCORE_ARBORETUM_SERPENT_H
#define LEGIONCORE_ARBORETUM_SERPENT_H

#include "Define.h"
#include <array>

namespace ArboretumSerpent
{
constexpr uint32 MapId = 870;
constexpr uint32 FeedHatchling = 110455;
constexpr uint32 RingTraining = 30144;
constexpr uint32 SpeedTraining = 30145;
constexpr uint32 CheckpointTraining = 30187;
constexpr uint32 CheckpointBalloon = 58438;
constexpr uint32 SkyRace = 30152;
constexpr uint32 FinishLine = 58530;
constexpr uint32 CeremonyWindblade = 58594;
constexpr uint32 CeremonyCamera = 58595;
constexpr std::array<uint32, 3> CeremonyQuests{31810, 30188, 31811};
constexpr int8 TrainingProgressSaveSlot = 127;
constexpr std::array<uint64, 9> FlightPennants{ 226378, 226775, 226777, 226780, 227357, 224526, 227360, 227065, 227048 };
constexpr std::array<uint64, 10> CheckpointSpawns{ 402810, 402811, 402812, 402813, 402814, 402815, 227440, 227439, 227438, 227437 };
constexpr uint32 AllTrainingRings = (uint32(1) << (FlightPennants.size() - 1)) - 1;
constexpr uint32 AllTrainingCheckpoints = (uint32(1) << CheckpointSpawns.size()) - 1;

struct TrainerChallenge
{
    uint32 Quest;
    uint32 Entry;
    uint64 Spawn;
};

constexpr std::array<TrainerChallenge, 5> TrainerChallenges{{
    {31717, 58506, 226394}, {31718, 58508, 226384}, {31719, 58509, 226403},
    {31720, 58510, 226449}, {31721, 58511, 226380}
}};
constexpr int32 TrainerChallengerGuid = 1;
constexpr int32 TrainerWinnerGuid = 2;

inline TrainerChallenge const* FindTrainerChallenge(uint32 entry, uint64 spawn)
{
    for (auto const& challenge : TrainerChallenges)
        if (challenge.Entry == entry && challenge.Spawn == spawn)
            return &challenge;
    return nullptr;
}

inline bool IsCeremonyQuest(uint32 quest)
{
    return quest == CeremonyQuests[0] || quest == CeremonyQuests[1] || quest == CeremonyQuests[2];
}

inline bool IsPenCompanion(uint32 entry, uint64 spawn)
{
    return (entry >= 65669 && entry <= 65673 && spawn == 400820 + (entry - 65669)) ||
        (entry == 65674 && spawn == 261578);
}
}

#endif
