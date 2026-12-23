#pragma once

#include "ObjectGuid.h"

namespace NetherstormSocretharAldor
{
    constexpr uint32 MapId = 530, Quest = 10409;
    constexpr uint32 Trigger = 23491, Ishanah = 18538, Socrethar = 20132;
    constexpr uint64 TriggerSpawn = 410409, BossSpawn = 25273;

    inline ObjectGuid TriggerGuid()
    {
        return ObjectGuid::Create<HighGuid::Creature>(MapId, Trigger, TriggerSpawn);
    }
}
