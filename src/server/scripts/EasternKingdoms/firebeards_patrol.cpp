#include "Creature.h"
#include "Item.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

namespace
{
constexpr uint32 Quest = 27804;
constexpr uint32 TwilightHighlands = 4922;
constexpr uint32 Bucket = 62508;
constexpr uint32 Fire = 46849;
constexpr uint32 Burning = 87252;
constexpr uint32 GiveBucket = 87272;
constexpr uint32 BucketQuest = 88269;
constexpr float SplashRadius = 7.0f;
constexpr std::array<uint32, 4> BucketHelpers{46804,46807,46831,46922};

bool NeedsBucketQuest(Player const* player)
{
    return player && player->IsAlive() && player->GetMapId() == 0 && player->GetZoneId() == TwilightHighlands &&
        player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
}

bool SameAttempt(Player* player, std::shared_ptr<QuestCancellationReceipt const> const& receipt)
{
    return NeedsBucketQuest(player) && receipt && !receipt->load(std::memory_order_acquire) &&
        player->GetQuestCancellationReceipt(Quest) == receipt;
}

struct npc_firebeards_patrol_fire : ScriptedAI
{
    explicit npc_firebeards_patrol_fire(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        if (!me->HasAura(Burning))
            me->CastSpell(me, Burning, true);
        _relight = 0;
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType) override { damage = 0; }

    bool Douse()
    {
        if (_relight || !me->HasAura(Burning))
            return false;
        me->RemoveAurasDueToSpell(Burning);
        _relight = 120000;
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_relight)
            return;
        if (_relight <= diff)
            Reset();
        else
            _relight -= diff;
    }

private:
    uint32 _relight = 0;
};

class spell_firebeards_patrol_douse : public SpellScript
{
    PrepareSpellScript(spell_firebeards_patrol_douse);

    SpellCastResult CheckCast()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* item = GetCastItem();
        if (!NeedsBucketQuest(player) || !item || item->GetEntry() != Bucket || item->GetOwnerGUID() != player->GetGUID())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return GetExplTargetDest() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void RememberAttempt()
    {
        if (auto* player = GetCaster()->ToPlayer())
            _attempt = player->GetQuestCancellationReceipt(Quest);
    }

    void SelectFires(std::list<WorldObject*>& targets)
    {
        auto const* destination = GetExplTargetDest();
        targets.remove_if([&](WorldObject const* target)
        {
            auto const* fire = target->ToCreature();
            return !destination || !fire || fire->GetEntry() != Fire || !fire->HasAura(Burning) ||
                fire->GetExactDist2d(destination) > SplashRadius ||
                std::abs(fire->GetPositionZ() - destination->GetPositionZ()) > 10.0f || !GetCaster()->InSamePhase(fire);
        });
    }

    void Douse(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        auto* fire = GetHitCreature();
        if (!SameAttempt(player, _attempt) || !fire || fire->GetEntry() != Fire)
            return;
        if (auto* flames = dynamic_cast<npc_firebeards_patrol_fire*>(fire->AI()); flames && flames->Douse())
            player->KilledMonsterCredit(Fire, fire->GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_firebeards_patrol_douse::CheckCast);
        BeforeCast += SpellCastFn(spell_firebeards_patrol_douse::RememberAttempt);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_firebeards_patrol_douse::SelectFires, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_firebeards_patrol_douse::Douse, EFFECT_0, SPELL_EFFECT_REMOVE_AURA);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class spell_firebeards_patrol_refill : public AuraScript
{
    PrepareAuraScript(spell_firebeards_patrol_refill);

    void Refill(AuraEffect const*)
    {
        PreventDefaultAction();
        auto* player = GetTarget()->ToPlayer();
        if (!player || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE)
        {
            Remove();
            return;
        }
        if (!NeedsBucketQuest(player) || player->HasItemCount(Bucket, 1, true))
            return;

        Creature* helper = nullptr;
        float distance = 25.0f;
        for (uint32 entry : BucketHelpers)
            if (auto* nearby = player->FindNearestCreature(entry, distance); nearby &&
                player->InSamePhase(nearby) && player->IsWithinLOSInMap(nearby))
            {
                helper = nearby;
                distance = player->GetDistance(nearby);
            }
        if (helper)
            helper->CastSpell(player, GiveBucket, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_firebeards_patrol_refill::Refill, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_firebeards_patrol_give_bucket : public SpellScript
{
    PrepareSpellScript(spell_firebeards_patrol_give_bucket);

    void RememberAttempt()
    {
        auto* helper = GetCaster()->ToCreature();
        auto* target = GetExplTargetUnit();
        if (helper && std::find(BucketHelpers.begin(), BucketHelpers.end(), helper->GetEntry()) != BucketHelpers.end())
            if (auto* player = target ? target->ToPlayer() : nullptr; NeedsBucketQuest(player))
                _attempt = player->GetQuestCancellationReceipt(Quest);
    }

    void Deliver(SpellEffIndex effect)
    {
        auto* player = GetHitPlayer();
        if (!SameAttempt(player, _attempt) || player->HasItemCount(Bucket, 1, true))
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_firebeards_patrol_give_bucket::RememberAttempt);
        OnEffectHitTarget += SpellEffectFn(spell_firebeards_patrol_give_bucket::Deliver, EFFECT_0, SPELL_EFFECT_CREATE_ITEM);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class FirebeardsPatrolLogin : public PlayerScript
{
public:
    FirebeardsPatrolLogin() : PlayerScript("FirebeardsPatrolLogin") { }

    void OnLogin(Player* player, bool) override
    {
        if (player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player->HasAura(BucketQuest))
            player->CastSpell(player, BucketQuest, true);
    }
};
}

void AddSC_firebeards_patrol()
{
    RegisterCreatureAI(npc_firebeards_patrol_fire);
    RegisterSpellScript(spell_firebeards_patrol_douse);
    RegisterAuraScript(spell_firebeards_patrol_refill);
    RegisterSpellScript(spell_firebeards_patrol_give_bucket);
    new FirebeardsPatrolLogin();
}
