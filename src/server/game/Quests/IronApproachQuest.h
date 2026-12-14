#ifndef LEGIONCORE_IRON_APPROACH_QUEST_H
#define LEGIONCORE_IRON_APPROACH_QUEST_H

namespace IronApproach
{
inline uint32 VictoryCriteria(uint32 quest)
{
    switch (quest)
    {
        case 36573: return 38400;
        case 36574: return 38411;
        case 36575: return 38396;
        case 36576: return 38398;
        default: return 0;
    }
}
}

#endif
