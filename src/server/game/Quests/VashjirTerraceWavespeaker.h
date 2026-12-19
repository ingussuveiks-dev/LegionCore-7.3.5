#ifndef LEGION_VASHJIR_TERRACE_WAVESPEAKER_H
#define LEGION_VASHJIR_TERRACE_WAVESPEAKER_H

#include "LosingGround.h"
#include "VashjirBattlemaiden.h"

namespace VashjirTerraceWavespeaker
{
constexpr uint32 Valoren = 920391, Tulra = 920392;
constexpr uint32 PostVision = 79048, SlaughterCredit = 41221, SummonProperties = 492;

inline bool IsSpeaker(uint32 entry) { return entry == Valoren || entry == Tulra; }
inline uint32 EntryFor(Player const& player) { return player.GetTeam() == HORDE ? Tulra : Valoren; }

inline bool NeedsSpeaker(Player const& player)
{
    uint32 const vision = VashjirBattlemaiden::SlaughterQuest(player);
    uint32 const departure = LosingGround::QuestFor(player);
    return player.IsAlive() && player.GetMapId() == VashjirBattlemaiden::MapId && !player.GetVehicle() &&
        !player.HasPendingTeleport() && !player.IsBeingTeleported() && !player.isInFlight() &&
        !player.HasAura(77665) &&
        ((player.GetQuestStatus(vision) == QUEST_STATUS_COMPLETE && player.FindQuestSlot(vision) < MAX_QUEST_LOG_SIZE &&
          player.GetQuestObjectiveData(vision, SlaughterCredit)) ||
         (player.GetQuestRewardStatus(vision) && player.GetQuestStatus(departure) == QUEST_STATUS_NONE));
}

inline bool IsOwner(Player const& player, Creature const& creature)
{
    TempSummon const* speaker = creature.ToTempSummon();
    return speaker && speaker->GetSummonerGUID() == player.GetGUID() && creature.GetEntry() == EntryFor(player) &&
        creature.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == PostVision && creature.IsAlive() && !creature.IsDespawn() &&
        NeedsSpeaker(player) && creature.IsInPersonnalVisibilityList(player.GetGUID());
}

inline bool CanInteract(Player const& player, Creature const& creature)
{
    return IsOwner(player, creature) &&
        player.IsWithinDistInMap(&creature, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&creature);
}
}

#endif
