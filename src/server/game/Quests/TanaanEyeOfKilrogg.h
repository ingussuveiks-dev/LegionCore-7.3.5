#pragma once

#include "GameObject.h"
#include "Player.h"
#include <algorithm>

namespace TanaanEyeOfKilrogg
{
constexpr uint32 MapId = 1464;
constexpr uint32 QuestId = 38274;
constexpr uint32 EyeItem = 122574;
constexpr uint32 Ritual = 241611;
constexpr uint64 RitualSpawn = 116234;
constexpr uint32 Start = 189037;
constexpr uint32 RitualPulse = 188440;
constexpr uint32 Visions = 184282;
constexpr uint32 GuldanController = 181681;
constexpr uint32 KilroggController = 181672;
constexpr uint32 SummonGuldan = 181682;
constexpr uint32 SummonKilrogg = 181673;
constexpr uint32 Guldan = 91542;
constexpr uint32 Kilrogg = 91390;
constexpr uint32 Eye = 91475;
constexpr uint32 CallAriok = 182942;
constexpr uint32 Ariok = 92318;

inline bool IsRitual(GameObject const& object)
{
    return object.GetMapId() == MapId && object.GetEntry() == Ritual && object.GetDBTableGUIDLow() == RitualSpawn &&
        object.GetGoType() == GAMEOBJECT_TYPE_GOOBER && object.GetGOInfo()->goober.spell == Start;
}

inline bool HasEye(Player const& player)
{
    return player.GetMapId() == MapId && player.IsActiveQuest(QuestId) && player.HasItemCount(EyeItem, 1, false);
}

inline bool CanBegin(Player& player)
{
    return HasEye(player) && player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Eye);
}

inline bool HasActor(Player const& player, uint32 entry)
{
    std::list<Creature*> actors;
    player.GetCreatureListWithEntryInGrid(actors, entry, 65.0f);
    return std::any_of(actors.begin(), actors.end(), [&player](Creature const* actor)
    {
        return actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && !actor->IsDespawn() &&
            actor->CanTargetQuestObject(&player);
    });
}
}
