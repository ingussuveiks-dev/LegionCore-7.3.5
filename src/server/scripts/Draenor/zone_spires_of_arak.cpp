#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "CreatureTextMgr.h"
#include "GameObjectAI.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SmartAI.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

enum eSpells
{
    // ruhamar
    SPELL_SOLAR_RADIATION       = 167708,
    SPELL_SHARP_BEAK            = 167614, // 12
    SPELL_SOLAR_BREATH          = 167679, // 29
    SPELL_LOOSE_QUILLS          = 167647, // 115 (fly)
    SPELL_BLOOD_FEATHER         = 167625, // 15 + script adds
    SPELL_SLEEP_ADDS            = 160641,
    SPELL_FIX_TARGET            = 167757,

    EVENT_GROUP_GROUND          = 1
};

// 83746
class boss_ruhamar : public CreatureScript
{
public:
    boss_ruhamar() : CreatureScript("boss_ruhamar") { }

    struct boss_ruhamarAI : public ScriptedAI
    {
        boss_ruhamarAI(Creature* creature) : ScriptedAI(creature), summons(me) {}

        EventMap events;
        SummonList summons;
        uint32 healthPct;
        Position oldpos;

        void Reset()
        {
            me->GetMotionMaster()->MovePath(439156, true);
            me->SetCanFly(true);
            me->SetDisableGravity(true);
            me->SetReactState(REACT_AGGRESSIVE);

            events.Reset();
            summons.DespawnAll();
            healthPct = 98;
        }

        void EnterCombat(Unit* unit)
        {
            me->SetDisableGravity(false);
            me->CastSpell(me, SPELL_SOLAR_RADIATION);
            events.RescheduleEvent(EVENT_1, 12000, EVENT_GROUP_GROUND);
            events.RescheduleEvent(EVENT_2, 29000, EVENT_GROUP_GROUND);
            events.RescheduleEvent(EVENT_3, 85000);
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
                healthPct -= urand(2,4);
                events.RescheduleEvent(EVENT_4, 10, EVENT_GROUP_GROUND);
            }
        }

        void OnApplyOrRemoveAura(uint32 spellId, AuraRemoveMode mode, bool apply)
        {
            if (!apply && spellId == SPELL_LOOSE_QUILLS)
                me->GetMotionMaster()->MovePoint(2, oldpos.GetPositionX(), oldpos.GetPositionY(), oldpos.GetPositionZ());
        }

        void MovementInform(uint32 type, uint32 point)
        {
            if (type == WAYPOINT_MOTION_TYPE)
                me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());

            if (type != POINT_MOTION_TYPE)
                return;

            me->GetMotionMaster()->MovementExpired();
            if (point == 1)
                me->CastSpell(me, SPELL_LOOSE_QUILLS);
            else if (point == 2)
            {
                me->SetCanFly(false);
                me->SetDisableGravity(false);
                me->SetReactState(REACT_AGGRESSIVE);

                events.RescheduleEvent(EVENT_1, 12000, EVENT_GROUP_GROUND);
                events.RescheduleEvent(EVENT_2, 29000, EVENT_GROUP_GROUND);
                events.RescheduleEvent(EVENT_3, 85000);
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
					DoCastVictim(SPELL_SHARP_BEAK);
					events.RescheduleEvent(EVENT_1, 12000, EVENT_GROUP_GROUND);
					break;
				case EVENT_2:
					DoCastVictim(SPELL_SOLAR_BREATH);
					events.RescheduleEvent(EVENT_2, 29000, EVENT_GROUP_GROUND);
					break;
				case EVENT_3:
				{
					events.CancelEventGroup(EVENT_GROUP_GROUND);

					me->SetCanFly(true);
					me->SetDisableGravity(true);
					me->SetReactState(REACT_PASSIVE);
					me->AttackStop();
					Position pos;
					pos.Relocate(me);
					oldpos = pos;
					pos.m_positionZ += 10.0f;
					me->GetMotionMaster()->MovePoint(1, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
					break;
				}
                    case EVENT_4:
                        DoCastVictim(SPELL_BLOOD_FEATHER);
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_ruhamarAI(creature);
    }
};

// 83769
class npc_energized_phoenix : public CreatureScript
{
public:
    npc_energized_phoenix() : CreatureScript("npc_energized_phoenix") { }

    struct npc_energized_phoenixAI : public ScriptedAI
    {
        npc_energized_phoenixAI(Creature* creature) : ScriptedAI(creature) {}

        EventMap events;
        bool moveComplete = true;
        bool sleeping = false;
        uint32 moveTimer = 0;
		ObjectGuid targetMove;

        void Reset()
        {
            events.Reset();
            moveComplete = true;
            sleeping = false;
            moveTimer = 0;
            targetMove.Clear();
        }

        void EnterCombat(Unit* unit)
        {
        }


        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (sleeping)
            {
                damage = 0;
                return;
            }
            if (damage >= me->GetHealth(attacker))
            {
                damage = 0;

                sleeping = true;
                moveComplete = true;
                me->CastStop();
                me->SetHealth(me->GetMaxHealth());
                me->CastSpell(me, 167629, true);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_REMOVE_CLIENT_CONTROL);
                me->CastSpell(me, SPELL_SLEEP_ADDS, true);
                me->GetMotionMaster()->MovementExpired(true);
                me->SetDisplayId(66325);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
            }
        }

        void IsSummonedBy(Unit* owner)
        {
            if (owner->GetGUID() != me->GetGUID())
            {
                std::list<Creature*> adds;
                GetCreatureListWithEntryInGrid(adds, me, me->GetEntry(), 5.0f);
                if (!adds.empty())
                    for (std::list<Creature*>::iterator itr = adds.begin(); itr != adds.end(); ++itr)
                    {
                        if ((*itr)->HasAura(SPELL_SLEEP_ADDS))
                        {
                            (*itr)->RemoveAurasDueToSpell(SPELL_SLEEP_ADDS);
                            (*itr)->AI()->IsSummonedBy((*itr));
                        }
                    }
            }

            sleeping = false;
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_REMOVE_CLIENT_CONTROL);
            me->SetDisplayId(me->GetNativeDisplayId());

            moveComplete = false;
            moveTimer = 2000;

            std::list<Player*> targets;
            targets.clear();
            GetPlayerListInGrid(targets, me, 70.0f);
            if (!targets.empty())
            {
                std::list<Player*>::const_iterator itr = targets.begin();
                std::advance(itr, urand(0, targets.size() - 1));
                if (*itr)
                    targetMove = (*itr)->GetGUID();

                me->GetMotionMaster()->MoveFollow((*itr), PET_FOLLOW_DIST, (*itr)->GetFollowAngle());
                me->CastSpell((*itr), SPELL_FIX_TARGET);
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
                    Player* target = ObjectAccessor::GetPlayer(*me, targetMove);
                    if (!target)
                    {
                        IsSummonedBy(me); // tru refind
                        return;
                    }

                    if (me->GetDistance(target) < 3.0f)
                    {
                        sleeping = true;
                        moveComplete = true;

                        me->CastStop();
                        me->SetHealth(me->GetMaxHealth());
                        me->CastSpell(me, 167629, true);
                        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_REMOVE_CLIENT_CONTROL);
                        me->CastSpell(me, SPELL_SLEEP_ADDS, true);
                        me->GetMotionMaster()->MovementExpired(true);
                        me->SetDisplayId(66325);
                        me->AttackStop();
                        me->SetReactState(REACT_PASSIVE);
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
        return new npc_energized_phoenixAI(creature);
    }
};

namespace WhenAllIsAligned
{
enum : uint32
{
    Map = 1116,
    Quest = 35704,
    FlightAura = 174121,
    SummonFlight = 174120,
    ElderRaven = 87023,
    Adherents = 82806,
    RequiredAdherents = 80,
    DawnPhase = 3767
};

struct npc_aligned_kaalu : public SmartAI
{
    explicit npc_aligned_kaalu(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        SmartAI::IsSummonedBy(summoner);
        TempSummon* flight = summoner ? summoner->ToTempSummon() : nullptr;
        if (!flight || flight->GetMapId() != Map || flight->GetEntry() != ElderRaven ||
            flight->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonFlight)
            return;

        Unit* owner = flight->GetSummoner();
        Player* player = owner ? owner->ToPlayer() : nullptr;
        if (!player || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || !player->HasAura(FlightAura))
            return;

        _flight = flight->GetGUID();
        std::set<uint32> phases = me->GetPhases();
        phases.insert(DawnPhase);
        me->SetPhaseId(phases, true);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (_flight.IsEmpty())
            return;

        Creature* flight = ObjectAccessor::GetCreature(*me, _flight);
        if (!flight)
        {
            me->DespawnOrUnsummon();
            return;
        }

        Unit* owner = flight->ToTempSummon()->GetSummoner();
        Player* player = owner ? owner->ToPlayer() : nullptr;
        if (!player || !player->IsAlive() || player->GetVehicleBase() != me || !player->HasAura(FlightAura) ||
            player->GetQuestStatus(Quest) != QUEST_STATUS_COMPLETE || player->GetQuestObjectiveData(Quest, Adherents) != RequiredAdherents)
            return;

        if (!_returnStarted && flight->AI())
        {
            _returnStarted = true;
            flight->AI()->SetData(3, 3);
        }
    }

private:
    ObjectGuid _flight;
    bool _returnStarted = false;
};
}

namespace TerokkArena
{
constexpr uint32 Quest = 35896;
constexpr uint32 Draenor = 1116;
constexpr uint32 BladefistHold = 7317;
constexpr uint32 ArenaPhase = 178403;
constexpr uint32 Avatar = 84017;
constexpr uint32 AvatarSummon = 167996;
constexpr uint32 Kargath = 84053;
constexpr uint32 KargathPlacement = 11297271;
constexpr uint32 ShatteredHand = 84120;
constexpr uint32 Ravager = 84058;
constexpr uint32 ExitTeleport = 167162;
constexpr uint32 KargathsKill = 168287;
constexpr uint32 BerserkerRush = 170208;
constexpr uint32 BladeDance = 170222;
constexpr uint32 Capture = 170439;
constexpr uint32 TalonKingsFury = 172553;
constexpr uint32 JumpPoint = 1;
constexpr int32 CaptureHealth = 75;
Position const Landing{295.33f, 2845.24f, 78.0973f, 3.61981f};

bool IsInArena(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() &&
        player.GetMapId() == Draenor && player.GetAreaId() == BladefistHold &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasAura(ArenaPhase);
}

bool ClearedArena(Player const& player)
{
    return player.GetQuestObjectiveData(Quest, ShatteredHand) == 25 && player.GetQuestObjectiveData(Quest, Ravager) == 4;
}

Player* Summoner(Creature* creature)
{
    auto* summon = creature->ToTempSummon();
    auto* owner = summon ? summon->GetSummoner() : nullptr;
    return owner ? owner->ToPlayer() : nullptr;
}

Creature* RiddenAvatar(Player& player)
{
    auto* vehicle = player.GetVehicleCreatureBase();
    return vehicle && vehicle->GetEntry() == Avatar && vehicle->IsAlive() && !vehicle->IsDespawn() &&
        vehicle->HasQuestObjectScope() && !vehicle->IsQuestObjectExpired() && Summoner(vehicle) == &player &&
        vehicle->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == AvatarSummon ? vehicle : nullptr;
}

void Speak(Creature* actor, uint8 group, Player const& player)
{
    sCreatureTextMgr->SendChat(actor, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
}

class spell_terokk_arena_avatar : public SpellScript
{
    PrepareSpellScript(spell_terokk_arena_avatar);

    void PreventExtraAvatar(SpellEffIndex index)
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !IsInArena(*player) || player->GetVehicle())
        {
            PreventHitDefaultEffect(index);
            return;
        }

        for (auto const& guid : *player->GetSummonList(Avatar))
            if (auto* existing = player->GetMap()->GetCreature(guid); existing && existing->IsAlive() && !existing->IsDespawn() &&
                existing->HasQuestObjectScope() && !existing->IsQuestObjectExpired())
            {
                PreventHitDefaultEffect(index);
                return;
            }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_terokk_arena_avatar::PreventExtraAvatar, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

struct npc_terokk_arena_avatar : ScriptedAI
{
    explicit npc_terokk_arena_avatar(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (player && IsInArena(*player) && me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == AvatarSummon)
            player->BindQuestObject(Quest, me);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!me->HasQuestObjectScope())
            return;

        auto* player = Summoner(me);
        if (player && IsInArena(*player) && RiddenAvatar(*player) == me)
        {
            _unoccupied = 0;
            if (!_published)
                PublishKargath(*player);
            return;
        }

        _unoccupied += diff;
        if (_unoccupied >= 3000)
            me->DespawnOrUnsummon(1);
    }

private:
    void PublishKargath(Player& player)
    {
        _published = true;
        auto const* placement = sObjectMgr->GetCreatureData(KargathPlacement);
        if (!placement || placement->mapid != Draenor || placement->id != Kargath)
        {
            TC_LOG_ERROR("scripts", "The Avatar of Terokk: missing Bladefist Hold Kargath placement %u", KargathPlacement);
            return;
        }

        Position const start{placement->posX, placement->posY, placement->posZ, placement->orientation};
        auto* kargath = me->GetMap()->SummonCreature(Kargath, start, nullptr, 600000, &player,
            player.GetGUID(), 0, 0, player.GetGUID());
        if (kargath)
            player.BindQuestObject(Quest, kargath);
        else
            TC_LOG_ERROR("scripts", "The Avatar of Terokk: could not summon personal Kargath");
    }

    uint32 _unoccupied = 0;
    bool _published = false;
};

struct npc_terokk_arena_kargath : ScriptedAI
{
    explicit npc_terokk_arena_kargath(Creature* creature) : ScriptedAI(creature) { }

    enum class Stage : uint8 { Intro, Waiting, Challenge, Jumping, Fighting, Captured, Farewell, Finisher, Aftermath, Return, Done };

    bool CanBeVisibleFor(WorldObject const*) const override { return me->isSummon(); }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    Creature* FinisherTarget() const
    {
        auto* owner = Summoner(me);
        auto* avatar = _stage == Stage::Finisher && owner && IsInArena(*owner) && ClearedArena(*owner) ? RiddenAvatar(*owner) : nullptr;
        return avatar && me->IsWithinDistInMap(avatar, 15.0f) ? avatar : nullptr;
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* owner = Summoner(me);
        if (_stage != Stage::Fighting || !owner || !IsInArena(*owner) || !RiddenAvatar(*owner) ||
            !attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != owner)
        {
            damage = 0;
            return;
        }

        // Unit::ModifyHealth applies the remaining damage in the attacker's health scale.
        uint64 const threshold = me->CountPctFromMaxHealth(CaptureHealth, attacker);
        uint64 const current = me->GetHealth(attacker);
        if (current > threshold && damage < current - threshold)
            return;

        damage = current > threshold ? uint32(current - threshold) : 0;
        _stage = Stage::Captured;
        _delay = 1;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->HasQuestObjectScope())
            return;

        auto* owner = Summoner(me);
        if (!owner || !IsInArena(*owner) || !me->IsWithinDistInMap(owner, 130.0f))
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        auto* avatar = RiddenAvatar(*owner);
        if (_stage <= Stage::Finisher && !avatar)
        {
            me->DespawnOrUnsummon(1);
            return;
        }

        if (_delay > diff)
        {
            _delay -= diff;
            return;
        }
        _delay = 0;
        switch (_stage)
        {
            case Stage::Intro:
                Speak(me, 0, *owner);
                _stage = Stage::Waiting;
                break;
            case Stage::Waiting:
                if (!ClearedArena(*owner) || !me->IsWithinDistInMap(owner, 65.0f))
                    return;
                Speak(me, 4, *owner);
                Speak(avatar, 0, *owner);
                avatar->CastSpell(avatar, TalonKingsFury, true);
                _stage = Stage::Challenge;
                _delay = 7000;
                break;
            case Stage::Challenge:
                Speak(me, 5, *owner);
                _stage = Stage::Jumping;
                _delay = 5000;
                me->GetMotionMaster()->MoveJump(Landing, 10.0f, 10.0f, JumpPoint, true);
                break;
            case Stage::Fighting:
                if (!me->getVictim())
                    AttackStart(avatar);
                if (!_bladeDance && me->IsWithinMeleeRange(avatar))
                {
                    _bladeDance = true;
                    me->CastSpell(avatar, BladeDance, true);
                }
                DoMeleeAttackIfReady();
                break;
            case Stage::Captured:
                me->AttackStop();
                me->GetMotionMaster()->Clear();
                me->SetReactState(REACT_PASSIVE);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                me->RemoveAurasDueToSpell(BerserkerRush);
                avatar->AddAura(Capture, avatar);
                Speak(me, 6, *owner);
                Speak(avatar, 1, *owner);
                _stage = Stage::Farewell;
                _delay = 6000;
                break;
            case Stage::Farewell:
                Speak(avatar, 2, *owner);
                _stage = Stage::Finisher;
                _delay = 6000;
                break;
            case Stage::Finisher:
                me->CastSpell(avatar, KargathsKill, true);
                if (_stage == Stage::Finisher)
                {
                    if (++_finisherAttempts == 3)
                    {
                        avatar->RemoveAurasDueToSpell(Capture);
                        me->DespawnOrUnsummon(1);
                        TC_LOG_WARN("scripts", "The Avatar of Terokk: Kargath's finisher did not hit the personal avatar");
                    }
                    _delay = 1000;
                }
                break;
            case Stage::Aftermath:
                Speak(me, 8, *owner);
                _stage = Stage::Return;
                _delay = 3000;
                break;
            case Stage::Return:
                ReturnToShade(*owner);
                break;
            case Stage::Jumping:
                TC_LOG_DEBUG("scripts", "The Avatar of Terokk: Kargath did not reach his arena landing");
                me->DespawnOrUnsummon(1);
                break;
            case Stage::Done:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (_stage != Stage::Jumping || type != EFFECT_MOTION_TYPE || id != JumpPoint || me->GetExactDist(Landing) > 3.0f)
            return;

        auto* owner = Summoner(me);
        auto* avatar = owner ? RiddenAvatar(*owner) : nullptr;
        if (!avatar || !IsInArena(*owner))
            return;

        _stage = Stage::Fighting;
        _delay = 0;
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->CastSpell(me, BerserkerRush, true);
        AttackStart(avatar);
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (spell->Id != KargathsKill || !target || target != FinisherTarget())
            return;

        auto* owner = Summoner(me);
        _stage = Stage::Aftermath;
        _delay = 3000;
        owner->ExitVehicle();
        target->ToCreature()->DespawnOrUnsummon(1);
        Speak(me, 7, *owner);
    }

private:
    void ReturnToShade(Player& player)
    {
        auto const* destination = sSpellMgr->GetSpellTargetPosition(ExitTeleport);
        if (destination && !player.GetVehicle() && ClearedArena(player))
        {
            player.CastSpell(&player, ExitTeleport, true);
            auto const& request = player.GetTeleportDest();
            if (player.IsBeingTeleportedNear() && request.GetMapId() == destination->target_mapId &&
                request.GetExactDist(destination->target_X, destination->target_Y, destination->target_Z) < 1.0f)
            {
                _stage = Stage::Done;
                player.KilledMonsterCredit(Kargath);
                player.RemoveAurasDueToSpell(ArenaPhase);
                me->DespawnOrUnsummon(1);
                return;
            }
        }
        if (++_returnAttempts == 3)
        {
            TC_LOG_WARN("scripts", "The Avatar of Terokk: the native exit teleport did not reach the return destination");
            me->DespawnOrUnsummon(1);
        }
        _delay = 1000;
    }

    Stage _stage = Stage::Intro;
    uint32 _delay = 0;
    uint8 _finisherAttempts = 0;
    uint8 _returnAttempts = 0;
    bool _bladeDance = false;
};

class spell_terokk_arena_finisher : public SpellScript
{
    PrepareSpellScript(spell_terokk_arena_finisher);

    void SelectOwnedAvatar(WorldObject*& target)
    {
        auto* caster = GetCaster()->ToCreature();
        auto* kargath = caster ? CAST_AI(npc_terokk_arena_kargath, caster->AI()) : nullptr;
        target = kargath ? kargath->FinisherTarget() : nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_terokk_arena_finisher::SelectOwnedAvatar, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};
}

void AddSC_terokk_arena()
{
    using namespace TerokkArena;
    RegisterCreatureAI(npc_terokk_arena_avatar);
    RegisterCreatureAI(npc_terokk_arena_kargath);
    RegisterSpellScript(spell_terokk_arena_avatar);
    RegisterSpellScript(spell_terokk_arena_finisher);
}

namespace TerokkFall
{
constexpr uint32 Quest = 35895;
constexpr uint32 Draenor = 1116;
constexpr uint32 SethekkHollow = 7145;
constexpr uint32 MemoryPhase = 3841;
constexpr uint32 Avatar = 83554;
constexpr uint32 Narrator = 83557;
constexpr uint32 Lithic = 83599;
constexpr uint32 Outcast = 83600;
constexpr uint32 Guard = 83647;
constexpr uint32 RalliedGuard = 83716;
constexpr uint32 RallyGuard = 167574;
constexpr uint32 SummonAvatar = 167335;
constexpr uint32 Transform = 167408;
constexpr uint32 Blackout = 167901;
constexpr uint32 Command = 167522;
constexpr uint32 Eye = 233382;
constexpr uint32 ReturnSpell = 167162;
constexpr std::array<uint32, 4> Attacks{167458, 167883, 167884, 167885};
constexpr std::array<ObjectGuid::LowType, 7> GuardSpawns{11297179, 11297189, 11297195, 11297200, 11297201, 11297207, 11297214};

bool InMemory(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == Draenor &&
        player.GetAreaId() == SethekkHollow && player.HasPhaseId(MemoryPhase) && player.IsActiveQuest(Quest);
}

Creature* RiddenAvatar(Player& player)
{
    auto* avatar = player.GetVehicleCreatureBase();
    if (!avatar || avatar->GetEntry() != Avatar || !avatar->HasQuestObjectScope() || avatar->IsQuestObjectExpired() ||
        avatar->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonAvatar)
        return nullptr;
    auto* summon = avatar->ToTempSummon();
    return summon && summon->GetSummonerGUID() == player.GetGUID() ? avatar : nullptr;
}

class spell_terokk_fall_summon : public SpellScript
{
    PrepareSpellScript(spell_terokk_fall_summon);

    void AllowOneAvatar(SpellEffIndex index)
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || player->GetMapId() != Draenor || player->GetAreaId() != SethekkHollow ||
            !player->IsActiveQuest(Quest) || player->GetVehicle() || player->HasPendingTeleport())
        {
            PreventHitDefaultEffect(index);
            return;
        }
        // The native area autocast runs before the queued area phase update.
        if (!player->HasPhaseId(MemoryPhase))
        {
            player->GetPhaseMgr().Recalculate();
            player->GetPhaseMgr().Update();
        }
        if (!InMemory(*player))
        {
            PreventHitDefaultEffect(index);
            return;
        }
        for (auto const& guid : *player->GetSummonList(Avatar))
            if (auto* creature = player->GetMap()->GetCreature(guid); creature && creature->IsAlive() &&
                !creature->IsDespawn() && creature->HasQuestObjectScope() && !creature->IsQuestObjectExpired())
            {
                PreventHitDefaultEffect(index);
                return;
            }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_terokk_fall_summon::AllowOneAvatar, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

struct npc_terokk_fall_guard : ScriptedAI
{
    explicit npc_terokk_fall_guard(Creature* actor) : ScriptedAI(actor) { }
    bool CanBeVisibleFor(WorldObject const*) const override { return me->HasQuestObjectScope(); }
};

struct npc_terokk_fall_ally : ScriptedAI
{
    explicit npc_terokk_fall_ally(Creature* actor) : ScriptedAI(actor) { }

    void UpdateAI(uint32) override
    {
        auto* summon = me->ToTempSummon();
        auto* owner = summon ? summon->GetSummoner() : nullptr;
        auto* player = owner ? owner->ToPlayer() : nullptr;
        auto* avatar = player && InMemory(*player) ? RiddenAvatar(*player) : nullptr;
        if (!avatar)
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        auto* target = avatar->getAttackerForHelper();
        if (target && target->GetEntry() == Outcast && me->IsWithinDistInMap(target, 20.0f))
        {
            if (me->getVictim() != target)
                AttackStart(target);
            DoMeleeAttackIfReady();
        }
    }
};

struct npc_terokk_fall_avatar : ScriptedAI
{
    explicit npc_terokk_fall_avatar(Creature* actor) : ScriptedAI(actor) { }

    enum Event : uint32
    {
        FirstLine = 1, SecondLine, ThirdLine, ChangeForm, RemoveBlackout, Ready,
        GuardLine, OutcastLine, AnzuLine, FarewellLine, Return
    };

    bool IsReady() const { return _ready && !_outro; }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!me->HasQuestObjectScope())
            return;
        auto* summon = me->ToTempSummon();
        auto* unit = summon ? summon->GetSummoner() : nullptr;
        auto* player = unit ? unit->ToPlayer() : nullptr;
        if (!player || !InMemory(*player) || RiddenAvatar(*player) != me)
        {
            if (_boarded)
            {
                FinishRide(player, diff);
            }
            else if ((_waitingForRider += diff) >= 5000)
                me->DespawnOrUnsummon(1);
            return;
        }
        if (!_boarded)
            Begin(*player);

        if (!_outro && !_foundLithic && _introductionDone)
            if (auto* lithic = me->FindNearestCreature(Lithic, 10.0f, true);
                lithic && lithic->GetDBTableGUIDLow() == 11297175 && me->IsWithinLOSInMap(lithic))
            {
                _foundLithic = true;
                player->KilledMonsterCredit(Lithic, lithic->GetGUID());
                Speak(*player, 3);
                player->CastSpell(player, Blackout, true);
                _events.ScheduleEvent(RemoveBlackout, 12000);
                _events.ScheduleEvent(ChangeForm, 15900);
                _events.ScheduleEvent(Ready, 16000);
            }

        if (_ready && !_outro && !_toldOutcast && player->GetQuestObjectiveData(Quest, Outcast) == 20)
        {
            _toldOutcast = true;
            _events.ScheduleEvent(OutcastLine, 1000);
        }
        _events.Update(diff);
        while (uint32 event = _events.ExecuteEvent())
            Advance(*player, event);
    }

    void StartOutro(Player& player)
    {
        if (!IsReady())
            return;
        _outro = true;
        _events.Reset();
        Speak(player, 14);
        player.CastSpell(&player, Blackout, true);
        _events.ScheduleEvent(AnzuLine, 12000);
        _events.ScheduleEvent(FarewellLine, 24000);
        _events.ScheduleEvent(Return, 34000);
    }

    void PublishGuardLine()
    {
        if (!_toldGuards)
        {
            _toldGuards = true;
            _events.ScheduleEvent(GuardLine, 1000);
        }
    }

private:
    void Begin(Player& player)
    {
        _boarded = true;
        me->ToTempSummon()->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
        std::fill(std::begin(me->m_templateSpells), std::end(me->m_templateSpells), 0);
        player.VehicleSpellInitialize();
        if (auto* narrator = me->GetMap()->SummonCreature(Narrator, me->GetPosition(), nullptr, 0,
            me, player.GetGUID(), 0, 0, player.GetGUID()))
            _narrator = narrator->GetGUID();
        else
            TC_LOG_WARN("scripts", "Terokk's Fall: the personal narrator could not be published");
        Speak(player, 0);
        _events.ScheduleEvent(FirstLine, 3000);
        _events.ScheduleEvent(SecondLine, 8000);
        _events.ScheduleEvent(ThirdLine, 14000);
        if (player.GetQuestObjectiveData(Quest, Lithic))
        {
            _foundLithic = true;
            _events.ScheduleEvent(ChangeForm, 1);
            _events.ScheduleEvent(Ready, 1000);
        }
    }

    void Advance(Player& player, uint32 event)
    {
        switch (event)
        {
            case FirstLine: player.CastSpell(&player, 164329, true); break;
            case SecondLine: Speak(player, 1); break;
            case ThirdLine: Speak(player, 2); _introductionDone = true; break;
            case ChangeForm: me->CastSpell(me, Transform, true); break;
            case RemoveBlackout: player.RemoveAurasDueToSpell(Blackout); Speak(player, 4); break;
            case Ready:
                _ready = me->HasAura(Transform);
                if (_ready)
                {
                    // A client can reconnect after clicking the Eye and before the return.
                    if (player.GetQuestObjectiveData(Quest, Eye))
                    {
                        StartOutro(player);
                        break;
                    }
                    Speak(player, 5);
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
                    me->m_templateSpells[0] = Trinity::Containers::SelectRandomContainerElement(Attacks);
                    me->m_templateSpells[1] = Command;
                    player.VehicleSpellInitialize();
                    PublishGuards(player);
                }
                else
                    TC_LOG_WARN("scripts", "Terokk's Fall: avatar transformation was not acknowledged");
                break;
            case GuardLine: Speak(player, 12); break;
            case OutcastLine: Speak(player, 13); break;
            case AnzuLine: Speak(player, 15); break;
            case FarewellLine: Speak(player, 16); break;
            case Return:
                player.ExitVehicle();
                FinishRide(&player, 0);
                break;
        }
    }

    void PublishGuards(Player& player)
    {
        for (auto const guid : GuardSpawns)
        {
            auto const* placement = sObjectMgr->GetCreatureData(guid);
            if (!placement || placement->mapid != Draenor || placement->id != Guard)
            {
                TC_LOG_WARN("scripts", "Terokk's Fall: missing village guard placement " UI64FMTD, guid);
                continue;
            }
            Position const position{placement->posX, placement->posY, placement->posZ, placement->orientation};
            if (auto* guard = me->GetMap()->SummonCreature(Guard, position, nullptr, 0,
                me, player.GetGUID(), 0, 0, player.GetGUID()))
                _guards.push_back(guard->GetGUID());
        }
    }

    void Speak(Player const& player, uint8 group)
    {
        if (auto* narrator = ObjectAccessor::GetCreature(*me, _narrator))
            sCreatureTextMgr->SendChat(narrator, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

    void ClearActors()
    {
        if (auto* narrator = ObjectAccessor::GetCreature(*me, _narrator))
            narrator->DespawnOrUnsummon(1);
        for (auto const& guid : _guards)
            if (auto* guard = ObjectAccessor::GetCreature(*me, guid))
                guard->DespawnOrUnsummon(1);
    }

    void FinishRide(Player* player, uint32 diff)
    {
        if (player && InMemory(*player) && !player->GetVehicle() && !player->HasPendingTeleport())
        {
            if (_returnDelay > diff)
            {
                _returnDelay -= diff;
                return;
            }
            player->RemoveAurasDueToSpell(Blackout);
            player->RemoveAurasDueToSpell(164329);
            player->CastSpell(player, ReturnSpell, true);
            if (!player->HasPendingTeleport())
            {
                if (++_returnAttempts < 3)
                {
                    _returnDelay = 1000;
                    return;
                }
                TC_LOG_WARN("scripts", "Terokk's Fall: the native return did not request a teleport");
            }
        }
        ClearActors();
        me->DespawnOrUnsummon(1);
    }

    EventMap _events;
    ObjectGuid _narrator;
    std::vector<ObjectGuid> _guards;
    uint32 _waitingForRider = 0;
    uint32 _returnDelay = 0;
    uint8 _returnAttempts = 0;
    bool _boarded = false;
    bool _introductionDone = false;
    bool _foundLithic = false;
    bool _toldGuards = false;
    bool _toldOutcast = false;
    bool _ready = false;
    bool _outro = false;
};

npc_terokk_fall_avatar* Story(Creature* actor)
{
    return actor ? CAST_AI(npc_terokk_fall_avatar, actor->GetDisabledAI() ? actor->GetDisabledAI() : actor->GetAI()) : nullptr;
}

class spell_terokk_fall_command : public SpellScript
{
    PrepareSpellScript(spell_terokk_fall_command);

    Creature* FindGuard() const
    {
        auto* avatar = GetCaster()->ToCreature();
        auto* rider = avatar && avatar->GetVehicleKit() ? avatar->GetVehicleKit()->GetPassenger(0) : nullptr;
        auto* player = rider ? rider->ToPlayer() : nullptr;
        auto* story = Story(avatar);
        if (!player || !InMemory(*player) || RiddenAvatar(*player) != avatar || !story || !story->IsReady() ||
            player->GetQuestObjectiveData(Quest, Guard) >= 5)
            return nullptr;

        std::list<Creature*> targets;
        avatar->GetCreatureListWithEntryInGrid(targets, Guard, 10.0f);
        auto scope = avatar->GetQuestObjectScope().lock();
        targets.remove_if([&](Creature* actor)
        {
            return !actor->IsAlive() || actor->IsDespawn() || actor->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) ||
                actor->IsQuestObjectExpired() ||
                actor->GetQuestObjectScope().lock() != scope || !avatar->IsWithinLOSInMap(actor);
        });
        if (targets.empty())
            return nullptr;
        targets.sort([&](Creature const* left, Creature const* right) { return avatar->GetExactDist(left) < avatar->GetExactDist(right); });
        return targets.front();
    }

    SpellCastResult CheckCast() { return FindGuard() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS; }

    void Rally(SpellEffIndex)
    {
        auto* guard = FindGuard();
        if (!guard)
            return;
        auto* avatar = GetCaster()->ToCreature();
        auto* player = avatar->GetVehicleKit()->GetPassenger(0)->ToPlayer();
        auto const* spell = sSpellMgr->GetSpellInfo(RallyGuard);
        auto const* summon = spell ? spell->GetEffect(EFFECT_0, DIFFICULTY_NONE) : nullptr;
        auto const* properties = summon ? sSummonPropertiesStore.LookupEntry(summon->MiscValueB) : nullptr;
        if (!properties || !summon || summon->MiscValue != RalliedGuard)
            return;
        if (auto* ally = avatar->GetMap()->SummonCreature(summon->MiscValue, guard->GetPosition(), properties,
            120000, player, avatar->GetGUID(), RallyGuard, 0, player->GetGUID()))
        {
            ally->setFaction(player->getFaction());
            ally->GetMotionMaster()->MoveFollow(avatar, 2.0f, float(PET_FOLLOW_ANGLE));
            guard->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            guard->DespawnOrUnsummon(1);
            player->KilledMonsterCredit(Guard, guard->GetGUID());
            if (player->GetQuestObjectiveData(Quest, Guard) == 5)
                Story(avatar)->PublishGuardLine();
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_terokk_fall_command::CheckCast);
        OnEffectHit += SpellEffectFn(spell_terokk_fall_command::Rally, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_terokk_fall_attack : public SpellScript
{
    PrepareSpellScript(spell_terokk_fall_attack);

    void RefreshAttack()
    {
        auto* avatar = GetCaster()->ToCreature();
        auto* story = Story(avatar);
        if (!story || !story->IsReady() || GetSpell()->IsTriggered() || avatar->m_templateSpells[0] != GetSpellInfo()->Id)
            return;
        auto* rider = avatar->GetVehicleKit()->GetPassenger(0);
        if (auto* player = rider ? rider->ToPlayer() : nullptr; player && RiddenAvatar(*player) == avatar)
        {
            avatar->m_templateSpells[0] = Trinity::Containers::SelectRandomContainerElement(Attacks);
            player->VehicleSpellInitialize();
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_terokk_fall_attack::RefreshAttack);
    }
};

struct go_terokk_fall_eye : GameObjectAI
{
    explicit go_terokk_fall_eye(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (go->GetMapId() != Draenor || go->GetDBTableGUIDLow() != 25147045)
            return false;
        auto* avatar = RiddenAvatar(*player);
        auto* story = Story(avatar);
        if (!InMemory(*player) || player->HasPendingTeleport() || !story || !story->IsReady() || !go->isSpawned() ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) ||
            !player->IsWithinLOSInMap(go) || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE ||
            !player->GetQuestObjectiveData(Quest, Lithic) || player->GetQuestObjectiveData(Quest, Guard) != 5 ||
            player->GetQuestObjectiveData(Quest, Outcast) != 20)
            return true;
        player->KillCreditGO(Eye, go->GetGUID());
        if (player->GetQuestObjectiveData(Quest, Eye))
            story->StartOutro(*player);
        return true;
    }
};
}

void AddSC_terokk_fall()
{
    using namespace TerokkFall;
    RegisterCreatureAI(npc_terokk_fall_avatar);
    RegisterCreatureAI(npc_terokk_fall_guard);
    RegisterCreatureAI(npc_terokk_fall_ally);
    RegisterSpellScript(spell_terokk_fall_summon);
    RegisterSpellScript(spell_terokk_fall_command);
    RegisterSpellScript(spell_terokk_fall_attack);
    RegisterGameObjectAI(go_terokk_fall_eye);
}

void AddSC_wod_spires_of_arak()
{
    new boss_ruhamar();
    new npc_energized_phoenix();
    using WhenAllIsAligned::npc_aligned_kaalu;
    RegisterCreatureAI(npc_aligned_kaalu);
    AddSC_terokk_arena();
    AddSC_terokk_fall();
}
