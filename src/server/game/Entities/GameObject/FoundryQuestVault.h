#pragma once

#include "DB2Stores.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Player.h"

namespace FoundryQuestVault
{
    constexpr uint32 MapId = 1205;
    constexpr uint32 Entry = 234745;
    constexpr uint32 Spawn = 145566;
    constexpr uint32 LootId = 55472;
    constexpr uint32 Quest = 36012;
    constexpr uint32 Orb = 115494;
    constexpr uint32 IronMaidensEncounter = 1695;
    constexpr uint32 AdmiralGaran = 77557;

    inline bool IsVault(GameObject const& object)
    {
        return object.GetMapId() == MapId && object.GetEntry() == Entry && object.GetDBTableGUIDLow() == Spawn &&
            object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetGOInfo()->GetLootId() == LootId &&
            object.GetGOInfo()->chest.questID == Quest;
    }

    inline bool HasVictory(InstanceScript const& instance)
    {
        auto const* encounter = sDungeonEncounterStore.LookupEntry(IronMaidensEncounter);
        return encounter && encounter->MapID == MapId && encounter->Bit < 32 &&
            (instance.GetCompletedEncounterMask() & (uint32(1) << encounter->Bit));
    }

    inline bool CanSee(GameObject const& vault, Player const& player)
    {
        auto const* instance = vault.GetInstanceScript();
        return instance && HasVictory(*instance) && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE &&
            player.HasQuestForItem(Orb);
    }

    inline bool CanOpen(GameObject const& vault, Player const& player)
    {
        return player.IsAlive() && !player.isInCombat() && CanSee(vault, player);
    }
}
