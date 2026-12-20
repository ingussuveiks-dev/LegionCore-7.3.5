#pragma once

#include "Define.h"
#include <array>

namespace HellfireChaosTomes
{
constexpr uint32 MapId = 1448;
constexpr uint32 Quest = 39000;
constexpr uint32 Tome = 127115;
constexpr int32 DropChance = 80;

struct CorpseSource
{
    uint32 Entry;
    uint32 Spawn;
    uint32 Encounter;
};

constexpr std::array CorpseSources{
    CorpseSource{89890, 504160, 1777}, // Fel Lord Zakuun
    CorpseSource{90199, 503866, 1783}, // Gorefiend
    CorpseSource{90269, 504737, 1784}, // Tyrant Velhari
    CorpseSource{90284, 504072, 1785}, // Iron Reaver
    CorpseSource{90378, 503799, 1786}, // Kilrogg Deadeye
    CorpseSource{90435, 504081, 1787}, // Kormrok
    CorpseSource{90316, 504735, 1788}, // Shadow-Lord Iskar
    CorpseSource{91349, 504290, 1795}, // Mannoroth
    CorpseSource{91331, 504707, 1799}, // Archimonde
    CorpseSource{93068, 504244, 1800} // Xhul'horac
};

inline CorpseSource const* FindCorpse(uint32 entry, uint32 spawn)
{
    for (auto const& source : CorpseSources)
        if (source.Entry == entry && source.Spawn == spawn)
            return &source;
    return nullptr;
}
}
