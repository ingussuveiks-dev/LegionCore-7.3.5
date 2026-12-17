#ifndef LEGIONCORE_XARIL_BOMBING_RUN_H
#define LEGIONCORE_XARIL_BOMBING_RUN_H

#include "Creature.h"
#include <algorithm>
#include <array>

namespace XarilBombingRun
{
constexpr uint32 Pandaria = 870, Story = 31211, Daily = 31216;
constexpr uint32 StoryFlyer = 63675, DailyFlyer = 63779, StorySummon = 124256, DailySummon = 124435;
constexpr int32 RecoverPassenger = 2;
constexpr std::array<uint32, 5> Infantry{{63613,63615,63635,63636,65455}};
constexpr std::array<uint32, 3> HeavyTargets{{63637,63625,65513}};

inline uint32 FlightQuest(Creature const* actor)
{
    if (!actor || actor->GetMapId() != Pandaria || !actor->HasQuestObjectScope())
        return 0;
    uint32 const spell = actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL);
    if (actor->GetEntry() == StoryFlyer && spell == StorySummon)
        return Story;
    if (actor->GetEntry() == DailyFlyer && spell == DailySummon)
        return Daily;
    return 0;
}

inline bool IsPrivateTarget(Creature const& actor)
{
    if (actor.GetMapId() != Pandaria || !actor.HasQuestObjectScope() || !actor.GetCreatorGUID().IsVehicle())
        return false;
    uint32 const entry = actor.GetEntry();
    return std::find(Infantry.begin(), Infantry.end(), entry) != Infantry.end() ||
        std::find(HeavyTargets.begin(), HeavyTargets.end(), entry) != HeavyTargets.end();
}
}

#endif
