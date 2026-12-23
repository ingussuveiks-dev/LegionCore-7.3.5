#pragma once

#include "NetherstormSalhadaar.h"
#include <bitset>

namespace NetherstormSalhadaar
{
    constexpr uint32 King = 20454, Conduit = 20769, Mirror = 21425;
    constexpr uint64 KingSpawn = 26090;
    constexpr std::array<uint64, 3> ConduitSpawns{260451, 260452, 260453};
    constexpr uint32 ConduitShield = 45537, GravityFlux = 36533, Stasis = 36527;
    constexpr uint32 FirstMirror = 36848, SecondMirror = 36847;
    constexpr uint32 PeacefulFaction = 35, HostileFaction = 1796;
    constexpr float DisruptorRange = 10.0f;
    constexpr uint32 SetupTimeout = 2 * MINUTE * IN_MILLISECONDS;
    constexpr uint32 PullTimeout = 12 * IN_MILLISECONDS;
    constexpr uint32 BarrierFlags = UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE;

    Creature* Placed(Map& map, uint32 entry, uint64 spawn)
    {
        return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    }

    bool CanUse(Player const& player)
    {
        return player.IsInWorld() && player.IsAlive() && !player.IsBeingTeleported() &&
            player.GetMapId() == MapId && player.GetInstanceId() == 0 &&
            player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
    }

    class KingAI final : public ScriptedAI
    {
    public:
        explicit KingAI(Creature* creature) : ScriptedAI(creature), _mirrors(me) { }

        void Reset() override
        {
            _mirrors.DespawnAll();
            _disrupted.reset();
            _starter.Clear();
            _group.Clear();
            _pullTarget.Clear();
            _attempt.reset();
            _remaining = 0;
            _flux = urand(5000, 10000);
            _stasis = urand(15000, 25000);
            _mirrorCasts = 0;
            _mirrorFailures = 0;
            _mirrorRetry = 0;
            _released = false;
            // Some neighboring spawns are still loading when the boss is initialized.
            _restoreConduits = true;
            me->setFaction(PeacefulFaction);
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, BarrierFlags);
        }

        bool CanDisrupt(Player const& player) const
        {
            if (!CanUse(player) || _released || _restoreConduits || !me->IsAlive() || me->IsInEvadeMode() ||
                player.GetMap() != me->GetMap() || !player.InSamePhase(me))
                return false;
            if (_starter.IsEmpty())
                return true;
            if (!StarterPresent())
                return false;

            Group const* group = player.GetGroup();
            return player.GetGUID() == _starter || (!_group.IsEmpty() && group && group->GetGUID() == _group);
        }

        Creature* FindConduit(WorldObject const& origin) const
        {
            Creature* nearest = nullptr;
            float range = DisruptorRange;
            for (std::size_t index = 0; index < ConduitSpawns.size(); ++index)
            {
                Creature* conduit = Placed(*me->GetMap(), Conduit, ConduitSpawns[index]);
                if (_disrupted[index] || !conduit || !conduit->IsAlive() || conduit->IsDespawn() ||
                    !origin.InSamePhase(conduit) || !origin.IsWithinLOSInMap(conduit))
                    continue;
                float const distance = origin.GetExactDist(conduit);
                if (distance <= range)
                {
                    nearest = conduit;
                    range = distance;
                }
            }
            return nearest;
        }

        void Disrupt(Player& player, GameObject const& disruptor)
        {
            if (!CanDisrupt(player))
                return;
            Creature* conduit = FindConduit(disruptor);
            if (!conduit)
                return;
            if (_starter.IsEmpty())
            {
                auto receipt = player.GetQuestCancellationReceipt(Quest);
                if (!receipt || receipt->load(std::memory_order_acquire))
                    return;
                _attempt = receipt;
                _starter = player.GetGUID();
                if (Group const* group = player.GetGroup())
                    _group = group->GetGUID();
            }

            auto const slot = std::find(ConduitSpawns.begin(), ConduitSpawns.end(), conduit->GetDBTableGUIDLow());
            _disrupted.set(slot - ConduitSpawns.begin());
            me->RemoveAurasDueToSpell(ConduitShield, conduit->GetGUID());
            conduit->DespawnOrUnsummon(0, Seconds(600));
            _remaining = SetupTimeout;
            if (_disrupted.all())
            {
                _released = true;
                _pullTarget = player.GetGUID();
                _remaining = PullTimeout;
                me->setFaction(HostileFaction);
                me->SetReactState(REACT_DEFENSIVE);
                me->RemoveFlag(UNIT_FIELD_FLAGS, BarrierFlags);
                Talk(0);
                AttackStart(&player);
            }
        }

        void AttackStart(Unit* target) override
        {
            if (_released)
                ScriptedAI::AttackStart(target);
        }

        void DamageTaken(Unit*, uint32& damage, DamageEffectType) override
        {
            if (!_released)
                damage = 0;
        }

        void JustSummoned(Creature* summon) override
        {
            if (summon->GetEntry() != Mirror)
                return;
            _mirrors.Summon(summon);
            summon->setFaction(me->getFaction());
            summon->SetReactState(REACT_AGGRESSIVE);
            if (Unit* target = me->getVictim(); target && summon->AI())
                summon->AI()->AttackStart(target);
        }

        void SummonedCreatureDespawn(Creature* summon) override { _mirrors.Despawn(summon); }
        void JustDied(Unit*) override { _mirrors.DespawnAll(); }

        void UpdateAI(uint32 diff) override
        {
            if (_restoreConduits)
                RestoreConduits();
            if (!_released)
            {
                if (!_starter.IsEmpty() && (!StarterPresent() || _remaining <= diff))
                    Reset();
                else if (_remaining)
                    _remaining -= diff;
                return;
            }

            if (!me->isInCombat())
            {
                if (_remaining <= diff)
                    Reset();
                else
                {
                    _remaining -= diff;
                    if (Player* target = ObjectAccessor::GetPlayer(*me, _pullTarget);
                        target && CanUse(*target) && target->InSamePhase(me) && me->GetExactDist(target) <= 70.0f)
                        AttackStart(target);
                }
                return;
            }
            if (!UpdateVictim())
                return;

            _flux = diff >= _flux ? 0 : _flux - diff;
            _stasis = diff >= _stasis ? 0 : _stasis - diff;
            _mirrorRetry = diff >= _mirrorRetry ? 0 : _mirrorRetry - diff;
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (_mirrorCasts < 2 && !_mirrorRetry && me->HealthBelowPct(25))
            {
                uint32 const spell = _mirrorCasts ? SecondMirror : FirstMirror;
                auto const result = me->CastSpell(me, spell, false);
                if (result == SPELL_CAST_OK)
                {
                    ++_mirrorCasts;
                    _mirrorFailures = 0;
                }
                else if (++_mirrorFailures >= 3)
                {
                    TC_LOG_WARN("scripts", "Salhadaar spawn %u failed to cast mirror %u (result %u)",
                        uint32(KingSpawn), spell, uint32(result));
                    ++_mirrorCasts;
                    _mirrorFailures = 0;
                }
                _mirrorRetry = 1000;
            }
            else if (!_flux)
            {
                DoCast(me, GravityFlux);
                _flux = urand(15000, 25000);
            }
            else if (!_stasis)
            {
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 30.0f, true))
                    DoCast(target, Stasis);
                _stasis = urand(10000, 30000);
            }
            DoMeleeAttackIfReady();
        }

    private:
        bool StarterPresent() const
        {
            auto const receipt = _attempt.lock();
            Player* player = ObjectAccessor::GetPlayer(*me, _starter);
            if (!receipt || receipt->load(std::memory_order_acquire) || !player || !CanUse(*player) ||
                player->GetMap() != me->GetMap() || !player->InSamePhase(me) || me->GetExactDist(player) > 100.0f)
                return false;
            Group const* group = player->GetGroup();
            return _group.IsEmpty() ? !group : group && group->GetGUID() == _group;
        }

        void RestoreConduits()
        {
            _restoreConduits = false;
            for (uint64 spawn : ConduitSpawns)
            {
                if (Creature* conduit = Placed(*me->GetMap(), Conduit, spawn))
                {
                    if (!conduit->IsAlive())
                    {
                        if (conduit->getDeathState() == CORPSE)
                            conduit->RemoveCorpse(false);
                        conduit->Respawn();
                    }
                }
                else
                    _restoreConduits = true;
            }
        }

        SummonList _mirrors;
        std::bitset<ConduitSpawns.size()> _disrupted;
        ObjectGuid _starter, _group, _pullTarget;
        std::weak_ptr<QuestCancellationReceipt const> _attempt;
        uint32 _remaining = 0, _flux = 0, _stasis = 0, _mirrorRetry = 0;
        uint8 _mirrorCasts = 0, _mirrorFailures = 0;
        bool _released = false, _restoreConduits = true;
    };

    KingAI* FindKing(WorldObject const& source)
    {
        if (source.GetMapId() != MapId || source.GetInstanceId())
            return nullptr;
        Creature* boss = Placed(*source.GetMap(), King, KingSpawn);
        if (boss && source.GetExactDist(boss) <= 70.0f)
            return dynamic_cast<KingAI*>(boss->AI());
        return nullptr;
    }

    class npc_nexus_king_salhadaar : public CreatureScript
    {
    public:
        npc_nexus_king_salhadaar() : CreatureScript("npc_nexus_king_salhadaar") { }
        CreatureAI* GetAI(Creature* creature) const override { return new KingAI(creature); }
    };

    class go_protectorate_disruptor : public GameObjectScript
    {
        struct AI : GameObjectAI
        {
            explicit AI(GameObject* object) : GameObjectAI(object) { }

            void UpdateAI(uint32) override
            {
                if (_used || go->GetSpellId() != PlaceDisruptor || !go->HasQuestObjectScope())
                    return;
                _used = true;
                Player* player = ObjectAccessor::GetPlayer(*go, go->GetSummonerGUID());
                if (!player || !player->InSamePhase(go) || player->GetExactDist(go) > DisruptorRange)
                    return;
                if (KingAI* king = FindKing(*go))
                    king->Disrupt(*player, *go);
            }

            bool _used = false;
        };

    public:
        go_protectorate_disruptor() : GameObjectScript("go_protectorate_disruptor") { }
        GameObjectAI* GetAI(GameObject* object) const override { return new AI(object); }
    };

    class spell_protectorate_disruptor : public SpellScript
    {
        PrepareSpellScript(spell_protectorate_disruptor);

        SpellCastResult Check()
        {
            Player* player = GetCaster()->ToPlayer();
            Item const* item = GetCastItem();
            if (!player || !item || item->GetEntry() != Disruptor || player->GetItemByGuid(item->GetGUID()) != item)
                return SPELL_FAILED_BAD_TARGETS;
            KingAI* king = FindKing(*player);
            return king && king->CanDisrupt(*player) && king->FindConduit(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
        }

        void Register() override { OnCheckCast += SpellCheckCastFn(spell_protectorate_disruptor::Check); }
    };
}
