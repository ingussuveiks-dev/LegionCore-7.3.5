#pragma once

#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace NetherstormDimensius
{
constexpr uint32 MapId = 530, QuestId = 10439;
constexpr uint32 Saeed = 20985, Dimensius = 19554, SpawnOfDimensius = 21780;
constexpr uint32 ProtectorateAvenger = 21805;
constexpr uint32 Consume = 37422;
constexpr uint32 ConduitDestroyed = 1;
constexpr uint64 SaeedSpawn = 27379, BossSpawn = 23634;
constexpr uint32 StartMarch = GOSSIP_ACTION_INFO_DEF + 1, StartAttack = GOSSIP_ACTION_INFO_DEF + 2;
constexpr uint32 CaptainMenu = 8228, CaptainReadyMenu = 8230;
constexpr uint32 Protected = UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE;
constexpr std::array<uint32, 5> ShadowRain{37399, 37405, 37397, 37396, 37409};

// First halt at 16 for the player's confirmation, then challenge Dimensius at 18.
static std::array<Position, 18> const Route{{
    {4254.23f, 2108.69f, 144.247f}, {4239.06f, 2114.86f, 146.952f}, {4225.45f, 2118.14f, 152.244f},
    {4211.32f, 2107.93f, 156.698f}, {4206.56f, 2104.48f, 160.319f}, {4178.02f, 2075.21f, 163.157f},
    {4175.38f, 2061.21f, 167.984f}, {4188.63f, 2023.80f, 184.663f}, {4173.80f, 1993.33f, 204.116f},
    {4142.52f, 1973.01f, 218.002f}, {4101.52f, 2007.56f, 230.967f}, {4092.63f, 2026.51f, 236.429f},
    {4059.49f, 2060.78f, 250.161f}, {4032.52f, 2077.06f, 254.449f}, {4001.34f, 2099.20f, 254.212f},
    {3993.95f, 2090.21f, 254.320f}, {3989.37f, 2083.43f, 256.391f}, {3951.24f, 2024.99f, 257.005f}
}};

struct ActorSpawn { uint32 Entry; uint64 Spawn; };
constexpr std::array<ActorSpawn, 9> Escort{{
    {20984, 27376}, {20984, 27377}, {20984, 27378}, {21783, 29681}, {21783, 29682},
    {21805, 29763}, {21805, 29764}, {21805, 29765}, {21805, 29766}
}};

inline Creature* Find(Creature const& from, uint32 entry, uint64 spawn)
{
    return from.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
}

class CaptainAI;

class DimensiusAI final : public Scripted_NoMovementAI
{
public:
    explicit DimensiusAI(Creature* creature) : Scripted_NoMovementAI(creature), _adds(creature) { }

    void Reset() override
    {
        _captain.Clear();
        _adds.DespawnAll();
        _events.Reset();
        _summoned = false;
        _rainTimer = 0;
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, Protected);
        me->SetDisplayId(20011);
    }

    bool Open(Creature& captain)
    {
        if (me->GetDBTableGUIDLow() != BossSpawn || !me->IsAlive() || !_captain.IsEmpty() || !me->IsWithinDistInMap(&captain, 40.0f))
            return false;

        _captain = captain.GetGUID();
        me->SetDisplayId(me->GetNativeDisplayId());
        me->RemoveFlag(UNIT_FIELD_FLAGS, Protected);
        me->SetReactState(REACT_AGGRESSIVE);
        AttackStart(&captain);
        _events.ScheduleEvent(37412, 5000);
        _events.ScheduleEvent(37500, 2000);
        _events.ScheduleEvent(Consume, 20000);
        Talk(0);
        return true;
    }

    void Close(ObjectGuid const& captain)
    {
        if (_captain != captain)
            return;
        if (me->IsAlive())
            EnterEvadeMode();
        else
            Reset();
    }

    void JustSummoned(Creature* add) override
    {
        _adds.Summon(add);
        add->SetReactState(REACT_PASSIVE);
        add->SetFacingToObject(me);
    }

    void SummonedCreatureDespawn(Creature* add) override { RemoveFeeder(add); }
    void SummonedCreatureDies(Creature* add, Unit*) override { RemoveFeeder(add); }
    void SetData(uint32 type, uint32 value) override
    {
        if (type == ConduitDestroyed && value == 1 && _captain.IsEmpty() && me->IsAlive() &&
            me->GetDBTableGUIDLow() == BossSpawn && me->GetMapId() == MapId)
            Talk(1);
    }
    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override;
    void JustDied(Unit* killer) override;
    void UpdateAI(uint32 diff) override;
    Creature* ConsumeTarget() const;

private:
    CaptainAI* Captain() const;
    void RemoveFeeder(Creature* add)
    {
        _adds.Despawn(add);
        me->RemoveAurasDueToSpell(37450, add->GetGUID());
        if (_rainTimer && _adds.empty())
        {
            me->InterruptNonMeleeSpells(false);
            for (uint32 spell : ShadowRain)
                me->RemoveAurasDueToSpell(spell);
            _rainTimer = 0;
        }
    }
    ObjectGuid _captain;
    SummonList _adds;
    EventMap _events;
    uint32 _rainTimer = 0;
    bool _summoned = false;
};

class CaptainAI final : public ScriptedAI
{
public:
    explicit CaptainAI(Creature* creature) : ScriptedAI(creature) { }

    bool IsParticipant(Player const& player) const
    {
        return IsQuestPlayer(player) && player.GetQuestObjectiveData(QuestId, Saeed) == 1 &&
            std::find(_participants.begin(), _participants.end(), player.GetGUID()) != _participants.end();
    }

    bool IsEscort(Unit const& unit) const
    {
        return &unit == me || std::any_of(_allies.begin(), _allies.end(), [&](Ally const& ally) { return ally.Guid == unit.GetGUID(); });
    }

    Creature* NearestSoldier(Creature const& boss) const
    {
        if (_stage != Stage::Combat || _boss != boss.GetGUID())
            return nullptr;

        Creature* target = nullptr;
        float distance = 25.0f;
        for (Ally const& enlisted : _allies)
            if (Creature* soldier = me->GetMap()->GetCreature(enlisted.Guid); soldier && soldier->IsAlive() &&
                boss.GetExactDist(soldier) < distance && boss.IsWithinDistInMap(soldier, distance) && boss.IsWithinLOSInMap(soldier))
            {
                target = soldier;
                distance = boss.GetExactDist(soldier);
            }
        return target;
    }

    uint32 Option(Player const& player) const
    {
        if (!IsQuestPlayer(player) || !me->IsAlive() || me->GetDBTableGUIDLow() != SaeedSpawn ||
            me->GetMapId() != MapId || !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) || me->isInCombat())
            return 0;
        if (_stage == Stage::Camp)
            return StartMarch;
        if (_stage == Stage::Ready && IsParticipant(player))
            return StartAttack;
        return 0;
    }

    void Select(Player& player, uint32 action)
    {
        if (!action || Option(player) != action)
            return;
        if (action == StartAttack)
        {
            _stage = Stage::Approach;
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            Talk(2);
            MoveNext();
            return;
        }

        _leader = player.GetGUID();
        _camp = me->GetHomePosition();
        _campWalking = me->IsWalking();
        _stage = Stage::March;
        _expires = 300000;
        _absence = 0;
        _point = 0;
        Enlist(player);
        if (Group* party = player.GetGroup())
            for (GroupReference* ref = party->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->getSource(); member && member != &player && IsQuestPlayer(*member) && member->IsAtGroupRewardDistance(me))
                    Enlist(*member);

        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->setFaction(1807);
        me->SetWalk(false);
        for (ActorSpawn const& spawn : Escort)
            if (Creature* ally = Find(*me, spawn.Entry, spawn.Spawn); ally && ally->IsAlive() && !ally->isInCombat() && ally->IsWithinDistInMap(me, 30.0f))
            {
                _allies.push_back({ally->GetGUID(), ally->GetHomePosition(), ally->IsWalking()});
                ally->setFaction(1807);
                ally->SetWalk(false);
            }
        Follow();
        Talk(0);
        MoveNext();
    }

    void Reset() override { ReturnToCamp(false); }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE || !IsMarching() || point != _point || !point || point > Route.size() ||
            me->GetExactDist(&Route[point - 1]) > 4.0f)
            return;

        if (point == 16)
        {
            _stage = Stage::Ready;
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            Talk(1);
        }
        else if (point == Route.size())
        {
            _stage = Stage::Challenge;
            _delay = 3000;
            Talk(3);
        }
        else
            _next = true;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (IsMarching() && who->IsCreature() && !who->GetAffectingPlayer() && !me->getVictim() &&
            me->IsWithinDistInMap(who, 10.0f) && me->IsWithinLOSInMap(who))
            if (Player* leader = Leader(); leader && leader->IsValidAttackTarget(who))
            {
                me->SetHomePosition(me->GetPosition());
                AttackStart(who);
            }
    }

    void EnterCombat(Unit* victim) override
    {
        if (IsMarching() || _stage == Stage::Ready)
            me->SetHomePosition(me->GetPosition());
        for (Ally const& enrolled : _allies)
            if (Creature* ally = me->GetMap()->GetCreature(enrolled.Guid); ally && ally->IsAlive() && ally->IsWithinDistInMap(me, 35.0f))
            {
                ally->SetHomePosition(ally->GetPosition());
                ally->AI()->AttackStart(victim);
            }
    }

    void EnterEvadeMode() override
    {
        if (!IsMarching() && _stage != Stage::Ready)
        {
            ReturnToCamp(true);
            return;
        }
        me->CombatStop(true);
        me->getThreatManager().clearReferences();
        Follow();
        if (IsMarching())
            MoveCurrent();
    }

    void JustDied(Unit*) override
    {
        if (Player* leader = Leader(); leader && IsParticipant(*leader))
            leader->FailQuest(QuestId);
        ReturnToCamp(false);
    }

    void BossDied()
    {
        if (_stage == Stage::Combat)
        {
            _stage = Stage::VictoryLine;
            _delay = 3000;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == Stage::Camp)
            return;
        if (_stage == Stage::VictoryLine || _stage == Stage::VictoryReturn)
        {
            if (_delay > diff)
                _delay -= diff;
            else if (_stage == Stage::VictoryReturn)
                ReturnToCamp(true);
            else
            {
                if (Creature* avenger = VictorySpeaker())
                    avenger->AI()->Talk(0);
                _stage = Stage::VictoryReturn;
                _delay = 4000;
            }
            return;
        }

        Player* leader = Leader();
        if (!leader || !IsParticipant(*leader) || !me->IsWithinDistInMap(leader, 90.0f))
            _absence += diff;
        else
            _absence = 0;
        if (_absence >= 12000 || _expires <= diff)
        {
            ReturnToCamp(true);
            return;
        }
        _expires -= diff;

        if (_stage == Stage::Challenge)
        {
            if (_delay > diff)
                _delay -= diff;
            else if (Creature* boss = Find(*me, Dimensius, BossSpawn))
            {
                auto* ai = dynamic_cast<DimensiusAI*>(boss->AI());
                me->SetHomePosition(me->GetPosition());
                if (ai && ai->Open(*me))
                {
                    _boss = boss->GetGUID();
                    _stage = Stage::Combat;
                    AttackStart(boss);
                }
                else
                    ReturnToCamp(true);
            }
            else
                ReturnToCamp(true);
            return;
        }

        if (UpdateVictim())
        {
            if (_cleave <= diff)
            {
                me->CastSpell(me->getVictim(), 15496, false);
                _cleave = 8000;
            }
            else
                _cleave -= diff;
            DoMeleeAttackIfReady();
        }
        else if (IsMarching())
        {
            if (_next)
            {
                _next = false;
                MoveNext();
            }
            else if (_movementTimeout <= diff)
                ReturnToCamp(true);
            else
                _movementTimeout -= diff;
        }
    }

private:
    enum class Stage : uint8 { Camp, March, Ready, Approach, Challenge, Combat, VictoryLine, VictoryReturn };
    struct Ally { ObjectGuid Guid; Position Home; bool Walking; };

    static bool IsQuestPlayer(Player const& player) { return player.IsAlive() && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; }
    Player* Leader() const { return _leader.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(*me, _leader); }
    bool IsMarching() const { return _stage == Stage::March || _stage == Stage::Approach; }

    void Enlist(Player& player)
    {
        _participants.push_back(player.GetGUID());
        if (!player.GetQuestObjectiveData(QuestId, Saeed))
            player.KilledMonsterCredit(Saeed, me->GetGUID());
    }

    void MoveCurrent()
    {
        if (_point && _point <= Route.size())
        {
            _movementTimeout = 24000;
            me->GetMotionMaster()->MovePoint(_point, Route[_point - 1]);
        }
    }

    void MoveNext()
    {
        ++_point;
        MoveCurrent();
    }

    void Follow()
    {
        for (std::size_t index = 0; index < _allies.size(); ++index)
            if (Creature* ally = me->GetMap()->GetCreature(_allies[index].Guid); ally && ally->IsAlive() && !ally->getVictim())
                ally->GetMotionMaster()->MoveFollow(me, 3.0f + float(index / 3) * 2.0f, 2.4f + float(index % 3) * 0.7f);
    }

    Creature* VictorySpeaker() const
    {
        Creature* speaker = nullptr;
        float distance = 0.0f;
        for (Ally const& enlisted : _allies)
            if (Creature* ally = me->GetMap()->GetCreature(enlisted.Guid); ally && ally->GetEntry() == ProtectorateAvenger &&
                ally->IsAlive() && ally->AI() && me->IsWithinDistInMap(ally, 40.0f))
            {
                float const candidate = me->GetExactDist(ally);
                if (!speaker || candidate < distance)
                {
                    speaker = ally;
                    distance = candidate;
                }
            }
        return speaker;
    }

    void ReturnToCamp(bool teleport)
    {
        bool const wasActive = _stage != Stage::Camp;
        bool const victory = _stage == Stage::VictoryReturn;
        _stage = Stage::Camp;
        if (!_boss.IsEmpty())
        {
            if (Creature* boss = me->GetMap()->GetCreature(_boss))
                if (auto* ai = dynamic_cast<DimensiusAI*>(boss->AI()))
                    ai->Close(me->GetGUID());
            _boss.Clear();
        }
        for (Ally const& enrolled : _allies)
            if (Creature* ally = me->GetMap()->GetCreature(enrolled.Guid))
            {
                ally->CombatStop(true);
                ally->getThreatManager().clearReferences();
                ally->RestoreFaction();
                ally->SetHomePosition(enrolled.Home);
                ally->SetWalk(enrolled.Walking);
                if (ally->IsAlive())
                {
                    ally->GetMotionMaster()->Clear(false);
                    if (victory)
                        ally->CastSpell(ally, 35517, true);
                    ally->NearTeleportTo(ally->GetHomePosition());
                }
            }
        _allies.clear();
        _participants.clear();
        _leader.Clear();
        _next = false;
        _cleave = 4000;
        me->CombatStop(true);
        me->getThreatManager().clearReferences();
        me->RestoreFaction();
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        if (wasActive)
        {
            me->SetHomePosition(_camp);
            me->SetWalk(_campWalking);
        }
        if (wasActive && me->IsAlive())
        {
            me->GetMotionMaster()->Clear(false);
            if (teleport)
                me->CastSpell(me, 35517, true);
            me->NearTeleportTo(me->GetHomePosition());
        }
    }

    Stage _stage = Stage::Camp;
    ObjectGuid _leader, _boss;
    Position _camp;
    std::vector<ObjectGuid> _participants;
    std::vector<Ally> _allies;
    uint32 _point = 0, _expires = 0, _absence = 0, _movementTimeout = 0, _delay = 0, _cleave = 4000;
    bool _next = false, _campWalking = false;
};

inline CaptainAI* DimensiusAI::Captain() const
{
    if (Creature* captain = _captain.IsEmpty() ? nullptr : me->GetMap()->GetCreature(_captain))
        return dynamic_cast<CaptainAI*>(captain->AI());
    return nullptr;
}

inline Creature* DimensiusAI::ConsumeTarget() const
{
    if (CaptainAI* captain = Captain())
        return captain->NearestSoldier(*me);
    return nullptr;
}

inline void DimensiusAI::DamageTaken(Unit* attacker, uint32& damage, DamageEffectType)
{
    CaptainAI* captain = Captain();
    if (!captain || !attacker)
        damage = 0;
    else if (Player* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
    {
        if (!captain->IsParticipant(*player))
            damage = 0;
    }
    else if (!captain->IsEscort(*attacker))
        damage = 0;
    else if (damage >= me->GetHealth())
        damage = me->GetHealth() - 1;
}

inline void DimensiusAI::JustDied(Unit*)
{
    _adds.DespawnAll();
    if (CaptainAI* captain = Captain())
        captain->BossDied();
}

inline void DimensiusAI::UpdateAI(uint32 diff)
{
    if (_captain.IsEmpty())
        return;
    if (!_summoned && me->HealthBelowPct(75))
    {
        _summoned = true;
        for (uint8 index = 0; index < 4; ++index)
        {
            Position pos = me->GetPosition();
            me->MovePositionToFirstCollision(pos, 24.0f, float(index) * float(M_PI) / 2.0f);
            me->SummonCreature(SpawnOfDimensius, pos, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 120000);
        }
        if (!_adds.empty())
            _rainTimer = 5000;
    }
    if (_rainTimer)
    {
        if (_rainTimer <= diff)
        {
            me->InterruptNonMeleeSpells(false);
            // Feeding suppresses ordinary casts while the encounter produces Shadow Rain.
            me->CastSpell(me, ShadowRain[urand(0, ShadowRain.size() - 1)], true);
            _rainTimer = 5000;
        }
        else
            _rainTimer -= diff;
        return;
    }
    if (!UpdateVictim())
        return;
    _events.Update(diff);
    if (me->HasUnitState(UNIT_STATE_CASTING))
        return;
    if (uint32 spell = _events.ExecuteEvent())
    {
        if (spell == Consume)
        {
            if (Creature* target = ConsumeTarget())
                me->CastSpell(target, spell, false);
            _events.ScheduleEvent(spell, 25000);
        }
        else
        {
            me->CastSpell(me->getVictim(), spell, false);
            _events.ScheduleEvent(spell, spell == 37412 ? 22000 : 4000);
        }
    }
    DoMeleeAttackIfReady();
}

class spell_dimensius_consume_soldier final : public SpellScript
{
    PrepareSpellScript(spell_dimensius_consume_soldier);

    Creature* Candidate() const
    {
        if (Creature* caster = GetCaster()->ToCreature(); caster && caster->GetDBTableGUIDLow() == BossSpawn && caster->GetMapId() == MapId)
            if (auto* ai = dynamic_cast<DimensiusAI*>(caster->AI()))
                return ai->ConsumeTarget();
        return nullptr;
    }

    SpellCastResult CheckCast() { return Candidate() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS; }
    void Select(WorldObject*& target) { target = Candidate(); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dimensius_consume_soldier::CheckCast);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dimensius_consume_soldier::Select, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class SaeedScript final : public CreatureScript
{
public:
    SaeedScript() : CreatureScript("npc_netherstorm_saeed") { }

    CreatureAI* GetAI(Creature* creature) const override { return new CaptainAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (auto* ai = dynamic_cast<CaptainAI*>(creature->AI()))
        {
            player->PlayerTalkClass->ClearMenus();
            uint32 const action = ai->Option(*player);
            uint32 const menu = action == StartAttack ? CaptainReadyMenu : CaptainMenu;
            player->PlayerTalkClass->GetGossipMenu().SetMenuId(menu);
            if (action)
                player->PlayerTalkClass->GetGossipMenu().AddMenuItem(menu, 0, GOSSIP_SENDER_MAIN, action);
            player->SEND_GOSSIP_MENU(action == StartAttack ? 10232 : 10229, creature->GetGUID());
        }
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender == GOSSIP_SENDER_MAIN)
            if (auto* ai = dynamic_cast<CaptainAI*>(creature->AI()))
                ai->Select(*player, action);
        player->CLOSE_GOSSIP_MENU();
        return true;
    }
};

class DimensiusScript final : public CreatureScript
{
public:
    DimensiusScript() : CreatureScript("npc_netherstorm_dimensius") { }
    CreatureAI* GetAI(Creature* creature) const override { return new DimensiusAI(creature); }
};

class FeederAI final : public Scripted_NoMovementAI
{
public:
    explicit FeederAI(Creature* creature) : Scripted_NoMovementAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (Creature* boss = summoner ? summoner->ToCreature() : nullptr; boss && boss->GetEntry() == Dimensius &&
            boss->GetDBTableGUIDLow() == BossSpawn && boss->GetMapId() == MapId)
            _boss = boss->GetGUID();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_boss.IsEmpty() || !_attempts)
            return;
        if (_delay > diff)
        {
            _delay -= diff;
            return;
        }
        Creature* boss = me->GetMap()->GetCreature(_boss);
        if (!boss || !boss->IsAlive() || boss->HasFlag(UNIT_FIELD_FLAGS, Protected) || boss->HasAura(37450, me->GetGUID()))
        {
            _attempts = 0;
            return;
        }
        --_attempts;
        _delay = 500;
        if (!me->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            me->CastSpell(boss, 37450, false);
    }

private:
    ObjectGuid _boss;
    uint32 _delay = 500;
    uint8 _attempts = 3;
};

class FeederScript final : public CreatureScript
{
public:
    FeederScript() : CreatureScript("npc_netherstorm_dimensius_feeder") { }
    CreatureAI* GetAI(Creature* creature) const override { return new FeederAI(creature); }
};
}
