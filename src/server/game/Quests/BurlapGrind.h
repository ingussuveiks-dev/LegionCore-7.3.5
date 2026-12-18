#ifndef LEGION_BURLAP_GRIND_H
#define LEGION_BURLAP_GRIND_H

#include "Creature.h"
#include <algorithm>
#include <array>

namespace BurlapGrind
{
constexpr uint32 MapId = 870;
constexpr uint32 FirstQuest = 30747;
constexpr uint32 DailyQuest = 30821;
constexpr uint32 Burrberry = 60679;
constexpr uint32 CampBurrberry = 369645;
constexpr uint32 Kota = 60587;
constexpr uint32 CampKota = 379713;
constexpr uint32 KotaVehicle = 60754;
constexpr uint32 Credit = 60737;
constexpr uint32 BeginRide = 117621;
constexpr uint32 Leap = 117623;
constexpr uint32 LeapImpact = 117632;
constexpr uint32 RidePhase = 1001;
constexpr int32 EndRideAction = 1;

constexpr std::array<uint32, 9> Hozen{60742, 60743, 60744, 60745, 60746, 60747, 60749, 60752, 60753};

inline bool IsQuest(uint32 quest)
{
    return quest == FirstQuest || quest == DailyQuest;
}

inline bool IsHozen(uint32 entry)
{
    return std::find(Hozen.begin(), Hozen.end(), entry) != Hozen.end();
}

inline bool IsQuestGiver(Creature const& actor, uint32 quest)
{
    return !IsQuest(quest) || actor.GetEntry() != Burrberry || actor.GetMapId() != MapId ||
        actor.GetDBTableGUIDLow() == CampBurrberry;
}

inline bool IsRide(Creature const* actor)
{
    return actor && actor->GetEntry() == KotaVehicle && actor->GetMapId() == MapId && actor->HasQuestObjectScope() &&
        actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == BeginRide && IsQuest(actor->GetCustomData());
}

inline bool IsPersonalTarget(Creature const& actor)
{
    return IsHozen(actor.GetEntry()) && actor.GetMapId() == MapId && actor.HasQuestObjectScope() &&
        actor.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == BeginRide;
}
}

#endif
