#pragma once

#include "Define.h"
#include <array>

namespace FoundryElementalRunes
{
    constexpr uint32 MapId = 1205;
    constexpr uint32 Rune = 115510;

    struct Source
    {
        uint32 Entry;
        uint32 Spawn;
        uint32 WeeklyCredit;
        bool IsMaiden = false;
    };

    constexpr std::array Sources{
        Source{76877, 501923, 76877}, // Gruul
        Source{77182, 502065, 77182}, // Oregorger
        Source{76806, 501883, 76806}, // The Blast Furnace
        Source{76973, 501189, 76973}, // Hans'gar
        Source{76974, 501122, 76973}, // Franzok
        Source{76814, 501161, 76814}, // Flamebender Ka'graz
        Source{77692, 501764, 77692}, // Kromog
        Source{76865, 502339, 76865}, // Beastlord Darmac
        Source{76906, 502331, 76906}, // Operator Thogar
        Source{77231, 502372, 77557, true}, // Enforcer Sorka
        Source{77477, 502370, 77557, true}, // Marak the Blooded
        Source{77557, 502369, 77557, true}, // Admiral Gar'an
        Source{77325, 501681, 77325} // Blackhand
    };

    inline Source const* Find(uint32 entry, uint32 spawn)
    {
        for (auto const& source : Sources)
            if (source.Entry == entry && source.Spawn == spawn)
                return &source;
        return nullptr;
    }

    constexpr uint32 QuestItemForBoss(uint32 entry)
    {
        switch (entry)
        {
            case 76806: return 115479; // Heart of the Fury
            case 76814: return 115493; // Flamebender's Tome
            case 77325: return 115523; // Severed Arm
            default: return 0;
        }
    }
}
