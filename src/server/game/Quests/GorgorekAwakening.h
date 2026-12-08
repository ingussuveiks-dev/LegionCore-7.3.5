#ifndef GORGOREK_AWAKENING_H
#define GORGOREK_AWAKENING_H

#include "Creature.h"
#include "Player.h"

namespace GorgorekAwakening
{
constexpr uint32 MapId = 1116;
constexpr uint32 AllianceQuest = 36134;
constexpr uint32 HordeQuest = 36136;
constexpr uint32 Thisalee = 84185;
constexpr uint32 Choluna = 88530;
constexpr uint32 ThisaleeSpawn = 25394051;
constexpr uint32 CholunaSpawn = 1000025;
constexpr uint32 Duurg = 84153;
constexpr uint32 DuurgSpawn = 301459;
constexpr uint32 SleepingGorgorekSpawn = 301498;
constexpr uint32 SceneSpell = 176779;
constexpr uint32 Scene = 887;
constexpr uint32 ScenePackage = 1037;

inline uint32 QuestFor(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceQuest : HordeQuest;
}

inline bool IsDuurg(Creature const& creature)
{
    return creature.GetEntry() == Duurg && creature.GetMapId() == MapId && creature.GetDBTableGUIDLow() == DuurgSpawn;
}

inline bool CanFightDuurg(Player const& player)
{
    uint32 const quest = QuestFor(player);
    return player.GetMapId() == MapId && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestObjectiveData(quest, Thisalee) && !player.GetQuestObjectiveData(quest, Duurg) &&
        !player.HasAura(SceneSpell);
}
}

#endif
