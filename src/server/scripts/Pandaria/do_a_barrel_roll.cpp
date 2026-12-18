#include "BarrelRoll.h"
#include "DB2Stores.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
using namespace BarrelRoll;

constexpr uint32 SummonProperties = 827;
constexpr uint32 Board = 116914;
constexpr uint32 Fuse = 120842;
constexpr uint32 Detonating = 1;

Position const KegReturn{3107.42f, 2846.02f, 470.63f, 5.9f};

Player* KegOwner(Creature const& keg)
{
    auto const* summon = keg.ToTempSummon();
    if (!summon || keg.GetEntry() != KegVehicle || keg.GetMapId() != MapId || keg.IsDespawn() ||
        !keg.HasQuestObjectScope() || keg.IsQuestObjectExpired() ||
        keg.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonKeg)
        return nullptr;

    return ObjectAccessor::GetPlayer(keg, summon->GetSummonerGUID());
}

Player* Rider(Creature const* keg, bool allowCompleted = false)
{
    auto* player = keg ? KegOwner(*keg) : nullptr;
    if (!player || !player->IsAlive() || player->GetVehicleBase() != keg || !keg->GetVehicleKit() ||
        keg->GetVehicleKit()->GetPassenger(0) != player)
        return nullptr;

    QuestStatus const status = player->GetQuestStatus(QuestId);
    return status == QUEST_STATUS_INCOMPLETE || (allowCompleted && status == QUEST_STATUS_COMPLETE) ? player : nullptr;
}

bool IsTarget(WorldObject const* object)
{
    auto const* target = object ? object->ToCreature() : nullptr;
    return target && target->IsAlive() && IsBattleUnit(*target);
}

bool CanBoard(Player* player, Creature const* source)
{
    if (!player || !source || source->GetEntry() != KegSource || source->GetMapId() != MapId ||
        source->GetDBTableGUIDLow() != GateKeg || !source->IsAlive() || !player->IsAlive() ||
        player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || player->GetVehicle() ||
        player->GetVehicleKit() || player->isInFlight() || player->HasPendingTeleport() ||
        !player->IsWithinDistInMap(source, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(source) ||
        !player->canSeeOrDetect(source))
        return false;

    for (ObjectGuid const& guid : *player->GetSummonList(KegVehicle))
        if (auto const* keg = ObjectAccessor::GetCreature(*player, guid); keg && KegOwner(*keg) == player)
            return false;

    return true;
}

class npc_ox_gate_keg_vehicle : public CreatureScript
{
public:
    npc_ox_gate_keg_vehicle() : CreatureScript("npc_ox_gate_keg_vehicle") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* keg) : ScriptedAI(keg) { }

        void UpdateLifecycle(uint32 diff) override
        {
            if (me->IsDespawn() || !me->ToTempSummon())
                return;
            if (Rider(me, true))
            {
                _boarded = true;
                return;
            }
            if (!_boarded && diff < _joinTime)
            {
                _joinTime -= diff;
                return;
            }
            me->DespawnOrUnsummon();
        }

    private:
        uint32 _joinTime = 5000;
        bool _boarded = false;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }
};

class spell_ox_gate_board_keg : public SpellScript
{
    PrepareSpellScript(spell_ox_gate_board_keg);

    SpellCastResult Check()
    {
        auto* source = GetOriginalTarget();
        return CanBoard(GetCaster()->ToPlayer(), source ? source->ToCreature() : nullptr) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Summon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* player = GetCaster()->ToPlayer();
        auto* target = GetOriginalTarget();
        auto* source = target ? target->ToCreature() : nullptr;
        auto const* properties = sSummonPropertiesStore.LookupEntry(SummonProperties);
        if (!properties || !CanBoard(player, source))
            return;

        auto keg = std::make_unique<TempSummon>(properties, player, false);
        auto* map = player->GetMap();
        if (!keg->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player->GetPhaseMask(),
                KegVehicle, 0, player->GetTeam(), player->GetPositionX(), player->GetPositionY(),
                player->GetPositionZ(), source->GetOrientation()) || !keg->GetVehicleKit())
            return;

        // The driver is private. The Osul battle units are shared spawns
        // admitted by the keg's detonation and fire target checks.
        player->BindQuestObject(QuestId, keg.get(), false);
        if (!keg->HasQuestObjectScope())
            return;

        keg->SetPhaseId(player->GetPhases(), false);
        keg->SetCreatorGUID(player->GetGUID());
        keg->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SummonKeg);
        keg->AddPlayerInPersonnalVisibilityList(player->GetGUID());
        keg->SetHomePosition(keg->GetPosition());
        keg->setFaction(player->getFaction());
        keg->InitStats(120000);
        keg->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        if (!map->AddToMap(static_cast<Creature*>(keg.get())))
            return;

        auto* actor = keg.release();
        actor->InitSummon();
        player->CastSpell(actor, Board, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_ox_gate_board_keg::Check);
        OnEffectHit += SpellEffectFn(spell_ox_gate_board_keg::Summon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_ox_gate_ignite_keg : public SpellScript
{
    PrepareSpellScript(spell_ox_gate_ignite_keg);

    SpellCastResult Check()
    {
        auto* keg = GetCaster()->ToCreature();
        if (!Rider(keg) || keg->GetCustomData() == Detonating)
            return SPELL_FAILED_BAD_TARGETS;
        return keg->HasAura(Fuse) ? SPELL_FAILED_SPELL_IN_PROGRESS : SPELL_CAST_OK;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_ox_gate_ignite_keg::Check); }
};

class aura_ox_gate_keg_fuse : public AuraScript
{
    PrepareAuraScript(aura_ox_gate_keg_fuse);

    void Expire(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* keg = GetTarget()->ToCreature();
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || !Rider(keg, true))
            return;

        // Vehicle control swaps the creature AI while its driver is seated.
        keg->SetCustomData(Detonating);
        keg->CastSpell(keg, Detonation, true);
        if (!keg->IsDespawn())
            keg->SetCustomData(0);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(aura_ox_gate_keg_fuse::Expire, EFFECT_0,
            SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

class aura_ox_gate_keg_fire : public AuraScript
{
    PrepareAuraScript(aura_ox_gate_keg_fire);

    void FilterTick(AuraEffect const*)
    {
        auto* caster = GetCaster();
        if (!Rider(caster ? caster->ToCreature() : nullptr) || !IsTarget(GetTarget()))
            PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(aura_ox_gate_keg_fire::FilterTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

class spell_ox_gate_detonate_keg : public SpellScript
{
    PrepareSpellScript(spell_ox_gate_detonate_keg);

    SpellCastResult Check()
    {
        auto* keg = GetCaster()->ToCreature();
        return Rider(keg, true) && keg->GetCustomData() == Detonating ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Filter(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !IsTarget(target); });
    }

    void SuppressObsoleteSeatSwitch(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void ReturnToCamp()
    {
        auto* keg = GetCaster()->ToCreature();
        auto* player = Rider(keg, true);
        if (!player || keg->GetCustomData() != Detonating)
            return;

        player->ExitVehicle();
        player->NearTeleportTo(KegReturn);
        keg->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_ox_gate_detonate_keg::Check);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ox_gate_detonate_keg::Filter, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_ox_gate_detonate_keg::SuppressObsoleteSeatSwitch, EFFECT_1, SPELL_EFFECT_FORCE_CAST);
        AfterCast += SpellCastFn(spell_ox_gate_detonate_keg::ReturnToCamp);
    }
};
}

void AddSC_do_a_barrel_roll()
{
    new npc_ox_gate_keg_vehicle();
    RegisterSpellScript(spell_ox_gate_board_keg);
    RegisterSpellScript(spell_ox_gate_ignite_keg);
    RegisterAuraScript(aura_ox_gate_keg_fuse);
    RegisterAuraScript(aura_ox_gate_keg_fire);
    RegisterSpellScript(spell_ox_gate_detonate_keg);
}
