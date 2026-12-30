#ifndef LEGION_QUEST_ARRIVAL_H
#define LEGION_QUEST_ARRIVAL_H

#include "QuestDef.h"

namespace QuestArrival
{
struct Route
{
    uint32 Trigger;
    uint32 QuestId;
    uint32 ObjectiveId;
};

constexpr Route Routes[] = {
    {216, 870, 254343},    // The Forgotten Pools
    {4473, 10269, 252850}, // Triangulation Point One
    {4475, 10275, 254036}, // Triangulation Point Two
    {5881, 25621, 267090}, // Field Test: Gnomecorder
    {5940, 25930, 266737}, // Ascending the Vale
    {6245, 27341, 266465}, // Scouting the Shore (Alliance)
    {6304, 27610, 262110}, // Scouting the Shore (Horde)
    {6571, 28635, 258219}  // A Haunting in Hillsbrad
};

inline QuestObjective const* GetObjective(Quest const& quest)
{
    for (auto const& route : Routes)
    {
        if (route.QuestId != quest.GetQuestId())
            continue;

        for (auto const& objective : quest.GetObjectives())
            if (objective.ID == route.ObjectiveId && objective.Type == QUEST_OBJECTIVE_AREATRIGGER && objective.ObjectID == -1)
                return &objective;
        break;
    }
    return nullptr;
}
}

#endif
