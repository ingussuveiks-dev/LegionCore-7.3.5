#ifndef RAVENSKAR_ARRIVAL_H
#define RAVENSKAR_ARRIVAL_H

#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"

namespace RavenskarArrival
{
constexpr uint32 MapId = 1116;
constexpr uint32 Sekara = 80740;
constexpr uint32 SekaraSpawn = 325049;
constexpr uint32 Krikka = 80869;
constexpr uint32 Vakora = 80871;
constexpr uint32 KrikkaDialogue = 8086900;
constexpr uint32 ArrivalSpell = 163348;
constexpr uint32 KrikkaSpell = 163444;
constexpr uint32 Marker = 35028;
constexpr uint32 WordsOfTheRavenMother = 34922;
constexpr uint32 TheBloodmane = 34923;

inline bool CanStart(Player const& player)
{
    return player.IsAlive() && player.GetMapId() == MapId && !player.IsQuestRewarded(Marker) &&
        (player.GetQuestStatus(WordsOfTheRavenMother) == QUEST_STATUS_COMPLETE ||
         player.GetQuestStatus(TheBloodmane) == QUEST_STATUS_COMPLETE);
}

inline TempSummon* FindActor(Player& owner, uint32 entry, uint32 spell)
{
    for (ObjectGuid const& guid : *owner.GetSummonList(entry))
        if (Creature* creature = owner.GetMap()->GetCreature(guid))
            if (TempSummon* actor = creature->ToTempSummon())
                if (actor->IsAlive() && actor->GetSummonerGUID() == owner.GetGUID() &&
                    actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spell)
                    return actor;

    return nullptr;
}
}

#endif
