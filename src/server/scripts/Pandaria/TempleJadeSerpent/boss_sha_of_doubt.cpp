/*==============
==============*/
#include "AreaTriggerAI.h"
#include "GameObject.h"
#include "HealingAmount.h"
#include "temple_of_jade_serpent.h"

enum eBosses
{
    BOSS_SHA_OF_DOUBT
};

enum eSpells
{
    SPELL_WITHER_WILL           = 106736,
    SPELL_TOUCH_OF_NOTHINGNESS  = 106113,
    SPELL_FIGMENT_OF_DOUBT      = 106937,
    SPELL_BOUNDS_OF_REALITY     = 131498,
    SPELL_BOUNDS_OF_REALITY_2   = 117665,
    SPELL_CHI_WAVE              = 132464,
    SPELL_CHI_WAVE_2            = 132466,
    
    SPELL_FIGMENT_OF_DOUBT_2    = 106935,
    SPELL_FIGMENT_OF_DOUBT_3    = 106936,
    SPELL_COPY_WEAPON           = 41054,
    SPELL_COPY_WEAPON_2         = 41055,
    SPELL_GROW                  = 104921,
    SPELL_DROWNED_STATE         = 117509,
    SPELL_DRAW_DOUBT            = 106290,
    SPELL_KNOCK_BACK_SELF       = 117525,
    SPELL_GATHERING_DOUBT       = 117570,
    SPELL_GATHERING_DOUBT_2     = 117571,
    SPELL_INVISIBILITY_DETECTION= 126839,
    SPELL_RELEASE_DOUBT         = 106112
};

enum eEvents
{
    EVENT_WITHER_WILL           = 1,
    EVENT_TOUCH_OF_NOTHINGNESS  = 2,
    EVENT_BOUNDS_OF_REALITY     = 3,

    EVENT_GATHERING_DOUBT       = 4,

    EVENT_SPELL_PHANTOM_STRIKE  = 5,
    EVENT_SPELL_ARMOR_BUFF      = 6,
    EVENT_SPELL_FURY            = 7,
    EVENT_SANCTUARY             = 8,
    EVENT_SIPHON_ESSENCE        = 9,
    EVENT_STUN                  = 10,
    EVENT_BLADE_SONG            = 11,
    EVENT_UNTAMED_FURY          = 12,
    EVENT_GLIMPSE_OF_MADNESS    = 13
};

enum eCreatures
{
    CREATURE_SHA_OF_DOUBT       = 56439
};

enum eTalks
{
    TALK_AGGRO,
    TALK_DEATH,
    TALK_FIGMENT_01,
    TALK_FIGMENT_02,
    TALK_RESET,
    TALK_SLAY_01,
    TALK_SLAY_02
};

struct boss_sha_of_doubt : public BossAI
{
    explicit boss_sha_of_doubt(Creature* creature) : BossAI(creature, BOSS_SHA_OF_DOUBT)
    {
        DoCast(SPELL_INVISIBILITY_DETECTION);
    }

    bool isAtBoundsOfReality;

    void Reset() override
    {
        _Reset();
        Talk(TALK_RESET);
        events.Reset();
    }

    void KilledUnit(Unit* u) override
    {
        if (!u && !u->IsPlayer())
            return;

        Talk(TALK_SLAY_01 + urand(0, 1));
    }

    void EnterEvadeMode() override
    {
        std::list<Creature*> creList;
        GetCreatureListWithEntryInGrid(creList, me, 56792, 100.0f);
        if (!creList.empty())
            for (auto& cre : creList)
                cre->DespawnOrUnsummon();

        ScriptedAI::EnterEvadeMode();
    }

    void JustDied(Unit* /*u*/) override
    {
        Talk(TALK_DEATH);
    }

    void EnterCombat(Unit* /*unit*/) override
    {
        Talk(TALK_AGGRO);
        events.RescheduleEvent(EVENT_WITHER_WILL, 5000);
        events.RescheduleEvent(EVENT_TOUCH_OF_NOTHINGNESS, 500);
        events.RescheduleEvent(EVENT_BOUNDS_OF_REALITY, 3000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
            case EVENT_WITHER_WILL:
                if (!me->HasAura(SPELL_BOUNDS_OF_REALITY_2))
                {
                    if (auto target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                    {
                        DoCast(target, SPELL_WITHER_WILL, false);
                        DoCast(target, SPELL_WITHER_WILL, false);
                    }
                }
                events.RescheduleEvent(EVENT_WITHER_WILL, 5000);
                break;
            case EVENT_TOUCH_OF_NOTHINGNESS:
                if (!me->HasAura(SPELL_BOUNDS_OF_REALITY_2))

                    if (auto target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                        DoCast(target, SPELL_TOUCH_OF_NOTHINGNESS, false);

                events.RescheduleEvent(EVENT_TOUCH_OF_NOTHINGNESS, 30000);
                break;
            case EVENT_BOUNDS_OF_REALITY:
                Talk(TALK_FIGMENT_01 + urand(0, 1));
                instance->SetData(8, 0);
                DoCast(SPELL_BOUNDS_OF_REALITY_2);
                instance->instance->ApplyOnEveryPlayer([&](Player* player)
                {
                    if (player->IsAlive())
                        player->CastSpell(player, SPELL_FIGMENT_OF_DOUBT_3, true);
                });

                events.RescheduleEvent(EVENT_BOUNDS_OF_REALITY, 60000);
            break;
            }
        }

        if (!me->HasAura(SPELL_BOUNDS_OF_REALITY_2))
            DoMeleeAttackIfReady();
    }
};

class mob_figment_of_doubt : public CreatureScript
{
    public:
        mob_figment_of_doubt() : CreatureScript("mob_figment_of_doubt") {}

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new mob_figment_of_doubt_AI(creature);
        }

        enum Classes
        {
            CLASS_DPS,
            CLASS_HEAL,
            CLASS_TANK,
        };

        struct mob_figment_of_doubt_AI : public ScriptedAI
        {
            explicit mob_figment_of_doubt_AI(Creature* creature) : ScriptedAI(creature)
            {
                me->CastSpell(me, SPELL_GROW, false);
                Classes cl = Classes(me->GetInstanceScript()->GetData(8));
                if (cl <= CLASS_TANK)
                    _class = cl;
                else
                    _class = CLASS_DPS;
            }

            EventMap events;
            Classes _class;

            void JustDied(Unit* /*killer*/) override
            {
                DoCast(SPELL_DROWNED_STATE);
                me->RemoveAura(SPELL_GATHERING_DOUBT);
                me->ForcedDespawn(5000);
                me->GetInstanceScript()->SetData(9, _class);
            }

            void IsSummonedBy(Unit* owner) override
            {
                DoCast(owner, SPELL_DRAW_DOUBT, false);
                AttackStart(owner);
                me->SetReactState(REACT_PASSIVE);
            }

            void EnterCombat(Unit* u) override
            {
                DoCast(SPELL_GATHERING_DOUBT);
                events.RescheduleEvent(EVENT_GATHERING_DOUBT, 1000);
                
                events.RescheduleEvent(EVENT_SIPHON_ESSENCE, 8000);
                switch (_class)
                {
                case CLASS_DPS:
                    events.RescheduleEvent(EVENT_SPELL_FURY, 5000);
                    events.RescheduleEvent(EVENT_BLADE_SONG, 13000);
                    events.RescheduleEvent(EVENT_GLIMPSE_OF_MADNESS, 8000);
                case CLASS_HEAL:
                    events.RescheduleEvent(EVENT_SPELL_PHANTOM_STRIKE, 20000);
                    events.RescheduleEvent(EVENT_STUN, 7000);
                case CLASS_TANK:
                    events.RescheduleEvent(EVENT_SPELL_ARMOR_BUFF, 10000);
                    events.RescheduleEvent(EVENT_SANCTUARY, 10000);
                    events.RescheduleEvent(EVENT_STUN, 7000);
                    break;
                }
            }

            void UpdateAI(uint32 diff) override
            {
                if (!UpdateVictim())
                    return;

                events.Update(diff);

                if (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                    case EVENT_GATHERING_DOUBT:
                        if (me->GetAuraCount(SPELL_GATHERING_DOUBT_2) == 30)
                        {
                            DoCast(SPELL_RELEASE_DOUBT);
                            me->RemoveAura(SPELL_GATHERING_DOUBT);
                            me->DealDamage(me, me->GetMaxHealth());
                            me->ForcedDespawn(5000);

                            if (ObjectGuid guid_sha_of_doubt = me->GetInstanceScript()->GetGuidData(CREATURE_SHA_OF_DOUBT))
                            {
                                if (auto creature = me->GetMap()->GetCreature(guid_sha_of_doubt))
                                {
                                    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(SPELL_RELEASE_DOUBT))
                                    {
                                        DoCast(creature, SPELL_CHI_WAVE, true);
                                        me->HealBySpell(creature, spellInfo, HealingAmount::Apply(creature->GetMaxHealth(), 0, 0.1f));
                                    }
                                }
                            }
                        }
                        else
                            events.RescheduleEvent(EVENT_GATHERING_DOUBT, 1000);
                        break;
                    case EVENT_SPELL_PHANTOM_STRIKE:
                        if (auto victim = me->getVictim())
                            DoCast(victim, 9806, false);

                        events.RescheduleEvent(EVENT_SPELL_PHANTOM_STRIKE, 20000);
                        break;
                    case EVENT_SPELL_ARMOR_BUFF:
                        DoCast(34199);
                        events.RescheduleEvent(EVENT_SPELL_ARMOR_BUFF, 10000);
                        break;
                    case EVENT_SPELL_FURY:
                        DoCast(15494);
                        events.RescheduleEvent(EVENT_SPELL_FURY, 5000);
                        break;
                    case EVENT_SANCTUARY:
                        DoCast(69207);
                        events.RescheduleEvent(EVENT_SANCTUARY, 10000);
                        break;
                    case EVENT_SIPHON_ESSENCE:
                        DoCast(40291);
                        events.RescheduleEvent(EVENT_SIPHON_ESSENCE, 8000);
                        break;
                    case EVENT_STUN:
                        if (auto victim = me->getVictim())
                            DoCast(victim, 23454, false);

                        events.RescheduleEvent(EVENT_STUN, 7000);
                        break;
                    case EVENT_BLADE_SONG:
                        DoCast(38282);
                        events.RescheduleEvent(EVENT_BLADE_SONG, 13000);
                        break;
                    case EVENT_UNTAMED_FURY:
                        DoCast(23719);
                        events.RescheduleEvent(EVENT_UNTAMED_FURY, 9000);
                        break;
                    case EVENT_GLIMPSE_OF_MADNESS:
                        if (auto victim = me->getVictim())
                            me->CastSpell(victim, 26108, false);

                        events.RescheduleEvent(EVENT_GLIMPSE_OF_MADNESS, 8000);
                        break;
                    }
                }
                DoMeleeAttackIfReady();
            }
        };
};

namespace
{
constexpr uint32 BadFeelingWorseResult = 33107;
constexpr uint32 GhostOfLinDaGu = 72726;
constexpr uint32 BoilingBroth = 145887;
constexpr uint32 Noodles = 145884;
constexpr uint32 DashOfSpice = 146918;
constexpr uint32 NoodleMissile = 147144;
constexpr uint32 SpiceMissile = 147146;
constexpr uint32 NoodleField = 147143;
constexpr uint32 SpiceField = 147152;
constexpr uint32 NoodleSlow = 145883;
constexpr uint32 SpiceBurn = 146919;

enum LinGhostEvent : uint32
{
    EventBroth = 1,
    EventNoodles,
    EventSpice
};

struct npc_jade_serpent_lin_da_gu : public ScriptedAI
{
    explicit npc_jade_serpent_lin_da_gu(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override { _events.Reset(); }

    void EnterCombat(Unit*) override
    {
        me->MonsterYell(75286, LANG_UNIVERSAL, ObjectGuid::Empty);
        _events.ScheduleEvent(EventBroth, urand(2000, 4000));
        _events.ScheduleEvent(EventNoodles, urand(5000, 8000));
        _events.ScheduleEvent(EventSpice, 10000);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim && victim->IsPlayer())
            me->MonsterYell(urand(75289, 75290), LANG_UNIVERSAL, ObjectGuid::Empty);
    }

    void EnterEvadeMode() override
    {
        // The scroll is reusable when the party loses the encounter.
        me->RemoveAllAreaObjects();
        me->DespawnOrUnsummon();
    }

    void JustDied(Unit*) override
    {
        me->MonsterYell(75291, LANG_UNIVERSAL, ObjectGuid::Empty);
        me->RemoveAllAreaObjects();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EventBroth:
                me->MonsterYell(75288, LANG_UNIVERSAL, ObjectGuid::Empty);
                DoCast(me, BoilingBroth);
                _events.ScheduleEvent(EventBroth, urand(15000, 25000));
                break;
            case EventNoodles:
                me->MonsterYell(75287, LANG_UNIVERSAL, ObjectGuid::Empty);
                DoCast(me, Noodles);
                _events.ScheduleEvent(EventNoodles, urand(12000, 15000));
                break;
            case EventSpice:
                DoCast(me, DashOfSpice);
                _events.ScheduleEvent(EventSpice, 22000);
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

class spell_jade_serpent_lin_terrace_missiles : public SpellScript
{
    PrepareSpellScript(spell_jade_serpent_lin_terrace_missiles);

    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({NoodleMissile, SpiceMissile}); }

    bool Load() override
    {
        return GetCaster()->GetEntry() == GhostOfLinDaGu && GetCaster()->GetMapId() == LinFamilyScrollQuest::MapId;
    }

    void LaunchMissiles()
    {
        Unit* caster = GetCaster();
        bool const noodles = GetSpellInfo()->Id == Noodles;
        uint32 const missile = noodles ? NoodleMissile : SpiceMissile;
        float const radius = noodles ? 15.f : 25.f;
        for (uint8 launched = 0, attempt = 0; launched < 3 && attempt < 12; ++attempt)
        {
            Position const landing = caster->GetRandomNearPosition(radius);
            if (std::abs(landing.GetPositionZ() - caster->GetPositionZ()) > 3.f ||
                !caster->IsWithinLOS(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ() + 1.f))
                continue;

            if (caster->CastSpell(landing, missile, true) == SPELL_CAST_OK)
                ++launched;
        }
    }

    void Register() override { AfterCast += SpellCastFn(spell_jade_serpent_lin_terrace_missiles::LaunchMissiles); }
};

struct at_jade_serpent_lin_terrace_field : public AreaTriggerAI
{
    explicit at_jade_serpent_lin_terrace_field(AreaTrigger* field) : AreaTriggerAI(field) { }

    void OnUnitEnter(Unit* target) override
    {
        Unit* ghost = GetGhost();
        if (uint32 const aura = GetFieldAura(); ghost && aura && target->IsPlayer() && target->IsAlive() &&
            ghost->IsValidAttackTarget(target))
            ghost->CastSpell(target, aura, true);
    }

    void OnUnitExit(Unit* target) override
    {
        Unit* ghost = GetGhost();
        uint32 const aura = GetFieldAura();
        if (!ghost || !aura || !target->IsPlayer())
            return;

        std::list<AreaTrigger*> fields;
        ghost->GetAreaObjectList(fields, at->GetSpellId());
        for (AreaTrigger* other : fields)
            if (other != at && other->IsInWorld() && !other->IsPreDelete() && other->GetDuration() != 0 &&
                other->IsUnitAffected(target->GetGUID()))
                return;
        target->RemoveAura(aura, ghost->GetGUID());
    }

    void BeforeRemove(Unit* target) override { OnUnitExit(target); }

private:
    Unit* GetGhost() const
    {
        Unit* caster = at->GetCaster();
        return caster && caster->GetEntry() == GhostOfLinDaGu && at->GetMapId() == LinFamilyScrollQuest::MapId ? caster : nullptr;
    }

    uint32 GetFieldAura() const
    {
        switch (at->GetSpellId())
        {
            case NoodleField: return NoodleSlow;
            case SpiceField: return SpiceBurn;
            default: return 0;
        }
    }
};

class go_jade_serpent_lin_family_scroll : public GameObjectScript
{
public:
    go_jade_serpent_lin_family_scroll() : GameObjectScript("go_jade_serpent_lin_family_scroll") { }

    bool OnGossipHello(Player* player, GameObject* scroll) override
    {
        if (!IsOriginalScroll(*scroll))
            return false;
        if (!CanRead(*player, *scroll))
            return true;

        if (player->GetQuestStatus(BadFeelingWorseResult) != QUEST_STATUS_INCOMPLETE)
            return false;

        SummonGhost(*player, *scroll);
        return true;
    }

    bool OnQuestAccept(Player* player, GameObject* scroll, Quest const* quest) override
    {
        if (quest->GetQuestId() == BadFeelingWorseResult && CanRead(*player, *scroll))
            SummonGhost(*player, *scroll);
        return false;
    }

private:
    static bool IsOriginalScroll(GameObject const& scroll)
    {
        return scroll.GetEntry() == LinFamilyScrollQuest::Scroll &&
            scroll.GetDBTableGUIDLow() == LinFamilyScrollQuest::ScrollSpawn &&
            scroll.GetMapId() == LinFamilyScrollQuest::MapId && scroll.GetInstanceId();
    }

    static bool CanRead(Player& player, GameObject& scroll)
    {
        if (!IsOriginalScroll(scroll) || !scroll.isSpawned() || !player.IsAlive() ||
            !player.canSeeOrDetect(&scroll) || !scroll.IsWithinDistInMap(&player, scroll.GetInteractionDistance()) ||
            !player.IsWithinLOS(scroll.GetPositionX(), scroll.GetPositionY(), scroll.GetPositionZ() + 1.f))
            return false;

        return LinFamilyScrollQuest::HasShaVictory(scroll.GetInstanceScript());
    }

    static void SummonGhost(Player& player, GameObject& scroll)
    {
        if (player.GetQuestStatus(BadFeelingWorseResult) == QUEST_STATUS_INCOMPLETE &&
            !scroll.FindNearestCreature(GhostOfLinDaGu, 60.f))
        {
            Position const terrace{903.f, -2709.f, 192.3f, 1.74f};
            if (Creature* ghost = scroll.SummonCreature(GhostOfLinDaGu, terrace, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 120000))
                ghost->MonsterYell(75285, LANG_UNIVERSAL, ObjectGuid::Empty);
        }
    }
};
}

void AddSC_boss_sha_of_doubt()
{
    RegisterCreatureAI(boss_sha_of_doubt);
    new mob_figment_of_doubt();
    RegisterCreatureAI(npc_jade_serpent_lin_da_gu);
    RegisterSpellScript(spell_jade_serpent_lin_terrace_missiles);
    RegisterAreaTriggerAI(at_jade_serpent_lin_terrace_field);
    new go_jade_serpent_lin_family_scroll();
}
