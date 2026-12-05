#ifndef LEGIONCORE_LYNDRAS_TAILORING_H
#define LEGIONCORE_LYNDRAS_TAILORING_H

#include "TanithriaTailoring.h"

namespace LyndrasTailoring
{
constexpr uint32 QuestId = 38949;
constexpr uint32 RobeRecipe = 186763;
constexpr uint32 BracersRecipe = 186764;
constexpr uint32 FinishingTable = 242658;
constexpr uint64 TableSpawn = 108799;
constexpr uint32 MapId = 1220;
constexpr uint32 ZoneId = 7334;

inline bool IsRecipe(uint32 spellId)
{
    return spellId == RobeRecipe || spellId == BracersRecipe;
}

inline bool CanPractice(Player& player)
{
    return player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.IsInWorld() && player.IsAlive() &&
        player.GetMapId() == MapId && player.GetZoneId() == ZoneId && player.GetSkillValue(SKILL_TAILORING) > 0;
}

inline bool IsUsableTable(GameObject const& table, Player const& player)
{
    return table.GetEntry() == FinishingTable && table.GetDBTableGUIDLow() == TableSpawn &&
        TanithriaTailoring::CanUseFinishingTable(table, player);
}
}

#endif
