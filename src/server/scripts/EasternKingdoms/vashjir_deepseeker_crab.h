namespace NespirahCrab
{
constexpr uint32 Entry = 41520;
constexpr uint32 Net = 77682;
constexpr uint32 LootCrab = 77684;
constexpr uint32 CrabItem = 56182;
constexpr uint32 AllianceQuest = 25909;
constexpr uint32 HordeQuest = 25989;
constexpr uint32 Chamber = 4962;

uint32 CaptureQuest(Player const& player)
{
    return player.GetTeam() == HORDE ? HordeQuest : AllianceQuest;
}
}

struct npc_vashjir_deepseeker_crab : SmartAI
{
    explicit npc_vashjir_deepseeker_crab(Creature* creature) : SmartAI(creature) { }

    void Reset() override
    {
        SmartAI::Reset();
        ClearCapture();
        _pickedUp = false;
    }

    bool CanNet(Player const& player) const
    {
        using namespace NespirahCrab;
        return !_pickedUp && me->GetMapId() == 0 && me->GetAreaId() == Chamber && me->IsAlive() && !me->IsDespawn() &&
            player.IsAlive() && player.IsInWorld() && !player.IsBeingTeleported() && me->InSamePhase(&player) &&
            player.GetQuestStatus(CaptureQuest(player)) == QUEST_STATUS_INCOMPLETE &&
            (!HasCapture() || _capturer == player.GetGUID());
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        using namespace NespirahCrab;
        if (spell->Id != Net)
        {
            SmartAI::SpellHit(caster, spell);
            return;
        }

        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || !CanNet(*player) || !me->HasAura(Net, player->GetGUID()))
            return;

        auto receipt = player->GetQuestCancellationReceipt(CaptureQuest(*player));
        if (!receipt || receipt->load())
            return;

        _capturer = player->GetGUID();
        _receipt = std::move(receipt);
        SmartAI::SpellHit(caster, spell);
        // The native faction change ends the fight. Evade would clear the original net aura.
        me->CombatStop(true);
        me->DeleteThreatList();
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker) override
    {
        using namespace NespirahCrab;
        Player* player = clicker ? clicker->ToPlayer() : nullptr;
        if (!player || !CanNet(*player) || !HasCapture() || _capturer != player->GetGUID() ||
            player->GetQuestCancellationReceipt(CaptureQuest(*player)) != _receipt ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;

        uint32 const before = player->GetItemCount(CrabItem);
        player->CastSpell(player, LootCrab, true);
        if (player->GetItemCount(CrabItem) == before)
            return;

        _pickedUp = true;
        ClearCapture();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_capturer.IsEmpty() && !HasCapture())
            ClearCapture();
        SmartAI::UpdateAI(diff);
    }

private:
    bool HasCapture() const
    {
        return _receipt && !_receipt->load() && me->HasAura(NespirahCrab::Net, _capturer);
    }

    void ClearCapture()
    {
        if (!_capturer.IsEmpty())
        {
            me->RemoveAura(NespirahCrab::Net, _capturer);
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            me->setFaction(me->GetCreatureTemplate()->faction);
            _capturer.Clear();
            _receipt.reset();
        }
    }

    ObjectGuid _capturer;
    std::shared_ptr<QuestCancellationReceipt const> _receipt;
    bool _pickedUp = false;
};

class spell_vashjir_hurl_crab_net : public SpellScript
{
    PrepareSpellScript(spell_vashjir_hurl_crab_net);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* target = GetExplTargetUnit();
        Creature* crab = target ? target->ToCreature() : nullptr;
        auto* ai = crab && crab->GetEntry() == NespirahCrab::Entry ? dynamic_cast<npc_vashjir_deepseeker_crab*>(crab->AI()) : nullptr;
        return player && ai && ai->CanNet(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_vashjir_hurl_crab_net::CheckCast); }
};
