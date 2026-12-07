#ifndef STORMHEIM_ASSAULT_H
#define STORMHEIM_ASSAULT_H

#include "ConditionMgr.h"
#include "Group.h"
#include "QuestData.h"
#include "StormheimAssaultActors.h"

namespace StormheimAssault
{
constexpr uint32 ZoneId = 7541;
constexpr uint32 Souls = QUEST_SOULS_OF_THE_VRYKUL;
constexpr uint32 Murlocs = QUEST_STORMHEIM_MURLOC_ASSAULT;
constexpr uint32 Morheim = 7862;
constexpr uint32 BilgefinShore = 7863;
constexpr uint32 StormsReach = 8168;

inline bool Active(Player* player, uint32 questId)
{
    return player && player->IsInWorld() && player->IsAlive() && player->GetMapId() == MapId && player->GetZoneId() == ZoneId &&
        player->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE &&
        player->CanRewardWorldQuest(sQuestDataStore->GetQuestTemplate(questId));
}

inline bool CanInteract(Player* player, Creature* actor, uint32 questId)
{
    if (!Active(player, questId))
        return false;
    if (Group const* group = player->GetGroup())
        if (group->isRaidGroup() && !sQuestDataStore->GetQuestTemplate(questId)->IsAllowedInRaid(player->GetMap()->GetDifficultyID()))
            return false;
    return actor && actor->IsAlive() &&
        actor->HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) &&
        player->IsWithinDistInMap(actor, INTERACTION_DISTANCE) && player->InSamePhase(actor) &&
        player->IsWithinLOSInMap(actor);
}

inline void Consume(Creature& actor)
{
    actor.RemoveFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    actor.DespawnOrUnsummon(2000);
}
}

class condition_stormheim_assault_attempt : public ConditionScript
{
public:
    condition_stormheim_assault_attempt() : ConditionScript("condition_stormheim_assault_attempt") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto* object = source.mConditionTargets[0];
        return object && StormheimAssault::Active(object->ToPlayer(), condition->ConditionValue1);
    }
};

#endif
