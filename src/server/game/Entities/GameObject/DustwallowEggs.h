#ifndef DUSTWALLOW_EGGS_H
#define DUSTWALLOW_EGGS_H

#include "GameObject.h"
#include "Player.h"

namespace DustwallowEggs
{
struct Egg
{
    uint32 Entry;
    uint32 Quest;
    uint32 Lock;
    uint32 Opening;
};

constexpr Egg Eggs[] = {{205267, 25051, 1691, 3365}, {20359, 27415, 99, 8386}};

inline Egg const* Find(GameObject const& object)
{
    if (object.GetMapId() != 1 || object.GetGoType() != GAMEOBJECT_TYPE_GOOBER || !object.GetDBTableGUIDLow())
        return nullptr;
    for (auto const& egg : Eggs)
        if (object.GetEntry() == egg.Entry && object.GetGOInfo()->goober.questID == egg.Quest &&
            object.GetGOInfo()->GetLockId() == egg.Lock)
            return &egg;
    return nullptr;
}

inline bool CanOpen(GameObject const& object, Player& player, Egg const& egg)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.IsBeingTeleported() &&
        !player.GetVehicle() && player.GetQuestStatus(egg.Quest) == QUEST_STATUS_INCOMPLETE && object.isSpawned() &&
        object.getLootState() == GO_READY && !object.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
        object.IsWithinDistInMap(&player, object.GetInteractionDistance()) && player.IsWithinLOSInMap(&object);
}
}

#endif
