#ifndef LEGIONCORE_TANITHRIA_TAILORING_H
#define LEGIONCORE_TANITHRIA_TAILORING_H

#include "GameObject.h"
#include "Player.h"

namespace TanithriaTailoring
{
constexpr uint32 QuestId = 38945;
constexpr uint32 Recipe = 186738;
constexpr uint32 Robe = 127294;
constexpr uint32 CraftingCredit = 94349;
constexpr uint32 MapId = 1220;
constexpr uint32 ShopArea = 8415;
constexpr uint32 FinishingTable = 242640;
constexpr uint64 TableSpawn = 110441;

inline bool CanPractice(Player& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId &&
        player.GetAreaId() == ShopArea && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        player.GetSkillValue(SKILL_TAILORING) > 0;
}

inline bool CanUseFinishingTable(GameObject const& table, Player const& player)
{
    return table.isSpawned() && table.CanTargetQuestObject(&player) && table.InSamePhase(&player) &&
        player.IsWithinDistInMap(&table, table.GetInteractionDistance()) && player.IsWithinLOSInMap(&table);
}

inline bool IsUsableTable(GameObject const& table, Player const& player)
{
    return table.GetEntry() == FinishingTable && table.GetDBTableGUIDLow() == TableSpawn && CanUseFinishingTable(table, player);
}
}

#endif
