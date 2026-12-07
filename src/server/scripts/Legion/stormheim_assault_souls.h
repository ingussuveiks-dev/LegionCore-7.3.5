#ifndef STORMHEIM_ASSAULT_SOULS_H
#define STORMHEIM_ASSAULT_SOULS_H

#include "stormheim_assault.h"
#include "GameTime.h"
#include "MotionMaster.h"
#include "MoveSpline.h"

namespace StormheimAssault
{
constexpr uint32 FirstFocusSpawn = 25301001;
constexpr uint32 Focus = 116800;
constexpr uint32 Beam = 232645;
constexpr uint32 Breaking = 234177;
constexpr uint32 LandingPoint = 1;
constexpr uint32 WardFlags = UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC;

inline uint32 HarvesterForSpell(uint32 spell)
{
    switch (spell)
    {
        case 232677: return 116809;
        case 232678: return 116810;
        case 232680: return 116811;
        case 232682: return 116812;
        case 232683: return 116813;
        default: return 0;
    }
}

class KormagAI : public ScriptedAI
{
public:
    explicit KormagAI(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        ScriptedAI::InitializeAI();
        if (me->IsAlive())
            RaiseWard();
    }

    void JustRespawned() override { RaiseWard(); }

    bool CanBreak(Creature const* focus) const
    {
        uint32 const bit = FocusBit(focus);
        return state == WardState::Shielded && rotation && rotation == CurrentRotation() &&
            bit && !(broken & bit) && me->IsAlive();
    }

    bool BreakFocus(Creature* focus)
    {
        if (!CanBreak(focus))
            return false;

        broken |= FocusBit(focus);
        me->RemoveAurasDueToSpell(Beam, focus->GetGUID());
        if (broken == 3)
        {
            state = WardState::Landing;
            me->GetMotionMaster()->MoveLand(LandingPoint, me->GetHomePosition());
        }
        return true;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == LandingPoint && state == WardState::Landing &&
            me->GetExactDist(me->GetHomePosition()) < 1.f)
            Landed();
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType) override
    {
        if (state != WardState::Grounded || !rotation || rotation != CurrentRotation())
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        uint32 const current = CurrentRotation();
        if (rotation != current)
        {
            me->CombatStop(true);
            me->DeleteThreatList();
            me->SetFullHealth();
            RaiseWard();
        }
        if (!rotation)
            return;

        if (state == WardState::Shielded)
        {
            if (beamTimer > diff)
            {
                beamTimer -= diff;
                return;
            }
            beamTimer = 1000;
            for (uint32 spawn : {FirstFocusSpawn, FirstFocusSpawn + 1})
            {
                auto* focus = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Focus, spawn));
                if (focus && CanBreak(focus) && focus->IsAlive() && !me->HasAura(Beam, focus->GetGUID()))
                    focus->AddAura(Beam, me);
            }
            return;
        }
        if (state == WardState::Landing)
        {
            // A movement interruption must leave a reachable encounter.
            if (me->movespline->Finalized())
            {
                if (me->GetExactDist(me->GetHomePosition()) < 1.f)
                    Landed();
                else
                    me->GetMotionMaster()->MoveLand(LandingPoint, me->GetHomePosition());
            }
            return;
        }
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    enum class WardState { Shielded, Landing, Grounded };

    static uint32 CurrentRotation()
    {
        auto* active = sQuestDataStore->GetWorldQuest(sQuestDataStore->GetQuestTemplate(Souls));
        return active && active->ResetTime > GameTime::GetGameTime() ? active->StartTime : 0;
    }

    static uint32 FocusBit(Creature const* focus)
    {
        if (focus->GetDBTableGUIDLow() == FirstFocusSpawn)
            return 1;
        return focus->GetDBTableGUIDLow() == FirstFocusSpawn + 1 ? 2 : 0;
    }

    void RaiseWard()
    {
        rotation = CurrentRotation();
        me->RemoveAurasDueToSpell(Beam);
        broken = 0;
        beamTimer = 0;
        state = WardState::Shielded;
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, WardFlags);
        me->SetDisableGravity(true);
        Position const& home = me->GetHomePosition();
        me->NearTeleportTo(home.GetPositionX(), home.GetPositionY(), home.GetPositionZ() + 8.f, home.GetOrientation());
    }

    void Landed()
    {
        state = WardState::Grounded;
        me->SetDisableGravity(false);
        me->SetCanFly(false);
        me->RemoveFlag(UNIT_FIELD_FLAGS, WardFlags);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    uint32 broken = 0;
    uint32 beamTimer = 0;
    uint32 rotation = 0;
    WardState state = WardState::Shielded;
};

inline KormagAI* NearbyKormag(Creature* focus)
{
    auto* boss = focus->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Kormag, KormagSpawn));
    if (boss && boss->IsAIEnabled && focus->IsWithinDistInMap(boss, 35.f))
        return dynamic_cast<KormagAI*>(boss->AI());
    return nullptr;
}
}

class npc_stormheim_kormag : public CreatureScript
{
public:
    npc_stormheim_kormag() : CreatureScript("npc_stormheim_kormag") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == StormheimAssault::MapId &&
            creature->GetDBTableGUIDLow() == StormheimAssault::KormagSpawn)
            return new StormheimAssault::KormagAI(creature);
        return nullptr;
    }
};

class spell_stormheim_soul_device : public SpellScript
{
    PrepareSpellScript(spell_stormheim_soul_device);

    bool Allows(Player* player, Creature* target)
    {
        using namespace StormheimAssault;
        if (!CanInteract(player, target, Souls) || target->GetAreaId() != StormsReach)
            return false;
        if (GetSpellInfo()->Id == Breaking)
        {
            auto* boss = target->GetEntry() == Focus ? NearbyKormag(target) : nullptr;
            return boss && boss->CanBreak(target);
        }
        return target->GetEntry() == HarvesterForSpell(GetSpellInfo()->Id);
    }

    SpellCastResult Check()
    {
        Unit* target = GetExplTargetUnit();
        return Allows(GetCaster()->ToPlayer(), target ? target->ToCreature() : nullptr) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void DeviceHit(SpellEffIndex)
    {
        using namespace StormheimAssault;
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (!Allows(player, target))
            return;

        uint32 const entry = target->GetEntry();
        if (entry == Focus)
        {
            auto* boss = NearbyKormag(target);
            if (!boss || !boss->BreakFocus(target))
                return;
        }
        Consume(*target);
        if (entry == Focus)
            player->RewardPlayerAndGroupAtEvent(entry, player);
        else
            player->KilledMonsterCredit(entry);
    }

    void DeferCredit(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormheim_soul_device::Check);
        OnEffectHitTarget += SpellEffectFn(spell_stormheim_soul_device::DeviceHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        if (m_scriptSpellId == StormheimAssault::Breaking)
            OnEffectHitTarget += SpellEffectFn(spell_stormheim_soul_device::DeferCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT2);
        else
            OnEffectHitTarget += SpellEffectFn(spell_stormheim_soul_device::DeferCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }
};

#endif
