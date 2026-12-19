#ifndef DraenorNumismatics_h__
#define DraenorNumismatics_h__

#include "Define.h"
#include <array>

namespace DraenorNumismatics
{
    constexpr uint32 AllianceQuest = 38345;
    constexpr uint32 HordeQuest = 38346;
    constexpr std::array<uint32, 8> CollectorQuests{AllianceQuest, HordeQuest, 38394, 38395, 38396, 38397, 38402, 38404};
    constexpr uint32 Coin = 122618;
    constexpr uint32 DraenorRandomHeroic = 789;
    constexpr uint32 LegionRandomHeroic = 1046;

    // Both queues use this first-heroic reward spell. Its mapless spell
    // cooldown is reserved for the shared, per-character coin receipt.
    constexpr uint32 DailyRewardSpell = 183895;
}

#endif
