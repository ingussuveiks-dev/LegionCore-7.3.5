#ifndef TRINITY_FOLLOWING_THE_YOUNG_HOME_H
#define TRINITY_FOLLOWING_THE_YOUNG_HOME_H

#include "GameObject.h"
#include "Player.h"

namespace FollowingTheYoungHome
{
constexpr uint32 QuestId = 28176;
constexpr uint32 Forest = 5595;
constexpr uint32 Lair = 5660;
constexpr uint32 FlameItem = 63126;
constexpr uint32 Flame = 89008;
constexpr uint32 SummonWhelp = 89006;
constexpr uint32 Whelp = 47853;
constexpr uint32 Controller = 47855;
constexpr uint32 Infiltration = 47874;
constexpr uint32 WhelpProperties = 64;
constexpr uint32 WhelpsPerAttempt = 3;
constexpr uint32 FirstEggSpawn = 14621300;
constexpr uint32 LastEggSpawn = 14621354;
constexpr float FlameRange = 10.0f;

inline bool Active(Player* player)
{
    return player && player->GetMapId() == 0 && player->IsAlive() && player->CanContact() && !player->IsSpectator() &&
        !player->HasPendingTeleport() && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

inline bool IsEgg(GameObject const* egg)
{
    return egg && egg->GetMapId() == 0 && egg->GetDBTableGUIDLow() >= FirstEggSpawn && egg->GetDBTableGUIDLow() <= LastEggSpawn &&
        (egg->GetEntry() == 206846 || egg->GetEntry() == 206847 || egg->GetEntry() == 206848) &&
        egg->GetGoType() == GAMEOBJECT_TYPE_TRAP && egg->GetGOInfo()->trap.spell == SummonWhelp;
}

inline bool CanOpen(Player* player, GameObject const* egg)
{
    return Active(player) && IsEgg(egg) && player->HasItemCount(FlameItem, 1) && egg->isSpawned() &&
        egg->getLootState() == GO_READY && player->IsWithinDistInMap(egg, FlameRange) &&
        player->InSamePhase(egg) && player->IsWithinLOSInMap(egg);
}
}

#endif
