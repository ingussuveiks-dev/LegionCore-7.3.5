#ifndef LEGIONCORE_NAGRAND_GROMMASHAR_H
#define LEGIONCORE_NAGRAND_GROMMASHAR_H

namespace Grommashar
{
constexpr uint32 Outdoor = 1116;
constexpr uint32 Battlefield = 1329;
constexpr uint32 GatesArea = 7069;
constexpr uint32 Entrance = 4799;
constexpr uint32 Graveyard = 4820;
constexpr uint32 OutdoorGate = 4867;
constexpr uint32 Grokglok = 82131;
constexpr uint32 Durn = 82132;
constexpr uint32 Garrosh = 82133;
constexpr uint32 Thrall = 82518;
constexpr uint32 Finale = 164204;
constexpr uint32 ReturnSpell = 164208;
constexpr uint32 FirstGate = 233945;
constexpr uint32 InnerGate = 235995;
constexpr uint32 ThroneGate = 233648;
constexpr uint32 StartAction = GOSSIP_ACTION_INFO_DEF + 1;
constexpr size_t DuelLineCount = 5;

struct Route
{
    uint32 Quest;
    uint32 ScenarioId;
    uint32 Commander;
    uint32 Scout;
    uint32 Siege;
    uint32 Guard;
    uint32 Introduction;
    uint32 StartEvent;
    uint32 BendEvent;
    uint32 RallyEvent;
    uint32 GateEvent;
    ObjectGuid::LowType Receiver;
    uint32 FireLine;
    std::array<uint32, 3> Formation;
};

Route const AllianceRoute{35169, 508, 81404, 81405, 83498, 82382, 165550, 41156, 41895, 41827, 41829, 376891, 84331, {81844, 82382, 82385}};
Route const HordeRoute{35171, 509, 81414, 81416, 83502, 81856, 165552, 41162, 41896, 41828, 41897, 376889, 84384, {81874, 81860, 81862}};

// The entrance and route use the native 1329 landmarks. The intermediate
// positions use the matching 1116 spawns and the floor of the same terrain.
Position const CommandPost{2270.5f, 5088.4f, 205.8f, 5.85f};
Position const FirstBend{2171.12f, 5110.22f, 205.864f, 6.0859f};
Position const PackmasterSquare{2136.58f, 5124.22f, 205.913f, 4.61327f};
Position const Rally{1979.361f, 5044.759f, 195.425f, 6.184f};
Position const HungererGround{1936.356f, 5211.723f, 183.74f, 5.67f};
Position const FinalGates{1826.0f, 5180.0f, 208.7f, 2.27f};
Position const Throne{1743.731f, 5233.914f, 221.992f, 5.576f};

Route const& For(Player const& player)
{
    return player.GetTeam() == HORDE ? HordeRoute : AllianceRoute;
}

bool HasQuest(Player const& player)
{
    return player.IsActiveQuest(For(player).Quest) && !player.GetQuestRewardStatus(For(player).Quest);
}

Scenario* GetScenario(Player const& player)
{
    auto* scenario = player.GetMapId() == Battlefield ? sScenarioMgr->GetScenario(player.GetInstanceId()) : nullptr;
    return scenario && scenario->GetScenarioId() == For(player).ScenarioId ? scenario : nullptr;
}

void ReturnToGate(Player& player)
{
    if (auto const* safe = sWorldSafeLocsStore.LookupEntry(OutdoorGate))
        player.TeleportTo(Outdoor, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, safe->Loc.O * float(M_PI) / 180.0f);
}

class player_grommashar_entrance : public PlayerScript
{
public:
    player_grommashar_entrance() : PlayerScript("player_grommashar_entrance") { }

    void OnUpdate(Player* player, uint32) override
    {
        if (player->GetMapId() != Outdoor || player->GetAreaId() != GatesArea || !player->IsAlive() ||
            player->HasPendingTeleport() || player->IsSpectator() || player->GetVehicle() || !HasQuest(*player))
            return;
        auto const& route = For(*player);
        auto const* safe = sWorldSafeLocsStore.LookupEntry(Entrance);
        if (!safe || safe->MapID != Battlefield || player->GetQuestObjectiveData(route.Quest, Garrosh) ||
            player->GetExactDist(safe->Loc.X, safe->Loc.Y, safe->Loc.Z) > 22.0f)
            return;

        uint32 const previousScenario = player->GetScenarioId();
        player->SetScenarioId(route.ScenarioId);
        if (!player->TeleportTo(Battlefield, safe->Loc.X, safe->Loc.Y, safe->Loc.Z,
            safe->Loc.O * float(M_PI) / 180.0f, TELE_TO_SEAMLESS))
            player->SetScenarioId(previousScenario);
    }
};

struct instance_grommashar : InstanceScript
{
    explicit instance_grommashar(InstanceMap* map) : InstanceScript(map) { }

    WorldLocation* GetClosestGraveYard(float, float, float) override
    {
        auto const* safe = sWorldSafeLocsStore.LookupEntry(Graveyard);
        if (!safe)
            return nullptr;
        _graveyard.WorldRelocate(Battlefield, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, safe->Loc.O * float(M_PI) / 180.0f);
        return &_graveyard;
    }

    void OnPlayerEnter(Player* player) override
    {
        auto* scenario = GetScenario(*player);
        if (!scenario || !HasQuest(*player) || (_owner && !CanJoin(*player)))
        {
            ReturnToGate(*player);
            return;
        }

        if (!_owner)
            _group = player->GetGroup() ? player->GetGroup()->GetGUID() : ObjectGuid::Empty;
        if (_owner)
        {
            if (scenario->IsCompleted(false) && player->GetQuestObjectiveData(For(*player).Quest, Garrosh))
                QueueReturn(*player);
            return;
        }
        _owner = player->GetGUID();
        if (scenario->IsCompleted(false) && player->GetQuestObjectiveData(For(*player).Quest, Garrosh))
        {
            QueueReturn(*player);
            return;
        }
        PrepareGates(scenario->GetCurrentStep());
        PrepareStage(*player, scenario->GetCurrentStep());
    }

    void OnPlayerLeave(Player* player) override
    {
        if (_owner != player->GetGUID())
            return;
        for (auto const& reference : instance->GetPlayers())
            if (auto* member = reference.getSource(); member && member != player && IsParticipant(*member))
            {
                _owner = member->GetGUID();
                return;
            }
        RemoveActors();
        for (auto const& guid : _formation)
            if (auto* unit = instance->GetCreature(guid))
                unit->DespawnOrUnsummon();
        _formation.clear();
        _duelTime = 0;
        _duelLine = 0;
        _stage = NoStage;
        _owner.Clear();
        _group.Clear();
        _returnTimer = 0;
    }

    void OnGameObjectCreate(GameObject* object) override
    {
        if (object->GetEntry() == FirstGate || object->GetEntry() == InnerGate || object->GetEntry() == ThroneGate)
        {
            _gates[object->GetEntry()] = object->GetGUID();
            if (_stage != NoStage)
                PrepareGates(_stage);
        }
    }

    bool CanTalk(Player& player, Creature const& actor) const
    {
        return IsParticipant(player) && player.IsAlive() && !player.HasPendingTeleport() &&
            actor.GetGUID() == _speaker && actor.IsAlive() &&
            player.IsWithinDistInMap(&actor, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&actor);
    }

    void Talk(Player& player, Creature& actor)
    {
        if (!CanTalk(player, actor))
            return;
        auto* scenario = GetScenario(player);
        auto const& route = For(player);
        uint32 event = 0;
        switch (scenario->GetCurrentStep())
        {
            case 0:
                if (!player.GetQuestObjectiveData(route.Quest, route.Commander))
                    player.CastSpell(&player, route.Introduction, true);
                if (!player.GetQuestObjectiveData(route.Quest, route.Commander))
                    return;
                // Effect 90 is personal. A nearby party member needs their
                // own cast before the shared stage removes this commander.
                instance->ApplyOnEveryPlayer([this, &actor, &route](Player* member)
                {
                    if (IsParticipant(*member) && member->IsAlive() && !member->HasPendingTeleport() &&
                        member->IsAtGroupRewardDistance(&actor) && member->IsWithinLOSInMap(&actor) &&
                        !member->GetQuestObjectiveData(route.Quest, route.Commander))
                        member->CastSpell(member, route.Introduction, true);
                });
                actor.MonsterSay(route.FireLine, LANG_UNIVERSAL, player.GetGUID());
                if (player.GetTeam() == HORDE)
                    actor.MonsterSay(84387, LANG_UNIVERSAL, player.GetGUID());
                OpenGate(FirstGate);
                event = route.StartEvent;
                break;
            case 1:
                event = route.BendEvent;
                break;
            case 3:
                actor.MonsterSay(player.GetTeam() == HORDE ? 84400 : 84345, LANG_UNIVERSAL, player.GetGUID());
                event = route.RallyEvent;
                break;
            case 5:
                if (player.GetTeam() == ALLIANCE)
                    actor.MonsterSay(84354, LANG_UNIVERSAL, player.GetGUID());
                OpenGate(ThroneGate);
                event = route.GateEvent;
                break;
            default:
                return;
        }

        player.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT, event, 1);
        if (scenario->GetCurrentStep() != _stage)
            _speaker.Clear();
    }

    bool BeginDuel(Creature& actor, Unit* attacker, uint32& damage)
    {
        if (actor.GetGUID() != _boss || _stage != 6)
            return false;
        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (_duelTime || !player || !IsParticipant(*player) ||
            !player->GetQuestObjectiveData(For(*player).Quest, For(*player).Commander))
        {
            damage = 0;
            return false;
        }
        uint64 const health = actor.GetHealth(attacker);
        uint64 const threshold = actor.GetMaxHealth(attacker) / 4;
        if (health > threshold && damage < health - threshold)
            return false;
        auto* thrall = Publish(Thrall, player->GetNearPosition(3.0f, float(M_PI)));
        damage = 0;
        if (!thrall)
            return false;
        _thrall = thrall->GetGUID();
        actor.CombatStop(true);
        actor.SetReactState(REACT_PASSIVE);
        actor.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        thrall->MonsterYell(player->GetTeam() == HORDE ? 84416 : 84363, LANG_UNIVERSAL, player->GetGUID());
        _duelTime = 2200;
        _duelLine = 0;
        return true;
    }

    bool CanPlayFinale(Player const& player) const
    {
        auto* boss = instance->GetCreature(_boss);
        auto const& route = For(player);
        return _stage == 6 && _duelTime && _duelLine == DuelLineCount && boss && instance->GetCreature(_thrall) &&
            IsParticipant(player) && player.IsAlive() && !player.isWatchingMovie() && player.IsAtGroupRewardDistance(boss) &&
            player.GetQuestObjectiveData(route.Quest, route.Commander);
    }

    void AcknowledgeFinale(Player& player)
    {
        auto* scenario = GetScenario(player);
        auto* boss = instance->GetCreature(_boss);
        if (scenario && !scenario->IsCompleted(false) && boss && _stage == 6 && _duelLine == DuelLineCount &&
            IsParticipant(player) && player.isWatchingMovie() && player.GetQuestObjectiveData(For(player).Quest, Garrosh))
            scenario->UpdateAchievementCriteria(CRITERIA_TYPE_KILL_CREATURE, Garrosh, 1, 0, boss, &player);
    }

    void Update(uint32 diff) override
    {
        auto* player = ViewPlayer();
        if (!player)
            return;
        if (!HasQuest(*player))
        {
            ReturnToGate(*player);
            return;
        }
        auto* scenario = GetScenario(*player);
        if (!scenario)
            return;
        if (scenario->IsCompleted(false))
        {
            if (_returnTimer > diff)
                _returnTimer -= diff;
            else
            {
                _returnTimer = 1000;
                instance->ApplyOnEveryPlayer([this](Player* member)
                {
                    if (IsParticipant(*member) && member->GetQuestObjectiveData(For(*member).Quest, Garrosh))
                        QueueReturn(*member);
                });
            }
            return;
        }
        if (scenario->GetCurrentStep() != _stage)
        {
            if (_actorRetry > diff)
                _actorRetry -= diff;
            else
                PrepareStage(*player, scenario->GetCurrentStep());
        }
        if (player->IsAlive())
            EngageFormation(*player);
        if (_duelTime && player->IsAlive())
        {
            if (_duelTime > diff)
                _duelTime -= diff;
            else
                ContinueDuel(*player);
        }
    }

private:
    static constexpr uint32 NoStage = 7;

    Player* ViewPlayer() const
    {
        auto* player = ObjectAccessor::FindPlayer(instance, _owner);
        return player && player->GetMap() == instance && player->IsInWorld() ? player : nullptr;
    }

    bool IsParticipant(Player const& player) const
    {
        return player.GetMap() == instance && HasQuest(player) && GetScenario(player) &&
            (player.GetGUID() == _owner || (_group && player.GetGroup() && player.GetGroup()->GetGUID() == _group));
    }

    bool CanJoin(Player const& player) const
    {
        auto const& route = For(player);
        return IsParticipant(player) && (GetScenario(player)->GetCurrentStep() == 0 ||
            player.GetQuestObjectiveData(route.Quest, route.Commander));
    }

    void OpenGate(uint32 entry)
    {
        auto it = _gates.find(entry);
        if (it != _gates.end())
            if (auto* gate = instance->GetGameObject(it->second))
                gate->SetGoState(GO_STATE_ACTIVE);
    }

    void PrepareGates(uint32 stage)
    {
        if (stage >= 1)
            OpenGate(FirstGate);
        if (stage >= 3)
            OpenGate(InnerGate);
        if (stage >= 6)
            OpenGate(ThroneGate);
    }

    Creature* Publish(uint32 entry, Position const& position)
    {
        auto* actor = instance->SummonCreature(entry, position);
        if (actor)
            _actors.push_back(actor->GetGUID());
        return actor;
    }

    void RallyFormation(Player& player, Position const& waypoint)
    {
        auto const& route = For(player);
        std::array<uint32, 4> const entries{route.Guard, route.Formation[0], route.Formation[1], route.Formation[2]};
        for (size_t i = 0; i < entries.size(); ++i)
        {
            Position const position = waypoint.GetPositionWithOffset(Position(-3.0f - float(i), float(i) * 2.0f - 3.0f));
            auto* unit = i < _formation.size() ? instance->GetCreature(_formation[i]) : nullptr;
            if (!unit || !unit->IsAlive())
            {
                if (unit)
                    unit->DespawnOrUnsummon();
                unit = instance->SummonCreature(entries[i], position);
                if (!unit)
                    continue;
                _formation.resize(entries.size());
                _formation[i] = unit->GetGUID();
                unit->setFaction(sObjectMgr->GetCreatureTemplate(route.Commander)->faction);
            }
            else if (!unit->isInCombat())
                unit->GetMotionMaster()->MovePoint(1, position);
        }
    }

    void PublishEnemy(uint32 entry, Position const& position)
    {
        if (auto* enemy = Publish(entry, position))
            _hostiles.push_back(enemy->GetGUID());
    }

    void EngageFormation(Player& player)
    {
        for (auto const& guid : _hostiles)
        {
            auto* enemy = instance->GetCreature(guid);
            if (!enemy || !enemy->IsAlive() || player.GetExactDist(enemy) > 25.0f)
                continue;
            for (auto const& allyGuid : _formation)
            {
                auto* ally = instance->GetCreature(allyGuid);
                if (!ally || !ally->IsAlive() || ally->getVictim() || ally->GetExactDist(enemy) > 22.0f ||
                    !ally->IsWithinLOSInMap(enemy) || !ally->IsHostileTo(enemy))
                    continue;
                ally->AI()->AttackStart(enemy);
                if (!enemy->getVictim() && enemy->IsHostileTo(ally))
                    enemy->AI()->AttackStart(ally);
            }
        }
    }

    void RemoveActors()
    {
        for (auto const& guid : _formation)
            if (auto* ally = instance->GetCreature(guid))
                ally->CombatStop(true);
        for (auto const& guid : _actors)
            if (auto* actor = instance->GetCreature(guid))
                actor->DespawnOrUnsummon();
        _actors.clear();
        _hostiles.clear();
        _speaker.Clear();
        _boss.Clear();
        _thrall.Clear();
    }

    void PrepareStage(Player& player, uint32 stage)
    {
        RemoveActors();
        auto const& route = For(player);
        Creature* actor = nullptr;
        switch (stage)
        {
            case 0:
                actor = Publish(route.Commander, CommandPost);
                if (actor)
                {
                    Publish(route.Siege, CommandPost.GetPositionWithOffset(Position(4.0f, 3.5f, 0.0f)));
                    Publish(route.Scout, CommandPost.GetPositionWithOffset(Position(0.0f, -3.0f, 0.0f)));
                    RallyFormation(player, CommandPost);
                }
                break;
            case 1:
                actor = Publish(route.Scout, FirstBend);
                RallyFormation(player, FirstBend);
                break;
            case 2:
                actor = Publish(Grokglok, PackmasterSquare);
                RallyFormation(player, PackmasterSquare.GetPositionWithOffset(Position(-5.0f, 0.0f)));
                PublishEnemy(81718, PackmasterSquare.GetPositionWithOffset(Position(3.0f, -2.0f)));
                PublishEnemy(81599, {2144.28f, 5120.54f, 205.646f, 4.13857f});
                break;
            case 3:
                actor = Publish(route.Commander, Rally);
                RallyFormation(player, Rally);
                PublishEnemy(81668, {2112.07f, 5091.89f, 196.648f, 0.31999f});
                PublishEnemy(81668, {2111.12f, 5094.74f, 196.672f, 0.165775f});
                PublishEnemy(81599, {2136.57f, 5090.89f, 200.274f, 0.565086f});
                break;
            case 4:
                actor = Publish(Durn, HungererGround);
                RallyFormation(player, HungererGround.GetPositionWithOffset(Position(-5.0f, 0.0f)));
                break;
            case 5:
                actor = Publish(route.Commander, FinalGates);
                RallyFormation(player, FinalGates);
                break;
            case 6:
                actor = Publish(Garrosh, Throne);
                break;
            default:
                return;
        }
        if (!actor)
        {
            _actorRetry = 3000;
            TC_LOG_WARN("scripts", "Grommashar: could not publish the actor for scenario %u step %u", route.ScenarioId, stage);
            return;
        }
        _actorRetry = 0;
        _stage = stage;
        PrepareGates(stage);
        if (stage == 2 || stage == 4 || stage == 6)
        {
            _boss = actor->GetGUID();
            if (stage != 6)
                _hostiles.push_back(_boss);
        }
        else
            _speaker = actor->GetGUID();
    }

    void ContinueDuel(Player& player)
    {
        auto* boss = instance->GetCreature(_boss);
        auto* thrall = instance->GetCreature(_thrall);
        if (!boss || !thrall)
        {
            _duelTime = 0;
            _duelLine = 0;
            _stage = NoStage;
            return;
        }

        auto const lines = player.GetTeam() == HORDE ?
            std::array<uint32, DuelLineCount>{84417, 84418, 84419, 84421, 84422} :
            std::array<uint32, DuelLineCount>{84364, 84365, 84366, 84368, 84369};
        if (_duelLine < std::size(lines))
        {
            auto* speaker = _duelLine == 1 || _duelLine == 2 ? thrall : boss;
            speaker->MonsterSay(lines[_duelLine++], LANG_UNIVERSAL, player.GetGUID());
            _duelTime = 3000;
            return;
        }

        instance->ApplyOnEveryPlayer([this](Player* member)
        {
            if (CanPlayFinale(*member))
                member->CastSpell(member, Finale, true);
            AcknowledgeFinale(*member);
        });
        _duelTime = GetScenario(player)->IsCompleted(false) ? 0 : 1000;
    }

    void QueueReturn(Player& player)
    {
        if (player.isWatchingMovie() || player.HasPendingTeleport())
            return;
        player.CastSpell(&player, ReturnSpell, true);
    }

    ObjectGuid _owner;
    ObjectGuid _group;
    ObjectGuid _speaker;
    ObjectGuid _boss;
    ObjectGuid _thrall;
    std::vector<ObjectGuid> _actors;
    std::vector<ObjectGuid> _formation;
    std::vector<ObjectGuid> _hostiles;
    std::unordered_map<uint32, ObjectGuid> _gates;
    uint32 _stage = NoStage;
    uint32 _actorRetry = 0;
    uint32 _duelTime = 0;
    size_t _duelLine = 0;
    WorldLocation _graveyard;
    uint32 _returnTimer = 0;
};

class npc_grommashar_command : public CreatureScript
{
public:
    npc_grommashar_command() : CreatureScript("npc_grommashar_command") { }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        if (actor->GetMapId() != Battlefield)
            return false;
        if (auto* script = dynamic_cast<instance_grommashar*>(actor->GetInstanceScript()); script && script->CanTalk(*player, *actor))
        {
            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->GetGossipMenu().AddMenuItem(-1, GossipOptionNpc::None,
                "We are ready to move ahead.", GOSSIP_SENDER_MAIN, StartAction, "", 0);
            player->PlayerTalkClass->SendGossipMenu(player->GetGossipTextId(actor), actor->GetGUID());
        }
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        if (actor->GetMapId() != Battlefield)
            return false;
        player->PlayerTalkClass->SendCloseGossip();
        if (sender == GOSSIP_SENDER_MAIN && action == StartAction)
            if (auto* script = dynamic_cast<instance_grommashar*>(actor->GetInstanceScript()))
                script->Talk(*player, *actor);
        return true;
    }
};

struct npc_grommashar_combat : ScriptedAI
{
    explicit npc_grommashar_combat(Creature* actor) : ScriptedAI(actor) { }

    void EnterCombat(Unit* attacker) override
    {
        if (me->GetEntry() == Grokglok)
            me->MonsterYell(84337, LANG_UNIVERSAL, attacker->GetGUID());
        if (me->GetEntry() == Garrosh)
            me->MonsterYell(84355, LANG_UNIVERSAL, attacker->GetGUID());
        _ability = 5500;
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (me->GetEntry() == Garrosh)
            if (auto* script = dynamic_cast<instance_grommashar*>(me->GetInstanceScript()))
            {
                script->BeginDuel(*me, attacker, damage);
                return;
            }
        uint64 const health = me->GetHealth(attacker);
        if (me->GetMapId() == Battlefield && health <= damage &&
            (!attacker || !attacker->GetCharmerOrOwnerPlayerOrPlayerItself()))
            damage = health ? uint32(health - 1) : 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        if (_ability > diff)
            _ability -= diff;
        else
        {
            if (me->GetEntry() == Durn)
                me->CastSpell(me, 167110, false);
            if (me->GetEntry() == Garrosh)
                me->CastSpell(me->getVictim(), 167759, false);
            _ability = 14000;
        }
        DoMeleeAttackIfReady();
    }

private:
    uint32 _ability = 5500;
};

class spell_grommashar_return : public SpellScript
{
    PrepareSpellScript(spell_grommashar_return);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* scenario = player ? GetScenario(*player) : nullptr;
        return scenario && scenario->IsCompleted(false) && !player->isWatchingMovie() &&
            player->GetQuestObjectiveData(For(*player).Quest, Garrosh) ?
            SPELL_CAST_OK : SPELL_FAILED_NOT_HERE;
    }

    void Destination()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || Check() != SPELL_CAST_OK)
            return;
        if (auto const* receiver = sObjectMgr->GetCreatureData(For(*player).Receiver))
        {
            WorldLocation destination(Outdoor, receiver->posX - 1.5f, receiver->posY, receiver->posZ, receiver->orientation);
            SetExplTargetDest(destination);
            GetSpell()->AddDestTarget(SpellDestination(destination.GetPositionX(), destination.GetPositionY(),
                destination.GetPositionZ(), destination.GetOrientation(), destination.GetMapId()), EFFECT_0);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_grommashar_return::Check);
        OnCast += SpellCastFn(spell_grommashar_return::Destination);
    }
};

class spell_grommashar_finale : public SpellScript
{
    PrepareSpellScript(spell_grommashar_finale);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* script = player ? dynamic_cast<instance_grommashar*>(player->GetInstanceScript()) : nullptr;
        return script && script->CanPlayFinale(*player) ? SPELL_CAST_OK : SPELL_FAILED_NOT_HERE;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_grommashar_finale::Check);
    }
};
}

void AddSC_grommashar_quests()
{
    using namespace Grommashar;
    new player_grommashar_entrance();
    new npc_grommashar_command();
    RegisterInstanceScript(instance_grommashar, Grommashar::Battlefield);
    RegisterCreatureAI(npc_grommashar_combat);
    RegisterSpellScript(spell_grommashar_return);
    RegisterSpellScript(spell_grommashar_finale);
}

#endif
