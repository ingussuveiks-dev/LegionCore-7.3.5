#ifndef LEGIONCORE_KARABOR_VISION_H
#define LEGIONCORE_KARABOR_VISION_H

namespace KaraborVision
{
constexpr uint32 MapId = 1277;
constexpr uint32 ScenarioId = 450;
constexpr uint32 QuestId = 33059;
constexpr uint32 ElixirItem = 111591;
constexpr uint32 ElixirSpell = 161135;
constexpr uint32 EntryCredit = 79802;
constexpr uint32 WitnessCredit = 79803;
constexpr uint32 WorldVelen = 79043;
constexpr ObjectGuid::LowType MoonwillowVelen = 355778;
constexpr uint32 Velen = 79522;
constexpr uint32 Yrel = 79521;
constexpr uint32 Krull = 79560;
constexpr uint32 Vorka = 74023;
constexpr uint32 Epilogue = 161144;
constexpr uint32 EpilogueScene = 674;
constexpr uint32 EpiloguePackage = 862;
constexpr uint32 IntroEvent = 40063;
constexpr uint32 VorkaEvent = 40093;
constexpr uint32 FinalEvent = 40075;
constexpr uint16 EntrySafeLocation = 4732;
constexpr uint16 GraveyardSafeLocation = 4733;
constexpr uint32 ReturnInteraction = 1;
constexpr uint32 FinalGossipText = 81697;
constexpr uint32 VorkaBombardment = 160743;
constexpr uint32 KrullSmash = 176947;
constexpr uint32 KrullLeap = 177016;
constexpr uint32 KrullPath = 356085;

constexpr uint32 AtIntro = 0;
constexpr uint32 AtKrull = 1;
constexpr uint32 AtVorka = 2;
constexpr uint32 AtFinalDefense = 3;

// The courtyard area trigger marks the foot of the stairs.
Position const Courtyard{579.56946f, -3073.7153f, 59.603985f};

using Receipt = std::shared_ptr<QuestCancellationReceipt const>;

struct Transfer
{
    Receipt Attempt;
    bool IsReturn = false;
};

std::mutex TransferMutex;
std::unordered_map<ObjectGuid, Transfer> Transfers;

bool ReturnToMoonwillow(Player& player)
{
    auto const* placement = sObjectMgr->GetCreatureData(MoonwillowVelen);
    return placement && placement->id == WorldVelen && placement->mapid == 1116 &&
        player.TeleportTo(placement->mapid, placement->posX, placement->posY, placement->posZ, placement->orientation);
}

Scenario* GetScenario(Player const& player)
{
    if (player.GetMapId() != MapId)
        return nullptr;
    auto* scenario = sScenarioMgr->GetScenario(player.GetInstanceId());
    return scenario && scenario->GetScenarioId() == ScenarioId ? scenario : nullptr;
}

bool BeginTransfer(Player& player, bool returning)
{
    auto receipt = player.GetQuestCancellationReceipt(QuestId);
    if (!receipt || receipt->load() || player.HasPendingTeleport())
        return false;

    uint32 previousScenario = player.GetScenarioId();
    bool requested = false;
    if (returning)
        requested = ReturnToMoonwillow(player);
    else if (auto const* entrance = sWorldSafeLocsStore.LookupEntry(EntrySafeLocation); entrance && entrance->MapID == MapId)
    {
        player.SetScenarioId(ScenarioId);
        requested = player.TeleportTo(MapId, entrance->Loc.X, entrance->Loc.Y, entrance->Loc.Z, 4.712389f);
    }

    if (!requested)
    {
        player.SetScenarioId(previousScenario);
        TC_LOG_WARN("scripts", "Fate of Karabor: could not request the %s transfer", returning ? "return" : "entry");
        return false;
    }

    std::lock_guard lock(TransferMutex);
    Transfers.insert_or_assign(player.GetGUID(), Transfer{std::move(receipt), returning});
    return true;
}

struct instance_karabor_vision : InstanceScript
{
    explicit instance_karabor_vision(InstanceMap* map) : InstanceScript(map), Defense(*map) { }

    KaraborDefense::Progress Defense;

    uint32 GetData(uint32 type) const override
    {
        if (type != ScenarioId)
            return 0;
        auto* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
        return scenario ? scenario->GetScenarioId() : 0;
    }

    WorldLocation* GetClosestGraveYard(float, float, float) override
    {
        uint32 const selected = GetData(ScenarioId);
        uint16 location = GraveyardSafeLocation;
        if (selected == KaraborDefense::ScenarioId)
        {
            auto* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
            location = scenario->GetCurrentStep() < KaraborDefense::AtKara ?
                KaraborDefense::FirstGraveyard : KaraborDefense::HarborGraveyard;
        }
        else if (selected != ScenarioId)
            return nullptr;
        auto const* graveyard = sWorldSafeLocsStore.LookupEntry(location);
        if (!graveyard)
            return nullptr;
        _graveyard.WorldRelocate(graveyard->MapID, graveyard->Loc.X, graveyard->Loc.Y, graveyard->Loc.Z, 4.712389f);
        return &_graveyard;
    }

    void OnPlayerEnter(Player* player) override
    {
        Defense.OnPlayerEnter(*player);
        if (GetScenario(*player) && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            _owner.IsEmpty())
            _owner = player->GetGUID();
        if (player->GetGUID() == _owner && !player->HasSceneStatus(EpilogueScene, SCENE_LAUNCH))
            _epilogueRequested = false;
    }

    void OnPlayerLeave(Player* player) override
    {
        if (KaraborDefense::GetScenario(*player))
            Defense.OnPlayerLeave(*player);
    }

    void OnCreatureCreate(Creature* actor) override
    {
        InstanceScript::OnCreatureCreate(actor);
        if (GetData(ScenarioId) == KaraborDefense::ScenarioId)
            Defense.OnCreatureCreate(*actor);
    }

    void OnUnitDeath(Unit* victim) override
    {
        if (GetData(ScenarioId) == KaraborDefense::ScenarioId)
            Defense.OnUnitDeath(*victim);
    }

    Player* GetViewer() const
    {
        auto* player = ObjectAccessor::FindPlayer(instance, _owner);
        if (!player || !player->IsInWorld() || !player->IsAlive() || player->IsSpectator() ||
            player->HasPendingTeleport() || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            !player->GetQuestObjectiveData(QuestId, EntryCredit) || !GetScenario(*player))
            return nullptr;
        return player;
    }

    bool MayBeginEpilogue(Player& player) const
    {
        auto* scenario = GetScenario(player);
        return GetViewer() == &player && scenario && scenario->GetCurrentStep() == AtFinalDefense &&
            !scenario->IsCompleted(false) && !_epilogueRequested;
    }

    void BeginEpilogue(Player& player)
    {
        if (!MayBeginEpilogue(player))
            return;
        _epilogueRequested = true;
        if (player.CastSpell(&player, Epilogue, true) != SPELL_CAST_OK || !player.HasSceneStatus(EpilogueScene, SCENE_LAUNCH))
        {
            _epilogueRequested = false;
            TC_LOG_WARN("scripts", "Fate of Karabor: epilogue %u failed to publish", EpiloguePackage);
        }
    }

    void FinishEpilogue(Player& player)
    {
        auto* scenario = GetScenario(player);
        if (!_epilogueRequested || GetViewer() != &player || !player.HasSceneStatus(EpilogueScene, SCENE_COMPLETE) ||
            !scenario || scenario->GetCurrentStep() != AtFinalDefense)
            return;

        if (!scenario->IsCompleted(false))
            player.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, FinalEvent, 1);
        _epilogueFinished = scenario->IsCompleted(false);
        if (_epilogueFinished)
            BeginTransfer(player, true);
    }

    void Update(uint32 diff) override
    {
        if (GetData(ScenarioId) == KaraborDefense::ScenarioId)
        {
            Defense.Update(diff);
            return;
        }
        if (_returnTimer > diff)
        {
            _returnTimer -= diff;
            return;
        }
        _returnTimer = 1000;

        auto* player = ObjectAccessor::FindPlayer(instance, _owner);
        if (!player || !player->IsInWorld() || player->HasPendingTeleport() || !GetScenario(*player))
            return;

        if (!player->IsActiveQuest(QuestId))
        {
            if (ReturnToMoonwillow(*player))
            {
                player->RemoveAurasDueToSpell(ElixirSpell);
                player->UnbindInstance(MapId, DIFFICULTY_N_SCENARIO);
            }
        }
        else if (_epilogueFinished && GetViewer() == player)
            BeginTransfer(*player, true);
    }

private:
    ObjectGuid _owner;
    WorldLocation _graveyard;
    uint32 _returnTimer = 0;
    bool _epilogueRequested = false;
    bool _epilogueFinished = false;
};

instance_karabor_vision* Vision(WorldObject const& actor)
{
    auto* map = actor.GetMap()->ToInstanceMap();
    return map && map->GetId() == MapId ? dynamic_cast<instance_karabor_vision*>(map->GetInstanceScript()) : nullptr;
}

class map_karabor_vision : public InstanceMapScript
{
public:
    map_karabor_vision() : InstanceMapScript("instance_karabor_vision", MapId) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const override { return new instance_karabor_vision(map); }
};

class spell_karabor_clarity_elixir : public SpellScript
{
    PrepareSpellScript(spell_karabor_clarity_elixir);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* item = GetCastItem();
        if (!player || !item || item->GetEntry() != ElixirItem || item->GetOwnerGUID() != player->GetGUID() ||
            player->GetMapId() != 1116 || player->GetZoneId() != 6719 || player->GetTeam() != ALLIANCE ||
            player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || player->HasPendingTeleport() ||
            !player->IsAlive() || player->IsMounted() || player->GetVehicle() || player->isInCombat() || player->IsSpectator())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void HoldCredit(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Enter() { BeginTransfer(*GetCaster()->ToPlayer(), false); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_karabor_clarity_elixir::Check);
        OnEffectHitTarget += SpellEffectFn(spell_karabor_clarity_elixir::HoldCredit, EFFECT_ALL, SPELL_EFFECT_KILL_CREDIT);
        AfterCast += SpellCastFn(spell_karabor_clarity_elixir::Enter);
    }
};

class spell_karabor_epilogue : public SpellScript
{
    PrepareSpellScript(spell_karabor_epilogue);

    void HoldCredit(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_karabor_epilogue::HoldCredit, EFFECT_ALL, SPELL_EFFECT_KILL_CREDIT);
    }
};

class scene_karabor_epilogue : public SceneTriggerScript
{
public:
    scene_karabor_epilogue() : SceneTriggerScript("scene_karabor_epilogue") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        if (scene->MiscValue == EpilogueScene && scene->SceneScriptPackageID == EpiloguePackage && event == "complete")
            if (auto* vision = Vision(*player))
                vision->FinishEpilogue(*player);
        return true;
    }
};

class player_karabor_transfers : public PlayerScript
{
public:
    player_karabor_transfers() : PlayerScript("player_karabor_transfers") { }

    void OnMapChanged(Player* player) override
    {
        Transfer transfer;
        {
            std::lock_guard lock(TransferMutex);
            auto iterator = Transfers.find(player->GetGUID());
            if (iterator == Transfers.end())
                return;
            transfer = std::move(iterator->second);
            Transfers.erase(iterator);
        }

        if (!transfer.Attempt || transfer.Attempt->load() ||
            transfer.Attempt != player->GetQuestCancellationReceipt(QuestId) || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
            return;

        if (!transfer.IsReturn)
        {
            if (auto* vision = Vision(*player); vision && GetScenario(*player))
                player->KilledMonsterCredit(EntryCredit);
            return;
        }

        auto const* placement = sObjectMgr->GetCreatureData(MoonwillowVelen);
        if (placement && player->GetMapId() == placement->mapid &&
            player->GetExactDist(placement->posX, placement->posY, placement->posZ) < 8.0f)
        {
            player->RemoveAurasDueToSpell(ElixirSpell);
            player->UnbindInstance(MapId, DIFFICULTY_N_SCENARIO);
            player->KilledMonsterCredit(WitnessCredit);
        }
    }

    void OnLogout(Player* player) override
    {
        std::lock_guard lock(TransferMutex);
        Transfers.erase(player->GetGUID());
    }
};

struct npc_karabor_vision_krull : ScriptedAI
{
    explicit npc_karabor_vision_krull(Creature* actor) : ScriptedAI(actor) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(_arrived ? REACT_AGGRESSIVE : REACT_PASSIVE);
        me->ApplyModFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE, !_arrived);
    }

    void DoAction(int32) override
    {
        if (_marching || _arrived || me->GetDBTableGUIDLow() != KrullPath)
            return;
        _marching = true;
        auto const* path = sWaypointMgr->GetPath(KrullPath);
        if (!path || path->empty())
        {
            TC_LOG_WARN("scripts", "Fate of Karabor: Krull path %u is missing", KrullPath);
            return;
        }
        _entrance = *path;
        // The last two captured points repeat the same position with no wait or action.
        if (_entrance.size() >= 2)
        {
            auto const& last = _entrance.back();
            auto const& previous = _entrance[_entrance.size() - 2];
            if (last.x == previous.x && last.y == previous.y && last.z == previous.z && !last.delay && !last.event_id)
                _entrance.pop_back();
        }
        me->GetMotionMaster()->MovePath(_entrance, false);
    }

    void Engage()
    {
        auto* vision = Vision(*me);
        auto* player = vision ? vision->GetViewer() : nullptr;
        if (!player || GetScenario(*player)->GetCurrentStep() != AtKrull)
            return;

        _arrived = true;
        me->SetHomePosition(me->GetPosition());
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        auto* yrel = me->FindNearestCreature(Yrel, 35.0f);
        if (yrel && yrel->IsAIEnabled && me->canCreatureAttack(yrel) && yrel->canCreatureAttack(me))
        {
            AttackStart(yrel);
            me->AddThreat(yrel, 1.0f);
            yrel->AI()->AttackStart(me);
        }
        else
        {
            AttackStart(player);
            me->AddThreat(player, 1.0f);
        }
        _events.ScheduleEvent(KrullSmash, 5000);
        _events.ScheduleEvent(KrullLeap, 10000);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* vision = Vision(*me);
        auto* player = vision ? vision->GetViewer() : nullptr;
        if (!_arrived || !player || (attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != player && damage >= me->GetHealth(attacker)))
            damage = 0;
    }

    void JustReachedHome() override
    {
        if (!_arrived)
            _marching = false;
        else
            Engage();
    }

    void UpdateLifecycle(uint32) override
    {
        if (_marching && !_arrived && me->IsAlive() && !_entrance.empty())
        {
            auto const& end = _entrance.back();
            if (me->GetExactDist(end.x, end.y, end.z) < 1.0f)
                Engage();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_arrived)
            return;
        if (!UpdateVictim())
            return;
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        if (uint32 event = _events.ExecuteEvent())
        {
            if (event == KrullSmash)
                DoCast(me, KrullSmash);
            else if (auto* vision = Vision(*me))
                if (auto* player = vision->GetViewer())
                    DoCast(player, KrullLeap);
            _events.ScheduleEvent(event, event == KrullSmash ? 12000 : 17000);
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    WaypointPath _entrance;
    bool _marching = false;
    bool _arrived = false;
};

struct npc_karabor_vision_velen : ScriptedAI
{
    explicit npc_karabor_vision_velen(Creature* actor) : ScriptedAI(actor) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (damage >= me->GetHealth(attacker))
            damage = me->GetHealth(attacker) - 1;
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == 1)
            _atCourtyard = true;
        if (type == POINT_MOTION_TYPE && point == 2)
        {
            _atStairs = true;
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 500;
        auto* vision = Vision(*me);
        auto* player = vision ? vision->GetViewer() : nullptr;
        if (!player || me->GetDBTableGUIDLow() != 355801)
            return;

        switch (GetScenario(*player)->GetCurrentStep())
        {
            case AtIntro:
                if (!_headedDown && me->IsWithinDistInMap(player, 16.0f) && me->IsWithinLOSInMap(player))
                {
                    _headedDown = true;
                    me->MonsterSay(81621, LANG_UNIVERSAL, player->GetGUID());
                    me->MonsterSay(81627, LANG_UNIVERSAL, player->GetGUID());
                    me->GetMotionMaster()->MovePoint(1, Courtyard);
                }
                if (_atCourtyard && player->GetExactDist(&Courtyard) < 10.0f && me->IsWithinLOSInMap(player))
                    player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, IntroEvent, 1);
                break;
            case AtKrull:
                StartKrull();
                break;
            case AtVorka:
                if (!_witnessedVorka && me->IsWithinDistInMap(player, 35.0f))
                    ShowVorka(*player);
                break;
            case AtFinalDefense:
                if (!_headedBack)
                {
                    _headedBack = true;
                    me->MonsterSay(81823, LANG_UNIVERSAL, player->GetGUID());
                    me->GetMotionMaster()->MovePoint(2, me->GetHomePosition());
                }
                break;
        }
    }

    void sGossipHello(Player* player) override
    {
        auto* vision = Vision(*me);
        if (_atStairs && vision && vision->MayBeginEpilogue(*player))
        {
            if (auto const* text = sBroadcastTextStore.LookupEntry(FinalGossipText))
            {
                player->ADD_GOSSIP_ITEM(GossipOptionNpc::None,
                    sDB2Manager.GetBroadcastTextValue(text, player->GetSession()->GetSessionDbcLocale(), player->getGender()),
                    GOSSIP_SENDER_MAIN, ReturnInteraction);
                player->SendPreparedGossip(me);
            }
        }
    }

    void sGossipSelect(Player* player, uint32, uint32 option) override
    {
        auto* vision = Vision(*me);
        if (_atStairs && vision && me->IsWithinDistInMap(player, INTERACTION_DISTANCE) && me->IsWithinLOSInMap(player) &&
            player->PlayerTalkClass->GetGossipOptionAction(option) == ReturnInteraction && vision->MayBeginEpilogue(*player))
        {
            player->PlayerTalkClass->SendCloseGossip();
            vision->BeginEpilogue(*player);
        }
    }

private:
    void StartKrull()
    {
        std::list<Creature*> targets;
        me->GetCreatureListWithEntryInGrid(targets, Krull, 85.0f);
        for (auto* krull : targets)
            if (krull->IsAlive() && krull->GetDBTableGUIDLow() == KrullPath && krull->IsAIEnabled)
            {
                krull->AI()->DoAction(1);
                break;
            }
    }

    void ShowVorka(Player& player)
    {
        auto* vorka = me->FindNearestCreature(Vorka, 180.0f);
        if (!vorka || vorka->GetDBTableGUIDLow() != 356284 || vorka->CastSpell(vorka, VorkaBombardment, true) != SPELL_CAST_OK)
            return;
        _witnessedVorka = true;
        sCreatureTextMgr->SendChat(vorka, 3, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        player.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, VorkaEvent, 1);
    }

    uint32 _timer = 0;
    bool _headedDown = false;
    bool _atCourtyard = false;
    bool _witnessedVorka = false;
    bool _headedBack = false;
    bool _atStairs = false;
};

void Register()
{
    new map_karabor_vision();
    new player_karabor_transfers();
    new scene_karabor_epilogue();
    RegisterSpellScript(spell_karabor_clarity_elixir);
    RegisterSpellScript(spell_karabor_epilogue);
    RegisterCreatureAI(npc_karabor_vision_krull);
    RegisterCreatureAI(npc_karabor_vision_velen);
}
}

inline KaraborDefense::Progress* KaraborDefense::GetProgress(WorldObject const& actor)
{
    auto* instance = KaraborVision::Vision(actor);
    return instance && instance->GetData(KaraborVision::ScenarioId) == ScenarioId ? &instance->Defense : nullptr;
}

#endif
