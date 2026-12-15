#pragma once

#include "DB2Stores.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"

namespace ShattrathEntry
{
    constexpr uint32 Draenor = 1116;
    constexpr uint32 Shattrath = 1207;
    constexpr uint32 ScenarioId = 331;
    constexpr uint32 StartSafeLocation = 4697;
    constexpr uint32 HordeQuest = 33731;
    constexpr uint32 AllianceQuest = 34099;
    inline Position const ArchOfShatar{3031.70f, 2831.60f, 67.00f, 0.f};
    constexpr float ArchRadius = 12.f;
    constexpr float ArchHeightTolerance = 4.f;

    inline bool TryEnter(Player& player)
    {
        if (player.GetMapId() != Draenor || !player.IsInWorld() || !player.IsAlive() || player.isInFlight() ||
            player.GetVehicle() || player.GetTransport() || player.HasPendingTeleport() ||
            player.GetExactDist2d(&ArchOfShatar) > ArchRadius ||
            std::abs(player.GetPositionZ() - ArchOfShatar.GetPositionZ()) > ArchHeightTolerance)
            return false;

        uint32 const quest = player.GetTeam() == HORDE ? HordeQuest : AllianceQuest;
        if (player.FindQuestSlot(quest) >= MAX_QUEST_LOG_SIZE ||
            (player.GetScenarioId() && player.GetScenarioId() != ScenarioId))
            return false;

        uint32 const victory = player.GetTeam() == HORDE ? 35001 : 34999;
        if (player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, victory) < 1)
            player.IncompleteQuest(quest);
        if (player.GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE)
            return false;

        auto const* placement = sWorldSafeLocsStore.LookupEntry(StartSafeLocation);
        auto const* instance = sObjectMgr->GetInstanceTemplate(Shattrath);
        uint32 const script = sObjectMgr->GetScriptId("instance_battle_for_shattrath");
        if (!placement || placement->MapID != Shattrath || !instance || !script || instance->ScriptId != script)
            return false;

        uint32 const previousScenario = player.GetScenarioId();
        player.SetScenarioId(ScenarioId);
        float const facing = placement->Loc.O * float(M_PI / 180.0);
        if (player.TeleportTo(Shattrath, placement->Loc.X, placement->Loc.Y, placement->Loc.Z, facing))
            return true;

        player.SetScenarioId(previousScenario);
        return false;
    }

    class ArchTrigger : public PlayerScript
    {
    public:
        ArchTrigger() : PlayerScript("shattrath_arch_entry") {}
        void OnUpdate(Player* player, uint32 /*diff*/) override { TryEnter(*player); }
    };
}
