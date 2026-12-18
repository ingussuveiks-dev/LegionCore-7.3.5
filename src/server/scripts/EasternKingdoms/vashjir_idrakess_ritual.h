namespace IdrakessRitual
{
constexpr uint32 Boss = 41731;
constexpr uint32 BossSpawn = 161763;
constexpr uint32 Mistress = 41795;
constexpr std::array<uint32, 2> Mistresses{164197, 164202};
constexpr uint32 Sphere = 77841;
constexpr uint32 RemoveSphere = 77897;
constexpr uint32 CallSphereRemoval = 77899;
constexpr float RitualRadius = 60.f;
constexpr uint32 PresenceCheck = 5000;

bool IsBoss(Creature const& creature)
{
    return creature.GetMapId() == 0 && creature.GetEntry() == Boss && creature.GetDBTableGUIDLow() == BossSpawn;
}
}

struct npc_vashjir_overseer_idrakess : SmartAI
{
    explicit npc_vashjir_overseer_idrakess(Creature* creature) : SmartAI(creature)
    {
        if (IdrakessRitual::IsBoss(*me))
            SetCanSeeEvenInPassiveMode(true);
    }

    void Reset() override
    {
        SmartAI::Reset();
        if (IdrakessRitual::IsBoss(*me))
            ResetRitual();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!IdrakessRitual::IsBoss(*me) || _stage == Stage::Fighting)
        {
            SmartAI::MoveInLineOfSight(who);
            return;
        }
        if (_stage == Stage::Waiting && CanStart(who))
            StartRitual(*who->ToPlayer());
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (!IdrakessRitual::IsBoss(*me) || _stage == Stage::Fighting)
            return;
        if (_stage == Stage::Waiting && attacker)
            if (Player* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself(); CanStart(player))
                StartRitual(*player);
        if (_stage != Stage::Fighting)
        {
            uint32 const health = me->GetHealth(attacker);
            // Converting target-scaled health back to spawn health rounds down.
            uint64 const minimum = me->GetMaxHealth(attacker) / std::max<uint64>(me->GetMaxHealth(), 1) + 1;
            damage = std::min<uint64>(damage, health > minimum ? health - minimum : 0);
        }
    }

    void JustReachedHome() override
    {
        if (IdrakessRitual::IsBoss(*me))
            ResetRitual();
        SmartAI::JustReachedHome();
    }

    void UpdateAI(uint32 diff) override
    {
        if (IdrakessRitual::IsBoss(*me) && _stage == Stage::Shielded)
        {
            CheckRitualPresence(diff);
            if (Aura* aura = me->GetAura(IdrakessRitual::Sphere, me->GetGUID()))
                if (_stage == Stage::Shielded && aura->GetStackAmount() != Remaining() + _pendingRemoval)
                    aura->SetStackAmount(Remaining() + _pendingRemoval);
        }
        SmartAI::UpdateAI(diff);
    }

    void MistressDied(Creature& mistress)
    {
        using namespace IdrakessRitual;
        if (_stage != Stage::Shielded || !IsBoss(*me) || mistress.IsAlive() || mistress.GetEntry() != Mistress ||
            mistress.GetMap() != me->GetMap() || !me->InSamePhase(&mistress))
            return;
        auto const placement = std::find(Mistresses.begin(), Mistresses.end(), mistress.GetDBTableGUIDLow());
        if (placement == Mistresses.end())
            return;
        auto& defeated = _defeated[placement - Mistresses.begin()];
        if (defeated)
            return;
        defeated = true;
        ++_pendingRemoval;
        // The death signal normally covers both original placements with a
        // sixty-yard radius. A Mistress can be kited beyond it before dying.
        mistress.CastCustomSpell(CallSphereRemoval, SPELLVALUE_RADIUS_MOD, 60000, &mistress, true);
        if (_pendingRemoval)
            me->CastSpell(me, RemoveSphere, true);
    }

    void ApplySphereRemoval()
    {
        using namespace IdrakessRitual;
        if (!IsBoss(*me) || _stage != Stage::Shielded || !_pendingRemoval)
            return;
        --_pendingRemoval;
        me->RemoveAuraFromStack(Sphere, me->GetGUID());
        Talk(3);
        if (Remaining() || _pendingRemoval)
            Talk(4);
        else
        {
            _stage = Stage::Fighting;
            me->InterruptNonMeleeSpells(false, Sphere);
            me->RemoveAurasDueToSpell(Sphere);
            Talk(5);
            Talk(8);
            me->SetReactState(REACT_AGGRESSIVE);
        }
    }

    void JustDied(Unit* killer) override
    {
        if (IdrakessRitual::IsBoss(*me))
            Talk(6);
        SmartAI::JustDied(killer);
    }

private:
    enum class Stage { Waiting, Shielded, Fighting };

    bool CanStart(Unit* who) const
    {
        return who && who->IsPlayer() && who->IsAlive() && !who->ToPlayer()->isGameMaster() && !me->IsInEvadeMode() &&
            me->IsWithinDistInMap(who, 44.f) && me->IsWithinLOSInMap(who);
    }

    uint32 Remaining() const { return std::count(_defeated.begin(), _defeated.end(), false); }

    void ResetRitual()
    {
        _stage = Stage::Waiting;
        _defeated = {};
        _pendingRemoval = 0;
        _presenceCheck = IdrakessRitual::PresenceCheck;
        _emptyChecks = 0;
        me->InterruptNonMeleeSpells(false, IdrakessRitual::Sphere);
        me->RemoveAurasDueToSpell(IdrakessRitual::Sphere);
        me->SetReactState(REACT_PASSIVE);
    }

    void CheckRitualPresence(uint32 diff)
    {
        using namespace IdrakessRitual;
        if (diff < _presenceCheck)
        {
            _presenceCheck -= diff;
            return;
        }
        _presenceCheck = PresenceCheck;
        std::list<Player*> nearby;
        me->GetPlayerListInGrid(nearby, RitualRadius);
        if (std::any_of(nearby.begin(), nearby.end(), [](Player const* player) { return player->IsAlive() && !player->isGameMaster(); }))
            _emptyChecks = 0;
        else if (++_emptyChecks == 3)
        {
            Talk(7);
            ResetRitual();
            SmartAI::EnterEvadeMode();
        }
    }

    void StartRitual(Player& player)
    {
        using namespace IdrakessRitual;
        for (size_t i = 0; i < Mistresses.size(); ++i)
        {
            auto const guid = ObjectGuid::Create<HighGuid::Creature>(me->GetMapId(), Mistress, Mistresses[i]);
            if (Creature* mistress = me->GetMap()->GetCreature(guid))
                _defeated[i] = !mistress->IsAlive();
            else
                _defeated[i] = me->GetMap()->GetCreatureRespawnTime(Mistresses[i]) > GameTime::GetGameTime();
        }

        if (uint32 const remaining = Remaining())
        {
            _stage = Stage::Shielded;
            me->CastCustomSpell(Sphere, SPELLVALUE_AURA_STACK, remaining, me, true);
            Talk(0);
            Talk(1);
            Talk(2);
        }
        else
        {
            _stage = Stage::Fighting;
            me->SetReactState(REACT_AGGRESSIVE);
            SmartAI::MoveInLineOfSight(&player);
        }
    }

    Stage _stage = Stage::Waiting;
    std::array<bool, 2> _defeated{};
    uint8 _pendingRemoval = 0;
    uint32 _presenceCheck = IdrakessRitual::PresenceCheck;
    uint8 _emptyChecks = 0;
};

struct npc_vashjir_idrakess_mistress : SmartAI
{
    explicit npc_vashjir_idrakess_mistress(Creature* creature) : SmartAI(creature) { }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        if (me->GetMapId() != 0)
            return;
        auto const guid = ObjectGuid::Create<HighGuid::Creature>(me->GetMapId(), IdrakessRitual::Boss, IdrakessRitual::BossSpawn);
        Creature* boss = me->GetMap()->GetCreature(guid);
        auto* ai = boss && boss->IsAlive() ? dynamic_cast<npc_vashjir_overseer_idrakess*>(boss->AI()) : nullptr;
        if (ai)
            ai->MistressDied(*me);
    }
};

class spell_vashjir_remove_idrakess_sphere : public SpellScript
{
    PrepareSpellScript(spell_vashjir_remove_idrakess_sphere);

    void Remove(SpellEffIndex /*effect*/)
    {
        Creature* boss = GetHitCreature();
        if (auto* ai = boss ? dynamic_cast<npc_vashjir_overseer_idrakess*>(boss->AI()) : nullptr)
            ai->ApplySphereRemoval();
    }

    void Register() override { OnEffectHitTarget += SpellEffectFn(spell_vashjir_remove_idrakess_sphere::Remove, EFFECT_0, SPELL_EFFECT_DUMMY); }
};
