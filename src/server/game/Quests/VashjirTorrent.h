#ifndef LEGIONCORE_VASHJIR_TORRENT_H
#define LEGIONCORE_VASHJIR_TORRENT_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"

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
constexpr uint32 Vengeful = 48620;
constexpr uint32 HallazealBoss = 41659;
constexpr uint32 AscendedZealot = 42361;
constexpr uint32 AquaticBlast = 79222;
constexpr uint32 ConcussiveSplash = 79223;
constexpr uint64 HallazealSpawn = 159230;
constexpr uint32 TempleCombatPhase = 2;
constexpr int32 PrepareHallazealOffer = 1;

inline bool OwnsTorrent(Creature const* torrent, Player const& player)
{
    auto const* summon = torrent ? torrent->ToTempSummon() : nullptr;
    return summon && summon->GetSummonerGUID() == player.GetGUID() && summon->GetMapId() == MapId &&
        summon->GetAreaId() == Temple && summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon &&
        summon->HasQuestObjectScope() && !summon->IsQuestObjectExpired() && !summon->IsDespawn();
}

inline bool CanContinue(Creature const* source, Player const& player)
{
    return OwnsTorrent(source, player) && source->GetEntry() == Possessed && source->GetCustomData() == Hallazeal &&
        source->IsAlive() && player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetVehicleCreatureBase() == source && player.GetQuestRewardStatus(Extermination) &&
        player.GetQuestStatus(Hallazeal) == QUEST_STATUS_INCOMPLETE;
}

inline bool FoughtHallazeal(Creature const* boss, Player const& player)
{
    auto const* ride = player.GetVehicleCreatureBase();
    return boss && boss->GetEntry() == HallazealBoss && boss->GetDBTableGUIDLow() == HallazealSpawn &&
        boss->GetMapId() == MapId && boss->GetAreaId() == Temple && !boss->IsAlive() &&
        OwnsTorrent(ride, player) && ride->GetEntry() == Vengeful && ride->InSamePhase(boss) && player.InSamePhase(boss);
}

inline uint32 QuestFor(Creature const* source, Player const& player)
{
    if (!source || source->GetMapId() != MapId || source->GetAreaId() != Temple || !source->GetDBTableGUIDLow())
        return 0;
    if (source->GetEntry() == Bound && player.IsActiveQuest(Extermination))
        return Extermination;
    if (source->GetEntry() == Bound && player.IsActiveQuest(Hallazeal))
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
