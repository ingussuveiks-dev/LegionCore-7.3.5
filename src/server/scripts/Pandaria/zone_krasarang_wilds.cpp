#include "ScriptedEscortAI.h"
#include "DominationPointSiege.h"
#include "Item.h"
#include "Map.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <mutex>

enum eArnessSpells
{
    SPELL_GRAPPLING_HOOK    = 125623,
    SPELL_VANISH            = 125632,
    SPELL_VICIOUS_REND        = 125624,
};

enum eArnessEvents
{
    EVENT_GRAPPLING_HOOK        = 1,
    EVENT_VANISH                = 2,
    EVENT_VICIOUS_REND            = 3,
};

class mob_arness_the_scale : public CreatureScript
{
    public:
        mob_arness_the_scale() : CreatureScript("mob_arness_the_scale")
        { 
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new mob_arness_the_scaleAI(creature);
        }

        struct mob_arness_the_scaleAI : public ScriptedAI
        {
            mob_arness_the_scaleAI(Creature* creature) : ScriptedAI(creature)
            {
            }

            EventMap events;

            void Reset()
            {
                events.Reset();
                
                events.RescheduleEvent(EVENT_GRAPPLING_HOOK,  40000);
                events.RescheduleEvent(EVENT_VANISH,            20000);
                events.RescheduleEvent(EVENT_VICIOUS_REND,    15000);
            }

            void JustDied(Unit* /*killer*/)
            {
            }

            void UpdateAI(uint32 diff)
            {
                if (!UpdateVictim())
                    return;
                
                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                events.Update(diff);
                

                if (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_GRAPPLING_HOOK:
                            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                                me->CastSpell(target, SPELL_GRAPPLING_HOOK, false);
                            events.RescheduleEvent(EVENT_GRAPPLING_HOOK,      10000);
                            break;
                        case EVENT_VANISH:
                            me->CastSpell(me, SPELL_VANISH, false);
                            events.RescheduleEvent(EVENT_VANISH, 20000);
                            break;
                        case EVENT_VICIOUS_REND:
                            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO))
                                me->CastSpell(target, SPELL_VICIOUS_REND, false);
                            events.RescheduleEvent(EVENT_VICIOUS_REND, 15000);
                            break;
                        default:
                            break;
                    }
                }

                DoMeleeAttackIfReady();
            }
        };
};

namespace
{
using namespace DominationPointSiege;

struct SiegePlayback
{
    Operation const* Action;
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
    uint64 Sequence;
    uint8 Events = 0;
    bool MinimumPlayback = false;
    bool CanCredit = false;
};

std::mutex SiegePlaybacksMutex;
std::unordered_map<ObjectGuid, SiegePlayback> SiegePlaybacks;
uint64 SiegeSequence = 0;

bool NeedsScout(Player const& player, Operation const& operation, float range)
{
    if (!player.IsAlive() || player.GetTeam() != ALLIANCE || player.GetMapId() != DominationPointSiege::Map || player.GetZoneId() != Zone ||
        player.GetQuestStatus(DominationPointSiege::Quest) != QUEST_STATUS_INCOMPLETE ||
        player.FindQuestSlot(DominationPointSiege::Quest) >= MAX_QUEST_LOG_SIZE ||
        player.GetQuestObjectiveData(DominationPointSiege::Quest, operation.Scout))
        return false;

    Creature* scout = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(DominationPointSiege::Map, operation.Scout, operation.Spawn));
    return scout && scout->IsAlive() && player.InSamePhase(scout) && player.IsWithinDistInMap(scout, range) && player.IsWithinLOSInMap(scout);
}

void EndSiegePlayback(Player& player)
{
    uint32 scene = 0;
    {
        std::lock_guard guard(SiegePlaybacksMutex);
        if (auto playback = SiegePlaybacks.find(player.GetGUID()); playback != SiegePlaybacks.end())
        {
            scene = playback->second.Action->Scene;
            SiegePlaybacks.erase(playback);
        }
    }
    if (scene)
        player.SendSpellScene(scene, nullptr, false, nullptr);
}

class npc_krasarang_siege_scout : public CreatureScript
{
public:
    npc_krasarang_siege_scout() : CreatureScript("npc_krasarang_siege_scout") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        void OnSpellClick(Unit* clicker) override
        {
            Player* player = clicker ? clicker->ToPlayer() : nullptr;
            auto operation = std::find_if(Operations.begin(), Operations.end(), [this](Operation const& action)
            {
                return action.Scout == me->GetEntry() && action.Spawn == me->GetDBTableGUIDLow();
            });
            if (!player || operation == Operations.end() || !NeedsScout(*player, *operation, INTERACTION_DISTANCE) ||
                !sSpellMgr->GetSpellScene(operation->Scene))
                return;

            {
                std::lock_guard guard(SiegePlaybacksMutex);
                auto previous = SiegePlaybacks.find(player->GetGUID());
                if (previous != SiegePlaybacks.end() && !previous->second.Receipt->load() && NeedsScout(*player, *previous->second.Action, 65.0f))
                    return;
            }
            EndSiegePlayback(*player);

            auto receipt = player->GetQuestCancellationReceipt(DominationPointSiege::Quest);
            if (!receipt || receipt->load())
                return;

            uint64 sequence;
            {
                std::lock_guard guard(SiegePlaybacksMutex);
                sequence = ++SiegeSequence;
                SiegePlaybacks.emplace(player->GetGUID(), SiegePlayback{&*operation, std::move(receipt), sequence});
            }
            Position pos = me->GetPosition();
            player->SendSpellScene(operation->Scene, nullptr, true, &pos);

            // Every original package plays the opening scout upload before the result.
            player->AddDelayedEvent(10000, [player, sequence]()
            {
                std::lock_guard guard(SiegePlaybacksMutex);
                if (auto active = SiegePlaybacks.find(player->GetGUID()); active != SiegePlaybacks.end() && active->second.Sequence == sequence)
                    active->second.MinimumPlayback = true;
            });
            player->AddDelayedEvent(120000, [player, sequence]()
            {
                {
                    std::lock_guard guard(SiegePlaybacksMutex);
                    auto active = SiegePlaybacks.find(player->GetGUID());
                    if (active == SiegePlaybacks.end() || active->second.Sequence != sequence)
                        return;
                }
                EndSiegePlayback(*player);
            });
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }
};

class scene_krasarang_siege_scout : public SceneTriggerScript
{
public:
    scene_krasarang_siege_scout() : SceneTriggerScript("scene_krasarang_siege_scout") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        static constexpr std::array<char const*, 2> Demolishers{"demolisher1 - destroy", "demolisher2 - destroy"};
        static constexpr std::array<char const*, 5> Wolves{"wolf1", "wolf2", "wolf3", "wolf4", "wolf5"};
        uint32 spell = 0;
        {
            std::lock_guard guard(SiegePlaybacksMutex);
            auto active = SiegePlaybacks.find(player->GetGUID());
            if (active == SiegePlaybacks.end())
                return true;
            SiegePlayback& playback = active->second;
            Operation const& operation = *playback.Action;
            if (operation.Scene != uint32(scene->MiscValue))
                return true;
            if (event == "cancel" || playback.Receipt->load() || !NeedsScout(*player, operation, 65.0f))
            {
                SiegePlaybacks.erase(active);
                return true;
            }

            if (event == "complete" && player->HasSceneStatus(operation.Scene, SCENE_COMPLETE))
            {
                if (!playback.MinimumPlayback || playback.Events != operation.Events || playback.CanCredit)
                {
                    SiegePlaybacks.erase(active);
                    return true;
                }
                playback.CanCredit = true;
                spell = operation.CreditSpell;
            }
            else if (playback.Events < operation.Events)
            {
                char const* expected = operation.Events == Demolishers.size() ? Demolishers[playback.Events] : Wolves[playback.Events];
                if (event == expected)
                    ++playback.Events;
            }
        }

        if (spell)
        {
            player->CastSpell(player, spell, true);
            player->RemoveAurasDueToSpell(spell);
            std::lock_guard guard(SiegePlaybacksMutex);
            SiegePlaybacks.erase(player->GetGUID());
        }
        return true;
    }
};

class spell_krasarang_siege_scout_credit : public SpellScript
{
    PrepareSpellScript(spell_krasarang_siege_scout_credit);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return SPELL_FAILED_BAD_TARGETS;

        std::lock_guard guard(SiegePlaybacksMutex);
        auto active = SiegePlaybacks.find(player->GetGUID());
        return active != SiegePlaybacks.end() && active->second.CanCredit && !active->second.Receipt->load() &&
            active->second.Action->CreditSpell == GetSpellInfo()->Id && NeedsScout(*player, *active->second.Action, 65.0f) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    // The completed original client package has already played for this attempt.
    void SkipReplay(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krasarang_siege_scout_credit::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_krasarang_siege_scout_credit::SkipReplay, EFFECT_0, SPELL_EFFECT_ACTIVATE_SCENE3);
    }
};

class krasarang_siege_playback : public PlayerScript
{
public:
    krasarang_siege_playback() : PlayerScript("krasarang_siege_playback") { }

    void OnMapChanged(Player* player) override { EndSiegePlayback(*player); }
    void OnLogout(Player* player) override { EndSiegePlayback(*player); }
};

class spell_krasarang_bug_off_sprayer : public SpellScript
{
    PrepareSpellScript(spell_krasarang_bug_off_sprayer);

    static constexpr uint32 Quest = 32236;
    static constexpr uint32 Sprayer = 93026;
    static constexpr uint32 Dig = 6371;
    static constexpr uint32 Spider = 67759;
    static constexpr uint32 SprayCredit = 67641;
    static constexpr uint32 Shard = 68653;
    static constexpr uint32 SummonShard = 135226;
    static constexpr std::size_t ShardCount = 3;

    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({SummonShard}); }

    SpellCastResult CheckCast()
    {
        Player const* player = GetCaster()->ToPlayer();
        Item const* item = GetCastItem();
        if (!player || !item || item->GetEntry() != Sprayer || item->GetOwnerGUID() != player->GetGUID() ||
            !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() || player->GetTeam() != HORDE ||
            player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || player->FindQuestSlot(Quest) >= MAX_QUEST_LOG_SIZE)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        if (player->GetMapId() != 870 || player->GetAreaId() != Dig)
            return SPELL_FAILED_NOT_HERE;
        return SPELL_CAST_OK;
    }

    void Spray(SpellEffIndex)
    {
        if (CheckCast() != SPELL_CAST_OK)
            return;

        auto* player = GetCaster()->ToPlayer();
        auto* spider = GetHitCreature();
        if (!spider || spider->GetEntry() != Spider || spider->GetAreaId() != Dig || !spider->GetDBTableGUIDLow() ||
            !spider->IsAlive() || spider->IsDespawn() || !player->canSeeOrDetect(spider) ||
            !player->IsWithinLOSInMap(spider) || !player->IsWithinDistInMap(spider, GetSpellInfo()->GetMaxRange()))
            return;

        GuidList const previous = *spider->GetSummonList(Shard);
        for (std::size_t slot = 0; slot < ShardCount; ++slot)
            spider->CastSpell(spider->GetPosition(), SummonShard, true);

        std::vector<TempSummon*> shards;
        for (ObjectGuid const& guid : *spider->GetSummonList(Shard))
            if (std::find(previous.begin(), previous.end(), guid) == previous.end())
                if (auto* creature = spider->GetMap()->GetCreature(guid); creature && creature->IsAlive() && creature->IsInWorld())
                    if (auto* shard = creature->ToTempSummon(); shard && shard->GetSummonerGUID() == spider->GetGUID())
                        shards.push_back(shard);

        if (shards.size() != ShardCount)
        {
            for (auto* shard : shards)
                shard->DespawnOrUnsummon();
            TC_LOG_ERROR("scripts", "Bug Off: spell %u published %zu of %zu Shale Shards for spider %u",
                SummonShard, shards.size(), ShardCount, spider->GetDBTableGUIDLow());
            return;
        }

        for (auto* shard : shards)
            if (shard->AI())
                shard->AI()->AttackStart(player);

        // The visible spider is not the credit entry on the quest objective.
        player->KilledMonsterCredit(SprayCredit);
        spider->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krasarang_bug_off_sprayer::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_krasarang_bug_off_sprayer::Spray, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_krasarang_wilds()
{
    new mob_arness_the_scale();
    new npc_krasarang_siege_scout();
    new scene_krasarang_siege_scout();
    RegisterSpellScript(spell_krasarang_siege_scout_credit);
    RegisterSpellScript(spell_krasarang_bug_off_sprayer);
    new krasarang_siege_playback();
}
