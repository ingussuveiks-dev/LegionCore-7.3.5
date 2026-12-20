#ifndef TANAAN_FEL_DEFENSE_CANNON_QUEST_H
#define TANAAN_FEL_DEFENSE_CANNON_QUEST_H

#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"

namespace TanaanFelDefenseCannon
{
constexpr uint32 MapId = 1464;
constexpr uint32 AllianceQuest = 38444;
constexpr uint32 HordeQuest = 37934;
constexpr uint32 Cannon = 91884;
constexpr uint32 ReachCredit = 90260;
constexpr uint32 DestructionCredit = 91872;
constexpr uint32 SummonSpell = 182222;
constexpr uint32 CannonProperties = 719;
Position const Gate{4111.49f, -1688.28f, 67.4701f};

inline uint32 QuestFor(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? AllianceQuest : HordeQuest;
}

inline bool NeedsCannon(Player const& player)
{
    uint32 const quest = QuestFor(player);
    return player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
        (!player.GetQuestObjectiveData(quest, ReachCredit) || !player.GetQuestObjectiveData(quest, DestructionCredit));
}

inline bool IsOwner(Player const& player, Creature const& actor)
{
    auto const* summon = actor.ToTempSummon();
    return summon && summon->GetSummonerGUID() == player.GetGUID() &&
        actor.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonSpell;
}

inline Creature* FindCannon(Player& player)
{
    for (ObjectGuid const& guid : *player.GetSummonList(Cannon))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsInWorld() && actor->IsAlive() &&
            actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && !actor->IsDespawn() && IsOwner(player, *actor))
            return actor;
    return nullptr;
}
}

#endif
