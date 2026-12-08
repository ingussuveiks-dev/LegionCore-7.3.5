#ifndef LEGIONCORE_TRUTHGUARD_SAGA_H
#define LEGIONCORE_TRUTHGUARD_SAGA_H

#include "Player.h"

namespace TruthguardSaga
{
constexpr uint32 Northrend = 571;
constexpr uint32 HowlingFjord = 495;
constexpr uint32 EndOfSaga = 42005;
constexpr uint32 AuraStone = 136710;
constexpr uint32 TahuCredit = 108669;
constexpr uint32 CorrectGrave = 251288;
constexpr uint32 RitualCredit = 105788;
constexpr uint32 RitualAura = 209705;
constexpr uint32 Shrine = 42017;
constexpr uint32 YrgrimEventKey = 6;
constexpr uint32 ShrineMap = 1495;
constexpr uint32 Inna = 106245;
constexpr uint32 Shae = 106246;

inline bool IsInnaDismount(uint32 map, uint32 passenger, uint32 vehicle)
{
    return map == ShrineMap && passenger == Inna && vehicle == Shae;
}

inline bool IsDalaranMount(uint32 map, uint32 entry, uint64 spawn)
{
    return map == 1220 && entry == 105883 && spawn == 366029;
}

inline bool IsShrineMount(uint32 map, uint32 entry, uint64 spawn)
{
    return map == ShrineMap && entry == 106203 && spawn == 382186;
}

inline bool IsTravelMount(uint32 map, uint32 entry, uint64 spawn)
{
    return IsDalaranMount(map, entry, spawn) || IsShrineMount(map, entry, spawn);
}

inline bool CanDepartDalaran(Player const& player)
{
    return player.getClass() == CLASS_PALADIN && player.GetQuestStatus(Shrine) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestRewardStatus(Shrine);
}

bool CanReturnFromShrine(Player const& player);

inline bool IsGrave(uint32 map, uint32 entry, uint64 spawn)
{
    if (map != Northrend)
        return false;

    switch (spawn)
    {
        case 128050: return entry == 249044;
        case 128049: return entry == 249045;
        case 128048: return entry == CorrectGrave;
        default: return false;
    }
}

inline bool HasActiveQuest(Player const& player)
{
    return player.getClass() == CLASS_PALADIN && player.GetMapId() == Northrend && player.GetZoneId() == HowlingFjord &&
        player.GetQuestStatus(EndOfSaga) == QUEST_STATUS_INCOMPLETE;
}

inline bool IsGraveUseBlocked(Player const& player, uint32 entry)
{
    return !HasActiveQuest(player) || player.HasAura(RitualAura) ||
        player.GetQuestObjectiveData(EndOfSaga, entry == CorrectGrave ? RitualCredit : entry);
}
}

#endif
