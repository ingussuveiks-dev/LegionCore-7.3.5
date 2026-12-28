#ifndef LEGIONCORE_NAGRAND_TARNISHED_BRONZE_H
#define LEGIONCORE_NAGRAND_TARNISHED_BRONZE_H

#include "nagrand_kairozdormu_trail.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"

namespace KairozdormuTrail
{
namespace
{
constexpr uint32 EncounterProperties = 3133, EncounterLifetime = 480000;
constexpr uint32 Victory = 170975, VictoryCredit = 89324, Rewind = 170962;
constexpr uint32 KhadgarTank = 85591, KhadgarDamage = 85616, ChromieHeal = 85592, ChromieDamage = 85618;
constexpr uint32 ArcaneTank = 88398, SummonArcaneTank = 176466;
constexpr uint32 TimeBomb = 88360, Sands = 88366, LesserSands = 88384;
constexpr uint32 DragonForm = 177428, Ripples = 176464;
constexpr uint32 PetrifyingBreath = 176470, PetrifyingBreathStack = 176473, Petrified = 176475;
constexpr uint8 PetrificationStacks = 5;
constexpr uint32 Appearance = 170951, SummonSpirit = 169396;
constexpr uint32 SandField = 176461, StingingSands = 176119;
constexpr uint32 DraenorBaseHealth = 97854; // The authored 35x spirit and 3x/0.5x sand elementals share this base.
constexpr float FightRadius = 49.f;

enum class BronzeRole : uint8 { Damage, Heal, Tank };
struct RoleSpells
{
    uint32 Aura, KhadgarEntry, KhadgarSummon, ChromieEntry, ChromieSummon;
    uint32 KhadgarLine, KhadgarSound, ChromieLine, ChromieSound;
};

constexpr std::array<RoleSpells, 3> Roles{{
    {170940, KhadgarTank, 170938, ChromieHeal, 170939, 86988, 44973, 86989, 43848},
    {170989, KhadgarTank, 170938, ChromieDamage, 170987, 86990, 44974, 86991, 43849},
    {170990, KhadgarDamage, 170988, ChromieHeal, 170939, 86992, 44975, 0, 0}
}};

Player* EncounterOwner(Creature const& actor)
{
    auto const* summon = actor.ToTempSummon();
    auto const scope = actor.GetQuestObjectScope().lock();
    if (!summon || !scope || actor.IsQuestObjectExpired() || scope->Owner != summon->GetSummonerGUID())
        return nullptr;
    auto* owner = ObjectAccessor::GetPlayer(actor, scope->Owner);
    return owner && owner->GetMap() == actor.GetMap() ? owner : nullptr;
}

bool IsFightingPlayer(Player const& player)
{
    return IsPresent(player) && player.GetExactDist(&KairozArena) <= FightRadius &&
        player.GetQuestStatus(TarnishedBronze) == QUEST_STATUS_INCOMPLETE;
}

bool IsParticipant(Creature const& actor, Unit const* other)
{
    if (!other)
        return false;
    auto const scope = actor.GetQuestObjectScope().lock();
    if (!scope || actor.IsQuestObjectExpired() || actor.GetMap() != other->GetMap())
        return false;
    auto const* owner = other->GetCharmerOrOwnerPlayerOrPlayerItself();
    return (owner && owner->GetGUID() == scope->Owner) || other->GetQuestObjectScope().lock() == scope;
}

bool CanSelectTarnishedRole(Player& player, Creature const& actor)
{
    auto const* summon = actor.ToTempSummon();
    return IsFightingPlayer(player) && player.GetQuestRewardStatus(DragonsTale) &&
        AtSite(actor, Khadgar, Glade) && summon && summon->GetSummonerGUID() == player.GetGUID() &&
        player.GetNPCIfCanInteractWith(actor.GetGUID(), UNIT_NPC_FLAG_GOSSIP) == &actor &&
        player.IsWithinLOSInMap(&actor) && !FindActor(player, SpiritOfKairozdormu, KairozArena);
}

TempSummon* PlaceEncounterActor(Player& owner, uint32 entry, uint32 spell, Position const& position, bool flying = false)
{
    auto const* info = sObjectMgr->GetCreatureTemplate(entry);
    uint64 const health = info ? uint64(std::round(DraenorBaseHealth * double(info->HpMulti))) : 0;
    return PlaceActor(owner, entry, position,
        {flying ? ActorRole::FlyingVision : ActorRole::Ambush, TarnishedBronze, EncounterLifetime, EncounterProperties, spell, health});
}

class TarnishedAllyAI final : public ScriptedAI
{
public:
    using ScriptedAI::ScriptedAI;

    void AttackStart(Unit* victim) override
    {
        if (me->GetEntry() == ArcaneTank && IsParticipant(*me, victim))
            ScriptedAI::AttackStart(victim);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->GetEntry() == ArcaneTank && UpdateVictim())
            DoMeleeAttackIfReady();
    }

    void HealReceived(Unit* healer, uint64& amount) override
    {
        if (!IsParticipant(*me, healer))
            amount = 0;
    }

    void DamageTaken(Unit* attacker, uint32& amount, DamageEffectType /*type*/) override
    {
        if (!attacker || !attacker->HasQuestObjectScope() || !IsParticipant(*me, attacker))
            amount = 0;
    }
};

class TarnishedHazardAI final : public ScriptedAI
{
public:
    using ScriptedAI::ScriptedAI;

    void AttackStart(Unit* target) override
    {
        if (IsParticipant(*me, target))
            ScriptedAI::AttackStart(target);
    }

    void DamageTaken(Unit* attacker, uint32& amount, DamageEffectType /*type*/) override
    {
        if (!IsParticipant(*me, attacker))
            amount = 0;
        if (me->GetEntry() == TimeBomb)
        {
            if (amount)
                Bounce();
            amount = 0;
        }
    }

    void DamageDealt(Unit* victim, uint32& amount, DamageEffectType /*type*/) override
    {
        if (!IsParticipant(*me, victim))
            amount = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        Player* owner = EncounterOwner(*me);
        if (!owner || !IsFightingPlayer(*owner) || !FindActor(*owner, SpiritOfKairozdormu, KairozArena))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->GetEntry() == TimeBomb)
        {
            UpdateBomb(*owner, diff);
            return;
        }

        if (!UpdateVictim())
            return;
        if (_ability <= diff)
        {
            DoCastSelf(me->GetEntry() == Sands ? 176439 : 176459);
            _ability = 12000;
        }
        else
            _ability -= diff;
        DoMeleeAttackIfReady();
    }

private:
    void Bounce()
    {
        _fallTime = 5000;
        me->GetMotionMaster()->MovePoint(1, me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY(),
            me->GetHomePosition().GetPositionZ() + 8.f, false, 8.f);
    }

    void UpdateBomb(Player& owner, uint32 diff)
    {
        if (_age >= 22000)
        {
            me->DespawnOrUnsummon();
            return;
        }
        _age += diff;
        if (_fallTime)
        {
            if (_fallTime > diff)
            {
                _fallTime -= diff;
                return;
            }
            _fallTime = 0;
            me->GetMotionMaster()->MovePoint(2, me->GetHomePosition(), false, 1.65f);
        }

        if (!me->IsWithinDistInMap(&owner, 2.0f))
            return;
        Bounce();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != 2 || _fallTime || me->GetEntry() != TimeBomb)
            return;
        DoCastSelf(176367, true);
        me->DespawnOrUnsummon();
    }

    uint32 _ability = 8500, _age = 0, _fallTime = 750;
};

enum BronzeEvent : uint32
{
    IntroSpirit = 1, IntroChromie, Engage, AllyActions, Supernova, ThrowBombs, SandBolt, SpawnSands,
    StingingField, RestoreArcaneTank, DragonChange, DragonTail, DragonBreath, DragonRipples, TimeBlip
};

class TarnishedSpiritAI final : public ScriptedAI
{
public:
    using ScriptedAI::ScriptedAI;

    void Begin(BronzeRole role, Creature& khadgar, Creature& chromie, Creature* arcaneTank)
    {
        _role = role;
        _khadgar = khadgar.GetGUID();
        _chromie = chromie.GetGUID();
        _arcaneTank = arcaneTank ? arcaneTank->GetGUID() : ObjectGuid::Empty;
        _events.ScheduleEvent(IntroSpirit, 3000);
        _events.ScheduleEvent(IntroChromie, 6500);
        _events.ScheduleEvent(Engage, 8500);
    }

    void AttackStart(Unit* victim) override
    {
        if (_engaged && IsParticipant(*me, victim))
            ScriptedAI::AttackStart(victim);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& amount, DamageEffectType /*type*/) override
    {
        auto* owner = EncounterOwner(*me);
        if (!_engaged || _ending || !owner || !IsFightingPlayer(*owner) || !IsParticipant(*me, attacker))
        {
            amount = 0;
            return;
        }
        if (_dragon)
        {
            if (!_warnedRipples && amount >= me->GetHealth() - std::min(me->GetHealth(), me->GetMaxHealth() / 3))
            {
                _warnedRipples = true;
                _events.ScheduleEvent(DragonRipples, 1200);
            }
            return;
        }
        if (!_asked && amount >= me->GetHealth() - std::min(me->GetHealth(), me->CountPctFromMaxHealth(65)))
        {
            _asked = true;
            if (auto* khadgar = Actor(_khadgar))
                Speak(*khadgar, *owner, 86997, 44976);
        }
        uint64 const lowerLimit = std::max<uint64>(me->GetMaxHealth() / 2, 1);
        if (me->GetHealth() > lowerLimit && me->GetHealth() - lowerLimit <= amount)
        {
            amount = uint32(me->GetHealth() - lowerLimit);
            if (!_transforming)
            {
                _transforming = true;
                Speak(*me, *owner, 86998, 46600);
                _events.ScheduleEvent(DragonChange, 6000);
            }
        }
        else if (me->GetHealth() <= lowerLimit)
            amount = 0;
    }

    void DamageDealt(Unit* victim, uint32& amount, DamageEffectType /*type*/) override
    {
        if (_ending || !IsParticipant(*me, victim))
            amount = 0;
    }

    void OnAddThreat(Unit* victim, float& threat, SpellSchoolMask /*school*/, SpellInfo const* /*spell*/) override
    {
        if (!IsParticipant(*me, victim))
            threat = 0.f;
    }

    void EnterEvadeMode() override
    {
        Finish(EncounterOwner(*me), false);
    }

    void DoAction(int32 const /*action*/) override
    {
        Finish(EncounterOwner(*me), false);
    }

    bool CanClaimVictory(Player const& player) const
    {
        return _victoryPending && !me->IsAlive() && IsFightingPlayer(player) &&
            !player.GetQuestObjectiveData(TarnishedBronze, VictoryCredit) && EncounterOwner(*me) == &player;
    }

    void JustDied(Unit* killer) override
    {
        auto* owner = EncounterOwner(*me);
        bool const victory = _engaged && _dragon && owner && IsFightingPlayer(*owner) &&
            IsParticipant(*me, killer);
        if (victory)
        {
            Speak(*me, *owner, 87000, 46601);
            if (auto* khadgar = Actor(_khadgar))
                Speak(*khadgar, *owner, 87012, 44982);
            _victoryPending = true;
            owner->CastSpell(owner, Victory, true);
            _victoryPending = false;
        }
        Finish(owner, victory);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_ending)
            return;
        Player* owner = EncounterOwner(*me);
        auto* khadgar = Actor(_khadgar);
        auto* chromie = Actor(_chromie);
        if (!owner || !IsFightingPlayer(*owner) || !khadgar || !khadgar->IsAlive() || !chromie ||
            !chromie->IsAlive() || !_remaining || me->GetExactDist(&KairozArena) > FightRadius)
        {
            Finish(owner, false);
            return;
        }
        _remaining -= std::min(diff, _remaining);
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        if (uint32 event = _events.ExecuteEvent())
            RunEvent(event, *owner, *khadgar, *chromie);
        if (_engaged)
        {
            if (!UpdateVictim())
                AttackStart(Tank(*owner));
            DoMeleeAttackIfReady();
        }
    }

private:
    Creature* Actor(ObjectGuid guid) const
    {
        if (auto* actor = me->GetMap()->GetCreature(guid); actor && !actor->IsDespawn() &&
            actor->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock())
            return actor;
        return nullptr;
    }

    Unit* Tank(Player& owner) const
    {
        if (auto* elemental = Actor(_arcaneTank); elemental && elemental->IsAlive())
            return elemental;
        return &owner;
    }

    void RemoveHazards(bool bombsOnly)
    {
        for (auto iter = _hazards.begin(); iter != _hazards.end();)
        {
            auto* hazard = Actor(*iter);
            if (bombsOnly && hazard && hazard->GetEntry() != TimeBomb)
            {
                ++iter;
                continue;
            }
            if (hazard)
                hazard->DespawnOrUnsummon();
            iter = _hazards.erase(iter);
        }
    }

    void Finish(Player* owner, bool victory)
    {
        if (_ending)
            return;
        _ending = true;
        _events.Reset();
        RemoveHazards(false);
        me->RemoveAllAreaObjects();
        me->CombatStop(true);
        if (owner)
        {
            owner->RemoveAurasDueToSpell(PetrifyingBreathStack, me->GetGUID());
            owner->RemoveAurasDueToSpell(Petrified, me->GetGUID());
            if (!victory && IsFightingPlayer(*owner) && _engaged)
            {
                if (auto* khadgar = Actor(_khadgar))
                    Speak(*khadgar, *owner, 87006, 44980);
                if (auto* chromie = Actor(_chromie); chromie && chromie->IsAlive())
                {
                    Speak(*chromie, *owner, 87010, 43862);
                    chromie->CastSpell(owner, Rewind, true);
                }
            }
            for (auto const& roles : Roles)
                owner->RemoveAurasDueToSpell(roles.Aura);
        }
        for (auto const& guid : {_khadgar, _chromie, _arcaneTank})
            if (auto* ally = Actor(guid))
            {
                ally->CombatStop(true);
                ally->DespawnOrUnsummon();
            }
        me->DespawnOrUnsummon(victory ? 7000 : 0);
    }

    void AddHazard(Player& owner, uint32 entry, uint32 spell, float dx, float dy)
    {
        auto const point = OnGround(*me->GetMap(), KairozArena, dx, dy);
        bool const bomb = entry == TimeBomb;
        auto* hazard = PlaceEncounterActor(owner, entry, spell, point, bomb);
        if (!hazard)
            return;
        _hazards.push_back(hazard->GetGUID());
        hazard->setFaction(me->getFaction());
        if (bomb)
        {
            hazard->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            hazard->SetReactState(REACT_PASSIVE);
            hazard->CastSpell(hazard, 176365, true);
            hazard->CastSpell(hazard, 176366, true);
            hazard->GetMotionMaster()->MovePoint(3, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ() + 8.f, false, 20.f);
        }
        else
        {
            hazard->SetNoCallAssistance(true);
            hazard->SetNoSearchAssistance(true);
            hazard->SetReactState(REACT_AGGRESSIVE);
            hazard->AI()->AttackStart(entry == Sands ? &owner : Tank(owner));
        }
    }

    void Support(Player& owner, Creature& khadgar, Creature& chromie)
    {
        khadgar.CastSpell(me, 171030, TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
        if (_role == BronzeRole::Heal)
            chromie.CastSpell(me, 177566, TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
        else if (!owner.IsFullHealth() || !khadgar.IsFullHealth() || !chromie.IsFullHealth())
            chromie.CastSpell(&chromie, 170994, false);
        if (_role != BronzeRole::Tank)
        {
            auto* elemental = Actor(_arcaneTank);
            if (elemental && elemental->IsAlive())
            {
                elemental->AI()->AttackStart(me);
                me->AddThreat(elemental, 5000.f);
            }
            else if (!_events.GetNextEventTime(RestoreArcaneTank))
                _events.ScheduleEvent(RestoreArcaneTank, 9000);
        }
    }

    void RunEvent(uint32 event, Player& owner, Creature& khadgar, Creature& chromie)
    {
        switch (event)
        {
            case IntroSpirit:
                DoCastSelf(Appearance, true);
                Speak(*me, owner, 86995, 46599);
                break;
            case IntroChromie:
                Speak(chromie, owner, 86996, 43851);
                break;
            case Engage:
                _engaged = true;
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                me->SetReactState(REACT_AGGRESSIVE);
                AttackStart(Tank(owner));
                me->AddThreat(Tank(owner), 100000.f);
                _events.ScheduleEvent(AllyActions, 1800);
                _events.ScheduleEvent(Supernova, 16000);
                _events.ScheduleEvent(ThrowBombs, 9000);
                _events.ScheduleEvent(SandBolt, 6000);
                _events.ScheduleEvent(SpawnSands, 28000);
                _events.ScheduleEvent(StingingField, 14000);
                break;
            case AllyActions:
                Support(owner, khadgar, chromie);
                _events.ScheduleEvent(AllyActions, 3200);
                break;
            case Supernova:
                khadgar.CastSpell(&khadgar, 176465, TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
                if (auto* elemental = Actor(_arcaneTank); elemental && elemental->IsAlive())
                    elemental->CastSpell(elemental, 176646, true);
                _events.ScheduleEvent(Supernova, 18000);
                break;
            case ThrowBombs:
                AddHazard(owner, TimeBomb, 176362, -10.f, 4.f);
                AddHazard(owner, TimeBomb, 176362, -2.f, -9.f);
                _events.ScheduleEvent(ThrowBombs, 18000);
                break;
            case SandBolt:
                if (auto* victim = me->getVictim())
                    DoCast(victim, 177570);
                _events.ScheduleEvent(SandBolt, 9000);
                break;
            case SpawnSands:
                if (_greaterSands)
                    AddHazard(owner, Sands, 177447, 2.f, -10.f);
                else
                    for (int32 offset = -2; offset <= 2; ++offset)
                        AddHazard(owner, LesserSands, 177448, -10.f + float(offset) * 2.f, 5.f);
                _greaterSands = !_greaterSands;
                _events.ScheduleEvent(SpawnSands, 35000);
                break;
            case StingingField:
                me->CastSpell(owner.GetPosition(), SandField, true);
                _events.ScheduleEvent(StingingField, 34000);
                break;
            case RestoreArcaneTank:
                if (auto* elemental = PlaceEncounterActor(owner, ArcaneTank, SummonArcaneTank, khadgar.GetPosition()))
                {
                    elemental->setFaction(owner.getFaction());
                    elemental->SetNoCallAssistance(true);
                    elemental->SetNoSearchAssistance(true);
                    _arcaneTank = elemental->GetGUID();
                    elemental->AI()->AttackStart(me);
                    me->AddThreat(elemental, 100000.f);
                }
                break;
            case DragonChange:
                if (me->CastSpell(me, DragonForm, true) != SPELL_CAST_OK || !me->HasAura(DragonForm))
                {
                    Finish(&owner, false);
                    return;
                }
                _dragon = true;
                Speak(*me, owner, 86999, 47376);
                RemoveHazards(true);
                for (auto firstPhase : {ThrowBombs, SandBolt, SpawnSands, StingingField})
                    _events.CancelEvent(firstPhase);
                _events.ScheduleEvent(DragonTail, 7000);
                _events.ScheduleEvent(DragonBreath, 12000);
                _events.ScheduleEvent(TimeBlip, 7000);
                break;
            case TimeBlip:
                DoCastSelf(176459);
                _events.ScheduleEvent(TimeBlip, 13000);
                break;
            case DragonTail:
                DoCastSelf(176463);
                _events.ScheduleEvent(DragonTail, 13000);
                break;
            case DragonBreath:
                DoCastSelf(PetrifyingBreath);
                _events.ScheduleEvent(DragonBreath, 21000);
                break;
            case DragonRipples:
                Speak(*me, owner, 90574, 0);
                DoCastSelf(Ripples);
                _events.ScheduleEvent(DragonRipples, 24000);
                break;
            default:
                break;
        }
    }

    EventMap _events;
    BronzeRole _role = BronzeRole::Damage;
    ObjectGuid _khadgar, _chromie, _arcaneTank;
    std::vector<ObjectGuid> _hazards;
    uint32 _remaining = EncounterLifetime - 5000;
    bool _engaged = false, _transforming = false, _dragon = false, _victoryPending = false, _ending = false;
    bool _asked = false, _warnedRipples = false, _greaterSands = true;
};

bool StartTarnishedBronze(Player& player, Creature& actor, uint32 role)
{
    if (role >= Roles.size())
        return false;
    auto const& spells = Roles[role];
    auto const khadgarPos = OnGround(*player.GetMap(), KairozArena, -7.f, -3.f);
    auto const chromiePos = OnGround(*player.GetMap(), KairozArena, -9.f, 5.f);
    auto* khadgar = PlaceEncounterActor(player, spells.KhadgarEntry, spells.KhadgarSummon, khadgarPos);
    auto* chromie = PlaceEncounterActor(player, spells.ChromieEntry, spells.ChromieSummon, chromiePos);
    auto* elemental = role == uint32(BronzeRole::Tank) ? nullptr :
        PlaceEncounterActor(player, ArcaneTank, SummonArcaneTank, OnGround(*player.GetMap(), KairozArena, -3.f, -1.f));
    auto* spirit = PlaceEncounterActor(player, SpiritOfKairozdormu, SummonSpirit, KairozArena);
    auto* ai = spirit && spirit->IsAIEnabled ? dynamic_cast<TarnishedSpiritAI*>(spirit->AI()) : nullptr;
    if (!khadgar || !chromie || (!elemental && role != uint32(BronzeRole::Tank)) || !ai ||
        player.CastSpell(&player, spells.Aura, true) != SPELL_CAST_OK || !player.HasAura(spells.Aura))
    {
        for (auto* summon : {spirit, khadgar, chromie, elemental})
            if (summon)
                summon->UnSummon();
        player.RemoveAurasDueToSpell(spells.Aura);
        return false;
    }

    spirit->setFaction(14);
    spirit->setActive(true);
    spirit->SetNoCallAssistance(true);
    spirit->SetNoSearchAssistance(true);
    spirit->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    for (auto* ally : {khadgar, chromie, elemental})
        if (ally)
        {
            ally->setFaction(player.getFaction());
            ally->SetNoCallAssistance(true);
            ally->SetNoSearchAssistance(true);
        }

    ai->Begin(BronzeRole(role), *khadgar, *chromie, elemental);
    Speak(*khadgar, player, spells.KhadgarLine, spells.KhadgarSound);
    if (spells.ChromieLine)
        Speak(*chromie, player, spells.ChromieLine, spells.ChromieSound);
    actor.DespawnOrUnsummon();
    if (auto* guide = FindActor(player, Chromie, Glade))
        guide->DespawnOrUnsummon();
    return true;
}

class player_nagrand_tarnished_bronze final : public PlayerScript
{
public:
    player_nagrand_tarnished_bronze() : PlayerScript("player_nagrand_tarnished_bronze") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* spirit = FindFight(*player))
            spirit->AI()->DoAction(0);
        ClearStaleRole(*player);
    }

    void OnLogin(Player* player) override
    {
        ClearStaleRole(*player);
    }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        bool const hasRole = std::ranges::any_of(Roles, [player](RoleSpells const& role) { return player->HasAura(role.Aura); });
        if (!hasRole && player->GetQuestStatus(TarnishedBronze) != QUEST_STATUS_INCOMPLETE)
            return;

        auto* spirit = FindFight(*player);
        if (!spirit)
        {
            if (hasRole)
                ClearStaleRole(*player);
        }
        else if (!hasRole || !IsFightingPlayer(*player))
            spirit->AI()->DoAction(0);
    }

private:
    static Creature* FindFight(Player& player)
    {
        if (player.GetMapId() != MapId || !player.GetMap())
            return nullptr;
        auto* spirit = FindActor(player, SpiritOfKairozdormu, KairozArena);
        return spirit && spirit->IsAIEnabled ? spirit : nullptr;
    }

    static void ClearStaleRole(Player& player)
    {
        for (auto const& role : Roles)
            player.RemoveAurasDueToSpell(role.Aura);
    }
};

class spell_nagrand_tarnished_role final : public AuraScript
{
    PrepareAuraScript(spell_nagrand_tarnished_role);

    bool CheckAreaTarget(Unit* target)
    {
        auto* caster = GetCaster();
        if (!caster)
            return false;
        if (target == caster)
            return true;
        auto const scope = target->GetQuestObjectScope().lock();
        return scope && !target->IsQuestObjectExpired() && scope->Owner == caster->GetGUID() &&
            (target->GetEntry() == KhadgarTank || target->GetEntry() == KhadgarDamage ||
                target->GetEntry() == ChromieHeal || target->GetEntry() == ChromieDamage || target->GetEntry() == ArcaneTank);
    }

    void Register() override
    {
        DoCheckAreaTarget += AuraCheckAreaTargetFn(spell_nagrand_tarnished_role::CheckAreaTarget);
    }
};

class spell_nagrand_kairoz_victory final : public SpellScript
{
    PrepareSpellScript(spell_nagrand_kairoz_victory);

    void CheckVictory(SpellEffIndex index)
    {
        auto* target = GetHitUnit();
        auto* player = target ? target->ToPlayer() : nullptr;
        if (player && GetCaster() == player)
            for (auto const& guid : *player->GetSummonList(SpiritOfKairozdormu))
                if (auto* spirit = player->GetMap()->GetCreature(guid); spirit && spirit->IsAIEnabled)
                    if (auto* ai = dynamic_cast<TarnishedSpiritAI*>(spirit->AI()); ai && ai->CanClaimVictory(*player))
                        return;
        PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nagrand_kairoz_victory::CheckVictory, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }
};

class spell_nagrand_kairoz_ripples final : public SpellScript
{
    PrepareSpellScript(spell_nagrand_kairoz_ripples);

    void Filter(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return !caster->IsWithinLOSInMap(target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nagrand_kairoz_ripples::Filter, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_nagrand_kairoz_petrifying_breath final : public AuraScript
{
    PrepareAuraScript(spell_nagrand_kairoz_petrifying_breath);

    void Petrify(AuraEffect const* effect)
    {
        if (GetStackAmount() < PetrificationStacks)
            return;

        auto* caster = GetCaster();
        auto* spirit = caster ? caster->ToCreature() : nullptr;
        auto* target = GetTarget();
        if (!spirit || spirit->GetEntry() != SpiritOfKairozdormu || !spirit->IsAlive() || !spirit->HasAura(DragonForm) ||
            !target || !target->IsAlive() || !IsParticipant(*spirit, target) || target->HasAura(Petrified, spirit->GetGUID()))
            return;

        auto* owner = EncounterOwner(*spirit);
        if (!owner || !IsFightingPlayer(*owner))
            return;

        // Petrified is self-targeted and removes the breath stacks itself.
        target->CastSpell(target, Petrified, true, nullptr, effect, spirit->GetGUID());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nagrand_kairoz_petrifying_breath::Petrify, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class at_nagrand_stinging_sands final : public AreaTriggerAI
{
public:
    using AreaTriggerAI::AreaTriggerAI;

    void CalculateDuration(int32& duration) override
    {
        if (auto* caster = at->GetCaster(); caster && caster->GetEntry() == SpiritOfKairozdormu &&
            at->GetSpellId() == SandField && at->InheritQuestObjectScope(caster))
            if (auto const scope = at->GetQuestObjectScope().lock())
            {
                at->AddPlayerInPersonnalVisibilityList(scope->Owner);
                duration = 30000;
            }
    }

    bool IsValidTarget(Unit* caster, Unit* target, AreaTriggerActionMoment /*moment*/) override
    {
        auto* creature = caster ? caster->ToCreature() : nullptr;
        return creature && creature->GetEntry() == SpiritOfKairozdormu && at->HasQuestObjectScope() &&
            !at->IsQuestObjectExpired() && IsParticipant(*creature, target);
    }

    void OnUnitEnter(Unit* target) override
    {
        if (auto* caster = at->GetCaster(); IsValidTarget(caster, target, AT_ACTION_MOMENT_ENTER))
            caster->AddAura(StingingSands, target);
    }

    void OnUnitExit(Unit* target) override
    {
        if (target)
            target->RemoveAurasDueToSpell(StingingSands, at->GetCasterGUID());
    }
};
}

void AddSC_nagrand_tarnished_bronze()
{
    RegisterCreatureAI(TarnishedSpiritAI);
    RegisterCreatureAI(TarnishedAllyAI);
    RegisterCreatureAI(TarnishedHazardAI);
    RegisterAuraScript(spell_nagrand_tarnished_role);
    RegisterSpellScript(spell_nagrand_kairoz_victory);
    RegisterSpellScript(spell_nagrand_kairoz_ripples);
    RegisterAuraScript(spell_nagrand_kairoz_petrifying_breath);
    RegisterAreaTriggerAI(at_nagrand_stinging_sands);
    new player_nagrand_tarnished_bronze();
}
}

#endif
