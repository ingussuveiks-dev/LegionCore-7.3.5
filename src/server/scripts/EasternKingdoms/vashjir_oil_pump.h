#ifndef LEGIONCORE_VASHJIR_OIL_PUMP_H
#define LEGIONCORE_VASHJIR_OIL_PUMP_H

namespace VashjirOilPump
{
constexpr uint32 Pump = 56821;
constexpr uint32 Zone = 5145;
constexpr uint32 AllianceQuest = 26103;
constexpr uint32 HordeQuest = 26122;

inline uint32 QuestFor(Player const& player)
{
    return player.GetTeam() == HORDE ? HordeQuest : AllianceQuest;
}

inline uint32 OilFor(uint32 entry)
{
    switch (entry)
    {
        case 42108: return 56818;
        case 42112: return 56819;
        case 42113: return 56820;
        default: return 0;
    }
}

struct npc_vashjir_oil_wildlife : SmartAI
{
    explicit npc_vashjir_oil_wildlife(Creature* creature) : SmartAI(creature) { }

    void JustDied(Unit* killer) override
    {
        _drained = false;
        SmartAI::JustDied(killer);
    }

    bool CanDrain(Player const& player) const
    {
        auto const oil = OilFor(me->GetEntry());
        return oil && !_drained && me->GetMapId() == 0 && me->GetZoneId() == Zone && me->getDeathState() == CORPSE &&
            player.IsInWorld() && player.IsAlive() && !player.HasPendingTeleport() &&
            player.InSamePhase(me) && player.IsWithinLOSInMap(me) &&
            player.GetQuestStatus(QuestFor(player)) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(oil) < 4;
    }

    void Drain(Player& player)
    {
        if (CanDrain(player) && player.AddItem(OilFor(me->GetEntry()), 1))
            _drained = true;
    }

private:
    bool _drained = false;
};

class spell_vashjir_extract_oil : public SpellScript
{
    PrepareSpellScript(spell_vashjir_extract_oil);

    SpellCastResult CheckCast()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* target = GetExplTargetUnit();
        auto* wildlife = target ? dynamic_cast<npc_vashjir_oil_wildlife*>(target->GetAI()) : nullptr;
        auto const* pump = GetCastItem();
        if (!player || !wildlife || !wildlife->CanDrain(*player) || !pump || pump->GetEntry() != Pump ||
            pump->GetOwnerGUID() != player->GetGUID() || !Player::IsInventoryPos(pump->GetBagSlot(), pump->GetSlot()))
            return SPELL_FAILED_BAD_TARGETS;
        auto receipt = player->GetQuestCancellationReceipt(QuestFor(*player));
        if (!_attempt)
            _attempt = receipt;
        return _attempt && _attempt == receipt && !_attempt->load(std::memory_order_acquire) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Extract(SpellEffIndex)
    {
        auto* player = GetCaster()->ToPlayer();
        auto* target = GetHitUnit();
        auto* wildlife = target ? dynamic_cast<npc_vashjir_oil_wildlife*>(target->GetAI()) : nullptr;
        if (player && wildlife && _attempt && !_attempt->load(std::memory_order_acquire) &&
            player->GetQuestCancellationReceipt(QuestFor(*player)) == _attempt)
            wildlife->Drain(*player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_extract_oil::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_extract_oil::Extract, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}

#endif
