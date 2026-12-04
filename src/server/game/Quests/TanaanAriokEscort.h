#ifndef TRINITY_TANAAN_ARIOK_ESCORT_H
#define TRINITY_TANAAN_ARIOK_ESCORT_H

#include "Creature.h"
#include "Player.h"
#include "TemporarySummon.h"
#include <array>

namespace TanaanAriokEscort
{
constexpr uint32 MapId = 1265, Zone = 7025, BridgeArea = 7129, QuestId = 34423;
constexpr uint32 Ariok = 78556, Companion = 80087, Khadgar = 78560, Orb = 83670;
constexpr uint64 ContactSpawn = 258580, ReceiverSpawn = 258628;
constexpr std::array<uint64, 3> OrbSpawns{258587, 258601, 258606};
constexpr uint32 Talk = 159278, Controller = 161625, Summon = 161618, Properties = 3544;
constexpr uint32 ReachAltar = 161637, Eye = 164877, DestroyOrb = 167955, Reveal = 161771;
constexpr uint32 Camera = 165052, ReleaseCamera = 165053, March = 165061, ReachBridge = 169070;
constexpr uint32 EscortCredit = 78975, OrbCredit = 78966, BridgeCredit = 84456;
constexpr uint32 RevealScene = 694;
constexpr int8 ProgressSaveSlot = 127;
constexpr uint32 AllOrbs = (1u << OrbSpawns.size()) - 1;
constexpr uint32 FinishedReveal = 1u << OrbSpawns.size();
inline Position const Contact{3842.37f, -2787.32f, 94.3774f, 0.0f};
inline Position const Altar{3979.26f, -2918.31f, 60.8725f, 0.0f};
inline Position const UpperAltar{3980.0f, -2947.1f, 92.5933f, 1.6021f}; // Native scene path 11157.

inline uint32 OrbBit(Creature const& creature)
{
    if (creature.GetMapId() != MapId || creature.GetEntry() != Orb)
        return 0;
    for (uint8 i = 0; i < OrbSpawns.size(); ++i)
        if (creature.GetDBTableGUIDLow() == OrbSpawns[i])
            return 1u << i;
    return 0;
}

inline bool InStory(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        player.GetZoneId() == Zone && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

inline bool CanAct(Player const& player)
{
    return InStory(player) && !player.HasPendingTeleport() && !player.IsFlying() && !player.GetVehicle();
}

inline bool NeedsCompanion(Player const& player)
{
    return InStory(player) && player.GetExactDist2d(Contact) < 225.0f &&
        player.GetQuestObjectiveData(QuestId, Ariok) && player.GetQuestObjectiveData(QuestId, OrbCredit) < 3;
}

inline bool IsCompanion(TempSummon const& summon, Player const& player)
{
    return summon.GetEntry() == Companion && summon.GetSummonerGUID() == player.GetGUID() &&
        summon.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon && summon.HasQuestObjectScope() && !summon.IsQuestObjectExpired();
}

inline bool NearAltar(WorldObject const& actor)
{
    return actor.GetExactDist(Altar) < 40.0f || actor.GetExactDist(UpperAltar) < 23.0f;
}
}

#endif
