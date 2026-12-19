#ifndef HELLFIRE_CITADEL_ATTUNEMENTS_H
#define HELLFIRE_CITADEL_ATTUNEMENTS_H

#include "DBCEnums.h"
#include <array>

namespace HellfireCitadelAttunements
{
constexpr uint32 MapId = 1448;
constexpr uint32 Gorefiend = 90199;
constexpr uint32 Mannoroth = 91349;
constexpr uint32 GorefiendSpawn = 503866;
constexpr uint32 MannorothSpawn = 504290;
constexpr uint32 IronReaverEncounter = 1785;

struct RaidDifficulty
{
    Difficulty Mode;
    uint32 SoulQuest;
    uint32 SoulRemnant;
    uint32 SoulConduit;
    uint32 FelQuest;
    uint32 FelEssence;
    uint32 FelConduit;
};

constexpr std::array<RaidDifficulty, 3> Difficulties = {{
    {DIFFICULTY_NORMAL_RAID, 39499, 128416, 190418, 39502, 128419, 190426},
    {DIFFICULTY_HEROIC_RAID, 39500, 128417, 190423, 39504, 128420, 190429},
    {DIFFICULTY_MYTHIC_RAID, 39501, 128418, 190424, 39505, 128421, 190430}
}};

inline RaidDifficulty const* ForDifficulty(Difficulty mode)
{
    for (RaidDifficulty const& difficulty : Difficulties)
        if (difficulty.Mode == mode)
            return &difficulty;
    return nullptr;
}

inline bool IsWeeklyReceipt(uint32 spellId, Difficulty mode)
{
    RaidDifficulty const* difficulty = ForDifficulty(mode);
    return difficulty && (spellId == difficulty->SoulConduit || spellId == difficulty->FelConduit);
}
}

#endif
