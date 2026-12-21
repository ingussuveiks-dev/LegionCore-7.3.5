#ifndef LEGIONCORE_KEZAN_ROBBING_HOODS_H
#define LEGIONCORE_KEZAN_ROBBING_HOODS_H

#include "Creature.h"
#include "CreatureAI.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace KezanRobbingHoods
{
constexpr uint32 MapId = 648;
constexpr uint32 Quest = 14121;
constexpr uint32 HotRod = 34840;
constexpr uint32 SummonVehicle = 66393;
constexpr uint32 Looter = 35234;
constexpr uint32 Item = 47530;
constexpr uint32 TransferLoot = 67041;
constexpr int32 ContactTarget = Quest;

inline bool CanDeliverStolenLoot(Unit const* source, WorldObject const* target)
{
    auto const* looter = source ? source->ToCreature() : nullptr;
    auto const* driver = target ? target->ToPlayer() : nullptr;
    auto const* vehicle = driver ? driver->GetVehicleCreatureBase() : nullptr;
    auto const* summon = vehicle ? vehicle->ToTempSummon() : nullptr;
    return looter && looter->GetEntry() == Looter && looter->GetMapId() == MapId &&
        driver && driver->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE &&
        summon && summon->GetEntry() == HotRod && summon->GetSummonerGUID() == driver->GetGUID() &&
        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonVehicle && summon->IsInMap(looter) &&
        summon->GetVehicleKit() && summon->GetVehicleKit()->GetPassenger(0) == driver &&
        summon->AI() && summon->AI()->GetGUID(ContactTarget) == looter->GetGUID();
}
}

#endif
