#ifndef LEGIONCORE_GORGROND_IRON_APPROACH_H
#define LEGIONCORE_GORGROND_IRON_APPROACH_H

namespace IronApproach
{
constexpr uint32 WorldMap = 1116;
constexpr uint32 InstanceMapId = 1402;
constexpr uint32 ScenarioId = 723;
constexpr uint32 Entrance = 4879;
constexpr uint32 Graveyard = 4880;
constexpr uint32 Advance = 172103;
constexpr uint32 AccessArtifact = 172674;
constexpr uint32 ArtifactAura = 172875;
constexpr uint32 Artifact = 86496;
constexpr uint32 Goc = 85580;
constexpr uint32 Gar = 85571;
constexpr uint32 Rexxar = 85620;
constexpr uint32 Nisha = 84700;
constexpr uint32 FlightGossip = 91001;
constexpr uint32 StartGossip = 91002;
constexpr uint32 ExitGossip = 91003;
constexpr uint32 FlightKit = 3137;
constexpr uint32 IronDocksNode = 1524;
constexpr std::array<uint32, 5> Events{{42412, 42413, 42414, 42415, 42416}};

struct Route
{
    uint32 Credit;
    ObjectGuid::LowType FlightMaster;
    uint32 Spell;
    uint32 Mount;
    uint32 Path;
    uint32 Commander;
    uint32 Nodes;
};

Route const Horde{81055, 383460, 171593, 85891, 4577, 86401, 16};
Route const Alliance{81074, 383479, 171589, 85890, 4578, 85619, 13};

Route const& GetRoute(Player const& player)
{
    return player.GetTeam() == HORDE ? Horde : Alliance;
}

uint32 ActiveQuest(Player const& player, bool complete = false)
{
    std::array<uint32, 2> quests = player.GetTeam() == HORDE ?
        std::array<uint32, 2>{{36573, 36574}} : std::array<uint32, 2>{{36575, 36576}};
    for (uint32 quest : quests)
        if (player.IsActiveQuest(quest) && (player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE ||
            (complete && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)))
            return quest;
    return 0;
}

bool CanInteract(Player& player, Creature const& actor)
{
    return player.IsAlive() && actor.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() &&
        actor.IsWithinDistInMap(&player, INTERACTION_DISTANCE) && actor.IsWithinLOSInMap(&player);
}

Scenario* GetScenario(Player const& player)
{
    if (player.GetMapId() != InstanceMapId)
        return nullptr;
    auto* scenario = sScenarioMgr->GetScenario(player.GetInstanceId());
    return scenario && scenario->GetScenarioId() == ScenarioId ? scenario : nullptr;
}

struct FlightTransfer
{
    std::shared_ptr<QuestCancellationReceipt const> Attempt;
    uint32 Quest;
};

std::mutex TransferMutex;
std::unordered_map<ObjectGuid, FlightTransfer> Transfers;

bool ReturnToDocks(Player& player)
{
    auto const* placement = sObjectMgr->GetCreatureData(301425);
    if (!placement || placement->id != Nisha || placement->mapid != WorldMap || player.HasPendingTeleport())
        return false;
    if (!player.TeleportTo(WorldMap, placement->posX - 2.0f, placement->posY - 2.0f,
        placement->posZ, placement->orientation))
        return false;
    player.SetScenarioId(0);
    return true;
}

class ApproachConversation : public Conversation
{
public:
    ApproachConversation(ObjectGuid commander, ObjectGuid gar) : _commander(commander), _gar(gar) { }

    Creature* FindCreatureActor(uint32, uint32 entry, WorldObject* searcher) override
    {
        return searcher->GetMap()->GetCreature(entry == Gar ? _gar : _commander);
    }

private:
    ObjectGuid _commander;
    ObjectGuid _gar;
};

struct ActorPlacement
{
    uint32 Entry;
    Position Location;
};

// Hellscream quest-run spawns. The encounter publishes each combat group when its stage begins.
ActorPlacement const InitialEnemies[] =
{
    {85641, {8597.42f, 1457.88f, 67.5524f, 1.11568f}},
    {85641, {8621.54f, 1462.37f, 67.5524f, 1.07683f}},
    {85641, {8636.58f, 1465.81f, 67.5524f, 5.10922f}},
    {85641, {8648.78f, 1456.99f, 67.5524f, 2.82518f}},
    {85641, {8680.33f, 1474.2f, 67.5524f, 1.85376f}},
};

ActorPlacement const IronHordeReinforcements[] =
{
    {85643, {8693.01f, 1438.7f, 65.0276f, 1.91519f}},
    {85641, {8719.76f, 1458.33f, 67.8488f, 3.0044f}},
    {85644, {8703.92f, 1447.56f, 65.3999f, 3.96846f}},
    {85641, {8717.83f, 1455.21f, 67.235f, 2.00605f}},
    {85644, {8716.39f, 1451.94f, 66.6769f, 3.72075f}},
    {85644, {8723.8f, 1463.31f, 69.0207f, 3.62356f}},
};

ActorPlacement const GronnlingReinforcements[] =
{
    {85653, {8763.84f, 1477.73f, 77.8082f, 3.48543f}},
    {85653, {8759.61f, 1487.54f, 77.7619f, 3.87176f}},
    {85646, {8765.7f, 1484.81f, 78.4901f, 3.85371f}},
    {85646, {8763.53f, 1489.28f, 78.6392f, 3.75485f}},
    {85646, {8764.31f, 1478.16f, 78.0053f, 3.58045f}},
    {85643, {8759.71f, 1481.87f, 77.2951f, 3.74165f}},
};

ActorPlacement const GarPlacement{Gar, {8730.97f, 1461.99f, 69.9398f, 3.8601f}};
ActorPlacement const GocPlacement{Goc, {8797.03f, 1462.51f, 81.3797f, 5.73423f}};
Position const CommandPosition{8618.28f, 1413.0f, 64.9727f, 0.569045f};
Position const ArtifactPosition{8657.04f, 1409.79f, 67.6317f, 0.0f};
Position const PrimalPosition{8655.93f, 1409.55f, 67.6166f, 0.155831f};

struct instance_iron_approach : InstanceScript
{
    explicit instance_iron_approach(InstanceMap* map) : InstanceScript(map) { }

    WorldLocation* GetClosestGraveYard(float, float, float) override
    {
        auto const* safe = sWorldSafeLocsStore.LookupEntry(Graveyard);
        if (!safe)
            return nullptr;
        _graveyard.WorldRelocate(safe->MapID, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, 0.0f);
        return &_graveyard;
    }

    void OnPlayerEnter(Player* player) override
    {
        auto* scenario = GetScenario(*player);
        if (!scenario)
            return;
        uint32 const quest = ActiveQuest(*player, true);
        if (!quest || (!_owner.IsEmpty() && _owner != player->GetGUID()))
        {
            ReturnToDocks(*player);
            return;
        }

        auto const& route = GetRoute(*player);
        bool arrivedByFlight = false;
        {
            std::lock_guard lock(TransferMutex);
            auto flight = Transfers.find(player->GetGUID());
            if (flight != Transfers.end())
            {
                arrivedByFlight = flight->second.Quest == quest && !flight->second.Attempt->load();
                Transfers.erase(flight);
            }
        }
        if (arrivedByFlight)
            player->KilledMonsterCredit(route.Credit);
        if (!player->GetQuestObjectiveData(quest, route.Credit))
        {
            ReturnToDocks(*player);
            return;
        }

        _owner = player->GetGUID();
        _quest = quest;
        if (player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !player->GetQuestObjectiveData(quest, VictoryCriteria(quest)))
            player->IncompleteQuest(quest);
        _restoreArtifact = scenario->GetCurrentStep() >= 1 && scenario->GetCurrentStep() <= 3;
    }

    uint32 GetData(uint32 type) const override
    {
        return type == ScenarioId && !_owner.IsEmpty() ? _quest : 0;
    }

    void OnPlayerLeave(Player* player) override
    {
        if (player->GetGUID() != _owner)
            return;
        player->RemoveAurasDueToSpell(ArtifactAura);
        DismissPrimal();
    }

    bool CanStart(Player& player, Creature const& actor) const
    {
        auto* scenario = GetScenario(player);
        return IsOwner(player) && scenario && scenario->GetCurrentStep() == 0 &&
            (actor.GetGUID() == _commander || actor.GetGUID() == _guide) && !_confrontation && CanInteract(player, actor);
    }

    void Start(Player& player)
    {
        if (!PlayConversation(player, 171610, 114))
            return;
        _confrontation = 28347;
    }

    bool CanAdvance(Player const& player) const { return IsOwner(player) && _advancing; }

    bool CanInvoke(Player const& player) const
    {
        auto* scenario = GetScenario(player);
        return IsOwner(player) && player.IsAlive() && player.HasAura(ArtifactAura) &&
            scenario && scenario->GetCurrentStep() >= 1 && scenario->GetCurrentStep() <= 3 && _primal.IsEmpty();
    }

    void Invoke(Player& player)
    {
        if (!CanInvoke(player))
            return;
        uint32 const entry = _quest == 36573 || _quest == 36576 ? 85636 : 85637;
        auto* primal = instance->SummonCreature(entry, PrimalPosition, nullptr, 30000, &player,
            player.GetGUID(), AccessArtifact, 0, player.GetGUID());
        if (!primal)
            return;
        _primal = primal->GetGUID();
        primal->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        primal->SetReactState(REACT_AGGRESSIVE);
        if (GetScenario(player)->GetCurrentStep() == 1 && _enemies.empty())
            PublishWave(player, InitialEnemies, std::size(InitialEnemies));
        AttackWithPrimal(*primal);
    }

    void OnCreatureRemove(Creature* actor) override
    {
        if (actor->GetGUID() == _primal)
            _primal.Clear();
        InstanceScript::OnCreatureRemove(actor);
    }

    void EnemyDied(Creature const& actor, Unit* killer)
    {
        auto* player = ObjectAccessor::FindPlayer(instance, _owner);
        auto const it = _enemies.find(actor.GetGUID());
        if (!player || !IsOwner(*player) || it == _enemies.end())
            return;
        auto const* slayer = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!killer || (killer->GetGUID() != _primal && slayer != player))
        {
            _lostEnemies.push_back(it->second);
            _enemies.erase(it);
            return;
        }

        _enemies.erase(it);
        if (_enemies.empty() && _lostEnemies.empty())
            _waveFinished = true;
    }

    void Update(uint32 diff) override
    {
        auto* player = Viewer();
        if (!player)
        {
            if (auto* owner = ObjectAccessor::FindPlayer(instance, _owner);
                owner && owner->IsAlive() && !ActiveQuest(*owner, true))
                ReturnToDocks(*owner);
            return;
        }
        auto* scenario = GetScenario(*player);
        if (!scenario || scenario->IsCompleted(false) || player->GetQuestStatus(_quest) == QUEST_STATUS_COMPLETE)
            return;
        if (_commander.IsEmpty())
            PublishActors(*player);

        uint32 step = scenario->GetCurrentStep();
        if (_restoreArtifact)
        {
            _restoreArtifact = false;
            if (step >= 1 && step <= 3 && !player->HasAura(ArtifactAura))
                GiveArtifactPower(*player);
        }
        if (_confrontation && step == 0)
        {
            if (_confrontation > diff)
            {
                _confrontation -= diff;
                return;
            }
            _confrontation = 0;
            _advancing = true;
            SpellCastResult const cast = player->CastSpell(player, Advance, true);
            _advancing = false;
            if (cast != SPELL_CAST_OK || scenario->GetCurrentStep() == step)
                _confrontation = 1000;
            else
                GiveArtifactPower(*player);
            return;
        }

        if (_lostEnemies.empty() && _waveFinished)
        {
            FinishWave(*player, step);
            return;
        }

        if (!_lostEnemies.empty())
        {
            auto const pending = _lostEnemies;
            _lostEnemies.clear();
            for (auto const& failed : pending)
                PublishEnemy(*player, failed);
        }

        if (auto* primal = instance->GetCreature(_primal); primal && primal->IsAlive() && !primal->getVictim())
            AttackWithPrimal(*primal);
    }

private:
    bool IsOwner(Player const& player) const
    {
        return player.GetGUID() == _owner && _quest && player.IsActiveQuest(_quest);
    }

    Player* Viewer() const
    {
        auto* player = ObjectAccessor::FindPlayer(instance, _owner);
        return player && IsOwner(*player) && player->IsAlive() && player->CanContact() ? player : nullptr;
    }

    Creature* Summon(Player& player, ActorPlacement const& placement)
    {
        return instance->SummonCreature(placement.Entry, placement.Location, nullptr, 0, &player,
            player.GetGUID(), 0, 0, player.GetGUID());
    }

    void PublishActors(Player& player)
    {
        auto const& route = GetRoute(player);
        if (_gar.IsEmpty())
            if (auto* gar = Summon(player, GarPlacement))
            {
                _gar = gar->GetGUID();
                gar->SetReactState(REACT_PASSIVE);
                gar->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            }
        if (_artifact.IsEmpty())
            if (auto* artifact = Summon(player, {Artifact, ArtifactPosition}))
            {
                _artifact = artifact->GetGUID();
                artifact->CastSpell(artifact, 172862, true);
            }
        if (_guide.IsEmpty())
            if (auto* guide = Summon(player, {Rexxar, {8611.08f, 1403.14f, 64.9786f, 0.525306f}}))
            {
                _guide = guide->GetGUID();
                guide->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            }
        if (_commander.IsEmpty())
            if (auto* commander = Summon(player, {route.Commander, CommandPosition}))
                _commander = commander->GetGUID();
    }

    bool PlayConversation(Player& player, uint32 spell, uint32 conversation)
    {
        if (!instance->GetCreature(_commander) || (conversation != 117 && !instance->GetCreature(_gar)))
            return false;
        auto actor = std::make_unique<ApproachConversation>(_commander, _gar);
        if (!actor->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(),
            conversation, &player, sSpellMgr->GetSpellInfo(spell), player.GetPosition()))
            return false;
        actor.release();
        return true;
    }

    void GiveArtifactPower(Player& player)
    {
        if (auto* artifact = instance->GetCreature(_artifact))
            artifact->CastSpell(&player, ArtifactAura, true);
    }

    void PublishEnemy(Player& player, ActorPlacement const& placement)
    {
        auto* enemy = placement.Entry == Gar ? instance->GetCreature(_gar) : nullptr;
        if (!enemy || !enemy->IsAlive())
            enemy = Summon(player, placement);
        if (!enemy)
        {
            _lostEnemies.push_back(placement);
            return;
        }
        if (placement.Entry == Gar)
            _gar = enemy->GetGUID();
        _enemies.emplace(enemy->GetGUID(), placement);
        enemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_IMMUNE_TO_PC);
        enemy->SetReactState(REACT_AGGRESSIVE);
        if (enemy->IsWithinDistInMap(&player, 48.0f))
            enemy->AI()->AttackStart(&player);
    }

    void PublishWave(Player& player, ActorPlacement const* wave, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
            PublishEnemy(player, wave[i]);
    }

    void FinishWave(Player& player, uint32 step)
    {
        auto* scenario = GetScenario(player);
        if (step < 1 || step >= Events.size())
            return;
        if (step == 2 && !_gronnlingsArrived)
        {
            _gronnlingsArrived = true;
            _waveFinished = false;
            if (auto* gar = instance->GetCreature(_gar))
                gar->MonsterYell(87453, LANG_UNIVERSAL, player.GetGUID());
            PublishWave(player, GronnlingReinforcements, std::size(GronnlingReinforcements));
            return;
        }
        player.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, Events[step], 1);
        if (scenario->GetCurrentStep() == step)
            return;
        _waveFinished = false;
        switch (step)
        {
            case 1:
                PublishWave(player, IronHordeReinforcements, std::size(IronHordeReinforcements));
                break;
            case 2:
                if (auto* gar = instance->GetCreature(_gar))
                    gar->MonsterYell(87451, LANG_UNIVERSAL, player.GetGUID());
                PublishEnemy(player, GocPlacement);
                break;
            case 3:
                PlayConversation(player, 172526, 115);
                player.RemoveAurasDueToSpell(ArtifactAura);
                DismissPrimal();
                if (auto* artifact = instance->GetCreature(_artifact))
                    artifact->DespawnOrUnsummon();
                PublishEnemy(player, GarPlacement);
                break;
            case 4:
                PlayConversation(player, 172535, 117);
                break;
        }
    }

    void AttackWithPrimal(Creature& primal)
    {
        Creature* closest = nullptr;
        for (auto const& entry : _enemies)
            if (auto* enemy = instance->GetCreature(entry.first); enemy && enemy->IsAlive() &&
                (!closest || primal.GetDistance(enemy) < primal.GetDistance(closest)))
                closest = enemy;
        if (closest)
            primal.AI()->AttackStart(closest);
    }

    void DismissPrimal()
    {
        if (auto* primal = instance->GetCreature(_primal))
            primal->DespawnOrUnsummon();
        _primal.Clear();
    }

    ObjectGuid _owner;
    ObjectGuid _commander;
    ObjectGuid _guide;
    ObjectGuid _gar;
    ObjectGuid _artifact;
    ObjectGuid _primal;
    std::unordered_map<ObjectGuid, ActorPlacement> _enemies;
    std::vector<ActorPlacement> _lostEnemies;
    WorldLocation _graveyard;
    uint32 _quest = 0;
    uint32 _confrontation = 0;
    bool _advancing = false;
    bool _gronnlingsArrived = false;
    bool _restoreArtifact = false;
    bool _waveFinished = false;
};

instance_iron_approach* GetInstance(WorldObject const& actor)
{
    return actor.GetMapId() == InstanceMapId ?
        static_cast<instance_iron_approach*>(actor.GetInstanceScript()) : nullptr;
}

struct npc_iron_approach_enemy : ScriptedAI
{
    explicit npc_iron_approach_enemy(Creature* actor) : ScriptedAI(actor) { }

    void JustDied(Unit* killer) override
    {
        if (auto* approach = GetInstance(*me))
            approach->EnemyDied(*me, killer);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        _spells.Update(diff);
        if (!me->HasUnitState(UNIT_STATE_CASTING) && _spells.ExecuteEvent())
        {
            uint32 const spell = me->GetEntry() == Goc ? 172606 : me->GetEntry() == Gar ? 171041 : 0;
            if (spell)
                DoCastVictim(spell);
            _spells.ScheduleEvent(1, 9000);
        }
        DoMeleeAttackIfReady();
    }

    void EnterCombat(Unit*) override
    {
        if (me->GetEntry() == Goc || me->GetEntry() == Gar)
            _spells.RescheduleEvent(1, 5000);
    }

    void Reset() override { _spells.Reset(); }

private:
    EventMap _spells;
};

struct npc_iron_approach_primal : ScriptedAI
{
    explicit npc_iron_approach_primal(Creature* actor) : ScriptedAI(actor) { }

    void UpdateAI(uint32) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

struct npc_iron_approach_mount : ScriptedAI
{
    explicit npc_iron_approach_mount(Creature* actor) : ScriptedAI(actor) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        uint32 const quest = player ? ActiveQuest(*player) : 0;
        if (!quest || !me->GetVehicleKit() || me->GetMapId() != WorldMap || me->GetEntry() != GetRoute(*player).Mount ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != GetRoute(*player).Spell)
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        _attempt = player->GetQuestCancellationReceipt(quest);
        if (!_attempt || _attempt->load())
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        _owner = player->GetGUID();
        _origin = player->GetPosition();
        me->SetReactState(REACT_PASSIVE);
        me->setActive(true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        player->EnterVehicle(me, 0, true);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_owner.IsEmpty())
            return;
        auto* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->CanContact() || !ActiveQuest(*player) || _attempt->load() ||
            player->HasPendingTeleport() || _remaining <= diff)
        {
            Abort(player);
            return;
        }
        _remaining -= diff;
        if (!me->GetVehicleKit() || me->GetVehicleKit()->GetPassenger(0) != player)
        {
            if (_spline)
                Abort(player);
            return;
        }
        if (!_spline)
        {
            if (!me->NeedChangeAI && !Launch(*player))
                Abort(player);
            return;
        }
        if (me->movespline->GetId() != _spline)
            Abort(player);
        else if (me->movespline->Finalized())
            Land(*player);
    }

    void Abort(Player* player)
    {
        _owner.Clear();
        if (player && player->GetVehicleBase() == me)
            player->ExitVehicle(&_origin);
        if (player && player->GetViewpoint() == me)
            player->SetClientControl(player, true);
        me->DespawnOrUnsummon(1);
    }

private:
    bool Launch(Player& player)
    {
        auto const& route = GetRoute(player);
        if (route.Path >= sTaxiPathNodesByPath.size() || sTaxiPathNodesByPath[route.Path].size() != route.Nodes)
            return false;
        Movement::PointsArray points;
        for (auto const* node : sTaxiPathNodesByPath[route.Path])
        {
            if (!node || node->ContinentID != WorldMap)
                return false;
            points.emplace_back(node->Loc.X, node->Loc.Y, node->Loc.Z);
        }
        auto const& last = points.back();
        _landing.Relocate(last.x, last.y, last.z, me->GetOrientation());
        player.SetClientControl(me, false);
        Movement::MoveSplineInit spline(*me);
        spline.MovebyPath(points);
        spline.SetSmooth();
        spline.SetUncompressed();
        spline.SetFly();
        spline.SetVelocity(32.0f);
        int32 const duration = spline.Launch();
        if (duration <= 0)
            return false;
        _remaining = duration + 5000;
        _spline = me->movespline->GetId();
        return true;
    }

    void Land(Player& player)
    {
        uint32 const quest = ActiveQuest(player);
        auto receipt = player.GetQuestCancellationReceipt(quest);
        auto const* safe = sWorldSafeLocsStore.LookupEntry(Entrance);
        if (me->GetExactDist(_landing) > 3.0f || !safe || safe->MapID != InstanceMapId || !receipt || receipt->load())
        {
            Abort(&player);
            return;
        }

        player.ExitVehicle(&_landing);
        if (player.GetViewpoint() == me)
            player.SetClientControl(&player, true);
        _owner.Clear();
        me->DespawnOrUnsummon(1);
        uint32 const previousScenario = player.GetScenarioId();
        player.SetScenarioId(ScenarioId);
        {
            std::lock_guard lock(TransferMutex);
            Transfers.insert_or_assign(player.GetGUID(), FlightTransfer{std::move(receipt), quest});
        }
        if (player.TeleportTo(InstanceMapId, safe->Loc.X, safe->Loc.Y, safe->Loc.Z, 0.2f))
            return;
        player.SetScenarioId(previousScenario);
        std::lock_guard lock(TransferMutex);
        Transfers.erase(player.GetGUID());
        player.TeleportTo(WorldMap, _origin.GetPositionX(), _origin.GetPositionY(), _origin.GetPositionZ(),
            _origin.GetOrientation(), TELE_TO_SEAMLESS);
    }

    ObjectGuid _owner;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    Position _origin;
    Position _landing;
    uint32 _remaining = 5000;
    uint32 _spline = 0;
};

class spell_iron_approach_flight : public SpellScript
{
    PrepareSpellScript(spell_iron_approach_flight);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !ActiveQuest(*player) || player->GetMapId() != WorldMap || player->isInCombat() ||
            player->IsFlying() || GetSpellInfo()->Id != GetRoute(*player).Spell)
            return SPELL_FAILED_DONT_REPORT;
        auto const& route = GetRoute(*player);
        auto const* master = player->FindNearestCreature(route.Credit, INTERACTION_DISTANCE);
        if (!master || master->GetDBTableGUIDLow() != route.FlightMaster || !CanInteract(*player, *master))
            return SPELL_FAILED_DONT_REPORT;
        return SPELL_CAST_OK;
    }

    void SummonMount(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (Check() != SPELL_CAST_OK)
            return;
        auto* player = GetCaster()->ToPlayer();
        auto const& route = GetRoute(*player);
        auto const* effect = GetSpellInfo()->GetEffect(index);
        auto const* properties = sSummonPropertiesStore.LookupEntry(effect->MiscValueB);
        if (!properties || uint32(effect->MiscValue) != route.Mount ||
            route.Path >= sTaxiPathNodesByPath.size() || sTaxiPathNodesByPath[route.Path].size() != route.Nodes)
            return;
        auto const* first = sTaxiPathNodesByPath[route.Path].front();
        if (!first)
            return;
        Position const start{first->Loc.X, first->Loc.Y, first->Loc.Z, player->GetOrientation()};
        if (auto* mount = player->GetMap()->SummonCreature(route.Mount, start, properties, 130000,
            player, player->GetGUID(), GetSpellInfo()->Id, FlightKit, player->GetGUID()))
            mount->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    }

    void DeferCredit(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_iron_approach_flight::Check);
        OnEffectHit += SpellEffectFn(spell_iron_approach_flight::SummonMount, EFFECT_0, SPELL_EFFECT_SUMMON);
        OnEffectHitTarget += SpellEffectFn(spell_iron_approach_flight::DeferCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }
};

class spell_iron_approach_artifact : public SpellScript
{
    PrepareSpellScript(spell_iron_approach_artifact);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* approach = player ? GetInstance(*player) : nullptr;
        return approach && approach->CanInvoke(*player) ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void Invoke(SpellEffIndex)
    {
        if (Check() == SPELL_CAST_OK)
            GetInstance(*GetCaster())->Invoke(*GetCaster()->ToPlayer());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_iron_approach_artifact::Check);
        OnEffectHitTarget += SpellEffectFn(spell_iron_approach_artifact::Invoke, EFFECT_0, SPELL_EFFECT_SEND_EVENT);
    }
};

class spell_iron_approach_advance : public SpellScript
{
    PrepareSpellScript(spell_iron_approach_advance);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* approach = player ? GetInstance(*player) : nullptr;
        return approach && approach->CanAdvance(*player) ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_iron_approach_advance::Check); }
};

class npc_iron_approach_combat : public CreatureScript
{
public:
    npc_iron_approach_combat() : CreatureScript("npc_iron_approach_combat") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (actor->GetMapId() != InstanceMapId)
            return nullptr;
        if (actor->GetEntry() == 85636 || actor->GetEntry() == 85637)
            return new npc_iron_approach_primal(actor);
        return new npc_iron_approach_enemy(actor);
    }
};

class npc_iron_approach_gossip : public CreatureScript
{
public:
    npc_iron_approach_gossip() : CreatureScript("npc_iron_approach_gossip") { }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        auto const& route = GetRoute(*player);
        if (actor->GetMapId() == WorldMap && actor->GetDBTableGUIDLow() == route.FlightMaster &&
            ActiveQuest(*player) && CanInteract(*player, *actor))
        {
            player->PrepareGossipMenu(actor, actor->GetCreatureTemplate()->GossipMenuId, true);
            player->PlayerTalkClass->GetGossipMenu().AddMenuItem(-1, GossipOptionNpc::None,
                "I am needed urgently at the Iron Docks.", GOSSIP_SENDER_MAIN, FlightGossip, "", 0);
            player->SendPreparedGossip(actor);
            return true;
        }
        if (auto* approach = GetInstance(*player); approach && approach->CanStart(*player, *actor))
        {
            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->GetGossipMenu().AddMenuItem(-1, GossipOptionNpc::None,
                "Let's go.", GOSSIP_SENDER_MAIN, StartGossip, "", 0);
            player->PlayerTalkClass->SendGossipMenu(player->GetGossipTextId(actor), actor->GetGUID());
            return true;
        }
        auto* scenario = GetScenario(*player);
        if (scenario && scenario->IsCompleted(false) && actor->GetEntry() == Nisha &&
            ActiveQuest(*player, true) && CanInteract(*player, *actor))
        {
            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->GetGossipMenu().AddMenuItem(-1, GossipOptionNpc::None,
                "Show me where I can go.", GOSSIP_SENDER_MAIN, ExitGossip, "", 0);
            player->PlayerTalkClass->SendGossipMenu(player->GetGossipTextId(actor), actor->GetGUID());
            return true;
        }
        return false;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || (action != FlightGossip && action != StartGossip && action != ExitGossip))
            return false;
        player->PlayerTalkClass->SendCloseGossip();
        if (!CanInteract(*player, *actor))
            return true;
        auto const& route = GetRoute(*player);
        if (action == FlightGossip && actor->GetMapId() == WorldMap && actor->GetDBTableGUIDLow() == route.FlightMaster)
        {
            player->GetSession()->SendLearnNewTaxiNode(actor);
            player->CastSpell(player, route.Spell, false);
        }
        else if (action == StartGossip)
        {
            if (auto* approach = GetInstance(*player); approach && approach->CanStart(*player, *actor))
                approach->Start(*player);
        }
        else if (auto* scenario = GetScenario(*player); action == ExitGossip && scenario && scenario->IsCompleted(false) &&
            actor->GetEntry() == Nisha && ActiveQuest(*player, true) && ReturnToDocks(*player))
        {
            player->AddQuestDelayedEvent(ActiveQuest(*player, true), 100, [player]()
            {
                if (!player->IsInWorld() || player->GetMapId() != WorldMap || player->HasPendingTeleport())
                    return;
                auto* nisha = player->FindNearestCreature(Nisha, INTERACTION_DISTANCE);
                if (!nisha || nisha->GetDBTableGUIDLow() != 301425 || !CanInteract(*player, *nisha))
                    return;
                player->GetSession()->SendDiscoverNewTaxiNode(IronDocksNode);
                player->GetSession()->SendTaxiMenu(nisha);
            });
        }
        return true;
    }
};

class player_iron_approach : public PlayerScript
{
public:
    player_iron_approach() : PlayerScript("player_iron_approach") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* base = player->GetVehicleBase(); base && base->GetEntry() == GetRoute(*player).Mount)
            if (auto* flight = CAST_AI(npc_iron_approach_mount, base->GetDisabledAI() ? base->GetDisabledAI() : base->GetAI()))
                flight->Abort(player);
        std::lock_guard lock(TransferMutex);
        Transfers.erase(player->GetGUID());
    }
};
}

void AddSC_gorgrond_iron_approach()
{
    using namespace IronApproach;
    RegisterInstanceScript(instance_iron_approach, InstanceMapId);
    RegisterCreatureAI(npc_iron_approach_mount);
    RegisterSpellScript(spell_iron_approach_flight);
    RegisterSpellScript(spell_iron_approach_artifact);
    RegisterSpellScript(spell_iron_approach_advance);
    new npc_iron_approach_combat();
    new npc_iron_approach_gossip();
    new player_iron_approach();
}

#endif
