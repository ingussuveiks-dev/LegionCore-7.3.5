#ifndef STORMWIND_IMPOSTER_HAY_H
#define STORMWIND_IMPOSTER_HAY_H

#include "Creature.h"
#include "Player.h"

namespace StormwindImposterHay
{
constexpr uint32 QuestId = 37689;
constexpr uint32 StormwindZone = 1519;
constexpr uint32 Phase = 7434;
constexpr uint32 Bale = 111249;
constexpr uint32 GrappleCredit = 111189;
constexpr uint32 DefeatCredit = 114369;
constexpr uint32 Charge = 221481;
constexpr uint32 Shelter = 221482;
constexpr uint32 Hidden = 221483;
constexpr uint32 Protected = 221484;
constexpr uint32 PatrolDetection = 221508;
constexpr uint32 WantedAura = 221385;
constexpr uint32 ShelterEntry = 8122;
constexpr uint64 FirstBaleSpawn = 11712080;
constexpr uint32 BaleCount = 15;
constexpr uint32 AllBales = (1u << BaleCount) - 1;
constexpr int8 SaveSlot = 127;
constexpr float Radius = 3.f;
constexpr float ChargeRange = 30.f;

inline uint32 BaleBit(Creature const& bale)
{
    uint64 const guid = bale.GetDBTableGUIDLow();
    if (bale.GetEntry() != Bale || bale.GetMapId() != 0 || !bale.HasPhaseId(Phase) ||
        guid < FirstBaleSpawn || guid >= FirstBaleSpawn + BaleCount)
        return 0;

    return 1u << (guid - FirstBaleSpawn);
}

inline bool IsOnRoute(Player const& player)
{
    return player.GetMapId() == 0 && player.HasPhaseId(Phase) && player.getClass() == CLASS_ROGUE &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetQuestObjectiveData(QuestId, GrappleCredit) &&
        !player.GetQuestObjectiveData(QuestId, DefeatCredit);
}

inline bool CanHide(Player const& player)
{
    return IsOnRoute(player) && player.IsInWorld() && player.IsAlive() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() && !player.IsFlying();
}

inline bool IsSheltered(Unit const& unit)
{
    auto const* player = unit.ToPlayer();
    return player && player->HasAura(Hidden) && CanHide(*player);
}

inline bool IsStormwindPatroller(Unit const& unit)
{
    uint32 const entry = unit.GetEntry();
    return (entry == 68 || entry == 1976 || entry == 37944) && unit.IsCreature() &&
        unit.GetMapId() == 0 && unit.GetZoneId() == StormwindZone;
}

inline bool IsWantedByStormwind(Player const& player)
{
    return player.IsInWorld() && player.GetMapId() == 0 && player.GetCurrentZoneID() == StormwindZone &&
        player.getClass() == CLASS_ROGUE && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(QuestId, DefeatCredit);
}

inline bool HasPrivatePatrolAura(Unit const& target, uint32 spell)
{
    return spell == PatrolDetection && (target.GetEntry() == 1976 || target.GetEntry() == 37944) && IsStormwindPatroller(target);
}

inline bool CanSeePatrolAura(Player const& viewer, Unit const& target)
{
    return IsWantedByStormwind(viewer) && viewer.InSamePhase(&target);
}

inline bool ShelterPreventsAttack(Unit const& attacker, Unit const& target)
{
    return IsSheltered(attacker) || (IsSheltered(target) && IsStormwindPatroller(attacker));
}

inline bool HasAvailableBale(Player& player, uint32 bit)
{
    auto const* status = player.getQuestStatus(QuestId);
    return bit && status && !(status->SavedScriptData & bit) && player.GetQuestObjectiveData(QuestId, Bale) < int32(BaleCount);
}

inline bool CanUse(Player& player, Creature const& bale, float distance)
{
    return HasAvailableBale(player, BaleBit(bale)) && CanHide(player) && bale.IsAlive() &&
        bale.IsInMap(&player) && bale.InSamePhase(&player) && bale.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) &&
        player.GetExactDist(&bale) <= distance && player.IsWithinLOSInMap(&bale);
}
}

#endif
