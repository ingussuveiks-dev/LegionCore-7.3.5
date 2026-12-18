#ifndef LEGION_QUEST_ARRIVAL_H
#define LEGION_QUEST_ARRIVAL_H

#include "QuestDef.h"

namespace QuestArrival
{
struct Route
{
    uint32 Trigger;
    uint32 QuestId;
};

constexpr Route Routes[] = {
    {216, 870},    // The Forgotten Pools
    {5881, 25621}, // Field Test: Gnomecorder
    {5940, 25930}, // Ascending the Vale
    {6571, 28635}  // A Haunting in Hillsbrad
};

inline QuestObjective const* GetObjective(Quest const& quest)
{
    auto const& objectives = quest.GetObjectives();
    if (objectives.size() == 1 && objectives.front().Type == QUEST_OBJECTIVE_AREATRIGGER && objectives.front().ObjectID == -1)
        for (auto const& route : Routes)
            if (route.QuestId == quest.GetQuestId())
                return &objectives.front();
    return nullptr;
}
}

#endif
