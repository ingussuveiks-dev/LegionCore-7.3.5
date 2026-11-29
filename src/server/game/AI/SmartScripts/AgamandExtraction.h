#ifndef LEGION_AGAMAND_EXTRACTION_H
#define LEGION_AGAMAND_EXTRACTION_H

#include "Creature.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestObjectScope.h"

namespace AgamandExtraction
{
constexpr uint32 QuestId = 25006;
constexpr uint32 Malia = 39117;
constexpr uint64 MaliaSpawn = 135448;
constexpr uint32 Menu = 11156;
constexpr uint32 Spirit = 38980;
constexpr uint32 Shadow = 38981;

inline bool NeedsExtraction(Player const& player)
{
    return player.IsInWorld() && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE && !player.GetQuestObjectiveData(QuestId, Shadow);
}

inline Player* GetOwner(Creature const& actor)
{
    auto scope = actor.GetQuestObjectScope().lock();
    if (!scope || scope->Cancelled)
        return nullptr;

    Player* owner = ObjectAccessor::GetPlayer(actor, scope->Owner);
    return owner && owner->IsAlive() && NeedsExtraction(*owner) && actor.InSamePhase(owner) &&
        actor.IsWithinDistInMap(owner, 65.0f) ? owner : nullptr;
}

inline bool IsParticipant(Creature const& actor, Player const* candidate)
{
    Player* owner = GetOwner(actor);
    return owner && candidate && NeedsExtraction(*candidate) && actor.IsInMap(candidate) && actor.InSamePhase(candidate) &&
        actor.IsInPersonnalVisibilityList(candidate->GetGUID()) &&
        (candidate == owner || (owner->GetGroup() && candidate->GetGroup() == owner->GetGroup()));
}
}

#endif
