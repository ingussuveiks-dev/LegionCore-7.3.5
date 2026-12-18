#ifndef LEGIONCORE_UNGORO_OBSERVATIONS_H
#define LEGIONCORE_UNGORO_OBSERVATIONS_H

#include "Define.h"

namespace UnGoroObservations
{
constexpr uint32 QuestId = 24695;
constexpr uint32 Terrace = 4382;
constexpr uint32 Bloodpetal = 72156;
constexpr uint32 BloodpetalTravel = 72241;
constexpr uint32 BloodpetalArea = 4885;
constexpr uint32 BloodpetalCredit = 38358;
constexpr uint32 BloodpetalCompleteEffect = 72237;
constexpr uint32 ReturnToNablya = 72165;
constexpr uint32 PterrordaxTravel = 72175;
constexpr uint32 GorillaTravel = 72182;
constexpr uint32 DiemetradonForm = 72189;
constexpr uint32 DiemetradonTravel = 72191;

constexpr bool IsBloodpetal(uint32 entry)
{
    return entry >= 6509 && entry <= 6512;
}

// The travel aura restricts the normal action bar. Its replacement spells
// come from the corresponding 26972 OverrideSpellData entries (261–264).
constexpr bool AllowsSpell(uint32 travel, uint32 spell, bool triggered)
{
    switch (travel)
    {
        case BloodpetalTravel:
            return spell == ReturnToNablya || spell == 6603 || spell == 72226 || spell == 72477 || spell == 11922 ||
                (triggered && spell == BloodpetalCompleteEffect);
        case PterrordaxTravel:
            return spell == ReturnToNablya || spell == 6603 || spell == 72177 || (triggered && spell == 72193);
        case GorillaTravel:
            return spell == ReturnToNablya || spell == 6603 || (triggered && spell == 72186);
        case DiemetradonTravel:
            return spell == ReturnToNablya || spell == 6603 || spell == 72188 || spell == 72210 ||
                (triggered && (spell == 72190 || spell == 72192));
        default:
            return false;
    }
}
}

#endif
