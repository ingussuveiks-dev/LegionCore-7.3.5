#include "CombatAI.h"
#include "Creature.h"
#include "Item.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include <optional>

namespace
{
constexpr uint32 HeatThatJustDontQuit = 27981;
constexpr uint32 FurnaceFlasks = 62826;
constexpr uint32 FilledFurnaceFlask = 62827;

class FurnaceElementalState
{
public:
    explicit FurnaceElementalState(Creature* creature) : Elemental(creature) { }
    virtual ~FurnaceElementalState() = default;

    bool IsDrained() const { return OriginalScale.has_value(); }

    void Drain()
    {
        OriginalScale = Elemental->GetObjectScale();
        Elemental->SetObjectScale(*OriginalScale * 0.6f);
    }

    void RestoreScale()
    {
        if (OriginalScale)
        {
            Elemental->SetObjectScale(*OriginalScale);
            OriginalScale.reset();
        }
    }

private:
    Creature* Elemental;
    std::optional<float> OriginalScale;
};

template<class Base>
class FurnaceElementalAI : public Base, public FurnaceElementalState
{
public:
    explicit FurnaceElementalAI(Creature* creature) : Base(creature), FurnaceElementalState(creature) { }

    void Reset() override
    {
        RestoreScale();
        Base::Reset();
    }

    void JustRespawned() override
    {
        RestoreScale();
        Base::JustRespawned();
    }
};

using npc_searing_gorge_furnace_smart_elemental = FurnaceElementalAI<SmartAI>;
using npc_searing_gorge_furnace_elemental = FurnaceElementalAI<AggressorAI>;

class spell_searing_gorge_furnace_flasks : public SpellScript
{
    PrepareSpellScript(spell_searing_gorge_furnace_flasks);

    bool Validate(SpellInfo const* spell) override
    {
        auto const* target = spell->GetEffect(EFFECT_0);
        auto const* creation = spell->GetEffect(EFFECT_1);
        return target && target->Effect == SPELL_EFFECT_DUMMY && creation &&
            creation->Effect == SPELL_EFFECT_CREATE_ITEM && creation->ItemType == FilledFurnaceFlask;
    }

    FurnaceElementalState* GetElemental(Player const& player)
    {
        Unit* target = GetExplTargetUnit();
        Creature* elemental = target ? target->ToCreature() : nullptr;
        if (!elemental || !elemental->IsAlive() || elemental->IsInEvadeMode() || !elemental->GetDBTableGUIDLow() ||
            elemental->GetMapId() != 0 || elemental->GetZoneId() != 51 || !elemental->IsInMap(&player) || !elemental->InSamePhase(&player))
            return nullptr;

        uint32 const entry = elemental->GetEntry();
        if (entry != 5850 && entry != 5852 && entry != 5855 && entry != 47553)
            return nullptr;

        return dynamic_cast<FurnaceElementalState*>(elemental->AI());
    }

    SpellCastResult CheckFill()
    {
        Player const* player = GetCaster()->ToPlayer();
        Item const* flasks = GetCastItem();
        if (!player || !player->IsAlive() || !flasks || flasks->GetEntry() != FurnaceFlasks ||
            !Player::IsInventoryPos(flasks->GetBagSlot(), flasks->GetSlot()) ||
            player->GetQuestStatus(HeatThatJustDontQuit) != QUEST_STATUS_INCOMPLETE ||
            player->FindQuestSlot(HeatThatJustDontQuit) >= MAX_QUEST_LOG_SIZE || !player->HasQuestForItem(FilledFurnaceFlask))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto const* elemental = GetElemental(*player);
        return elemental && !elemental->IsDrained() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void BeforeStorage(SpellEffIndex effect)
    {
        if (GetHitUnit() != GetCaster() || CheckFill() != SPELL_CAST_OK)
        {
            PreventHitDefaultEffect(effect);
            return;
        }

        CountBefore = GetCaster()->ToPlayer()->GetItemCount(FilledFurnaceFlask);
        AwaitingStorage = true;
    }

    void ConfirmStorage()
    {
        if (!AwaitingStorage || GetHitUnit() != GetCaster())
            return;

        AwaitingStorage = false;
        Player const& player = *GetCaster()->ToPlayer();
        if (player.GetItemCount(FilledFurnaceFlask) > CountBefore)
            if (auto* elemental = GetElemental(player))
                elemental->Drain();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_searing_gorge_furnace_flasks::CheckFill);
        OnEffectHitTarget += SpellEffectFn(spell_searing_gorge_furnace_flasks::BeforeStorage, EFFECT_1, SPELL_EFFECT_CREATE_ITEM);
        AfterHit += SpellHitFn(spell_searing_gorge_furnace_flasks::ConfirmStorage);
    }

    uint32 CountBefore = 0;
    bool AwaitingStorage = false;
};
}

void AddSC_searing_gorge()
{
    RegisterCreatureAI(npc_searing_gorge_furnace_smart_elemental);
    RegisterCreatureAI(npc_searing_gorge_furnace_elemental);
    RegisterSpellScript(spell_searing_gorge_furnace_flasks);
}
