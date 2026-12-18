#ifndef ToTheDeeps_h__
#define ToTheDeeps_h__

#include "Creature.h"
#include "Player.h"

namespace ToTheDeeps
{
    constexpr uint32 Quest = 43644;
    constexpr uint32 ArrivalObjective = 285594;
    constexpr uint32 ArrivalCredit = 105805;
    constexpr uint32 Maelstrom = 1469;
    constexpr uint32 Vashjir = 0;
    constexpr uint32 Bubble = 111309;
    constexpr uint64 BubbleSpawn = 460043644;
    constexpr uint32 BubbleClick = 223353;
    constexpr uint32 Travel = 221694;
    constexpr uint32 FarTeleport = 0x400;

    inline bool NeedsArrival(Player const& player)
    {
        return player.IsAlive() && player.getClass() == CLASS_SHAMAN &&
            player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Quest, ArrivalCredit);
    }

    inline bool CanUseBubble(Player const& player, Creature const* bubble)
    {
        return bubble && bubble->GetEntry() == Bubble && bubble->GetDBTableGUIDLow() == BubbleSpawn &&
            bubble->IsAlive() && bubble->GetMapId() == Maelstrom && player.IsInMap(bubble) &&
            !player.GetVehicle() && !player.isInFlight() && !player.HasPendingTeleport() && NeedsArrival(player) &&
            player.InSamePhase(bubble) && player.IsWithinDistInMap(bubble, INTERACTION_DISTANCE) &&
            player.IsWithinLOSInMap(bubble);
    }
}

#endif
