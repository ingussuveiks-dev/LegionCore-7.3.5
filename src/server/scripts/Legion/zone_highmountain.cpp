#include <unordered_set>

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "AreaTriggerAI.h"
#include "CombatAI.h"
#include "Containers.h"
#include "QuestData.h"
#include "GameTime.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "rockaway_coast.h"
#include "highmountain_hunting.h"

enum eSpells
{
    // flotsam
    SPELL_STALKER           = 220277,
    SPELL_BREAKSAM          = 223317,
    SPELL_YAKSAM            = 223373,
    SPELL_GETSAM            = 220340,
    SPELL_JETSAM            = 220295,
    SPELL_REGEN             = 223304,

    // drugon
    SPELL_ICE_HURL              = 219803,
    SPELL_SNOW_CRASH            = 219493,
    SPELL_AVALANCHE             = 219542,
    SPELL_SNOW_PLOW             = 219601,
    SPELL_SNOW_PLOW_AURA        = 219602,
    SPELL_SNOW_PLOW_STUN        = 219610,
    // add
    SPELL_AVALANCHE_1           = 219687, // point
    SPELL_AVALANCHE_2           = 219689, // target
};

// 99929
class boss_flotsam : public CreatureScript
{
public:
    boss_flotsam() : CreatureScript("boss_flotsam") {}

    struct boss_flotsamAI : public ScriptedAI
    {
        boss_flotsamAI(Creature* creature) : ScriptedAI(creature), summons(me) {}

        EventMap events;
        SummonList summons;

        void Reset() override
        {
            events.Reset();
            me->SetMaxPower(POWER_MANA, 100);
            me->SetPower(POWER_MANA, 0);
            summons.DespawnAll();
            me->RemoveAura(SPELL_REGEN);
        }

        void EnterCombat(Unit* unit) override
        {
            events.RescheduleEvent(EVENT_1, urand(8000, 9000)); //триггер на рандома SPELL_STALKER линк SPELL_JETSAM
            events.RescheduleEvent(EVENT_2, urand (16000, 19000)); // SPELL_BREAKSAM
            events.RescheduleEvent(EVENT_3, 40000); //SPELL_YAKSAM
            events.RescheduleEvent(EVENT_4, 1000); //проверка маны. Если 100 - каст SPELL_GETSAM
            me->SetPower(POWER_MANA, 0);
            DoCast(SPELL_REGEN);
        }

        void JustDied(Unit* who) override
        {
            Talk(1);
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);
            DoZoneInCombat(summon, 150.0f);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        if (auto target = SelectTarget(SELECT_TARGET_RANDOM, 0, 40.0f, true))
                            DoCast(target, SPELL_STALKER, true);
                        events.RescheduleEvent(EVENT_1, urand(8000, 9000)); //триггер на рандома SPELL_STALKER ЛИНК SPELL_JETSAM
                        break;
                    case EVENT_2:
                        DoCast(SPELL_BREAKSAM);
                        events.RescheduleEvent(EVENT_2, urand (16000, 19000)); // SPELL_BREAKSAM
                        break;
                    case EVENT_3:
                        DoCast(SPELL_YAKSAM);
                        Talk(0);
                        events.RescheduleEvent(EVENT_3, 40000); //SPELL_YAKSAM
                        events.RescheduleEvent(EVENT_5, 6000); // adds
                        break;
                    case EVENT_4:
                        if (me->GetPower(POWER_MANA) == 100) //не понятно, когда и как копится энергия и почему стоит МАНАкост. (снифы нужны каста)
                            DoCast(SPELL_GETSAM);
                        events.RescheduleEvent(EVENT_4, 1000);
                        break;
                    case EVENT_5:
                        DoCast(223391);
                        DoCast(223403);
                        DoCast(223404);
                        break;
                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new boss_flotsamAI(creature);
    }
};

// 110772
class npc_jetsam_stalker : public CreatureScript
{
public:
    npc_jetsam_stalker() : CreatureScript("npc_jetsam_stalker") {}

    struct npc_jetsam_stalkerAI : public ScriptedAI
    {
        npc_jetsam_stalkerAI(Creature* creature) : ScriptedAI(creature)
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL);
            me->SetReactState(REACT_PASSIVE);
           // me->ApplySpellImmune(220354, IMMUNITY_DAMAGE, 0, true);
           first = false;
        }

        bool first;

        void IsSummonedBy(Unit* summoner) override
        {
            summoner->CastSpell(me, SPELL_JETSAM);
        }

        void SpellHit(Unit* /*caster */, SpellInfo const* spell) override
        {
            if (spell->Id == 220340 && !first)
            {
                first = true;
                DoCast(220367);
                me->DespawnOrUnsummon(100);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_jetsam_stalkerAI(creature);
    }
};

// 110378
class boss_drugon_the_frostblood : public CreatureScript
{
public:
    boss_drugon_the_frostblood() : CreatureScript("boss_drugon_the_frostblood") {}

    struct boss_drugon_the_frostbloodAI : public ScriptedAI
    {
        boss_drugon_the_frostbloodAI(Creature* creature) : ScriptedAI(creature), summons(me), timer_phase(0), inphase(false)
        {
        }

        EventMap events;
        SummonList summons;
        uint32 timer_phase;
        bool inphase;

        void Reset() override
        {
            events.Reset();
            me->RemoveAllAreaObjects();
            summons.DespawnAll();
            timer_phase = 3000;
            inphase = false;
        }

        void EnterCombat(Unit* unit) override
        {
            events.RescheduleEvent(EVENT_1, 6000);
            events.RescheduleEvent(EVENT_2, 11000);
            events.RescheduleEvent(EVENT_3, 20000);
            events.RescheduleEvent(EVENT_4, 33000);
        }

        void JustDied(Unit* who) override
        {
            summons.DespawnAll();
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);
            if (summon->GetEntry() == 110452)
            {
                for (uint8 i = 0; i < urand(3,5); ++i)
                    summon->CastSpell(summon, SPELL_AVALANCHE_1);

                std::list<Player*> targets;
                targets.clear();
                GetPlayerListInGrid(targets, summon, 30.0f);
                if (!targets.empty())
                    for (std::list<Player*>::iterator itr = targets.begin(); itr != targets.end(); ++itr)
                    {
                        if (urand(0, 1) == 1)
                            summon->CastSpell((*itr), SPELL_AVALANCHE_2);
                    }

            }
        }

        void SpellHitTarget(Unit* target, SpellInfo const* spell) override
        {
            if (spell->Id == SPELL_SNOW_PLOW)
            {
                me->StopAttack();
                AttackStart(target);
                inphase = true;
            }
            if (spell->Id == SPELL_SNOW_CRASH)
                target->CastSpell(target, 219497, true);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            if (inphase)
            {
                if (timer_phase <= diff)
                {
                    if (me->HasAura(SPELL_SNOW_PLOW_AURA))
                    {
                        if (auto target = me->getVictim())
                        {
                            if (me->IsWithinMeleeRange(target, me->GetAttackDist()))
                            {
                                me->RemoveAura(SPELL_SNOW_PLOW_AURA);
                                me->CastSpell(target, SPELL_SNOW_PLOW_STUN);
                                me->SetReactState(REACT_AGGRESSIVE);
                                Talk(1);
                                inphase = false;
                            }
                        }
                        else
                        {
                            me->RemoveAura(SPELL_SNOW_PLOW_AURA);
                            me->SetReactState(REACT_AGGRESSIVE);
                        }
                    }
                    else
                    {
                        inphase = false;
                        me->SetReactState(REACT_AGGRESSIVE);
                    }
                    timer_phase = 1000;
                }
                else
                    timer_phase -= diff;

                return;
            }

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(SPELL_ICE_HURL);
                        events.RescheduleEvent(EVENT_1, 10000);
                        break;
                    case EVENT_2:
                        DoCast(SPELL_SNOW_CRASH);
                        events.RescheduleEvent(EVENT_2, 11000);
                        break;
                    case EVENT_3:
                        if (auto target = SelectTarget(SELECT_TARGET_RANDOM, 0, 70.0f, true))
                            me->CastSpell(target, SPELL_AVALANCHE);
                        events.RescheduleEvent(EVENT_3, 20000);
                        break;
                    case EVENT_4:
                        if (auto target = SelectTarget(SELECT_TARGET_RANDOM, 0, 70.0f, true))
                            me->CastSpell(target, SPELL_SNOW_PLOW);
                        Talk(0);
                        inphase = true;
                        timer_phase = 3000;
                        events.RescheduleEvent(EVENT_4, 34000);
                        break;

                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new boss_drugon_the_frostbloodAI(creature);
    }
};

// 192179..192183 share area-trigger templates with older Brilliant Edge spells.
// Restrict the added damage action to High Crawliac's native cyclone family.
struct at_highmountain_shredding_cyclone : AreaTriggerAI
{
    explicit at_highmountain_shredding_cyclone(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    bool IsCyclone() const
    {
        return at->GetSpellId() >= 192179 && at->GetSpellId() <= 192183;
    }

    bool IsValidTarget(Unit* caster, Unit* target, AreaTriggerActionMoment /*moment*/) override
    {
        return IsCyclone() && caster && caster->GetEntry() == 95153 &&
            caster->IsAlive() && caster->isInCombat() && target && target->IsAlive() &&
            caster->IsValidAttackTarget(target);
    }

    void OnUpdate(uint32 /*diff*/) override
    {
        if (!IsCyclone())
            return;

        Unit* caster = at->GetCaster();
        if (!caster || (caster->GetEntry() == 95153 && (!caster->IsAlive() || !caster->isInCombat())))
            at->Despawn();
    }
};

namespace
{
constexpr uint32 LeystoneRumbler = 103604, RumblerShard = 109132;
constexpr uint32 SummonRumblerShard = 216987, RumblerShardEruption = 216990;

bool IsFightingLeystoneRumbler(Unit const* unit)
{
    return unit && unit->GetEntry() == LeystoneRumbler && unit->GetMapId() == 1220 && unit->GetAreaId() == 8050 &&
        unit->IsInWorld() && unit->IsAlive() && unit->isInCombat();
}

Unit* GetRumblerShardOwner(Unit* unit)
{
    if (!unit || unit->GetEntry() != RumblerShard || unit->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonRumblerShard)
        return nullptr;
    auto* summon = unit->ToTempSummon();
    return summon ? summon->GetSummoner() : nullptr;
}

bool IsRumblerShardTarget(Unit* owner, WorldObject* object)
{
    auto* player = object ? object->ToPlayer() : nullptr;
    return player && player->IsAlive() && owner->IsValidAttackTarget(player) && owner->InSamePhase(player);
}
}

struct npc_highmountain_leystone_rumbler : AggressorAI
{
    explicit npc_highmountain_leystone_rumbler(Creature* creature) : AggressorAI(creature), _shards(creature) { }

    void Reset() override
    {
        AggressorAI::Reset();
        _shards.DespawnAll();
    }

    void JustSummoned(Creature* crystal) override
    {
        AggressorAI::JustSummoned(crystal);
        if (GetRumblerShardOwner(crystal) != me)
            return;

        _shards.Summon(crystal);
        crystal->SetReactState(REACT_PASSIVE);
        crystal->AddDelayedEvent(3000, [crystal]
        {
            auto* owner = GetRumblerShardOwner(crystal);
            if (IsFightingLeystoneRumbler(owner) && crystal->IsInWorld() && crystal->InSamePhase(owner))
                crystal->CastSpell(crystal, RumblerShardEruption, true);
        });
        crystal->AddDelayedEvent(3500, [crystal] { crystal->DespawnOrUnsummon(); });
    }

    void SummonedCreatureDespawn(Creature* crystal) override { _shards.Despawn(crystal); }

private:
    SummonList _shards;
};

class spell_highmountain_rumbler_crystal_shards : public SpellScript
{
    PrepareSpellScript(spell_highmountain_rumbler_crystal_shards);

    bool Load() override { return IsFightingLeystoneRumbler(GetCaster()); }

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        auto* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target) { return !IsRumblerShardTarget(caster, target); });
        Trinity::Containers::RandomResizeList(targets, 3);
    }

    void SummonShard(SpellEffIndex /*effect*/)
    {
        auto* caster = GetCaster();
        auto* target = GetHitUnit();
        if (IsFightingLeystoneRumbler(caster) && IsRumblerShardTarget(caster, target))
            caster->CastSpell(target, SummonRumblerShard, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_highmountain_rumbler_crystal_shards::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_highmountain_rumbler_crystal_shards::SummonShard, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_highmountain_rumbler_shard_eruption : public SpellScript
{
    PrepareSpellScript(spell_highmountain_rumbler_shard_eruption);

    bool Load() override { return IsFightingLeystoneRumbler(GetRumblerShardOwner(GetCaster())); }

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        auto* owner = GetRumblerShardOwner(GetCaster());
        if (!IsFightingLeystoneRumbler(owner))
        {
            targets.clear();
            return;
        }
        targets.remove_if([owner](WorldObject* target) { return !IsRumblerShardTarget(owner, target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_highmountain_rumbler_shard_eruption::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

void AddSC_highmountain_rumbler()
{
    RegisterCreatureAI(npc_highmountain_leystone_rumbler);
    RegisterSpellScript(spell_highmountain_rumbler_crystal_shards);
    RegisterSpellScript(spell_highmountain_rumbler_shard_eruption);
}

class scene_highmountain_spearfishing : public SceneTriggerScript
{
public:
    scene_highmountain_spearfishing() : SceneTriggerScript("scene_highmountain_spearfishing") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        constexpr uint32 Quest = QUEST_MIGRATING_HIGHMOUNTAIN_SALMON, Spearfishing = 205405, SpearfishingCredit = 205401;
        if (scene->MiscValue != 1217 || scene->SceneScriptPackageID != 1576)
            return false;

        if (event != "credit" || !player->IsAlive() || player->IsSpectator() || player->GetMapId() != 1220 ||
            player->GetAreaId() != 7732 || !player->HasAura(Spearfishing) || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE ||
            player->FindQuestSlot(Quest) >= MAX_QUEST_LOG_SIZE || player->HasSpellCooldown(SpearfishingCredit))
            return true;

        if (auto const* quest = sQuestDataStore->GetQuestTemplate(Quest); quest && player->CanRewardWorldQuest(quest))
        {
            // The scene reports the same event for every fish. Keep the
            // native sequence of separate catches and discard burst repeats.
            player->AddSpellCooldown(SpearfishingCredit, 0, getPreciseTime() + 0.1);
            player->CastSpell(player, SpearfishingCredit, true);
        }
        return true;
    }
};

void AddSC_highmountain_spearfishing()
{
    new scene_highmountain_spearfishing();
}

void AddSC_highmountain()
{
    RegisterCreatureAI(npc_highmountain_addie_hunt);
    RegisterAuraScript(aura_highmountain_addie_hunt);
    RegisterSpellScript(spell_highmountain_hunting_skill);
    RegisterCreatureAI(npc_rockaway_vision);
    RegisterCreatureAI(npc_rockaway_ritualist);
    RegisterCreatureAI(npc_rockaway_tentacle);
    RegisterCreatureAI(npc_rockaway_slime);
    RegisterSpellScript(spell_rockaway_channel);
    RegisterAuraScript(spell_rockaway_taint);
    new boss_flotsam();
    new npc_jetsam_stalker();
    new boss_drugon_the_frostblood();
    RegisterAreaTriggerAI(at_highmountain_shredding_cyclone);
    AddSC_highmountain_rumbler();
    AddSC_highmountain_spearfishing();
}
