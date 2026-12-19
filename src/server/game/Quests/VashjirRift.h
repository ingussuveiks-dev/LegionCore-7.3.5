#ifndef LEGIONCORE_VASHJIR_RIFT_H
#define LEGIONCORE_VASHJIR_RIFT_H

#include "Creature.h"

namespace VashjirRift
{
inline bool IsQuestActor(Creature const& creature, uint32 quest)
{
    if (creature.GetEntry() != 41600) // Erunak Stonespeaker, shared by both caverns.
        return true;

    switch (quest)
    {
        case 26181: // Back to Darkbreak Cove
        case 26193: // Defending the Rift (Alliance)
            return creature.GetMapId() == 0 && creature.GetDBTableGUIDLow() == 162595;
        case 26182: // Back to the Tenebrous Cavern
        case 26194: // Defending the Rift (Horde)
            return creature.GetMapId() == 0 && creature.GetDBTableGUIDLow() == 162857;
        default:
            return true;
    }
}
}

#endif
