#ifndef TRINITY_TANAAN_KHADGAR_ESCORT_H
#define TRINITY_TANAAN_KHADGAR_ESCORT_H

#include "Player.h"
#include "TemporarySummon.h"

namespace TanaanKhadgarEscort
{
constexpr uint32 MapId = 1265;
constexpr uint32 QuestId = 34425;
constexpr uint32 Khadgar = 80244;
constexpr uint32 Summon = 161898;
constexpr uint32 SummonProperties = 3385;
constexpr uint32 TrainingGrounds = 7040;
constexpr uint32 TarThogBridge = 7129;
inline Position const FirstWaypoint = {4221.65f, -2792.03f, 21.2899f, 0.0f};

inline bool NeedsEscort(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Khadgar);
}

inline bool IsEscort(TempSummon const& summon, Player const& player)
{
    return summon.GetEntry() == Khadgar && summon.GetSummonerGUID() == player.GetGUID() &&
        summon.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon && summon.HasQuestObjectScope() && !summon.IsQuestObjectExpired();
}
}

#endif
