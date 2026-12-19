#pragma once

#include "SharedDefines.h"

namespace AshranCorpseLoot
{
constexpr uint32 MapId = 1191;
constexpr uint32 AllianceWildernessQuest = 36123;
constexpr uint32 HordeWildernessQuest = 36228;
constexpr uint32 TatteredArmorScraps = 114241;

constexpr uint32 WildernessQuest(TeamId team)
{
    return team == TEAM_ALLIANCE ? AllianceWildernessQuest : HordeWildernessQuest;
}

constexpr bool IsWilderness(uint32 area)
{
    switch (area)
    {
        case 7088: // Ring of Conquest
        case 7201: // Brute's Rise
        case 7275: // Molten Quarry
        case 7279: // Amphitheater of Annihilation
        case 7311: // Ashmaul Burial Grounds
        case 7378: // The Dark Woods
        case 7379: // Gorian Falls
        case 7438: // Seat of Kor'lok
        case 7548: // Ashran Mine
            return true;
        default:
            return false;
    }
}

constexpr uint32 TokenForRace(uint8 race)
{
    switch (race)
    {
        case RACE_HUMAN: return 112131;
        case RACE_ORC: return 112122;
        case RACE_DWARF: return 112126;
        case RACE_NIGHTELF: return 112124;
        case RACE_UNDEAD_PLAYER: return 112015;
        case RACE_TAUREN: return 112123;
        case RACE_GNOME: return 112127;
        case RACE_TROLL: return 112120;
        case RACE_GOBLIN: return 112125;
        case RACE_BLOODELF: return 112128;
        case RACE_DRAENEI: return 112121;
        case RACE_WORGEN: return 112119;
        case RACE_PANDAREN_ALLIANCE:
        case RACE_PANDAREN_HORDE: return 112113;
        default: return 0;
    }
}
}
