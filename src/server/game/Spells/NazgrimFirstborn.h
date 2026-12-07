#ifndef NAZGRIM_FIRSTBORN_H
#define NAZGRIM_FIRSTBORN_H

#include "Player.h"
#include "Vehicle.h"

namespace NazgrimFirstborn
{
constexpr uint32 MapId = 1;
constexpr uint32 Quest = 42484;
constexpr uint32 Credit = 107719;
constexpr uint32 Nazgrim = 107602;
constexpr uint32 VehicleEntry = 107597;
constexpr uint32 Raise = 213633;
constexpr uint32 GateSpell = 220016;
constexpr uint32 Gate = 252392;

inline bool CanReturn(Player* player)
{
    return player && player->IsAlive() && player->CanContact() && !player->IsSpectator() && !player->HasPendingTeleport() &&
        player->getClass() == CLASS_DEATH_KNIGHT && player->GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE &&
        player->GetQuestObjectiveData(Quest, Credit) && player->FindQuestSlot(Quest) != MAX_QUEST_LOG_SIZE;
}

inline Player* GetGateOwner(Unit* caster)
{
    Vehicle* kit = caster->GetVehicle();
    if (!kit || kit->GetPassenger(0) != caster)
        return nullptr;

    Unit* vehicle = kit->GetBase();
    if (vehicle->GetEntry() != VehicleEntry || vehicle->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Raise ||
        caster->GetAnyOwner() != vehicle)
        return nullptr;

    Unit* summoner = vehicle->GetAnyOwner();
    Player* owner = summoner ? summoner->ToPlayer() : nullptr;
    return CanReturn(owner) && vehicle->IsWithinDistInMap(owner, 35.0f) ? owner : nullptr;
}
}

#endif
