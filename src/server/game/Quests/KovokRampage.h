#ifndef LEGIONCORE_KOVOK_RAMPAGE_H
#define LEGIONCORE_KOVOK_RAMPAGE_H

#include "Creature.h"
#include <algorithm>
#include <array>

namespace KovokRampage
{
constexpr uint32 MapId = 870, ZoneId = 6138, QuestId = 31808;
constexpr uint32 Kovok = 63765, Destroyer = 64834, Summon = 131780;
constexpr uint32 Mantid = 67034, Required = 200;
constexpr int32 RecoverRider = 1;
constexpr std::array<uint32, 5> Enemies{{67034,67035,67030,67036,67039}};

inline bool IsRide(Creature const* actor)
{
    return actor && actor->GetMapId() == MapId && actor->GetEntry() == Destroyer && actor->HasQuestObjectScope() &&
        actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon;
}

inline bool IsPrivateTarget(Creature const& actor)
{
    if (actor.GetMapId() != MapId || !actor.HasQuestObjectScope() || !actor.GetCreatorGUID().IsVehicle())
        return false;
    return std::find(Enemies.begin(), Enemies.end(), actor.GetEntry()) != Enemies.end();
}

inline uint32 OfferedDaily(uint32 day, bool darkSkiesAvailable)
{
    constexpr uint32 DarkSkies = 31216;
    return darkSkiesAvailable && day % 2 == 1 ? DarkSkies : QuestId;
}
}

#endif
