#include "Creature.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 QuestId = 30968, Sha = 62541, Taoshi = 62802;
constexpr uint64 ShaSpawn = 256928, ReturnSpawn = 202612184;

bool IsEncounterTaoshi(Creature const& creature)
{
    auto const* summon = creature.ToTempSummon();
    return summon && summon->GetSummonerGUID() == ObjectGuid::Create<HighGuid::Creature>(870, Sha, ShaSpawn);
}

struct npc_townlong_sha_reward_taoshi : ScriptedAI
{
    explicit npc_townlong_sha_reward_taoshi(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        bool const recovery = me->GetDBTableGUIDLow() == ReturnSpawn;
        if (!recovery && !IsEncounterTaoshi(*me))
            return true;

        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!player || (!player->GetQuestRewardStatus(QuestId) &&
            (player->GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE || player->GetQuestObjectiveData(QuestId, Sha) != 1)))
            return false;

        if (!recovery)
            return true;

        // The death scene's Taoshi has priority while she is still available.
        std::list<Creature*> copies;
        me->GetCreatureListWithEntryInGrid(copies, Taoshi, 8.f);
        return std::none_of(copies.begin(), copies.end(), [player](Creature const* candidate)
        {
            return candidate->IsAlive() && !candidate->IsDespawn() && player->InSamePhase(candidate) && IsEncounterTaoshi(*candidate);
        });
    }
};
}

void AddSC_townlong_sha_of_hatred()
{
    RegisterCreatureAI(npc_townlong_sha_reward_taoshi);
}
