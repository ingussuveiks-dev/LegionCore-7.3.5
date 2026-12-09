#ifndef TRINITY_INVISIBLE_RAMPARTS_H
#define TRINITY_INVISIBLE_RAMPARTS_H

#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"

namespace InvisibleRamparts
{
constexpr uint32 MapId = 1116, Area = 7117, QuestId = 34780, Crystal = 230856, Charged = 161644;
constexpr uint32 Properties = 3054;
inline Position const FieldCenter{1197.46f, -1499.50f, -4.77202f};

struct Pylon
{
    uint32 Entry;
    uint32 SummonSpell;
    uint32 VisualActionList;
};

inline constexpr Pylon Pylons[] =
{
    {80086, 161725, 8008600},
    {80148, 161726, 8014800},
    {80149, 161728, 8014900}
};

inline bool IsCrystal(uint32 map, uint32 entry, uint64 spawn)
{
    return map == MapId && entry == Crystal && (spawn == 118909 || spawn == 118913 || spawn == 118918 || spawn == 118922);
}

inline bool HasActiveQuest(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId && player.GetAreaId() == Area &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

inline bool CanCarryCrystal(Player const& player)
{
    return HasActiveQuest(player) && !player.HasAura(Charged);
}

inline Pylon const* FindPylon(uint32 entry)
{
    for (Pylon const& pylon : Pylons)
        if (pylon.Entry == entry)
            return &pylon;
    return nullptr;
}

inline bool IsPylon(TempSummon const& actor, Player const& player, Pylon const& pylon)
{
    return actor.GetEntry() == pylon.Entry && actor.GetSummonerGUID() == player.GetGUID() &&
        actor.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == pylon.SummonSpell &&
        actor.HasQuestObjectScope() && !actor.IsQuestObjectExpired() && !actor.IsDespawn() && actor.IsAlive();
}

inline bool NeedsPylon(Player& player, Pylon const& pylon)
{
    if (player.GetQuestObjectiveData(QuestId, pylon.Entry))
        return false;
    for (ObjectGuid const& guid : *player.GetSummonList(pylon.Entry))
        if (Creature* creature = player.GetMap()->GetCreature(guid))
            if (TempSummon const* actor = creature->ToTempSummon(); actor && IsPylon(*actor, player, pylon))
                return false;
    return true;
}
}

#endif
