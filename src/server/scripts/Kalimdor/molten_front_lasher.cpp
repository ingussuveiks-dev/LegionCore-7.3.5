#include "Creature.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SomeLikeItHot.h"
#include "TemporarySummon.h"

namespace
{
using namespace SomeLikeItHot;
constexpr uint32 Rejuvenation = 98211;
constexpr uint32 Fireball = 99865;
constexpr uint32 LandAtPool = 1;
constexpr uint32 DrinkTime = 1800;

Player* LasherOwner(Creature const* lasher)
{
    auto const* summon = lasher ? lasher->ToTempSummon() : nullptr;
    if (!summon || summon->GetEntry() != Lasher || summon->GetMapId() != MapId ||
        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonLasher || !summon->IsAlive() ||
        !summon->HasQuestObjectScope() || summon->IsQuestObjectExpired() || summon->IsDespawn())
        return nullptr;

    Unit* summoner = summon->GetSummoner();
    Player* owner = summoner ? summoner->ToPlayer() : nullptr;
    return owner && owner->IsAlive() && owner->IsInMap(summon) && owner->InSamePhase(summon) &&
        owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE ? owner : nullptr;
}

struct npc_molten_front_ember_pool final : ScriptedAI
{
    explicit npc_molten_front_ember_pool(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (me->GetMapId() != MapId || summoner->GetEntry() != Scorpion ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonPool)
            return;
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        DoCastSelf(PoolAura, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_claimant.IsEmpty())
            return;
        if (diff >= _claimTime || !LasherOwner(me->GetMap()->GetCreature(_claimant)))
            _claimant.Clear();
        else
            _claimTime -= diff;
    }

    bool Claim(Creature const& lasher)
    {
        if (_consumed || !_claimant.IsEmpty() || !me->HasAura(PoolAura) || !LasherOwner(&lasher) ||
            !me->InSamePhase(&lasher) || !me->IsWithinLOSInMap(&lasher))
            return false;
        _claimant = lasher.GetGUID();
        _claimTime = 8000;
        return true;
    }

    bool IsClaimedBy(Creature const& lasher) const { return _claimant == lasher.GetGUID() && !_consumed && me->HasAura(PoolAura); }

    bool Drink(Creature const& lasher)
    {
        if (!IsClaimedBy(lasher) || !LasherOwner(&lasher) || !me->InSamePhase(&lasher) ||
            me->GetExactDist(&lasher) > 2.0f || !me->IsWithinLOSInMap(&lasher))
            return false;

        _consumed = true;
        me->RemoveAurasDueToSpell(PoolAura);
        me->DespawnOrUnsummon(200);
        return true;
    }

    bool BlocksNewPool() const { return !_consumed && _claimant.IsEmpty() && me->HasAura(PoolAura); }

private:
    ObjectGuid _claimant;
    uint32 _claimTime = 0;
    bool _consumed = false;
};

struct npc_molten_front_crimson_lasher final : ScriptedAI
{
    explicit npc_molten_front_crimson_lasher(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (LasherOwner(me) == summoner)
        {
            me->SetReactState(REACT_PASSIVE);
            me->ApplySpellImmune(0, IMMUNITY_ID, PoolAura, true);
            Follow(*summoner);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->HasQuestObjectScope())
            return;

        auto* owner = LasherOwner(me);
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (_pool)
        {
            auto* pool = me->GetMap()->GetCreature(_pool);
            auto* ai = pool ? CAST_AI(npc_molten_front_ember_pool, pool->AI()) : nullptr;
            if (!ai || !ai->IsClaimedBy(*me) || !owner->IsWithinDistInMap(pool, 25.0f))
            {
                Follow(*owner);
            }
            else if (_drinkRemaining)
            {
                if (me->GetExactDist(pool) > 2.0f || !me->IsWithinLOSInMap(pool))
                    Follow(*owner);
                else if (diff < _drinkRemaining)
                    _drinkRemaining -= diff;
                else
                {
                    if (ai->Drink(*me))
                        owner->KilledMonsterCredit(Credit);
                    Follow(*owner);
                }
            }
            else if (_arrived && me->GetExactDist(pool) <= 2.0f && me->IsWithinLOSInMap(pool))
            {
                me->GetMotionMaster()->MoveIdle();
                me->HandleEmoteCommand(EMOTE_ONESHOT_EAT);
                _drinkRemaining = DrinkTime;
            }
            return;
        }

        if (diff < _search)
        {
            _search -= diff;
            return;
        }
        _search = 500;
        if (!me->HasUnitState(UNIT_STATE_CASTING) && owner->IsWithinDistInMap(me, 25.0f) && !FindPool(*owner) &&
            owner->isInCombat() && owner->HealthBelowPct(85) && !owner->HasAura(Rejuvenation, me->GetGUID()))
            DoCast(owner, Rejuvenation);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        // Creature relocation can be queued until the map finishes updating the spline.
        if (type == EFFECT_MOTION_TYPE && id == LandAtPool && _pool)
            _arrived = true;
    }

private:
    bool FindPool(Player const& owner)
    {
        std::list<Creature*> pools;
        me->GetCreatureListWithEntryInGrid(pools, Pool, 16.0f);
        pools.sort([this](Creature const* left, Creature const* right) { return me->GetExactDist(left) < me->GetExactDist(right); });
        for (auto* pool : pools)
        {
            auto* ai = CAST_AI(npc_molten_front_ember_pool, pool->AI());
            if (!ai || !owner.IsWithinDistInMap(pool, 25.0f) || !ai->Claim(*me))
                continue;

            // The follow generator would resume underneath the jump and pull the lasher off the pool.
            me->GetMotionMaster()->Clear(false);
            me->StopMoving();
            _pool = pool->GetGUID();
            _arrived = me->GetExactDist(pool) <= 2.0f;
            if (!_arrived)
                me->GetMotionMaster()->MoveJump(pool->GetPositionX(), pool->GetPositionY(), pool->GetPositionZ(),
                    me->GetOrientation(), 11.0f, 4.0f, LandAtPool);
            return true;
        }
        return false;
    }

    void Follow(Unit& owner)
    {
        _pool.Clear();
        _arrived = false;
        _drinkRemaining = 0;
        me->GetMotionMaster()->Clear(false);
        me->GetMotionMaster()->MoveFollow(&owner, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
    }

    ObjectGuid _pool;
    uint32 _search = 500;
    uint32 _drinkRemaining = 0;
    bool _arrived = false;
};

struct npc_molten_front_emberspit_scorpion final : ScriptedAI
{
    explicit npc_molten_front_emberspit_scorpion(Creature* creature) : ScriptedAI(creature) { }

    void AttackStart(Unit* victim) override { AttackStartCaster(victim, 12.0f); }

    void Reset() override
    {
        _events.Reset();
        _pool.Clear();
    }

    void EnterCombat(Unit* /*target*/) override
    {
        _events.ScheduleEvent(SpitEmber, 3s);
        _events.ScheduleEvent(Fireball, 8s);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == Pool && summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonPool)
            _pool = summon->GetGUID();
    }

    void JustDied(Unit* killer) override
    {
        auto* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (player && player->IsAlive() && player->IsInMap(me) && player->InSamePhase(me))
            DoCastSelf(SummonPool, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (uint32 event = _events.ExecuteEvent())
        {
            if (event == SpitEmber)
            {
                auto* pool = me->GetMap()->GetCreature(_pool);
                auto* ai = pool ? CAST_AI(npc_molten_front_ember_pool, pool->AI()) : nullptr;
                auto* victim = me->getVictim();
                if ((!ai || !ai->BlocksNewPool()) && victim->IsPlayer() && victim->HasInArc(float(M_PI), me))
                    DoCast(victim, SpitEmber);
                _events.ScheduleEvent(SpitEmber, 6s);
            }
            else if (event == Fireball)
            {
                DoCastVictim(Fireball);
                _events.ScheduleEvent(Fireball, 12s);
            }
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    ObjectGuid _pool;
};
}

void AddSC_molten_front_lasher()
{
    RegisterCreatureAI(npc_molten_front_ember_pool);
    RegisterCreatureAI(npc_molten_front_crimson_lasher);
    RegisterCreatureAI(npc_molten_front_emberspit_scorpion);
}
