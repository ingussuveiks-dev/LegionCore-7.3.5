#ifndef LEGIONCORE_VASHJIR_PROMONTORY_H
#define LEGIONCORE_VASHJIR_PROMONTORY_H

#include "Creature.h"

namespace VashjirPromontory
{
inline bool IsQuestActor(Creature const& creature, uint32 quest)
{
    if (creature.GetEntry() != 41598)
        return true;

    switch (quest)
    {
        case 25983: // Promontory Point
        case 26056: // The Wavespeaker
        case 26070: // Clearing the Defiled
        case 26132: // Fiends from the Netherworld
            return creature.GetMapId() == 0 && creature.GetDBTableGUIDLow() == 158946;
        default:
            return true;
    }
}
}

#endif
