#pragma once

#include "Define.h"

#include <array>

namespace DraenorLegendaryFleet
{
constexpr uint32 MasterVsCommander = 39697;
constexpr uint32 DraenicSeaChart = 128693;

enum Sea : uint8
{
    BarrierSea,
    SouthSea
};

struct NavalMission
{
    uint32 Record;
    Sea Region;
};

constexpr std::array Missions{
    NavalMission{633, BarrierSea},
    NavalMission{634, SouthSea},
    NavalMission{750, SouthSea},
    NavalMission{751, BarrierSea},
    NavalMission{752, BarrierSea}
};

constexpr NavalMission const* Find(uint32 record)
{
    for (auto const& mission : Missions)
        if (mission.Record == record)
            return &mission;
    return nullptr;
}

constexpr uint32 Blockade(Sea region, bool horde)
{
    if (region == BarrierSea)
        return horde ? 652 : 518;
    return horde ? 651 : 520;
}

constexpr bool IsBlockadeIn(uint32 record, Sea region, bool horde)
{
    if (record == Blockade(region, horde))
        return true;
    if (region == BarrierSea)
        return horde ? record >= 725 && record <= 728 : record >= 721 && record <= 724;
    return horde ? record >= 733 && record <= 736 : record >= 729 && record <= 732;
}

constexpr bool IsBlockade(uint32 record, bool horde)
{
    return IsBlockadeIn(record, BarrierSea, horde) || IsBlockadeIn(record, SouthSea, horde);
}
}
