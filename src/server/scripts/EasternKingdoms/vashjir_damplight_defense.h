namespace DamplightDefense
{
constexpr uint32 QuestId = 25164;
constexpr uint32 VisionQuest = 25334;
constexpr uint32 Area = 5006;
constexpr uint32 Controller = 40163;
constexpr uint32 FathomLordEntry = 40161;
constexpr uint32 Attacker = 40162;
constexpr uint32 NpcAttacker = 39397;
constexpr uint32 DefensePhase = 74848;
constexpr uint32 EnterDefensePhase = 74858;
constexpr uint32 FinalePhase = 74849;
constexpr uint32 FinaleSight = 75334;
constexpr uint32 LeaveFinalePhase = 75324;
constexpr uint32 SummonAttacker = 74843;
constexpr uint32 SummonNpcAttacker = 74861;
constexpr uint32 Tsunami = 75312;
constexpr uint32 WaveGoal = 50;
constexpr uint32 WaveCount = 5028;
constexpr uint32 ShowWaveCount = 5034;
constexpr uint64 ControllerSpawn = 299164;
constexpr float CampRadius = 85.0f;

Position const Entry(-5151.3f, 3974.6f, -14.8f, 3.17f);
Position const Retreat(-5137.0f, 3975.1f, -30.92f, 0.f);

bool IsAtDefense(Player const& player, Creature const& camp)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsBeingTeleported() && player.GetMapId() == 0 &&
        player.GetAreaId() == Area && player.GetQuestRewardStatus(VisionQuest) && camp.IsWithinDistInMap(&player, CampRadius);
}
}

struct npc_vashjir_damplight_defense : ScriptedAI
{
    explicit npc_vashjir_damplight_defense(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        using namespace DamplightDefense;
        Player* player = who ? who->ToPlayer() : nullptr;
        if (!player || !IsAtDefense(*player, *me) || !_viewers.insert(player->GetGUID()).second)
            return;

        if (player->HasAura(DefensePhase))
            ShowCounter(*player, true, _kills);
    }

    void TrackAttacker(Creature& attacker)
    {
        if (_boss.IsEmpty())
            _attackers.insert(attacker.GetGUID());
    }

    void AttackerDefeated(Creature const& attacker)
    {
        using namespace DamplightDefense;
        if (!_attackers.erase(attacker.GetGUID()) || _viewers.empty() || !_boss.IsEmpty() ||
            _kills >= WaveGoal || !me->IsWithinDistInMap(&attacker, CampRadius))
            return;

        ++_kills;
        for (ObjectGuid guid : _viewers)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid); player && IsAtDefense(*player, *me) && player->HasAura(DefensePhase))
                player->SendUpdateWorldState(WaveCount, _kills);
    }

    bool IsFinalist(Player* player) const
    {
        using namespace DamplightDefense;
        return HasFinaleAttempt(player) && player->HasAura(FinalePhase);
    }

    void FathomLordRetreated(Creature& boss)
    {
        using namespace DamplightDefense;
        if (boss.GetGUID() != _boss)
            return;

        // Keep the eligible players before the native tidal wave updates their phases.
        GuidVector recipients;
        for (auto const& [guid, attempt] : _finalists)
            if (IsFinalist(ObjectAccessor::GetPlayer(*me, guid)))
                recipients.push_back(guid);
        boss.CastSpell(&boss, Tsunami, true);
        for (ObjectGuid guid : recipients)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
            {
                player->KilledMonsterCredit(FathomLordEntry);
                player->CastSpell(player, LeaveFinalePhase, true);
                player->RemoveAurasDueToSpell(FinaleSight);
            }
        ResetDefense();
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace DamplightDefense;
        if (me->GetDBTableGUIDLow() != ControllerSpawn)
            return;

        for (auto viewer = _viewers.begin(); viewer != _viewers.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, *viewer);
            if (player && IsAtDefense(*player, *me) && (player->HasAura(DefensePhase) || player->HasAura(FinalePhase)))
                ++viewer;
            else
            {
                if (player)
                    ShowCounter(*player, false);
                viewer = _viewers.erase(viewer);
            }
        }

        if (Creature* boss = ObjectAccessor::GetCreature(*me, _boss))
        {
            bool hasParticipants = false;
            for (auto const& [guid, attempt] : _finalists)
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid); HasFinaleAttempt(player))
                {
                    hasParticipants = true;
                    if (player->HasAura(DefensePhase) && !player->HasAura(FinalePhase))
                        ShowFinale(*player);
                }

            if (hasParticipants && _bossLifetime > diff)
            {
                _bossLifetime -= diff;
                return;
            }
            boss->DespawnOrUnsummon();
            ResetDefense();
        }
        else if (!_boss.IsEmpty() || _viewers.empty())
        {
            ResetDefense();
            return;
        }

        if (_nextAction > diff)
        {
            _nextAction -= diff;
            return;
        }
        _nextAction = 2500;
        for (auto attacker = _attackers.begin(); attacker != _attackers.end();)
            if (ObjectAccessor::GetCreature(*me, *attacker))
                ++attacker;
            else
                attacker = _attackers.erase(attacker);

        if (_kills == WaveGoal)
        {
            StartFinale(false);
            return;
        }

        for (ObjectGuid guid : _viewers)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid); player && player->IsActiveQuest(QuestId) &&
                player->GetQuestObjectiveData(QuestId, Controller) && !player->GetQuestObjectiveData(QuestId, FathomLordEntry))
            {
                StartFinale(true);
                return;
            }

        if (_attackers.size() < 5)
            me->CastSpell(Entry.GetPositionX(), Entry.GetPositionY(), Entry.GetPositionZ(), SummonNpcAttacker, true);
    }

private:
    bool HasFinaleAttempt(Player* player) const
    {
        using namespace DamplightDefense;
        if (!player || !IsAtDefense(*player, *me) || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
            return false;

        auto listener = _finalists.find(player->GetGUID());
        return listener != _finalists.end() && !listener->second->load() &&
            player->GetQuestCancellationReceipt(QuestId) == listener->second;
    }

    static void ShowCounter(Player& player, bool show, uint32 kills = 0)
    {
        using namespace DamplightDefense;
        player.SendUpdateWorldState(ShowWaveCount, show ? 1 : 0);
        if (show)
            player.SendUpdateWorldState(WaveCount, kills);
    }

    static void ShowFinale(Player& player)
    {
        using namespace DamplightDefense;
        player.CastSpell(&player, FinalePhase, true);
        player.CastSpell(&player, FinaleSight, true);
        ShowCounter(player, false);
    }

    void StartFinale(bool recover)
    {
        using namespace DamplightDefense;
        _finalists.clear();
        for (ObjectGuid guid : _viewers)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid); player && IsAtDefense(*player, *me) &&
                player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(QuestId, FathomLordEntry) &&
                (!recover || player->GetQuestObjectiveData(QuestId, Controller)))
                if (auto receipt = player->GetQuestCancellationReceipt(QuestId))
                    _finalists.emplace(guid, std::move(receipt));

        if (_finalists.empty())
        {
            ResetDefense();
            return;
        }

        auto* summoned = me->SummonCreature(FathomLordEntry, Entry, TEMPSUMMON_MANUAL_DESPAWN);
        if (!summoned)
        {
            if (++_spawnFailures >= 3)
            {
                TC_LOG_WARN("scripts", "Damplight defense could not publish the Fathom-Lord after three attempts");
                ResetDefense();
            }
            return;
        }
        _boss = summoned->GetGUID();
        _bossLifetime = 180000;
        summoned->SetPhaseMask(8, true);

        for (auto const& [guid, attempt] : _finalists)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, guid);
            if (!player || attempt->load())
                continue;

            ShowFinale(*player);
            player->KilledMonsterCredit(Controller);
        }
    }

    void ResetDefense()
    {
        _kills = 0;
        _spawnFailures = 0;
        _boss.Clear();
        _finalists.clear();
        for (ObjectGuid guid : _attackers)
            if (Creature* attacker = ObjectAccessor::GetCreature(*me, guid))
                attacker->DespawnOrUnsummon();
        _attackers.clear();
        for (ObjectGuid guid : _viewers)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                ShowCounter(*player, player->HasAura(DamplightDefense::DefensePhase));
    }

    GuidUnorderedSet _viewers;
    GuidUnorderedSet _attackers;
    std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> _finalists;
    ObjectGuid _boss;
    uint32 _nextAction = 2500;
    uint32 _bossLifetime = 0;
    uint32 _kills = 0;
    uint8 _spawnFailures = 0;
};

npc_vashjir_damplight_defense* FindDamplightDefense(WorldObject const& actor)
{
    using namespace DamplightDefense;
    if (actor.GetMapId() != 0 || actor.GetAreaId() != Area)
        return nullptr;
    auto* controller = actor.FindNearestCreature(Controller, CampRadius, true);
    return controller && controller->GetDBTableGUIDLow() == ControllerSpawn ?
        dynamic_cast<npc_vashjir_damplight_defense*>(controller->AI()) : nullptr;
}

Creature* FindDamplightDefender(Creature const& enemy)
{
    for (uint32 entry : {39389u, 40831u, 41896u, 39411u})
        if (Creature* ally = enemy.FindNearestCreature(entry, 55.f, true))
            return ally;
    return nullptr;
}

struct npc_vashjir_damplight_attacker : SmartAI
{
    explicit npc_vashjir_damplight_attacker(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        using namespace DamplightDefense;
        SmartAI::IsSummonedBy(summoner);
        uint32 const spell = me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL);
        if (spell != SummonAttacker && spell != SummonNpcAttacker)
            return;

        if (auto* controller = FindDamplightDefense(*me))
        {
            me->SetPhaseMask(4, true);
            controller->TrackAttacker(*me);
            if (Creature* ally = FindDamplightDefender(*me))
            {
                AttackStart(ally);
                ally->AI()->AttackStart(me);
            }
        }
    }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        if (auto* controller = FindDamplightDefense(*me))
            controller->AttackerDefeated(*me);
    }
};

struct npc_vashjir_damplight_fathom_lord : ScriptedAI
{
    explicit npc_vashjir_damplight_fathom_lord(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* camp = summoner ? summoner->ToCreature() : nullptr;
        if (camp && camp->GetDBTableGUIDLow() == DamplightDefense::ControllerSpawn)
        {
            _controller = camp->GetGUID();
            Talk(0);
        }
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (_retreating)
        {
            damage = 0;
            return;
        }
        uint64 const health = me->GetHealth(attacker);
        uint64 const threshold = std::max<uint64>(1, me->CountPctFromMaxHealth(10, attacker));
        uint64 const remaining = health > threshold ? health - threshold : 0;
        if (!damage || damage < remaining || _controller.IsEmpty())
            return;

        damage = uint32(remaining);
        _retreating = true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_retreating)
        {
            if (UpdateVictim())
                DoMeleeAttackIfReady();
            else if (Creature* ally = FindDamplightDefender(*me))
            {
                AttackStart(ally);
                ally->AI()->AttackStart(me);
            }
            return;
        }

        if (!_retreatTimer)
        {
            Talk(1);
            me->CombatStop();
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->GetMotionMaster()->MovePoint(1, DamplightDefense::Retreat, true);
            _retreatTimer = 15000;
        }
        else if (_arrived && me->GetExactDist(&DamplightDefense::Retreat) < 3.f)
        {
            if (Creature* camp = ObjectAccessor::GetCreature(*me, _controller))
                if (auto* controller = dynamic_cast<npc_vashjir_damplight_defense*>(camp->AI()))
                    controller->FathomLordRetreated(*me);
            me->DespawnOrUnsummon();
        }
        else if (_retreatTimer > diff)
            _retreatTimer -= diff;
        else
        {
            TC_LOG_WARN("scripts", "The Damplight Fathom-Lord did not reach his retreat point");
            me->DespawnOrUnsummon();
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (_retreating && type == POINT_MOTION_TYPE && point == 1)
            _arrived = true;
    }

private:
    ObjectGuid _controller;
    uint32 _retreatTimer = 0;
    bool _retreating = false;
    bool _arrived = false;
};

struct player_vashjir_damplight_defense : PlayerScript
{
    player_vashjir_damplight_defense() : PlayerScript("player_vashjir_damplight_defense") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        using namespace DamplightDefense;
        if (player->IsBeingTeleported() || !player->GetQuestRewardStatus(VisionQuest))
            return;

        bool const inCamp = player->GetMapId() == 0 && player->GetAreaId() == Area;
        auto const status = player->GetQuestStatus(QuestId);
        if (player->HasAura(FinalePhase) && (!inCamp || status != QUEST_STATUS_INCOMPLETE))
        {
            player->RemoveAurasDueToSpell(FinalePhase);
            player->RemoveAurasDueToSpell(FinaleSight);
        }
        if (player->IsAlive() && inCamp && status == QUEST_STATUS_INCOMPLETE &&
            !player->HasAura(DefensePhase) && !player->HasAura(FinalePhase))
            player->CastSpell(player, EnterDefensePhase, true);
    }
};

class spell_vashjir_damplight_tsunami : public SpellScript
{
    PrepareSpellScript(spell_vashjir_damplight_tsunami);

    void SelectFinalists(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->GetEntry() != DamplightDefense::FathomLordEntry)
            return;
        auto* controller = FindDamplightDefense(*GetCaster());
        targets.remove_if([controller](WorldObject* target) { return !controller || !controller->IsFinalist(target->ToPlayer()); });
    }

    void HandleCredit(SpellEffIndex effect)
    {
        // The controller records the completed retreat for each active listener once.
        if (GetCaster()->GetEntry() == DamplightDefense::FathomLordEntry)
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_vashjir_damplight_tsunami::SelectFinalists, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_vashjir_damplight_tsunami::SelectFinalists, EFFECT_1, TARGET_UNIT_DEST_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_vashjir_damplight_tsunami::SelectFinalists, EFFECT_2, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_damplight_tsunami::HandleCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT2);
    }
};
