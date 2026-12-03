#ifndef TRINITY_TANAAN_TANK_ESCORT_H
#define TRINITY_TANAAN_TANK_ESCORT_H

#include "Player.h"
#include "TemporarySummon.h"

namespace TanaanTankEscort
{
constexpr uint32 MapId = 1265, Quarry = 7043, Worldbreaker = 7044;
constexpr uint32 QuestId = 35747, TalkCredit = 80880, Gogluk = 86039, ClimbCredit = 80887;
constexpr uint32 Controller = 163388, Summon = 163387, SummonProperties = 3537;
constexpr uint32 NativeSummon = 80886, Thaelin = 78568, ContactSpawn = 259313;
constexpr uint32 ThaelinDisplay = 52540;
constexpr float FollowRange = 65.0f;
inline Position const ChainFoot(4065.76f, -1955.65f, 27.86f, 0.0f);
inline Position const Controls(4063.77f, -2020.122f, 75.47333f, 0.0f);

inline bool NeedsEscort(Player const& player)
{
    uint32 const area = player.GetAreaId();
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        (area == Quarry || area == Worldbreaker) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestObjectiveData(QuestId, TalkCredit) && !player.GetQuestObjectiveData(QuestId, ClimbCredit);
}

inline bool IsEscort(TempSummon const& summon, Player const& player)
{
    return summon.GetGUID().GetEntry() == NativeSummon && summon.GetSummonerGUID() == player.GetGUID() &&
        summon.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon && summon.HasQuestObjectScope() && !summon.IsQuestObjectExpired();
}
}

#endif
