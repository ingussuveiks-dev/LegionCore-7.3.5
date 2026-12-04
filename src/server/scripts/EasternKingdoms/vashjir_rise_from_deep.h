#ifndef VASHJIR_RISE_FROM_DEEP_H
#define VASHJIR_RISE_FROM_DEEP_H

namespace RiseFromDeep
{
constexpr uint32 SiraKess = 41456, Nazjar = 42077, ZinJatar = 42073, Azjentus = 42075;
constexpr uint32 Skinflayer = 42060, Dreadbringer = 42061, Fearweaver = 42062;
constexpr uint32 Hagrim = 42063, Ozumat = 42172, BridgeCredit = 42135;
constexpr uint32 PriestessOrders = 78266, CallerOrders = 78267, GuardOrders = 78268;
constexpr uint32 HoldBridge = 78329, PushAcrossBridge = 78330;
constexpr uint64 SiraKessSpawn = 910860, TempleNazjarSpawn = 163914;
Position const BridgeStart{-7300.44f, 4870.89f, -284.877f, 4.51855f};
Position const BridgeMiddle{-7298.31f, 4619.68f, -284.960f, 4.71239f};
Position const HagrimPosition{-7290.37f, 4513.03f, -261.145f, 1.55845f};

bool IsRider(Player const& player)
{
    return player.IsAlive() && HasActiveRise(player) && GetThirdBattlemaiden(player);
}

void ClearPhases(Player& player)
{
    for (uint32 spell : {SummonThird, ThirdInitialPhase, ThirdTemplePhase, ThirdBridgePhase, ThirdAftermathPhase})
        player.RemoveAurasDueToSpell(spell);
}

void RepairIncompleteQuestLog(Player& player)
{
    for (uint32 id : {RiseQuest(player), DevoutAssembly, HerLadysHand, AtAllCosts, FinalJudgment})
        if (player.GetQuestStatus(id) == QUEST_STATUS_COMPLETE)
            if (Quest const* quest = sQuestDataStore->GetQuestTemplate(id))
                for (QuestObjective const& objective : quest->GetObjectives())
                    if (player.GetQuestObjectiveData(quest, objective.StorageIndex) < objective.Amount)
                    {
                        player.IncompleteQuest(id);
                        break;
                    }
}

void RestorePhase(Player& player)
{
    uint32 phase = ThirdInitialPhase;
    if (player.GetQuestStatus(FinalJudgment) == QUEST_STATUS_COMPLETE || player.GetQuestRewardStatus(FinalJudgment))
        phase = ThirdAftermathPhase;
    else if (player.GetQuestObjectiveData(FinalJudgment, BridgeCredit))
        phase = ThirdBridgePhase;
    else if (player.GetQuestRewardStatus(AtAllCosts))
        phase = ThirdTemplePhase;

    if (!player.HasAura(phase))
        player.CastSpell(&player, phase, true);
}

class spell_vashjir_final_phase_master : public SpellScript
{
    PrepareSpellScript(spell_vashjir_final_phase_master);

    void Refresh(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (Player* player = GetHitPlayer(); player && player == GetCaster() && IsRider(*player))
            RestorePhase(*player);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_vashjir_final_phase_master::Refresh, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

bool IsNearActor(Player const& player, Creature const& actor, float distance = INTERACTION_DISTANCE)
{
    return actor.IsAlive() && player.InSamePhase(&actor) && player.IsWithinDistInMap(&actor, distance) && player.IsWithinLOSInMap(&actor);
}

uint32 OrdersQuest(uint32 entry) { return entry == HonorGuard ? HerLadysHand : DevoutAssembly; }

bool CanGiveOrders(Player const& player, Creature const& actor)
{
    uint32 const quest = OrdersQuest(actor.GetEntry());
    uint32 const bit = OrderBit(actor.GetEntry(), actor.GetDBTableGUIDLow());
    uint32 const previous = player.GetVashjirOrderProgress(quest);
    return bit && !(previous & bit) && (quest != HerLadysHand || (previous & (bit << TempleGuards.size()))) &&
        IsRider(player) && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && IsNearActor(player, actor);
}

class condition_vashjir_third_vision : public ConditionScript
{
public:
    condition_vashjir_third_vision() : ConditionScript("condition_vashjir_third_vision") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto player = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr;
        if (!player || !IsRider(*player))
            return false;

        if (uint32(condition->SourceEntry) == HerLadysHand)
            return IsNear(*player, Nazjar, TempleNazjarSpawn);
        if (!IsNear(*player, SiraKess, SiraKessSpawn))
            return false;
        if (uint32(condition->SourceEntry) == DevoutAssembly)
            return true;
        return player->GetQuestRewardStatus(DevoutAssembly) && player->GetQuestRewardStatus(HerLadysHand) &&
            (uint32(condition->SourceEntry) != FinalJudgment || player->GetQuestRewardStatus(AtAllCosts));
    }

private:
    static bool IsNear(Player& player, uint32 entry, uint64 spawn)
    {
        auto actor = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
        return actor && IsNearActor(player, *actor);
    }
};

class npc_vashjir_temple_orders : public CreatureScript
{
public:
    npc_vashjir_temple_orders() : CreatureScript("npc_vashjir_temple_orders") { }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        if (!CanGiveOrders(*player, *actor))
            return false;

        player->PrepareGossipMenu(actor, actor->GetCreatureTemplate()->GossipMenuId, true);
        player->PlayerTalkClass->GetGossipMenu().AddMenuItem(-1, GossipOptionNpc::None,
            "I bring orders from Lady Sira'kess.", GOSSIP_SENDER_MAIN, Orders, "", 0);
        player->SendPreparedGossip(actor);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != Orders)
            return false;

        if (CanGiveOrders(*player, *actor))
        {
            if (actor->GetEntry() == HonorGuard)
                actor->CastSpell(player, GuardOrders, true);
            else
                actor->CastSpell(player, actor->GetEntry() == TidePriestess ? PriestessOrders : CallerOrders, true);
            player->PlayerTalkClass->SendCloseGossip();
        }
        return true;
    }

private:
    static constexpr uint32 Orders = GOSSIP_ACTION_INFO_DEF + 1;
};

class spell_vashjir_temple_orders : public SpellScript
{
    PrepareSpellScript(spell_vashjir_temple_orders);

    void SelectRecipient(std::list<WorldObject*>& targets)
    {
        ObjectGuid const recipient = GetOriginalTargetGUID();
        targets.remove_if([recipient](WorldObject const* target) { return target->GetGUID() != recipient; });
    }

    void Credit(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto player = GetHitPlayer();
        auto actor = GetCaster()->ToCreature();
        if (player && actor && GetOriginalTargetGUID() == player->GetGUID() && CanGiveOrders(*player, *actor))
            player->CreditVashjirOrder(OrdersQuest(actor->GetEntry()), OrderBit(actor->GetEntry(), actor->GetDBTableGUIDLow()),
                actor->GetEntry(), actor->GetGUID());
    }

    void Register() override
    {
        if (m_scriptSpellId == GuardOrders)
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_vashjir_temple_orders::SelectRecipient, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
            OnEffectHitTarget += SpellEffectFn(spell_vashjir_temple_orders::Credit, EFFECT_0, SPELL_EFFECT_KILL_CREDIT);
        }
        else
            OnEffectHitTarget += SpellEffectFn(spell_vashjir_temple_orders::Credit, EFFECT_0, SPELL_EFFECT_KILL_CREDIT2);
    }
};

class npc_vashjir_guard_opponent : public CreatureScript
{
public:
    npc_vashjir_guard_opponent() : CreatureScript("npc_vashjir_guard_opponent") { }

    struct AI : ScriptedAI
    {
        AI(Creature* creature, uint32 bit) : ScriptedAI(creature), _bit(bit) { }

        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
        {
            auto player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if ((!player || !IsRider(*player) || player->GetQuestStatus(HerLadysHand) != QUEST_STATUS_INCOMPLETE) && damage >= me->GetHealth())
                damage = me->GetHealth() - 1;
        }

        void JustDied(Unit* killer) override
        {
            auto player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!player || !IsRider(*player) || !player->InSamePhase(me))
                return;

            if (Group* group = player->GetGroup())
                for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                    if (Player* member = reference->getSource(); member && IsRider(*member) && member->InSamePhase(me) && member->IsAtGroupRewardDistance(me))
                        member->MarkVashjirGuardDefeated(_bit);

            player->MarkVashjirGuardDefeated(_bit);
        }

    private:
        uint32 const _bit;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        uint64 const spawn = creature->GetDBTableGUIDLow();
        if (creature->GetMapId() == MapId && spawn >= FirstGuardOpponentSpawn && spawn < FirstGuardOpponentSpawn + TempleGuards.size())
            return new AI(creature, 1u << (spawn - FirstGuardOpponentSpawn));
        return nullptr;
    }
};

class npc_vashjir_third_battlemaiden : public VehicleScript
{
public:
    npc_vashjir_third_battlemaiden() : VehicleScript("npc_vashjir_third_battlemaiden") { }

    struct AI : ScriptedAI
    {
        explicit AI(Creature* creature) : ScriptedAI(creature) { }

        void UpdateLifecycle(uint32 diff) override
        {
            Unit* driver = me->GetVehicleKit()->GetPassenger(0);
            Player* player = driver ? driver->ToPlayer() : nullptr;
            if (!player)
            {
                if (_boarded)
                    ClearFormation();
                else if (_boardTime <= diff)
                    me->DespawnOrUnsummon();
                else
                    _boardTime -= diff;
                return;
            }
            _boarded = true;

            if (!IsRider(*player) || player->GetZoneId() != Zone)
            {
                player->ExitVehicle();
                return;
            }
            RestorePhase(*player);

            QuestStatus const judgment = player->GetQuestStatus(FinalJudgment);
            if (player->GetQuestRewardStatus(FinalJudgment) && CanConclude(*player))
            {
                player->CastSpell(player, ThirdVisionCredit, true);
                return;
            }
            if (judgment != QUEST_STATUS_INCOMPLETE && judgment != QUEST_STATUS_COMPLETE)
            {
                ClearFormation();
                return;
            }
            UpdateBridge(*player, diff, judgment == QUEST_STATUS_COMPLETE);
        }

        bool CanConclude(Player const& player) const
        {
            Creature* lady = Resolve(_commander);
            return _stage == Stage::Victory && lady && IsNearActor(player, *lady);
        }

        bool CanCredit(Player const& player, uint32 spell) const
        {
            return spell == HoldBridge ? _stage == Stage::Held && player.IsWithinDist3d(&BridgeMiddle, 35.0f) :
                _stage == Stage::Pushed && player.IsWithinDist3d(&BridgeMiddle, 45.0f) && player.GetQuestObjectiveData(FinalJudgment, BridgeCredit);
        }

        void ClearFormation()
        {
            for (ObjectGuid const& guid : _enemies)
                if (Creature* actor = Resolve(guid))
                    actor->DespawnOrUnsummon();
            for (ObjectGuid const& guid : _allies)
                if (Creature* actor = Resolve(guid))
                    actor->DespawnOrUnsummon();
            _enemies.clear();
            _allies.clear();
            _commander.Clear();
            _outroGroup = 0;
            _stage = Stage::Gathering;
        }

    private:
        enum class Stage { Gathering, FirstWave, Advancing, SecondWave, Held, Hagrim, Pushed, Victory };

        Creature* Resolve(ObjectGuid const& guid) const { return guid.IsEmpty() ? nullptr : me->GetMap()->GetCreature(guid); }

        void Speak(Player& player, uint32 entry, uint8 group) const
        {
            auto const& actors = entry == Hagrim ? _enemies : _allies;
            for (ObjectGuid const& guid : actors)
                if (Creature* actor = Resolve(guid); actor && actor->GetEntry() == entry && actor->IsAlive())
                {
                    sCreatureTextMgr->SendChat(actor, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
                    return;
                }
        }

        Creature* Publish(Player& player, uint32 entry, Position const& position, std::vector<ObjectGuid>& formation)
        {
            auto actor = me->SummonCreature(entry, position, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, player.GetGUID());
            if (!actor || !actor->HasQuestObjectScope())
            {
                if (actor)
                    actor->DespawnOrUnsummon();
                return nullptr;
            }
            actor->SetSwim(true);
            actor->setActive(true);
            formation.push_back(actor->GetGUID());
            return actor;
        }

        bool PublishFormation(Player& player, Position const& center)
        {
            Creature* lady = Publish(player, Nazjar, center, _allies);
            if (!lady)
                return false;
            _commander = lady->GetGUID();

            return Publish(player, ZinJatar, Offset(center, 5.0f, -4.0f), _allies) &&
                Publish(player, Azjentus, Offset(center, -5.0f, -4.0f), _allies) &&
                Publish(player, 42065, Offset(center, 8.0f, -7.0f), _allies) &&
                Publish(player, 42065, Offset(center, -8.0f, -7.0f), _allies);
        }

        static Position Offset(Position const& position, float x, float y)
        {
            return {position.GetPositionX() + x, position.GetPositionY() + y, position.GetPositionZ(), position.GetOrientation()};
        }

        bool PublishWave(Player& player, Position const& center, uint32 front)
        {
            _enemies.clear();
            return Publish(player, front, Offset(center, 6.0f, -14.0f), _enemies) &&
                Publish(player, front, Offset(center, -6.0f, -15.0f), _enemies) &&
                Publish(player, Fearweaver, Offset(center, 0.0f, -19.0f), _enemies);
        }

        bool UpdateCombat()
        {
            Creature* enemy = nullptr;
            for (ObjectGuid const& guid : _enemies)
            {
                Creature* actor = Resolve(guid);
                if (!actor)
                {
                    ClearFormation();
                    return false;
                }
                if (actor->IsAlive() && !enemy)
                    enemy = actor;
            }
            if (!enemy)
            {
                for (ObjectGuid const& guid : _enemies)
                    if (Creature* actor = Resolve(guid))
                        actor->DespawnOrUnsummon(2000ms);
                _enemies.clear();
                return true;
            }

            Creature* lady = Resolve(_commander);
            if (!lady || !lady->IsAlive())
            {
                ClearFormation();
                return false;
            }
            if (!enemy->getVictim() && enemy->AI())
                enemy->AI()->AttackStart(lady);
            for (ObjectGuid const& guid : _allies)
                if (Creature* ally = Resolve(guid); ally && ally->IsAlive() && ally->AI() && ally->getVictim() != enemy)
                    ally->AI()->AttackStart(enemy);
            return false;
        }

        void AdvanceFormation()
        {
            float offset = -8.0f;
            for (ObjectGuid const& guid : _allies)
                if (Creature* actor = Resolve(guid); actor && actor->IsAlive())
                {
                    actor->CombatStop(true);
                    actor->GetMotionMaster()->MovePoint(1, guid == _commander ? BridgeMiddle : Offset(BridgeMiddle, offset, 4.0f), false);
                    offset += 4.0f;
                }
        }

        void UpdateBridge(Player& player, uint32 diff, bool finished)
        {
            if (_stage == Stage::Victory)
            {
                if (_outroGroup && _outroGroup <= 8 && player.IsWithinDist3d(&BridgeMiddle, 40.0f))
                {
                    if (_outroDelay <= diff)
                    {
                        Speak(player, Nazjar, _outroGroup++);
                        _outroDelay = 6000;
                    }
                    else
                        _outroDelay -= diff;
                }
                return;
            }
            if (_stage != Stage::Gathering && (_timeRemaining <= diff || !player.IsWithinDist3d(&BridgeStart, 330.0f)))
            {
                ClearFormation();
                _retry = 4000;
                return;
            }
            if (_stage != Stage::Gathering)
                _timeRemaining -= diff;
            if (_retry > diff)
            {
                _retry -= diff;
                return;
            }
            _retry = 500;

            if (_stage == Stage::Gathering)
            {
                bool const checkpoint = player.GetQuestObjectiveData(FinalJudgment, BridgeCredit);
                Position const& center = checkpoint ? BridgeMiddle : BridgeStart;
                if (!player.IsWithinDist3d(&center, 35.0f))
                    return;
                if (!PublishFormation(player, center))
                {
                    ClearFormation();
                    _retry = 4000;
                    return;
                }
                _timeRemaining = 6 * MINUTE * IN_MILLISECONDS;
                if (finished && checkpoint && player.GetQuestObjectiveData(FinalJudgment, Hagrim))
                    _stage = Stage::Victory;
                else if (checkpoint)
                    _stage = Stage::Held;
                else if (PublishWave(player, BridgeStart, Skinflayer))
                {
                    _stage = Stage::FirstWave;
                    Speak(player, ZinJatar, 0);
                }
                else
                    ClearFormation();
                return;
            }

            if (_stage == Stage::FirstWave && player.IsWithinDist3d(&BridgeStart, 40.0f) && UpdateCombat())
            {
                Speak(player, Nazjar, 0);
                AdvanceFormation();
                _stage = Stage::Advancing;
            }
            else if (_stage == Stage::Advancing)
            {
                Creature* lady = Resolve(_commander);
                if (lady && lady->IsAlive() && lady->IsWithinDist3d(&BridgeMiddle, 5.0f) && player.IsWithinDist3d(&BridgeMiddle, 40.0f))
                {
                    if (PublishWave(player, BridgeMiddle, Dreadbringer))
                    {
                        _stage = Stage::SecondWave;
                        Speak(player, Nazjar, 1);
                        Speak(player, ZinJatar, 1);
                    }
                    else
                        ClearFormation();
                }
            }
            else if (_stage == Stage::SecondWave && player.IsWithinDist3d(&BridgeMiddle, 40.0f) && UpdateCombat())
            {
                Speak(player, Nazjar, 2);
                _stage = Stage::Held;
            }
            else if (_stage == Stage::Held && CanCredit(player, HoldBridge))
            {
                if (!player.GetQuestObjectiveData(FinalJudgment, BridgeCredit))
                    me->CastSpell(&player, HoldBridge, true);
                if (!player.GetQuestObjectiveData(FinalJudgment, BridgeCredit))
                    return;

                for (ObjectGuid const& guid : _allies)
                    if (Creature* ally = Resolve(guid))
                    {
                        ally->SetPhaseMask(player.GetPhaseMask(), true);
                        ally->SetPhaseId(player.GetPhases(), true);
                    }
                Creature* boss = Publish(player, Hagrim, HagrimPosition, _enemies);
                Creature* ozumat = Publish(player, Ozumat, Offset(HagrimPosition, 8.0f, 4.0f), _allies);
                if (boss && ozumat)
                {
                    _stage = Stage::Hagrim;
                    Speak(player, Hagrim, 0);
                    Speak(player, Nazjar, 3);
                }
                else
                    ClearFormation();
            }
            else if (_stage == Stage::Hagrim && player.IsWithinDist3d(&BridgeMiddle, 150.0f) && UpdateCombat())
                _stage = Stage::Pushed;
            else if (_stage == Stage::Pushed && CanCredit(player, PushAcrossBridge))
            {
                me->CastSpell(&player, PushAcrossBridge, true);
                if (player.GetQuestObjectiveData(FinalJudgment, Hagrim))
                {
                    for (ObjectGuid const& guid : _allies)
                        if (Creature* ally = Resolve(guid))
                        {
                            ally->SetPhaseMask(player.GetPhaseMask(), true);
                            ally->SetPhaseId(player.GetPhases(), true);
                        }
                    _stage = Stage::Victory;
                    _outroGroup = 4;
                    _outroDelay = 100;
                }
            }
        }

        std::vector<ObjectGuid> _allies;
        std::vector<ObjectGuid> _enemies;
        ObjectGuid _commander;
        Stage _stage = Stage::Gathering;
        uint32 _timeRemaining = 0;
        uint32 _boardTime = 3000;
        uint32 _retry = 0;
        uint32 _outroDelay = 0;
        uint8 _outroGroup = 0;
        bool _boarded = false;
    };

    static AI* GetScene(Creature* maiden)
    {
        if (!maiden)
            return nullptr;
        if (auto ai = dynamic_cast<AI*>(maiden->AI()))
            return ai;
        return dynamic_cast<AI*>(maiden->GetDisabledAI());
    }

    void OnRemovePassenger(Vehicle* vehicle, Unit* passenger) override
    {
        Player* player = passenger->ToPlayer();
        auto maiden = vehicle->GetBase()->ToTempSummon();
        if (!player || !maiden || maiden->GetSummonerGUID() != player->GetGUID())
            return;

        if (AI* scene = GetScene(maiden))
            scene->ClearFormation();
        ClearPhases(*player);
        maiden->DespawnOrUnsummon(100ms);
        player->AddDelayedEvent(100, [player]()
        {
            if (player->IsInWorld() && player->IsAlive() && player->GetMapId() == MapId && player->GetZoneId() == Zone &&
                !player->GetVehicle() && !player->HasPendingTeleport())
                player->CastSpell(player, ReturnThird, true);
        });
    }

    CreatureAI* GetAI(Creature* creature) const override { return new AI(creature); }
};

class spell_vashjir_bridge_checkpoint : public SpellScript
{
    PrepareSpellScript(spell_vashjir_bridge_checkpoint);

    void SelectRider(std::list<WorldObject*>& targets)
    {
        Creature* maiden = GetCaster()->ToCreature();
        Unit* rider = maiden && maiden->GetVehicleKit() ? maiden->GetVehicleKit()->GetPassenger(0) : nullptr;
        Player* player = rider ? rider->ToPlayer() : nullptr;
        auto scene = npc_vashjir_third_battlemaiden::GetScene(maiden);
        if (!player || !scene || !IsRider(*player) || GetThirdBattlemaiden(*player) != maiden ||
            player->GetQuestStatus(FinalJudgment) != QUEST_STATUS_INCOMPLETE || !scene->CanCredit(*player, GetSpellInfo()->Id))
            targets.clear();
        else
            targets.remove_if([rider](WorldObject const* target) { return target != rider; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_vashjir_bridge_checkpoint::SelectRider, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_vashjir_bridge_checkpoint::SelectRider, EFFECT_1, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

class spell_vashjir_third_vision_reward : public SpellScript
{
    PrepareSpellScript(spell_vashjir_third_vision_reward);

    SpellCastResult CheckCast()
    {
        auto player = GetCaster()->ToPlayer();
        auto scene = player ? npc_vashjir_third_battlemaiden::GetScene(GetThirdBattlemaiden(*player)) : nullptr;
        return player && scene && player->GetQuestRewardStatus(FinalJudgment) && scene->CanConclude(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void ReturnAfterCredit()
    {
        if (Player* player = GetHitPlayer(); player && player == GetCaster() && GetThirdBattlemaiden(*player) &&
            player->GetQuestStatus(RiseQuest(*player)) == QUEST_STATUS_COMPLETE)
            player->ExitVehicle();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_third_vision_reward::CheckCast);
        AfterHit += SpellHitFn(spell_vashjir_third_vision_reward::ReturnAfterCredit);
    }
};

}

#endif
