#pragma once

#include "Creature.h"

namespace MountainstriderRoundup
{
constexpr uint32 MapId = 1220;
constexpr uint32 QuestId = 42596;
constexpr uint32 StableMaster = 97854;
constexpr uint64 StableMasterSpawn = 283817;
constexpr uint32 Strider = 107680;
constexpr uint64 FirstStriderSpawn = 371031;
constexpr uint64 LastStriderSpawn = 371041;
constexpr uint32 RideMoose = 214322;
constexpr int8 RiderSeat = 0;

inline bool IsQuestStrider(Creature const* actor)
{
    return actor && actor->GetEntry() == Strider && actor->GetMapId() == MapId &&
        actor->GetDBTableGUIDLow() >= FirstStriderSpawn && actor->GetDBTableGUIDLow() <= LastStriderSpawn;
}
}
