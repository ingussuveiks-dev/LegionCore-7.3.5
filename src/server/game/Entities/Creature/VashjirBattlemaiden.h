#ifndef VASHJIR_BATTLEMAIDEN_H
#define VASHJIR_BATTLEMAIDEN_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <array>

namespace VashjirBattlemaiden
{
constexpr uint32 MapId = 0, Zone = 5144;
constexpr uint32 AllianceInvasion = 25760, HordeInvasion = 25957;
constexpr uint32 AllianceSlaughter = 25755, HordeSlaughter = 25966;
constexpr uint32 AllianceRise = 25626, HordeRise = 26135;
constexpr uint32 FirstBattlemaiden = 39584, SummonFirst = 73974;
constexpr uint32 SecondBattlemaiden = 41225, SummonSecond = 77565;
constexpr uint32 ThirdBattlemaiden = 41986, SummonThird = 78264;
constexpr uint32 Reoccupation = 25619, FathomLordsCall = 25637, WardQuest = 25658, NotSoonForgotten = 25659;
constexpr uint32 NoTrespassForgiven = 25859, SettingAnExample = 25861;
constexpr uint32 DevoutAssembly = 25896, HerLadysHand = 25629, AtAllCosts = 25860, FinalJudgment = 25951;
constexpr uint32 TempleEntry = 41982, FinalStoryCredit = 41222;
constexpr uint32 TidePriestess = 41985, FathomCaller = 41980, HonorGuard = 41999;
constexpr uint64 FathomCallerSpawn = 160648, FirstGuardOpponentSpawn = 910870;
constexpr int8 OrderProgressSaveSlot = 127;
constexpr std::array<uint64, 11> TemplePriestesses{163879, 163888, 163890, 163898, 163911, 163913,
    163922, 163925, 163933, 163965, 163975};
constexpr std::array<uint64, 12> TempleGuards{163932, 163897, 163923, 163937, 163930, 163939,
    163950, 163974, 163876, 163947, 163875, 163903};

constexpr uint32 PriestessOrderMask = (1u << (TemplePriestesses.size() + 1)) - 1;
constexpr uint32 GuardOrderMask = (1u << TempleGuards.size()) - 1;
constexpr uint32 GuardDefeatedMask = GuardOrderMask << TempleGuards.size();

inline uint32 OrderBit(uint32 entry, uint64 spawn)
{
    if (entry == FathomCaller)
        return spawn == FathomCallerSpawn ? 1u << TemplePriestesses.size() : 0;

    if (entry == TidePriestess)
        for (std::size_t index = 0; index < TemplePriestesses.size(); ++index)
            if (spawn == TemplePriestesses[index])
                return 1u << index;

    if (entry == HonorGuard)
        for (std::size_t index = 0; index < TempleGuards.size(); ++index)
            if (spawn == TempleGuards[index])
                return 1u << index;

    return 0;
}
constexpr uint32 NarsholaWard = 203185, Varkul = 41115;

inline uint32 InvasionQuest(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceInvasion : HordeInvasion;
}

inline bool HasActiveInvasion(Player const& player)
{
    uint32 const quest = InvasionQuest(player);
    return player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
}

inline uint32 SlaughterQuest(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceSlaughter : HordeSlaughter;
}

inline bool HasActiveSlaughter(Player const& player)
{
    uint32 const quest = SlaughterQuest(player);
    return player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
}

inline uint32 RiseQuest(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceRise : HordeRise;
}

inline bool HasActiveRise(Player const& player)
{
    uint32 const quest = RiseQuest(player);
    return player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE &&
        player.GetQuestObjectiveData(quest, TempleEntry) == 1;
}

inline Creature* GetBattlemaiden(Player const& player, uint32 entry, uint32 summon)
{
    Unit* base = player.GetVehicleBase();
    auto maiden = base && base->GetEntry() == entry ? base->ToTempSummon() : nullptr;
    return maiden && !maiden->IsQuestObjectExpired() && maiden->HasQuestObjectScope() &&
        maiden->GetSummonerGUID() == player.GetGUID() && maiden->GetVehicleKit()->GetPassenger(0) == &player &&
        maiden->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == summon ? maiden : nullptr;
}

inline Creature* GetFirstBattlemaiden(Player const& player) { return GetBattlemaiden(player, FirstBattlemaiden, SummonFirst); }
inline Creature* GetSecondBattlemaiden(Player const& player) { return GetBattlemaiden(player, SecondBattlemaiden, SummonSecond); }
inline Creature* GetThirdBattlemaiden(Player const& player) { return GetBattlemaiden(player, ThirdBattlemaiden, SummonThird); }

inline Creature* GetBattlemaidenForKill(Player const& player, uint32 quest)
{
    if (quest == AtAllCosts)
        return GetThirdBattlemaiden(player);
    if (quest == NoTrespassForgiven)
        return GetSecondBattlemaiden(player);
    return GetFirstBattlemaiden(player);
}

inline uint32 VisionKillQuest(Creature const& victim)
{
    CreatureData const* placement = victim.GetCreatureData();
    if (!placement || victim.GetMapId() != MapId || placement->zoneId != Zone)
        return 0;

    switch (victim.GetEntry())
    {
        case 39602: return placement->phaseMask == 2 ? Reoccupation : 0;
        case 41108: return placement->phaseMask == 1024 ? FathomLordsCall : 0;
        case 41105: return placement->phaseMask == 4 ? NoTrespassForgiven : 0;
        case 42057: return placement->phaseMask == 8 ? AtAllCosts : 0;
        case Varkul: return victim.GetDBTableGUIDLow() == 161315 ? NotSoonForgotten : 0;
        default: return 0;
    }
}
}

#endif
