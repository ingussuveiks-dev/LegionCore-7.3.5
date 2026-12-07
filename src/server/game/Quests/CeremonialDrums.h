#pragma once

#include "Creature.h"
#include "GameObject.h"
#include "Player.h"

namespace CeremonialDrums
{
constexpr uint32 MapId = 1220;
constexpr uint32 QuestId = 42622;
constexpr uint32 Drumtaker = 108145;
constexpr uint64 FirstDrumtaker = 12889510;
constexpr uint64 LastDrumtaker = 12889527;
constexpr uint32 SmallDrum = 250905;
constexpr uint32 SmallDrumItem = 138197;
constexpr uint32 SummonDrum = 214759;

inline bool IsQuestDrumtaker(Creature const* actor)
{
    return actor && actor->GetEntry() == Drumtaker && actor->GetMapId() == MapId &&
        actor->GetDBTableGUIDLow() >= FirstDrumtaker && actor->GetDBTableGUIDLow() <= LastDrumtaker;
}

inline bool IsSmallDrop(GameObject const& object)
{
    return object.GetMapId() == MapId && object.GetEntry() == SmallDrum &&
        object.GetSpellId() == SummonDrum && object.HasQuestObjectScope();
}

inline bool NeedsSmallDrum(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(SmallDrumItem) &&
        player.GetItemCount(SmallDrumItem, false) < 4;
}
}
