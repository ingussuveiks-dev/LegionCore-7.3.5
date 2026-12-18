namespace ClutchShark
{
using namespace WakeOfDestruction;

bool CanRide(Player const* player)
{
    if (!player || !player->IsAlive() || player->GetMapId() != WakeOfDestruction::MapId || player->GetZoneId() != ZoneId ||
        !player->HasItemCount(Orb))
        return false;
    QuestStatus const status = player->GetQuestStatus(QuestId);
    return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
}

Player* FindOwner(Creature& shark)
{
    auto* summon = shark.ToTempSummon();
    auto* summoner = summon ? summon->GetSummoner() : nullptr;
    auto* owner = summoner ? summoner->ToPlayer() : nullptr;
    if (!CanRide(owner) || shark.GetEntry() != Shark || shark.GetMapId() != WakeOfDestruction::MapId || !shark.IsAlive() ||
        shark.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonShark || !shark.HasQuestObjectScope() ||
        shark.IsQuestObjectExpired() || !shark.IsInPersonnalVisibilityList(owner->GetGUID()))
        return nullptr;
    return owner;
}

Player* FindRider(Creature& shark)
{
    Player* owner = FindOwner(shark);
    auto* vehicle = shark.GetVehicleKit();
    return owner && vehicle && vehicle->GetPassenger(0) == owner && owner->GetVehicleBase() == &shark ? owner : nullptr;
}

bool ValidGuardian(Creature const* guardian, Creature const& shark)
{
    return guardian && guardian->IsAlive() && guardian->GetEntry() == ZinjatarGuardian && guardian->GetDBTableGUIDLow() &&
        guardian->GetAreaId() == ClutchArea && shark.GetAreaId() == ClutchArea && shark.InSamePhase(guardian) &&
        shark.IsWithinDistInMap(guardian, 10.0f) && shark.IsWithinLOSInMap(guardian);
}

// Stay in the water outside Deepmist Grotto. The rider enters the grotto on their own.
Position const GrottoApproach(-5151.14f, 3369.71f, -72.0f);
Position const GrottoDismount(-5146.0f, 3342.0f, -87.5f);
}

struct npc_vashjir_dominated_shark : ScriptedAI
{
    explicit npc_vashjir_dominated_shark(Creature* creature) : ScriptedAI(creature) { }

    // The vehicle's native control handoff must keep the quest AI on its driver.
    void OnCharmed(bool /*apply*/) override { }

    bool IsReturning() const { return _returning; }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* owner = ClutchShark::FindOwner(*me);
        if (!owner || owner != summoner || !me->GetVehicleKit())
        {
            me->DespawnOrUnsummon();
            return;
        }

        me->SetReactState(REACT_PASSIVE);
        me->SetSwim(true);
        TryBoard(*owner);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto* summon = me->ToTempSummon();
        if (seat != 0 || !passenger->IsPlayer() || !summon || summon->GetSummonerGUID() != passenger->GetGUID())
            return;
        if (apply)
            _boarded = true;
        else if (_boarded)
            me->DespawnOrUnsummon(200);
    }

    bool StartReturn()
    {
        Player* rider = ClutchShark::FindRider(*me);
        if (_returning || !rider || rider->GetQuestStatus(WakeOfDestruction::QuestId) != QUEST_STATUS_COMPLETE)
            return false;

        _returning = true;
        _returnTimeout = 30000;
        me->setActive(true);
        rider->SetClientControl(me, false);
        if (me->GetAreaId() == WakeOfDestruction::Grotto || me->GetExactDist(&ClutchShark::GrottoDismount) < 8.f)
            me->GetMotionMaster()->MovePoint(2, ClutchShark::GrottoDismount, true, 18.f);
        else
            me->GetMotionMaster()->MovePoint(1, ClutchShark::GrottoApproach, true, 18.f);
        return true;
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (!_returning || type != POINT_MOTION_TYPE)
            return;

        if (point == 1)
            me->GetMotionMaster()->MovePoint(2, ClutchShark::GrottoDismount, true, 18.f);
        else if (point == 2)
            _returnArrived = true;
    }

    void UpdateAI(uint32 diff) override
    {
        Player* owner = ClutchShark::FindOwner(*me);
        if (!owner || me->GetZoneId() != WakeOfDestruction::ZoneId)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!_boarded && _boardTimer <= diff)
            TryBoard(*owner);
        else if (!_boarded)
            _boardTimer -= diff;

        if (!_returning)
        {
            if (owner->GetQuestStatus(WakeOfDestruction::QuestId) == QUEST_STATUS_COMPLETE &&
                !_returnEnabled && ClutchShark::FindRider(*me))
            {
                _returnEnabled = true;
                owner->CastSpell(owner, WakeOfDestruction::EnableReturn, true);
            }
            return;
        }

        if (_returnArrived && me->GetExactDist(&ClutchShark::GrottoDismount) < 3.0f)
        {
            if (Player* rider = ClutchShark::FindRider(*me))
                rider->ExitVehicle();
            return;
        }

        if (_returnTimeout > diff)
        {
            _returnTimeout -= diff;
            return;
        }

        _returning = false;
        _returnArrived = false;
        me->GetMotionMaster()->Clear();
        me->setActive(false);
        if (Player* rider = ClutchShark::FindRider(*me))
            rider->SetClientControl(me, true);
    }

private:
    void TryBoard(Player& owner)
    {
        if (++_boardAttempts > 4 || (owner.GetVehicleBase() && owner.GetVehicleBase() != me))
        {
            me->DespawnOrUnsummon();
            return;
        }
        _boardTimer = 250;
        if (!owner.IsBeingTeleported() && me->IsWithinDistInMap(&owner, 30.f) && me->IsWithinLOSInMap(&owner))
            owner.CastSpell(me, WakeOfDestruction::Board, true);
    }

    uint32 _boardTimer = 250;
    uint32 _returnTimeout = 0;
    uint8 _boardAttempts = 0;
    bool _boarded = false;
    bool _returnEnabled = false;
    bool _returnArrived = false;
    bool _returning = false;
};

class spell_vashjir_orb_of_suggestion : public SpellScript
{
    PrepareSpellScript(spell_vashjir_orb_of_suggestion);

    SpellCastResult CheckOrb()
    {
        using namespace WakeOfDestruction;
        Player* player = GetCaster()->ToPlayer();
        Unit* unit = GetExplTargetUnit();
        auto* shark = unit ? unit->ToCreature() : nullptr;
        Item* orb = GetCastItem();
        if (!ClutchShark::CanRide(player) || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            player->GetVehicle() || !orb || orb->GetEntry() != Orb || orb->GetOwnerGUID() != player->GetGUID() ||
            !shark || !shark->IsAlive() || !shark->GetDBTableGUIDLow() || !IsWildShark(shark->GetEntry()) ||
            shark->GetMapId() != WakeOfDestruction::MapId || shark->GetZoneId() != ZoneId || shark->HasAura(Dominate))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_vashjir_orb_of_suggestion::CheckOrb); }
};

class spell_vashjir_orb_of_suggestion_aura : public AuraScript
{
    PrepareAuraScript(spell_vashjir_orb_of_suggestion_aura);

    void RememberAttempt(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            if (Player* player = caster->ToPlayer(); ClutchShark::CanRide(player))
                _attempt = player->GetQuestCancellationReceipt(WakeOfDestruction::QuestId);
    }

    void CheckAttempt(AuraEffect const* /*effect*/)
    {
        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!_attempt || _attempt->load() || !ClutchShark::CanRide(player) ||
            player->GetQuestCancellationReceipt(WakeOfDestruction::QuestId) != _attempt)
            PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_vashjir_orb_of_suggestion_aura::RememberAttempt,
            EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_vashjir_orb_of_suggestion_aura::CheckAttempt,
            EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class spell_vashjir_eat_naga : public SpellScript
{
    PrepareSpellScript(spell_vashjir_eat_naga);

    SpellCastResult CheckEat()
    {
        Creature* shark = GetCaster()->ToCreature();
        auto* ai = shark && shark->IsAIEnabled ? dynamic_cast<npc_vashjir_dominated_shark*>(shark->AI()) : nullptr;
        Player* rider = ai && !ai->IsReturning() ? ClutchShark::FindRider(*shark) : nullptr;
        if (!rider || rider->GetQuestStatus(WakeOfDestruction::QuestId) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void EatGuardian(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        Creature* shark = GetCaster()->ToCreature();
        Creature* guardian = GetHitCreature();
        if (!shark || CheckEat() != SPELL_CAST_OK || !ClutchShark::ValidGuardian(guardian, *shark))
            return;

        Player* rider = ClutchShark::FindRider(*shark);
        if (!rider || shark->CastSpell(guardian, WakeOfDestruction::EatHit, true) != SPELL_CAST_OK)
            return;

        shark->Kill(guardian, false, GetSpellInfo());
        if (!guardian->IsAlive())
            shark->CastSpell(rider, WakeOfDestruction::EatCredit, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_eat_naga::CheckEat);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_eat_naga::EatGuardian, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_vashjir_shark_return : public SpellScript
{
    PrepareSpellScript(spell_vashjir_shark_return);

    void ReturnToCave(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        Creature* shark = GetCaster()->ToCreature();
        if (auto* ai = shark && shark->IsAIEnabled ? dynamic_cast<npc_vashjir_dominated_shark*>(shark->AI()) : nullptr)
            ai->StartReturn();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_shark_return::ReturnToCave, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
