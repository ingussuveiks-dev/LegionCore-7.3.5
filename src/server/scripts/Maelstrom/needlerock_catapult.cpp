#include "ConditionMgr.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellScript.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 Deepholm = 646, Needlerock = 5349, Quest = 26755;
constexpr uint32 Catapult = 43952, FungalTerror = 43954, TroggReinforcement = 43960;
constexpr uint32 Fire = 82294, Impact = 82297, Credit = 43978;

bool IsNeedlerockSpawn(Creature const* actor)
{
    if (!actor || actor->GetMapId() != Deepholm)
        return false;
    auto spawn = sObjectMgr->GetCreatureData(actor->GetDBTableGUIDLow());
    return spawn && spawn->mapid == Deepholm && spawn->areaId == Needlerock && spawn->id == actor->GetEntry();
}

Player* Driver(Unit* vehicle)
{
    auto catapult = vehicle->ToCreature();
    if (!IsNeedlerockSpawn(catapult) || catapult->GetEntry() != Catapult || !catapult->IsAlive() || catapult->IsDespawn())
        return nullptr;
    auto kit = catapult->GetVehicleKit();
    auto seat = kit ? kit->GetPassenger(0) : nullptr;
    auto player = seat ? seat->ToPlayer() : nullptr;
    return player && player->IsAlive() && player->CanContact() && !player->IsSpectator() && !player->HasPendingTeleport() &&
        player->GetVehicleBase() == vehicle && player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE ? player : nullptr;
}

bool IsBombardmentTarget(Creature const* target)
{
    return target && (target->GetEntry() == FungalTerror || target->GetEntry() == TroggReinforcement) &&
        IsNeedlerockSpawn(target);
}

class condition_needlerock_catapult_seat : public ConditionScript
{
public:
    condition_needlerock_catapult_seat() : ConditionScript("condition_needlerock_catapult_seat") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto player = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr;
        auto catapult = source.mConditionTargets[1] ? source.mConditionTargets[1]->ToCreature() : nullptr;
        return player && player->IsAlive() && player->CanContact() && !player->GetVehicle() &&
            !player->IsSpectator() && !player->HasPendingTeleport() && IsNeedlerockSpawn(catapult) &&
            catapult->GetEntry() == Catapult && catapult->IsAlive() && !catapult->IsDespawn() &&
            catapult->GetVehicleKit() && catapult->GetVehicleKit()->HasEmptySeat(0) &&
            player->IsWithinDistInMap(catapult, INTERACTION_DISTANCE) && player->canSeeOrDetect(catapult) &&
            player->IsWithinLOSInMap(catapult);
    }
};

class spell_needlerock_catapult_fire : public SpellScript
{
    PrepareSpellScript(spell_needlerock_catapult_fire);

    SpellCastResult CheckDriver()
    {
        auto player = Driver(GetCaster());
        return player && player->GetGUID() == _driver && _attempt &&
            !_attempt->load(std::memory_order_acquire) && player->GetQuestCancellationReceipt(Quest) == _attempt &&
            GetExplTargetDest() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    bool Load() override
    {
        if (auto player = Driver(GetCaster()))
        {
            _driver = player->GetGUID();
            _attempt = player->GetQuestCancellationReceipt(Quest);
        }
        return true;
    }

    void FireAtDestination(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto player = Driver(GetCaster());
        auto destination = GetExplTargetDest();
        if (!player || player->GetGUID() != _driver || !_attempt || _attempt->load(std::memory_order_acquire) ||
            player->GetQuestCancellationReceipt(Quest) != _attempt || !destination)
            return;

        // Keep the destination resolved by the original trajectory and carry the actual driver into the impact.
        SpellCastTargets targets;
        targets.SetDst(*destination);
        TriggerCastData trigger;
        trigger.triggerFlags = TRIGGERED_FULL_MASK;
        auto const& cast = *GetSpell();
        trigger.spellGuid = cast.m_castGuid[1].GetSubType() == SPELL_CAST_TYPE_NORMAL ? cast.m_castGuid[1] : cast.m_castGuid[0];
        trigger.originalCaster = _driver;
        trigger.casttime = cast.GetCastTime();
        trigger.SubType = SPELL_CAST_TYPE_MISSILE;
        trigger.miscData0 = Fire;
        GetCaster()->CastSpell(targets, sSpellMgr->GetSpellInfo(Impact), nullptr, trigger);
    }

    bool Validate(SpellInfo const*) override { return ValidateSpellInfo({Impact}); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_needlerock_catapult_fire::CheckDriver);
        OnEffectHit += SpellEffectFn(spell_needlerock_catapult_fire::FireAtDestination, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }

    ObjectGuid _driver;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class spell_needlerock_catapult_impact : public SpellScript
{
    PrepareSpellScript(spell_needlerock_catapult_impact);

    bool Load() override
    {
        if (GetCaster()->GetEntry() != Catapult)
            return false;
        if (auto player = Driver(GetCaster()); player && player == GetOriginalCaster() &&
            GetSpell()->IsTriggered() && GetSpell()->m_miscData[0] == Fire)
            _attempt = player->GetQuestCancellationReceipt(Quest);
        return true;
    }

    Player* GetAttacker()
    {
        auto player = Driver(GetCaster());
        return player && player == GetOriginalCaster() && _attempt &&
            !_attempt->load(std::memory_order_acquire) && player->GetQuestCancellationReceipt(Quest) == _attempt ? player : nullptr;
    }

    void SelectReinforcements(std::list<WorldObject*>& targets)
    {
        if (!GetAttacker())
        {
            targets.clear();
            return;
        }
        targets.remove_if([](WorldObject* actor)
        {
            return !IsBombardmentTarget(actor->ToCreature()) || !actor->ToCreature()->IsAlive();
        });
    }

    void CreditBombardment()
    {
        auto target = GetHitCreature();
        if (IsBombardmentTarget(target) && !target->IsAlive() && GetHitDamage() > 0)
            if (auto player = GetAttacker())
                player->KilledMonsterCredit(Credit);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_needlerock_catapult_impact::SelectReinforcements,
            EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_needlerock_catapult_impact::SelectReinforcements,
            EFFECT_1, TARGET_UNIT_DEST_AREA_ENTRY);
        AfterHit += SpellHitFn(spell_needlerock_catapult_impact::CreditBombardment);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}

void AddSC_needlerock_catapult()
{
    new condition_needlerock_catapult_seat();
    RegisterSpellScript(spell_needlerock_catapult_fire);
    RegisterSpellScript(spell_needlerock_catapult_impact);
}
