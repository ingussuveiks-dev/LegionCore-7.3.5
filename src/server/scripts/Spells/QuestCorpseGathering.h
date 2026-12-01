#ifndef TRINITY_QUEST_CORPSE_GATHERING_H
#define TRINITY_QUEST_CORPSE_GATHERING_H

#include "Creature.h"
#include "Item.h"
#include "Player.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include <algorithm>
#include <array>

namespace QuestCorpseGathering
{
class SourceAI : public SmartAI
{
public:
    SourceAI(Creature* creature, uint32 map, uint32 zone) : SmartAI(creature), Map(map), Zone(zone) { }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType type) override
    {
        SmartAI::DamageTakenAfterScaling(attacker, damage, type);
        if (damage && attacker && !attacker->IsPlayer() && attacker->IsControlledByPlayer() &&
            !me->hasLootRecipient() && IsPlacedSource())
            if (Player* owner = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
                me->SetLootRecipient(owner);
    }

    void JustDied(Unit* killer) override
    {
        Collectors.clear();
        SmartAI::JustDied(killer);
    }

    bool IsPlacedSource() const { return me->GetDBTableGUIDLow() && me->GetMapId() == Map && me->GetZoneId() == Zone; }
    bool HasCollected(ObjectGuid const& player) const { return Collectors.find(player) != Collectors.end(); }
    void MarkCollected(ObjectGuid const& player) { Collectors.insert(player); }

private:
    uint32 const Map;
    uint32 const Zone;
    GuidUnorderedSet Collectors;
};

struct Collection
{
    uint32 Spell;
    uint32 TargetEffect;
    uint32 Tool;
    uint32 Product;
    uint32 Quest;
    uint32 AlternateQuest;
    std::array<uint32, 4> Sources;
};

class GatherSpell : public SpellScript
{
    PrepareSpellScript(GatherSpell);

protected:
    virtual Collection const& GetCollection(uint32 spell) const = 0;

private:
    bool Validate(SpellInfo const* spell) override
    {
        Collection const& collection = GetCollection(spell->Id);
        auto const* target = spell->GetEffect(EFFECT_0);
        auto const* creation = spell->GetEffect(EFFECT_1);
        return spell->Id == collection.Spell && target && target->Effect == collection.TargetEffect && creation &&
            creation->Effect == SPELL_EFFECT_CREATE_ITEM && creation->ItemType == collection.Product;
    }

    Collection const& CurrentCollection() { return GetCollection(GetSpellInfo()->Id); }

    SourceAI* GetSource(Player const& player)
    {
        Unit* target = GetExplTargetUnit();
        Creature* corpse = target ? target->ToCreature() : nullptr;
        if (!corpse || corpse->getDeathState() != CORPSE || !corpse->IsInMap(&player) || !corpse->InSamePhase(&player) || !corpse->isTappedBy(&player))
            return nullptr;

        auto const& sources = CurrentCollection().Sources;
        if (std::find(sources.begin(), sources.end(), corpse->GetEntry()) == sources.end())
            return nullptr;

        auto* source = CAST_AI(SourceAI, corpse->AI());
        return source && source->IsPlacedSource() ? source : nullptr;
    }

    SpellCastResult CheckGather()
    {
        Collection const& collection = CurrentCollection();
        Player const* player = GetCaster()->ToPlayer();
        Item const* tool = GetCastItem();
        if (!player || !player->IsAlive() || !tool || tool->GetEntry() != collection.Tool ||
            !Player::IsInventoryPos(tool->GetBagSlot(), tool->GetSlot()) || !player->HasQuestForItem(collection.Product))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto hasActiveQuest = [player](uint32 quest)
        {
            return quest && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player->FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
        };
        if (!hasActiveQuest(collection.Quest) && !hasActiveQuest(collection.AlternateQuest))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto const* source = GetSource(*player);
        if (!source || source->HasCollected(player->GetGUID()))
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void BeforeStorage(SpellEffIndex effect)
    {
        if (GetHitUnit() != GetCaster() || CheckGather() != SPELL_CAST_OK)
        {
            PreventHitDefaultEffect(effect);
            return;
        }

        CountBefore = GetCaster()->ToPlayer()->GetItemCount(CurrentCollection().Product);
        AwaitingStorage = true;
    }

    void ConfirmStorage()
    {
        if (!AwaitingStorage || GetHitUnit() != GetCaster())
            return;

        AwaitingStorage = false;
        Player const& player = *GetCaster()->ToPlayer();
        if (player.GetItemCount(CurrentCollection().Product) > CountBefore)
            if (auto* source = GetSource(player))
                source->MarkCollected(player.GetGUID());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(GatherSpell::CheckGather);
        OnEffectHitTarget += SpellEffectFn(GatherSpell::BeforeStorage, EFFECT_1, SPELL_EFFECT_CREATE_ITEM);
        AfterHit += SpellHitFn(GatherSpell::ConfirmStorage);
    }

    uint32 CountBefore = 0;
    bool AwaitingStorage = false;
};
}

#endif
