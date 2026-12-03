#ifndef TRINITY_UMBRAL_HALLS_YREL_H
#define TRINITY_UMBRAL_HALLS_YREL_H

#include "Player.h"
#include "TemporarySummon.h"

namespace UmbralHallsYrel
{
constexpr uint32 MapId = 1265, Area = 7042;
constexpr uint32 AllianceQuest = 34434, HordeQuest = 34740;
constexpr uint32 Controller = 161109, Summon = 161108, Properties = 3520;
constexpr uint32 Companion = 79795, Credit = 79794;
constexpr float FollowRange = 65.0f;
inline Position const Start = {4614.92f, -2470.79f, 13.8467f, 0.0f};
inline Position const Arrival = {4516.582f, -2495.618f, 25.87184f, 0.0f};

inline uint32 QuestFor(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceQuest : HordeQuest;
}

inline bool NeedsEscort(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId && player.GetAreaId() == Area &&
        player.GetQuestStatus(QuestFor(player)) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestFor(player), Credit);
}

inline bool IsCompanion(TempSummon const& summon, Player const& player)
{
    return summon.GetEntry() == Companion && summon.GetSummonerGUID() == player.GetGUID() &&
        summon.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon && summon.HasQuestObjectScope() && !summon.IsQuestObjectExpired();
}

inline bool IsAtStart(Player const& player)
{
    return !player.GetVehicle() && !player.IsFlying() && player.GetExactDist(Start) < 30.0f;
}
}

#endif
