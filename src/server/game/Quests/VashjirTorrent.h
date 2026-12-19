#ifndef LEGIONCORE_VASHJIR_TORRENT_H
#define LEGIONCORE_VASHJIR_TORRENT_H

#include "Creature.h"
#include "Player.h"

namespace VashjirTorrent
{
constexpr uint32 MapId = 0;
constexpr uint32 Temple = 4971;
constexpr uint32 Extermination = 26154;
constexpr uint32 Hallazeal = 26143;
constexpr uint32 Rune = 57172;
constexpr uint32 Bind = 79045;
constexpr uint32 Summon = 78952;
constexpr uint32 Properties = 3021;
constexpr uint32 Board = 78955;
constexpr uint32 Possession = 42343;
constexpr uint32 Bound = 47969;
constexpr uint32 Ascendant = 41658;
constexpr uint32 Possessed = 42325;

inline uint32 QuestFor(Creature const* source, Player const& player)
{
    if (!source || source->GetMapId() != MapId || source->GetAreaId() != Temple || !source->GetDBTableGUIDLow())
        return 0;
    if (source->GetEntry() == Bound && player.IsActiveQuest(Extermination))
        return Extermination;
    if ((source->GetEntry() == Bound || source->GetEntry() == Ascendant) && player.IsActiveQuest(Hallazeal))
        return Hallazeal;
    return 0;
}

inline bool CanBind(Creature const* source, Player const& player)
{
    uint32 const quest = QuestFor(source, player);
    return quest && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.IsAlive() &&
        !player.IsSpectator() && !player.HasPendingTeleport() && !player.GetVehicle() && source->IsAlive() &&
        !source->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) &&
        source->InSamePhase(&player) && source->IsWithinDistInMap(&player, 30.f) && player.IsWithinLOSInMap(source);
}
}

#endif
