#ifndef LEGIONCORE_HILLSBRAD_BANSHEE_CAPTURE_H
#define LEGIONCORE_HILLSBRAD_BANSHEE_CAPTURE_H

#include "Creature.h"
#include "Player.h"

namespace HillsbradBansheeCapture
{
constexpr uint32 QuestId = 28538;
constexpr uint32 MirrorItem = 64445;
constexpr uint32 MirrorSpell = 90976;
constexpr uint32 SummonSpell = 90871;
constexpr uint32 FindCaptiveSpell = 90874;
constexpr uint32 BoardSpell = 90873;
constexpr uint32 Banshee = 48752;
constexpr uint32 Operative = 48741;
constexpr uint32 Assassin = 48742;
constexpr uint32 SummonProperties = 3083;
constexpr uint32 CarrierVehicle = 1126;

inline bool IsWounded(Unit const& target)
{
    return target.IsAlive() && target.GetHealth() <= target.CountPctFromMaxHealth(35);
}

inline bool IsCaptureTarget(Player const* player, Creature const* agent)
{
    return player && player->IsAlive() && player->GetMapId() == 0 &&
        player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player->HasItemCount(MirrorItem, 1) &&
        agent && (agent->GetEntry() == Operative || agent->GetEntry() == Assassin) && agent->GetDBTableGUIDLow() &&
        !agent->IsDespawn() && IsWounded(*agent) &&
        player->IsInMap(agent) && player->InSamePhase(agent);
}
}

#endif
