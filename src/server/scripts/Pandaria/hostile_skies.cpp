#include "HostileSkies.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
using namespace HostileSkies;

constexpr uint32 GroundHelper = 62788;
constexpr uint32 GroundHelperShot = 122542;
constexpr uint32 CrushingSlam = 127480;
constexpr uint32 BossCredit = 122533;
constexpr uint32 CannonVisual = 121321;
constexpr uint32 SlowFall = 130;
constexpr uint32 Lifetime = 600000;
constexpr uint32 SwarmerCount = 50;
constexpr uint32 WaveSize = 12;

Position const CannonPad{1215.37f, 4111.69f, 185.618f, 4.85f};
Position const GroundStart{1186.0f, 3963.0f, 68.622f, 0.75f};
Position const HelperStart{1191.0f, 3970.0f, 68.3f, 3.8f};
Position const FlyingBossStart{1234.0f, 4068.0f, 217.0f, 1.8f};

Player* Owner(Creature& actor)
{
    auto* summon = actor.ToTempSummon();
    auto* player = summon ? ObjectAccessor::GetPlayer(actor, summon->GetSummonerGUID()) : nullptr;
    return player && actor.HasQuestObjectScope() && !actor.IsQuestObjectExpired() && actor.CanTargetQuestObject(player) ? player : nullptr;
}

Player* Gunner(Unit* actor)
{
    auto* cannon = actor ? actor->ToCreature() : nullptr;
    if (!cannon || cannon->GetEntry() != Cannon || cannon->GetMapId() != MapId ||
        cannon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonCannon)
        return nullptr;

    auto* seat = cannon->GetVehicleKit();
    auto* player = Owner(*cannon);
    return player && player->IsAlive() && seat && seat->GetPassenger(0) == player &&
        player->GetVehicleBase() == cannon && player->GetQuestStatus(Gallery) == QUEST_STATUS_INCOMPLETE ? player : nullptr;
}

bool IsAirTarget(Creature const& creature)
{
    uint32 const source = creature.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL);
    return (creature.GetEntry() == Swarmer && source == Impact) ||
        (creature.GetEntry() == FlyingBoss && source == SummonFlyingBoss);
}

Creature* FindActor(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && creature->IsAlive() && !creature->IsDespawn() &&
            !creature->IsQuestObjectExpired())
            return creature;
    return nullptr;
}

void Speak(Creature* speaker, Player& player, uint8 group)
{
    if (speaker)
        sCreatureTextMgr->SendChat(speaker, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
}

TempSummon* Publish(Player& player, uint32 quest, uint32 entry, uint32 source, uint32 propertiesId,
    Position const& position, bool airborne = false)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;

    Map* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto summon = std::make_unique<TempSummon>(properties, &player, false);
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    player.BindQuestObject(quest, summon.get());
    if (!summon->HasQuestObjectScope())
        return nullptr;

    summon->SetPhaseId(player.GetPhases(), false);
    summon->SetHomePosition(position);
    summon->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, source);
    // The summon list and quest scope identify the participant. Marking the
    // enemies as creatures controlled by that player makes them friendly.
    if (entry == Cannon || entry == GroundHelper)
        summon->SetCreatorGUID(player.GetGUID());
    summon->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    summon->setActive(true);
    if (entry == Cannon)
    {
        summon->setFaction(player.getFaction());
        summon->SetReactState(REACT_PASSIVE);
        summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }
    if (airborne)
    {
        summon->SetCanFly(true);
        summon->SetDisableGravity(true);
        summon->SetReactState(REACT_PASSIVE);
    }

    summon->InitStats(Lifetime);
    summon->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
        return nullptr;

    auto* result = summon.release();
    result->InitSummon();
    return result;
}

void ClearFliers(Player& player, bool includeBoss)
{
    auto const swarmers = *player.GetSummonList(Swarmer);
    for (auto const& guid : swarmers)
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && IsAirTarget(*creature))
            creature->DespawnOrUnsummon();
    if (includeBoss)
        if (auto* boss = FindActor(player, FlyingBoss); boss && IsAirTarget(*boss))
            boss->DespawnOrUnsummon();
}

class CannonAI : public ScriptedAI
{
public:
    explicit CannonAI(Creature* actor) : ScriptedAI(actor) { }

    void UpdateLifecycle(uint32 diff) override
    {
        if (me->IsDespawn())
            return;

        auto* player = Owner(*me);
        if (!player || !player->IsAlive())
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!_boarded)
        {
            if (Gunner(me) == player)
            {
                me->SetPhaseId(player->GetPhases(), false);
                me->CastSpell(me, CannonVisual, true);
                _boarded = true;
                _nextWave = 1;
            }
            else if (diff >= _joinTimeout)
                me->DespawnOrUnsummon();
            else
                _joinTimeout -= diff;
            return;
        }

        if (player->GetQuestStatus(Gallery) == QUEST_STATUS_COMPLETE)
        {
            player->ExitVehicle();
            ClearFliers(*player, false);
            me->DespawnOrUnsummon(100);
            return;
        }
        if (Gunner(me) != player)
        {
            ClearFliers(*player, true);
            me->DespawnOrUnsummon();
            return;
        }

        if (!_nextWave)
            return;
        if (diff < _nextWave)
        {
            _nextWave -= diff;
            return;
        }
        _nextWave = 0;

        if (player->GetQuestObjectiveData(Gallery, Swarmer) >= SwarmerCount)
        {
            if (!FindActor(*player, FlyingBoss) && !player->GetQuestObjectiveData(Gallery, FlyingBoss))
                if (auto* boss = Publish(*player, Gallery, FlyingBoss, SummonFlyingBoss, 3042, FlyingBossStart, true))
                {
                    Speak(me->FindNearestCreature(Nurong, 9.0f), *player, 11);
                    boss->GetMotionMaster()->MovePoint(1, 1207.0f, 4146.0f, 222.0f, false);
                }
            return;
        }

        uint32 alive = 0;
        for (auto const& guid : *player->GetSummonList(Swarmer))
            if (auto* target = player->GetMap()->GetCreature(guid); target && target->IsAlive() && !target->IsDespawn() &&
                IsAirTarget(*target) && target->CanTargetQuestObject(player) && !target->IsQuestObjectExpired())
                ++alive;

        for (; alive < WaveSize; ++alive)
        {
            uint32 const lane = _lane++ % WaveSize;
            float const y = 4075.0f + float(lane % 4) * 9.0f;
            float const z = 204.0f + float(lane / 4) * 9.0f;
            bool const eastbound = lane % 2 == 0;
            Position const start{eastbound ? 1186.0f : 1250.0f, y, z, eastbound ? 0.2f : 3.35f};
            if (auto* target = Publish(*player, Gallery, Swarmer, Impact, 3042, start, true))
                target->GetMotionMaster()->MovePoint(1, eastbound ? 1255.0f : 1175.0f, y + 34.0f, z + 4.0f, false);
        }
    }

    void DoAction(int32 action) override
    {
        if (action == 1)
            _nextWave = 1;
    }

private:
    bool _boarded = false;
    uint32 _joinTimeout = 4000;
    uint32 _nextWave = 1;
    uint32 _lane = 0;
};

class FlierAI : public ScriptedAI
{
public:
    explicit FlierAI(Creature* actor) : ScriptedAI(actor) { }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* player = Gunner(attacker);
        if (!damage || !player || player != Owner(*me))
        {
            damage = 0;
            return;
        }

        if (me->GetEntry() == Swarmer)
        {
            // The authored cannon shot downs an ordinary swarmer in one hit.
            damage = std::max<uint64>(damage, me->GetHealth());
            return;
        }

        if (me->GetEntry() == FlyingBoss)
        {
            damage = 0;
            if (_shotDown || player->GetQuestObjectiveData(Gallery, Swarmer) < SwarmerCount)
                return;
            _shotDown = true;
            me->CastSpell(player, BossCredit, true);
            if (!player->GetQuestObjectiveData(Gallery, FlyingBoss))
            {
                _shotDown = false;
                return;
            }
            Speak(attacker->FindNearestCreature(Nurong, 9.0f), *player, 12);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            me->SetCanFly(false);
            me->SetDisableGravity(false);
            me->GetMotionMaster()->MoveFall();
            me->DespawnOrUnsummon(4500);
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE || _shotDown)
            return;
        if (me->GetEntry() == FlyingBoss)
        {
            if (point == 1)
                me->GetMotionMaster()->MovePoint(2, FlyingBossStart, false);
            else if (point == 2)
                me->GetMotionMaster()->MovePoint(1, 1207.0f, 4146.0f, 222.0f, false);
        }
        else
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32) override
    {
        auto* player = Owner(*me);
        if (!_shotDown && (!player || !Gunner(player->GetVehicleBase())))
            me->DespawnOrUnsummon();
    }

private:
    bool _shotDown = false;
};

class CanyonBossAI : public ScriptedAI
{
public:
    explicit CanyonBossAI(Creature* actor) : ScriptedAI(actor) { }

    void SetGUID(ObjectGuid const& helper, int32) override
    {
        _helper = helper;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* player = Owner(*me);
        if (!player || player->GetQuestStatus(Canyon) != QUEST_STATUS_INCOMPLETE || !attacker)
        {
            damage = 0;
            return;
        }
        if (attacker->GetGUID() == _helper)
        {
            damage = std::min<uint64>(damage, me->GetHealth() - 1);
            return;
        }
        if (attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != player)
        {
            damage = 0;
            return;
        }
        if (!me->HasInArc(float(M_PI), attacker))
            damage = std::min<uint64>(uint64(damage) * 2, std::numeric_limits<uint32>::max());
    }

    void UpdateAI(uint32 diff) override
    {
        auto* player = Owner(*me);
        auto* helper = me->GetMap()->GetCreature(_helper);
        if (!player || !player->IsAlive() || player->GetQuestStatus(Canyon) != QUEST_STATUS_INCOMPLETE ||
            player->GetExactDist(GroundStart) > 85.0f || !helper || !helper->IsAlive() || helper->IsDespawn())
        {
            if (helper)
                helper->DespawnOrUnsummon();
            me->DespawnOrUnsummon();
            return;
        }

        if (me->getVictim() != helper)
        {
            me->Attack(helper, true);
            me->GetMotionMaster()->MoveChase(helper);
        }

        if (diff >= _nextSlam)
        {
            if (!me->HasUnitState(UNIT_STATE_CASTING))
            {
                DoCast(me, CrushingSlam);
                _nextSlam = 12000;
            }
        }
        else
            _nextSlam -= diff;

        if (diff >= _nextShot)
        {
            _nextShot = 2000;
            helper->CastSpell(me, GroundHelperShot, true);
        }
        else
            _nextShot -= diff;
        DoMeleeAttackIfReady();
    }

    void JustDied(Unit*) override
    {
        if (auto* helper = me->GetMap()->GetCreature(_helper))
            helper->DespawnOrUnsummon(1500);
    }

private:
    ObjectGuid _helper;
    uint32 _nextShot = 1;
    uint32 _nextSlam = 5000;
};

class CanyonNurongAI : public ScriptedAI
{
public:
    explicit CanyonNurongAI(Creature* actor) : ScriptedAI(actor) { }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType) override
    {
        damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        auto* player = Owner(*me);
        if (!player || !player->IsAlive() || player->GetQuestStatus(Canyon) != QUEST_STATUS_INCOMPLETE ||
            player->GetExactDist(GroundStart) > 85.0f)
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (diff < _stepTimer)
        {
            _stepTimer -= diff;
            return;
        }

        _stepTimer = 4600;
        std::array<Position, 4> const route{{
            {1191.0f,3970.0f}, {1195.0f,3974.0f}, {1192.0f,3980.0f}, {1187.0f,3975.0f}
        }};
        auto next = route[_waypoint++ % route.size()];
        float const floor = me->GetMap()->GetHeight(next.GetPositionX(), next.GetPositionY(), 76.0f, true, 18.0f);
        if (floor != INVALID_HEIGHT)
        {
            next.m_positionZ = floor;
            me->GetMotionMaster()->MovePoint(1, next, true);
        }
    }

private:
    uint32 _stepTimer = 1;
    uint32 _waypoint = 0;
};

class npc_nurong_cannon : public CreatureScript
{
public:
    npc_nurong_cannon() : CreatureScript("npc_nurong_cannon") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        return actor->GetMapId() == MapId && actor->HasQuestObjectScope() ? new CannonAI(actor) : new ScriptedAI(actor);
    }
};

class npc_nurong_fliers : public CreatureScript
{
public:
    npc_nurong_fliers() : CreatureScript("npc_nurong_fliers") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        return actor->GetMapId() == MapId && IsAirTarget(*actor) && actor->HasQuestObjectScope() ?
            new FlierAI(actor) : new ScriptedAI(actor);
    }
};

class npc_nurong_ground_boss : public CreatureScript
{
public:
    npc_nurong_ground_boss() : CreatureScript("npc_nurong_ground_boss") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        return IsPrivateKill(*actor) ? new CanyonBossAI(actor) : new ScriptedAI(actor);
    }
};

class npc_nurong_ground_helper : public CreatureScript
{
public:
    npc_nurong_ground_helper() : CreatureScript("npc_nurong_ground_helper") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (actor->GetMapId() == MapId && actor->HasQuestObjectScope() &&
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonNurong)
            return new CanyonNurongAI(actor);
        return new SmartAI(actor);
    }
};

class npc_nurong_quest : public CreatureScript
{
public:
    npc_nurong_quest() : CreatureScript("npc_nurong_quest") { }

    bool OnQuestAccept(Player* player, Creature* actor, Quest const* quest) override
    {
        if (actor->GetMapId() != MapId || actor->GetEntry() != Nurong || actor->GetDBTableGUIDLow() != 238938)
            return false;
        if (quest->GetQuestId() == Gallery)
            Speak(actor, *player, 10);
        if (quest->GetQuestId() == Canyon)
            player->CastSpell(player, SlowFall, true);
        return false;
    }
};

class player_nurong_quests : public PlayerScript
{
public:
    player_nurong_quests() : PlayerScript("player_nurong_quests") { }

    void OnUpdate(Player* player, uint32) override
    {
        if (!player->IsAlive() || player->GetMapId() != MapId ||
            player->GetQuestStatus(Canyon) != QUEST_STATUS_INCOMPLETE)
            return;

        if (player->GetExactDist(CannonPad) < 14.0f && !player->HasAura(SlowFall))
            if (auto* nurong = player->FindNearestCreature(Nurong, 14.0f); nurong && nurong->GetDBTableGUIDLow() == 238938)
                player->CastSpell(player, SlowFall, true);

        if (player->GetExactDist(GroundStart) > 45.0f || player->GetPositionZ() > 84.0f || FindActor(*player, GroundBoss))
            return;

        auto* helper = FindActor(*player, GroundHelper);
        if (!helper)
            helper = Publish(*player, Canyon, GroundHelper, SummonNurong, 3276, HelperStart);
        if (!helper)
            return;

        if (auto* boss = Publish(*player, Canyon, GroundBoss, SummonNurong, 3042, GroundStart))
        {
            boss->AI()->SetGUID(helper->GetGUID(), 0);
            Speak(helper, *player, 10);
        }
    }

    void OnBeforeLogout(Player* player) override
    {
        if (!player->IsInWorld() || player->GetMapId() != MapId)
            return;
        if (auto* cannon = player->GetVehicleCreatureBase(); cannon && cannon->GetEntry() == Cannon &&
            cannon->HasQuestObjectScope() && cannon->GetCreatorGUID() == player->GetGUID())
            player->ExitVehicle();
    }
};

class spell_nurong_cannon_pickup : public SpellScript
{
    PrepareSpellScript(spell_nurong_cannon_pickup);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* prop = GetOriginalTarget() ? GetOriginalTarget()->ToCreature() : nullptr;
        return player && prop && prop->GetEntry() == Pickup && prop->GetDBTableGUIDLow() == PickupSpawn &&
            player->GetMapId() == MapId && player->GetQuestStatus(Gallery) == QUEST_STATUS_INCOMPLETE &&
            player->IsAlive() && !player->GetVehicle() && !player->GetVehicleKit() && !FindActor(*player, Cannon) &&
            player->IsWithinDistInMap(prop, INTERACTION_DISTANCE) && player->IsWithinLOSInMap(prop) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Summon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* owner = GetCaster()->ToPlayer();
        if (Check() != SPELL_CAST_OK || !owner)
            return;
        if (auto* cannon = Publish(*owner, Gallery, Cannon, SummonCannon, 3240, CannonPad))
            owner->CastSpell(cannon, MountCannon, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_nurong_cannon_pickup::Check);
        OnEffectHit += SpellEffectFn(spell_nurong_cannon_pickup::Summon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_nurong_cannon_aim : public SpellScript
{
    PrepareSpellScript(spell_nurong_cannon_aim);

    SpellCastResult Check()
    {
        auto* dest = GetExplTargetDest();
        return Gunner(GetCaster()) && dest && dest->GetExactDist(CannonPad) <= 140.0f &&
            dest->GetPositionZ() >= CannonPad.GetPositionZ() - 4.0f ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_nurong_cannon_aim::Check);
    }
};

class spell_nurong_cannon_impact : public SpellScript
{
    PrepareSpellScript(spell_nurong_cannon_impact);

    void Filter(std::list<WorldObject*>& targets)
    {
        auto* player = Gunner(GetCaster());
        targets.remove_if([&](WorldObject const* target)
        {
            auto const* flier = target->ToCreature();
            return !player || !flier || !IsAirTarget(*flier) || flier->IsQuestObjectExpired() ||
                flier->GetQuestObjectScope().lock() != GetCaster()->GetQuestObjectScope().lock();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nurong_cannon_impact::Filter, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

class spell_nurong_cannon_wave : public AuraScript
{
    PrepareAuraScript(spell_nurong_cannon_wave);

    void Tick(AuraEffect const*)
    {
        auto* player = GetTarget()->ToPlayer();
        auto* cannon = player ? player->GetVehicleCreatureBase() : nullptr;
        if (cannon && Gunner(cannon) == player)
        {
            PreventDefaultAction();
            if (auto* ai = cannon->GetDisabledAI() ? cannon->GetDisabledAI() : cannon->AI())
                ai->DoAction(1);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nurong_cannon_wave::Tick, EFFECT_2, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};
}

void AddSC_hostile_skies()
{
    new npc_nurong_cannon();
    new npc_nurong_fliers();
    new npc_nurong_ground_boss();
    new npc_nurong_ground_helper();
    new npc_nurong_quest();
    new player_nurong_quests();
    RegisterSpellScript(spell_nurong_cannon_pickup);
    RegisterSpellScript(spell_nurong_cannon_aim);
    RegisterSpellScript(spell_nurong_cannon_impact);
    RegisterAuraScript(spell_nurong_cannon_wave);
}
