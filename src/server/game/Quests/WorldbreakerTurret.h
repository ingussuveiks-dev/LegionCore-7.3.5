#ifndef TRINITY_WORLDBREAKER_TURRET_H
#define TRINITY_WORLDBREAKER_TURRET_H

#include "GameObject.h"
#include "Player.h"

namespace WorldbreakerTurret
{
constexpr uint32 MapId = 1265, DeckArea = 7044, QuestId = 34445;
constexpr uint32 Turret = 231261, Cannon = 232538, CannonOpening = 6477;
constexpr uint64 TurretSpawn = 105957, CannonSpawn = 105955;
constexpr uint32 Gallery = 161523, Seated = 164042, Unseat = 164043;
constexpr uint32 EnterCredit = 80929, GalleryCredit = 80016, RequiredHits = 200;
inline Position const TurretPosition(4051.4f, -2021.76f, 73.3409f, 0.0f);

inline bool IsControl(GameObject const& object, uint32 entry, uint64 spawn)
{
    return object.GetMapId() == MapId && object.GetEntry() == entry && object.GetDBTableGUIDLow() == spawn &&
        object.GetGoType() == GAMEOBJECT_TYPE_GOOBER;
}

inline bool OnDeck(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetAreaId() == DeckArea && player.GetExactDist(TurretPosition) <= 35.0f &&
        !player.IsFlying() && !player.GetVehicle() && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

inline bool UsingTurret(Player const& player)
{
    return OnDeck(player) && player.GetExactDist(TurretPosition) <= 8.0f && player.HasAura(Gallery) &&
        player.HasAura(Seated) && player.GetQuestObjectiveData(QuestId, EnterCredit);
}

inline bool CanUse(GameObject const& object, Player const& player)
{
    return OnDeck(player) && object.isSpawned() && object.getLootState() == GO_READY &&
        !object.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
        object.InSamePhase(&player) && object.IsWithinDistInMap(&player, object.GetInteractionDistance()) &&
        object.IsWithinLOSInMap(&player);
}

inline bool CanFireCannon(GameObject const& object, Player const& player)
{
    return CanUse(object, player) && !player.HasAura(Seated) && player.GetQuestObjectiveData(QuestId, EnterCredit) &&
        player.GetQuestObjectiveData(QuestId, GalleryCredit) >= RequiredHits && player.HasQuestForGO(Cannon);
}
}

#endif
