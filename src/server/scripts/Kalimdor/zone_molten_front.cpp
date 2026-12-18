#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "WardensWatching.h"

namespace
{
using namespace WardensWatching;

struct npc_molten_front_shadow_warden final : ScriptedAI
{
    explicit npc_molten_front_shadow_warden(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (GetOwner(me) == summoner)
            Follow(*summoner);
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*type*/) override
    {
        if (GetOwner(me) && victim && IsDruid(victim->GetEntry()))
        {
            uint64 const minimum = std::max<uint64>(1, victim->CountPctFromMaxHealth(30));
            damage = victim->GetHealth() > minimum ? std::min<uint64>(damage, victim->GetHealth() - minimum) : 0;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        auto* owner = GetOwner(me);
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (auto* trap = me->GetGameObject(SetTrap); trap && trap->isSpawned())
            return;

        if (diff < _search)
            _search -= diff;
        else
        {
            _search = 500;
            UpdateCompanion(*owner);
        }
        if (me->getVictim() && UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    void Follow(Unit& owner)
    {
        me->AttackStop();
        me->GetMotionMaster()->MoveFollow(&owner, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
    }

    void UpdateCompanion(Player& owner)
    {
        auto* target = owner.getVictim() ? owner.getVictim() : owner.GetSelectedUnit();
        auto* enemy = target ? target->ToCreature() : nullptr;
        if (!enemy || !enemy->IsAlive() || !enemy->isInCombat() || !me->IsWithinDistInMap(enemy, 28.0f) ||
            !me->IsValidAttackTarget(enemy) || !me->IsWithinLOSInMap(enemy) ||
            (enemy->hasLootRecipient() ? !enemy->isTappedBy(&owner) : (enemy->getVictim() != &owner && enemy->getVictim() != me)))
            return;

        if (IsDruid(enemy->GetEntry()) && !enemy->HealthAbovePct(CaptureHealth) &&
            !enemy->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
        {
            if (me->CastSpell(me, SetTrap, true) == SPELL_CAST_OK)
                if (auto* trap = me->GetGameObject(SetTrap))
                {
                    trap->AI()->SetGUID(enemy->GetGUID(), 0);
                    Follow(owner);
                }
            return;
        }

        if (me->getVictim() != enemy)
            AttackStart(enemy);
    }

    uint32 _search = 500;
};

struct go_molten_front_warden_trap final : GameObjectAI
{
    explicit go_molten_front_warden_trap(GameObject* trap) : GameObjectAI(trap) { }

    void SetGUID(ObjectGuid const& target, int32 /*id*/) override { _target = target; }
    ObjectGuid GetGUID(int32 /*id*/) override { return _target; }

private:
    ObjectGuid _target;
};

class spell_molten_front_capture_druid final : public SpellScript
{
    PrepareSpellScript(spell_molten_front_capture_druid);

    void Capture()
    {
        auto* warden = GetOriginalCaster();
        auto* owner = GetOwner(warden);
        auto* victim = GetHitCreature();
        auto* trap = owner ? warden->GetGameObject(SetTrap) : nullptr;
        // Target selection has already checked combat and proximity. The stun can end combat on impact.
        if (!victim || !trap || !victim->IsAlive() || !victim->HasAura(TrapRoot) ||
            trap->IsQuestObjectExpired() || trap->AI()->GetGUID(0) != victim->GetGUID() ||
            trap->GetQuestObjectScope().lock() != warden->GetQuestObjectScope().lock())
            return;

        victim->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        victim->CombatStop(true);
        warden->AddAura(Chains, victim);
        owner->RewardPlayerAndGroupAtEvent(Credit, trap);
        victim->DespawnOrUnsummon(3500, Seconds(45));
    }

    void Register() override { AfterHit += SpellHitFn(spell_molten_front_capture_druid::Capture); }
};
}

void AddSC_molten_front_wardens()
{
    RegisterCreatureAI(npc_molten_front_shadow_warden);
    RegisterGameObjectAI(go_molten_front_warden_trap);
    RegisterSpellScript(spell_molten_front_capture_druid);
}
