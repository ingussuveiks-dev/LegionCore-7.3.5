#ifndef LEGIONCORE_DRAENOR_TORMMOK_H
#define LEGIONCORE_DRAENOR_TORMMOK_H

#include "Define.h"

class Creature;
class Player;

namespace DraenorTormmok
{
constexpr uint32 FollowerId = 193;
constexpr uint32 BodyguardTrait = 231;
constexpr uint32 BarracksActor = 82656;
constexpr uint32 FieldActor = 86682;
constexpr uint32 Summon = 173449;
constexpr uint32 Maintain = 173450;
constexpr uint32 BeginTracking = 173452;
constexpr uint32 TrackingQuest = 36877;
constexpr uint32 EndTracking = 174042;
constexpr uint32 Defeated = 173649;
constexpr uint32 RemoveDefeatedSummon = 173656;
constexpr uint32 ReputationFaction = 1736;
constexpr int32 ReputationPerKill = 10;
constexpr int32 MaximumReputation = 20000;

namespace SwordQuest
{
constexpr uint32 AllianceQuest = 37126;
constexpr uint32 HordeQuest = 37180;
constexpr uint32 Vizier = 87538;
constexpr uint64 VizierSpawn = 322392;
constexpr uint8 RecoverSwordText = 5;
}

Creature* FindFieldActor(Player& player);
void Dismiss(Player& player);

inline bool IsBarracksAssignment(uint32 building)
{
    return building == 27 || building == 28;
}
}

#endif
