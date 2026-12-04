#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "GameObjectAI.h"
#include "DB2Stores.h"

namespace
{
constexpr uint32 InfrastructureImprovements = 38599;
constexpr uint32 TelemetryBeacon = 241443;
constexpr uint32 PlaceTelemetryBeacon = 183320;
constexpr uint32 TanaanJungleMap = 1464;
constexpr uint32 TanaanJungleZone = 6723;
constexpr uint64 FirstTelemetryBeaconSpawn = 910956;
constexpr uint32 TelemetryBeaconCount = 5;
constexpr uint32 PressingTheAttackAlliance = 39574;
constexpr uint32 PressingTheAttackHorde = 39526;
constexpr uint32 BonusObjectiveAreaComplete = 96044;
constexpr std::array<uint32, 7> TanaanAssaultAreas{4232, 4237, 4244, 4252, 4253, 4283, 4295};

class tanaan_assault_daily : public PlayerScript
{
public:
    tanaan_assault_daily() : PlayerScript("tanaan_assault_daily") { }

    void OnQuestReward(Player* player, Quest const* task) override
    {
        if (task->Type != QUEST_TYPE_TASK || task->QuestSortID != -403 || player->GetMapId() != TanaanJungleMap ||
            !player->SatisfyQuestRace(task, false))
            return;

        auto const site = std::find(TanaanAssaultAreas.begin(), TanaanAssaultAreas.end(), task->AreaGroupID);
        if (site == TanaanAssaultAreas.end())
            return;

        uint32 const quest = player->GetTeam() == ALLIANCE ? PressingTheAttackAlliance : PressingTheAttackHorde;
        auto progress = player->getQuestStatus(quest);
        if (!progress || progress->Status != QUEST_STATUS_INCOMPLETE || !player->IsActiveQuest(quest))
            return;

        uint32 zone, area;
        player->GetZoneAndAreaId(zone, area);
        auto const areas = sDB2Manager.GetAreasForGroup(*site);
        if (zone != TanaanJungleZone || std::find(areas.begin(), areas.end(), area) == areas.end())
            return;

        // The chapter, assault and bonus-task variants share the same physical site.
        uint32 const bit = 1u << (site - TanaanAssaultAreas.begin());
        if (progress->SavedScriptData & bit)
            return;

        int32 const count = player->GetQuestObjectiveData(quest, BonusObjectiveAreaComplete);
        progress->SavedScriptData |= bit;
        player->KilledMonsterCredit(BonusObjectiveAreaComplete);
        if (player->GetQuestObjectiveData(quest, BonusObjectiveAreaComplete) == count && player->getQuestStatus(quest) == progress)
            progress->SavedScriptData &= ~bit;
    }
};

struct go_tanaan_telemetry_beacon : GameObjectAI
{
    explicit go_tanaan_telemetry_beacon(GameObject* beacon) : GameObjectAI(beacon) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        auto player = seer ? seer->ToPlayer() : nullptr;
        return PositionBit() && player && player->GetTeam() == HORDE &&
            player->GetQuestStatus(InfrastructureImprovements) == QUEST_STATUS_INCOMPLETE;
    }

    bool GossipUse(Player* player) override
    {
        uint32 const bit = PositionBit();
        if (!bit || !player || player->GetTeam() != HORDE || !player->IsAlive() || player->IsSpectator() ||
            player->HasPendingTeleport() || !go->isSpawned() || !player->canSeeOrDetect(go) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !go->IsWithinLOSInMap(player))
            return true;

        auto progress = player->getQuestStatus(InfrastructureImprovements);
        if (!progress || progress->Status != QUEST_STATUS_INCOMPLETE || (progress->SavedScriptData & bit))
            return true;

        // The native goober casts this spell for the placing animation and companion creature credit.
        // The five physical beacons are counted separately in the accepted quest's saved progress.
        if (go->CastSpell(player, PlaceTelemetryBeacon) != SPELL_CAST_OK)
            return true;

        uint32 const previous = progress->SavedScriptData;
        int32 const count = player->GetQuestObjectiveData(InfrastructureImprovements, TelemetryBeacon);
        progress->SavedScriptData |= bit;
        player->KillCreditGO(TelemetryBeacon, go->GetGUID());
        if (player->GetQuestObjectiveData(InfrastructureImprovements, TelemetryBeacon) == count &&
            player->getQuestStatus(InfrastructureImprovements) == progress)
            progress->SavedScriptData = previous;

        return true;
    }

private:
    uint32 PositionBit() const
    {
        uint64 const spawn = go->GetDBTableGUIDLow();
        if (go->GetMapId() != TanaanJungleMap || go->GetEntry() != TelemetryBeacon ||
            spawn < FirstTelemetryBeaconSpawn || spawn >= FirstTelemetryBeaconSpawn + TelemetryBeaconCount)
            return 0;
        return 1u << (spawn - FirstTelemetryBeaconSpawn);
    }
};
}

enum eSpells
{
    // kazzak
    SPELL_MARK_OF_KAZZAR        = 187667, // 10
    SPELL_FEL_BREATH            = 187664, // 23
    SPELL_SUPREME_DOOM          = 187466, // 52 + trigger 187471
    SPELL_SUPREME_DOOM_TRIGGER  = 187471,
    SPELL_TWISTED_REFLECTION    = 187702, // 33% 66%
};

// 94015
class boss_kazzak_legion : public CreatureScript
{
public:
    boss_kazzak_legion() : CreatureScript("boss_kazzak_legion") { }

    struct boss_kazzak_legionAI : public ScriptedAI
    {
        boss_kazzak_legionAI(Creature* creature) : ScriptedAI(creature), summons(me) {}

        EventMap events;
        SummonList summons;
        uint32 healthPct;

        void Reset()
        {
            events.Reset();
            summons.DespawnAll();
            healthPct = 66;
        }

        void EnterCombat(Unit* unit)
        {
            events.RescheduleEvent(EVENT_1, 10000);
            events.RescheduleEvent(EVENT_2, 23000);
            events.RescheduleEvent(EVENT_3, 52000);
        }

        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);
            DoZoneInCombat(summon, 150.0f);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType dmgType)
        {
            if (me->HealthBelowPct(healthPct))
            {
                healthPct -= 33;
                events.RescheduleEvent(EVENT_4, 10);
            }
        }

        void UpdateAI(uint32 diff)
        {
            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
				switch (eventId)
				{
                    case EVENT_1:
                        DoCast(SPELL_MARK_OF_KAZZAR);
                        events.RescheduleEvent(EVENT_1, 10000);
                        break;
                    case EVENT_2:
                        DoCast(SPELL_FEL_BREATH);
                        events.RescheduleEvent(EVENT_2, 23000);
                        break;
                    case EVENT_3:
                        DoCast(SPELL_SUPREME_DOOM);
                        events.RescheduleEvent(EVENT_3, 52000);
                        break;
                    case EVENT_4:
                        DoCast(SPELL_TWISTED_REFLECTION);
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_kazzak_legionAI(creature);
    }
};

// 94712
class npc_twisted_reflection : public CreatureScript
{
public:
    npc_twisted_reflection() : CreatureScript("npc_twisted_reflection") { }

    struct npc_twisted_reflectionAI : public ScriptedAI
    {
        npc_twisted_reflectionAI(Creature* creature) : ScriptedAI(creature)
        {
            moveComplete = true;
        }

        bool moveComplete;
        uint32 moveTimer;
		ObjectGuid targetMove;


        void EnterCombat(Unit* unit)
        {
        }

        void IsSummonedBy(Unit* targ)
        {
            if (Creature* owner = me->FindNearestCreature(94015, 100.0f, true))
            {
                owner->AI()->JustSummoned(me); // hack
                me->AddAura(187709, me);
                targetMove = owner->GetGUID();
                me->SetReactState(REACT_PASSIVE);
                me->GetMotionMaster()->MoveFollow(owner, 0, 0);
                moveTimer = 2000;
                moveComplete = false;
            }
            else
                me->DespawnOrUnsummon();
        }


        void UpdateAI(uint32 diff)
        {
            if (!moveComplete)
            {
                if (moveTimer <= diff)
                {
                    Unit* target = Unit::GetUnit(*me, targetMove);
                    if (!target)
                    {
                        me->DespawnOrUnsummon();
                        return;
                    }

                    if (me->GetDistance(target) < 1.0f)
                    {
                        moveComplete = true;
                        target->CastSpell(target, 187711);
                        me->DespawnOrUnsummon();
                    }
                    moveTimer = 1000;
                }
                else
                    moveTimer -= diff;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_twisted_reflectionAI(creature);
    }
};

// 187668
class spell_mark_of_kazzak_legion : public SpellScriptLoader
{
    public:
        spell_mark_of_kazzak_legion() : SpellScriptLoader("spell_mark_of_kazzak_legion") { }

        class spell_mark_of_kazzak_legion_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_mark_of_kazzak_legion_AuraScript);

            void OnProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
            {
                Unit* caster = GetCaster();
                if(!caster)
                    return;

                if (Player* _player = caster->ToPlayer())
                {
                    float damage = int32(eventInfo.GetDamageInfo()->GetDamage());

                    if (damage)
                        _player->CastCustomSpell(_player, 187671, &damage, NULL, NULL, false);
                }
            }

            void Register() override
            {
                OnEffectProc += AuraEffectProcFn(spell_mark_of_kazzak_legion_AuraScript::OnProc, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_mark_of_kazzak_legion_AuraScript();
        }
};

// 187471
class spell_mark_of_kazzak_legion_trigger : public SpellScriptLoader
{
    public:
        spell_mark_of_kazzak_legion_trigger() : SpellScriptLoader("spell_mark_of_kazzak_legion_trigger") { }

        class spell_mark_of_kazzak_legion_trigger_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_mark_of_kazzak_legion_trigger_AuraScript);

            void OnTick(AuraEffect const* aurEff)
            {
                PreventDefaultAction();

                if (Unit* target = GetTarget())
                {
                    if (target->GetHealthPct() < 50)
                        target->CastSpell(target, 187632);
                }
            }

            void Register() override
            {
                OnEffectPeriodic += AuraEffectPeriodicFn(spell_mark_of_kazzak_legion_trigger_AuraScript::OnTick, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_mark_of_kazzak_legion_trigger_AuraScript();
        }
};

// 187466
class spell_supreme_doom : public SpellScriptLoader
{
    public:
        spell_supreme_doom() : SpellScriptLoader("spell_supreme_doom") { }

        class spell_supreme_doom_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_supreme_doom_SpellScript);

            void FilterTargets(std::list<WorldObject*>& targets)
            {
                if (!targets.empty())
                {
                    if (targets.size() >= 4)
                        Trinity::Containers::RandomResizeList(targets, targets.size()/ 4);
                    else
                        Trinity::Containers::RandomResizeList(targets, 1);
                }
            }

            void HandleScriptEffect(SpellEffIndex effIndex)
            {
                if (Unit* caster = GetCaster())
                {
                    if (Unit* target = GetHitUnit())
                    {
                        float damage = target->GetHealth() - 1;
                        caster->CastCustomSpell(target, SPELL_SUPREME_DOOM_TRIGGER, &damage, NULL, NULL, false);
                    }
                }
            }

            void Register()
            {
                OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_supreme_doom_SpellScript::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
                OnEffectHitTarget += SpellEffectFn(spell_supreme_doom_SpellScript::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_supreme_doom_SpellScript();
        }
};

void AddSC_wod_tanaan_jungle()
{
    RegisterGameObjectAI(go_tanaan_telemetry_beacon);
    new tanaan_assault_daily();
    new boss_kazzak_legion();
    new npc_twisted_reflection();
    new spell_mark_of_kazzak_legion();
    new spell_mark_of_kazzak_legion_trigger();
    new spell_supreme_doom();
}
