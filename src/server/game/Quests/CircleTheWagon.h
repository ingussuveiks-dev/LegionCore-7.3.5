#ifndef TRINITY_CIRCLE_THE_WAGON_H
#define TRINITY_CIRCLE_THE_WAGON_H

#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"

namespace CircleTheWagon
{
constexpr uint32 MapId = 1116, QuestId = 34779, Controller = 88274, LocateCredit = 81956;
constexpr uint32 FirstRoadTrigger = 231014, SecondRoadTrigger = 231015;
constexpr uint64 ControllerSpawn = 310526;
inline Position const WagonPosition{1386.41f, -1169.02f, -12.8855f};

struct CaravanActor
{
    uint32 Spell;
    uint32 Entry;
    uint32 Properties;
};

// Preserve the original invocation order and native destination of each summon spell.
inline constexpr CaravanActor Caravan[] =
{
    {164801, 81851, 64},
    {164798, 81855, 3352},
    {164797, 81850, 64},
    {164800, 81853, 64},
    {164799, 81852, 64},
    {164802, 81633, 64}
};
inline constexpr CaravanActor Maraad = Caravan[2];
inline constexpr CaravanActor RoadRaider = {164891, 81906, 3133};
inline constexpr CaravanActor RoadVoidspeaker = {164892, 81908, 3133};

inline bool CanBegin(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        player.GetExactDist(WagonPosition) <= 23.0f;
}

inline TempSummon* FindActor(Player& player, CaravanActor const& spec)
{
    for (ObjectGuid const& guid : *player.GetSummonList(spec.Entry))
        if (Creature* creature = player.GetMap()->GetCreature(guid))
            if (TempSummon* summon = creature->ToTempSummon(); summon && summon->GetEntry() == spec.Entry &&
                summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spec.Spell &&
                summon->GetSummonerGUID() == player.GetGUID() && summon->HasQuestObjectScope() &&
                !summon->IsQuestObjectExpired() && !summon->IsDespawn() && summon->IsAlive())
                return summon;
    return nullptr;
}

inline CaravanActor const* PublishedActor(uint32 spellId)
{
    if (spellId == RoadRaider.Spell)
        return &RoadRaider;
    if (spellId == RoadVoidspeaker.Spell)
        return &RoadVoidspeaker;
    if (spellId >= 164797 && spellId <= 164802)
        for (CaravanActor const& spec : Caravan)
            if (spec.Spell == spellId)
                return &spec;
    return nullptr;
}
}

#endif
