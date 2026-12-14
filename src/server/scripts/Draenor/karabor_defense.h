#ifndef LEGIONCORE_KARABOR_DEFENSE_H
#define LEGIONCORE_KARABOR_DEFENSE_H

namespace KaraborDefense
{
constexpr uint32 MapId = 1277;
constexpr uint32 ScenarioId = 449;
constexpr uint32 QuestId = 33256;
constexpr uint32 March = 33255;
constexpr uint32 MarchCredit = 72458;
constexpr uint32 DefenseCredit = 73772;
constexpr uint16 Entrance = 4729;
constexpr uint16 FirstGraveyard = 4773;
constexpr uint16 HarborGraveyard = 4772;
constexpr ObjectGuid::LowType OutdoorAkama = 11253203;
constexpr ObjectGuid::LowType EntranceAkama = 357516;
constexpr ObjectGuid::LowType HarborYrel = 357767;
constexpr ObjectGuid::LowType HarborKara = 357545;
constexpr ObjectGuid::LowType HarborVorka = 357555;
constexpr ObjectGuid::LowType HarborRaindash = 358020;
constexpr ObjectGuid::LowType EmbaariYrel = 357427;
constexpr uint32 Arnokk = 75358;
constexpr uint32 Yrel = 73395;
constexpr uint32 Kara = 79664;
constexpr uint32 Vorka = 74715;
constexpr uint32 Raindash = 80300;
constexpr uint32 KaraEnergy = 160909;
constexpr uint32 KaraEnergyDisplay = 160936;
constexpr uint32 KaraBenevolence = 149699;
constexpr uint32 KaraDefense = 161154;
constexpr uint32 KaraTriumph = 161115;
constexpr uint32 TriumphScene = 864;
constexpr uint32 TriumphPackage = 1017;
constexpr uint32 MeetYrel = 40077;
constexpr uint32 KaraEmpowered = 40209;
constexpr uint32 VorkaDefeated = 40049;
constexpr uint32 Departure = 173681;
constexpr uint32 DepartureScene = 877;
constexpr uint32 DeparturePackage = 1030;
constexpr uint32 Celebration = 173694;
constexpr uint32 CelebrationConversation = 173739;

constexpr uint32 AtArnokk = 0;
constexpr uint32 AtHarbor = 1;
constexpr uint32 AtKara = 2;
constexpr uint32 AtVorka = 3;

Scenario* GetScenario(Player const& player)
{
    if (player.GetMapId() != MapId)
        return nullptr;
    auto* scenario = sScenarioMgr->GetScenario(player.GetInstanceId());
    return scenario && scenario->GetScenarioId() == ScenarioId ? scenario : nullptr;
}

bool Enter(Player& player)
{
    auto const* placement = sWorldSafeLocsStore.LookupEntry(Entrance);
    if (!placement || placement->MapID != MapId || player.HasPendingTeleport())
        return false;

    uint32 const previousScenario = player.GetScenarioId();
    player.SetScenarioId(ScenarioId);
    if (player.TeleportTo(MapId, placement->Loc.X, placement->Loc.Y, placement->Loc.Z, 3.664f))
        return true;

    player.SetScenarioId(previousScenario);
    TC_LOG_WARN("scripts", "Defense of Karabor: could not request the scenario transfer");
    return false;
}

using Receipt = std::shared_ptr<QuestCancellationReceipt const>;

std::mutex ReturnsMutex;
std::unordered_map<ObjectGuid, Receipt> Returns;

bool RequestReturn(Player& player, bool complete)
{
    // The celebration scene's actor 12559 supplies the Embaari arrival area.
    auto const* placement = sObjectMgr->GetCreatureData(EmbaariYrel);
    if (!placement || placement->id != Yrel || placement->mapid != 1116 || player.HasPendingTeleport())
        return false;
    auto receipt = player.GetQuestCancellationReceipt(QuestId);
    if (complete && (!receipt || receipt->load()))
        return false;
    if (!player.TeleportTo(placement->mapid, 942.743f, -824.516f, -28.8338f, 3.95473f))
        return false;

    if (complete)
    {
        std::lock_guard lock(ReturnsMutex);
        Returns.insert_or_assign(player.GetGUID(), std::move(receipt));
    }
    return true;
}

void RemoveEnergy(Player& player)
{
    player.RemoveAurasDueToSpell(KaraEnergyDisplay);
    player.RemoveAurasDueToSpell(KaraBenevolence);
    player.RemoveAurasDueToSpell(KaraDefense);
}

using Spawn = ObjectGuid::LowType;

// Each lane uses the original harbor placements in the 7.3.5 world data.
constexpr std::array<std::array<Spawn, 4>, 6> HarborWaves{{
    {357825, 357826, 357827, 357846},
    {357801, 357802, 357803, 357869},
    {357828, 357829, 357847, 357848},
    {357804, 357805, 357870, 357871},
    {357849, 357852, 357853, 357824},
    {357854, 357855, 357857, 357865},
}};

bool IsHarborWaveActor(Spawn spawn)
{
    return std::ranges::any_of(HarborWaves, [spawn](auto const& wave)
    {
        return std::ranges::find(wave, spawn) != wave.end();
    });
}

class Progress
{
public:
    explicit Progress(InstanceMap& map) : _map(map) { }

    void OnPlayerEnter(Player& player)
    {
        if (!GetScenario(player) || player.GetTeam() != ALLIANCE)
            return;

        if ((_owner.IsEmpty() && (player.GetQuestObjectiveData(March, MarchCredit) ||
            player.GetQuestRewardStatus(March))) || player.GetGUID() == _owner)
        {
            _owner = player.GetGUID();
            if (player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !player.GetQuestObjectiveData(QuestId, DefenseCredit))
                player.IncompleteQuest(QuestId);
            if (!player.HasSceneStatus(DepartureScene, SCENE_LAUNCH))
                _departureRequested = false;
        }
    }

    void OnPlayerLeave(Player& player)
    {
        if (player.GetGUID() == _owner)
            RemoveEnergy(player);
    }

    void OnAkamaAcceptance(Player& player, Creature const& akama)
    {
        if (akama.GetDBTableGUIDLow() == EntranceAkama && GetScenario(player) && player.GetTeam() == ALLIANCE &&
            player.GetQuestRewardStatus(March) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            (_owner.IsEmpty() || player.GetGUID() == _owner))
            _owner = player.GetGUID();
    }

    void OnCreatureCreate(Creature& actor)
    {
        switch (auto const spawn = actor.GetDBTableGUIDLow())
        {
            case EntranceAkama:
            case HarborYrel:
            case HarborKara:
            case HarborVorka:
            case HarborRaindash:
                _actors.insert_or_assign(spawn, actor.GetGUID());
                if (spawn == HarborVorka)
                {
                    actor.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    actor.SetReactState(REACT_PASSIVE);
                }
                if (spawn == HarborRaindash && !_victoryWitnessed)
                    actor.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                break;
            default:
                if (IsHarborWaveActor(spawn))
                {
                    _actors.insert_or_assign(spawn, actor.GetGUID());
                    actor.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    actor.SetReactState(REACT_PASSIVE);
                    actor.SetVisible(false);
                }
                break;
        }
    }

    Player* GetDefender(bool canBeComplete = false) const
    {
        auto* player = ObjectAccessor::FindPlayer(&_map, _owner);
        if (!player || !player->IsInWorld() || !player->IsAlive() || player->IsSpectator() ||
            player->HasPendingTeleport() || !GetScenario(*player))
            return nullptr;
        auto const status = player->GetQuestStatus(QuestId);
        if (status != QUEST_STATUS_INCOMPLETE && (!canBeComplete || status != QUEST_STATUS_COMPLETE))
            return nullptr;
        return player;
    }

    bool CanDepart(Player& player) const
    {
        auto* scenario = GetScenario(player);
        return GetDefender(true) == &player && scenario && scenario->IsCompleted(false) &&
            _victoryWitnessed && !_departureRequested;
    }

    void MarkDeparture() { _departureRequested = true; }

    bool CanFight(Creature const& actor, Player const& player) const
    {
        auto* scenario = GetScenario(player);
        if (!scenario)
            return false;
        if (actor.GetEntry() == Vorka)
            return scenario->GetCurrentStep() == AtVorka && _vorkaReleased;
        return scenario->GetCurrentStep() == AtArnokk;
    }

    bool IsAttacker(WorldObject const& actor) const { return _enemies.contains(actor.GetGUID()); }

    void FinishDeparture(Player& player)
    {
        if (_departureRequested && GetDefender(true) == &player && player.HasSceneStatus(DepartureScene, SCENE_COMPLETE))
            _departureFinished = RequestReturn(player, true);
    }

    void FinishTriumph(Player& player)
    {
        auto* scenario = GetScenario(player);
        if (!_victoryStarted || _victoryWitnessed || !scenario || !scenario->IsCompleted(false) ||
            GetDefender() != &player || !player.HasSceneStatus(TriumphScene, SCENE_COMPLETE))
            return;

        _victoryWitnessed = true;
        player.KilledMonsterCredit(DefenseCredit);
        Say(HarborYrel, 82762, player);
        if (auto* raindash = FindActor(HarborRaindash))
            raindash->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void TickEnergy(Player& player, Creature& kara)
    {
        auto* scenario = GetScenario(player);
        if (GetDefender() != &player || !scenario || scenario->GetCurrentStep() != AtKara ||
            kara.GetDBTableGUIDLow() != HarborKara || !kara.IsAlive() || !player.IsWithinDistInMap(&kara, 65.0f))
            return;

        uint32 const maxEnergy = player.GetMaxPower(POWER_ALTERNATE);
        if (!maxEnergy)
            return;
        _energy = std::min(_energy + 1, maxEnergy);
        player.SetPower(POWER_ALTERNATE, _energy);
        if (_energy == 75)
            kara.CastSpell(&kara, KaraDefense, true);
    }

    void OnUnitDeath(Unit& victim)
    {
        _enemies.erase(victim.GetGUID());
        auto* player = GetDefender();
        if (!player)
            return;
        auto* scenario = GetScenario(*player);
        auto* actor = victim.ToCreature();
        if (actor && actor->GetDBTableGUIDLow() == HarborVorka && scenario->GetCurrentStep() == AtVorka &&
            player->IsWithinDistInMap(actor, 120.0f))
        {
            player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, VorkaDefeated, 1);
            if (scenario->IsCompleted(false))
                StartTriumph(*player);
        }
    }

    void Update(uint32 diff)
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 1000;

        auto* owner = ObjectAccessor::FindPlayer(&_map, _owner);
        if (owner && owner->IsInWorld() && !owner->HasPendingTeleport() && _started && !owner->IsActiveQuest(QuestId))
        {
            RemoveEnergy(*owner);
            RequestReturn(*owner, false);
            return;
        }

        auto* player = GetDefender(true);
        if (!player)
            return;

        auto* scenario = GetScenario(*player);
        if (scenario->IsCompleted(false))
        {
            if (!_victoryWitnessed)
                StartTriumph(*player);
            if (_departureRequested && !_departureFinished && player->HasSceneStatus(DepartureScene, SCENE_COMPLETE))
                FinishDeparture(*player);
            return;
        }

        uint32 const step = scenario->GetCurrentStep();
        if (!_started)
        {
            _started = true;
            Say(EntranceAkama, 82580, *player);
        }

        if (step != _step)
        {
            if (step == AtHarbor)
                Say(EntranceAkama, 82581, *player);
            _step = step;
        }

        if (step == AtHarbor)
            MeetHarborYrel(*player);
        else if (step == AtKara)
            DefendKara(*player);
        else if (step == AtVorka)
            ReleaseVorka(*player);
    }

private:
    Creature* FindActor(Spawn spawn) const
    {
        auto it = _actors.find(spawn);
        return it == _actors.end() ? nullptr : _map.GetCreature(it->second);
    }

    void Say(Spawn spawn, uint32 text, Player& player) const
    {
        if (auto* actor = FindActor(spawn))
            actor->MonsterSay(text, LANG_UNIVERSAL, player.GetGUID());
    }

    void MeetHarborYrel(Player& player)
    {
        auto* yrel = FindActor(HarborYrel);
        if (!yrel || !player.IsWithinDistInMap(yrel, 12.0f) || !player.IsWithinLOSInMap(yrel))
            return;
        player.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, MeetYrel, 1);
    }

    void DefendKara(Player& player)
    {
        auto* kara = FindActor(HarborKara);
        if (!kara || !kara->IsAlive() || !player.IsWithinDistInMap(kara, 65.0f))
            return;

        uint32 const maxEnergy = player.GetMaxPower(POWER_ALTERNATE);
        if (maxEnergy && _energy >= maxEnergy && _wave == HarborWaves.size())
        {
            kara->RemoveAurasDueToSpell(KaraEnergy);
            RemoveEnergy(player);
            Say(HarborYrel, 82584, player);
            player.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, KaraEmpowered, 1);
            return;
        }

        if (!kara->HasAura(KaraEnergy))
        {
            if (kara->CastSpell(kara, KaraEnergy, true) != SPELL_CAST_OK || !kara->HasAura(KaraEnergy))
                return;
            Say(HarborYrel, 82583, player);
        }
        if (!player.HasAura(KaraBenevolence))
            player.CastSpell(&player, KaraBenevolence, true);

        if (_wave >= HarborWaves.size())
            return;
        if (_wave && _energy < _wave * 15)
            return;

        std::array<Creature*, HarborWaves.front().size()> enemies{};
        std::size_t next = 0;
        for (auto spawn : HarborWaves[_wave])
        {
            auto const* point = sObjectMgr->GetCreatureData(spawn);
            if (!point || point->mapid != MapId)
                break;
            _map.LoadGrid(point->posX, point->posY);
            auto* enemy = FindActor(spawn);
            if (!enemy || !enemy->IsAlive())
                break;
            enemies[next++] = enemy;
        }
        if (next != enemies.size())
        {
            if (!_waveFailureReported)
                TC_LOG_WARN("scripts", "Defense of Karabor: could not find every actor in harbor wave %u", uint32(_wave + 1));
            _waveFailureReported = true;
            return;
        }

        for (auto* enemy : enemies)
        {
            _enemies.insert(enemy->GetGUID());
            enemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            enemy->SetVisible(true);
            enemy->SetReactState(REACT_AGGRESSIVE);
            if (enemy->IsAIEnabled)
                enemy->AI()->AttackStart(&player);
        }
        _waveFailureReported = false;
        ++_wave;
    }

    void ReleaseVorka(Player& player)
    {
        auto* vorka = FindActor(HarborVorka);
        auto* yrel = FindActor(HarborYrel);
        if (!vorka || !yrel || _vorkaReleased || !player.IsWithinDistInMap(vorka, 180.0f))
            return;
        _vorkaReleased = true;
        vorka->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        vorka->SetReactState(REACT_AGGRESSIVE);
        vorka->GetMotionMaster()->MoveJump(yrel->GetNearPosition(7.0f, 1.5708f), 22.0f, 18.0f, 1);
        vorka->MonsterYell(81973, LANG_UNIVERSAL, player.GetGUID());
    }

    void StartTriumph(Player& player)
    {
        if (_victoryStarted && player.HasSceneStatus(TriumphScene, SCENE_LAUNCH))
            return;
        auto* kara = FindActor(HarborKara);
        if (!kara || kara->CastSpell(kara, KaraTriumph, true) != SPELL_CAST_OK)
            return;
        _victoryStarted = player.HasSceneStatus(TriumphScene, SCENE_LAUNCH);
        for (auto guid : _enemies)
            if (auto* enemy = _map.GetCreature(guid))
            {
                enemy->SetVisible(false);
                enemy->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                enemy->SetReactState(REACT_PASSIVE);
                enemy->CombatStop(true);
            }
        _enemies.clear();
    }

    InstanceMap& _map;
    ObjectGuid _owner;
    std::unordered_map<Spawn, ObjectGuid> _actors;
    std::set<ObjectGuid> _enemies;
    uint32 _timer = 0;
    uint32 _step = AtArnokk;
    uint32 _energy = 0;
    std::size_t _wave = 0;
    bool _started = false;
    bool _vorkaReleased = false;
    bool _victoryStarted = false;
    bool _victoryWitnessed = false;
    bool _waveFailureReported = false;
    bool _departureRequested = false;
    bool _departureFinished = false;
};

Progress* GetProgress(WorldObject const& actor);

struct npc_karabor_defense_enemy : ScriptedAI
{
    explicit npc_karabor_defense_enemy(Creature* actor) : ScriptedAI(actor) { }

    void Reset() override { _events.Reset(); }

    void EnterCombat(Unit*) override
    {
        if (me->GetEntry() == Arnokk)
        {
            Talk(1);
            _events.ScheduleEvent(151732, 4000);
            _events.ScheduleEvent(151766, 9000);
        }
        else if (me->GetEntry() == Vorka)
        {
            _events.ScheduleEvent(150278, 4000);
            _events.ScheduleEvent(152247, 8000);
        }
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* defense = GetProgress(*me);
        if (!defense)
            return;
        auto* player = defense->GetDefender();
        if (!player || !defense->CanFight(*me, *player) ||
            (damage >= me->GetHealth(attacker) && attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != player))
            damage = 0;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == 1)
            if (auto* defense = GetProgress(*me))
                if (auto* target = defense->GetDefender())
                {
                    me->SetHomePosition(me->GetPosition());
                    AttackStart(target);
                    me->AddThreat(target, 1.0f);
                }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        if (uint32 spell = _events.ExecuteEvent())
        {
            DoCastVictim(spell);
            _events.ScheduleEvent(spell, 10000);
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

class spell_karabor_kara_energy : public AuraScript
{
    PrepareAuraScript(spell_karabor_kara_energy);

    void Tick(AuraEffect const*)
    {
        auto* kara = GetTarget()->ToCreature();
        if (kara)
            if (auto* defense = GetProgress(*kara))
                if (auto* player = defense->GetDefender())
                    defense->TickEnergy(*player, *kara);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_karabor_kara_energy::Tick, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_karabor_kara_defense : public SpellScript
{
    PrepareSpellScript(spell_karabor_kara_defense);

    void SelectAttackers(std::list<WorldObject*>& targets)
    {
        if (auto* defense = GetProgress(*GetCaster()))
            targets.remove_if([defense](WorldObject const* actor) { return !defense->IsAttacker(*actor); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_karabor_kara_defense::SelectAttackers,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_karabor_kara_defense::SelectAttackers,
            EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class spell_karabor_defense_scenes : public SpellScript
{
    PrepareSpellScript(spell_karabor_defense_scenes);

    void SelectViewer(std::list<WorldObject*>& targets)
    {
        if (auto* defense = GetProgress(*GetCaster()))
        {
            auto* player = defense->GetDefender();
            targets.remove_if([player](WorldObject const* actor) { return actor != player; });
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_karabor_defense_scenes::SelectViewer,
            EFFECT_ALL, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

class spell_karabor_defense_departure : public SpellScript
{
    PrepareSpellScript(spell_karabor_defense_departure);

    SpellCastResult Check()
    {
        auto* dragon = GetCaster()->ToCreature();
        auto* player = GetExplTargetUnit() ? GetExplTargetUnit()->ToPlayer() : nullptr;
        if (!dragon || dragon->GetDBTableGUIDLow() != HarborRaindash || !player ||
            !player->IsWithinDistInMap(dragon, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(dragon))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto* defense = GetProgress(*player);
        return defense && defense->CanDepart(*player) ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void Play(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* player = GetHitPlayer();
        auto* defense = player ? GetProgress(*player) : nullptr;
        if (!defense || !defense->CanDepart(*player))
            return;

        Position start = GetCaster()->GetPosition();
        player->SendSpellScene(DepartureScene, GetSpellInfo(), true, &start);
        if (player->HasSceneStatus(DepartureScene, SCENE_LAUNCH))
            defense->MarkDeparture();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_karabor_defense_departure::Check);
        OnEffectHitTarget += SpellEffectFn(spell_karabor_defense_departure::Play, EFFECT_0, SPELL_EFFECT_ACTIVATE_SCENE3);
    }
};

class scene_karabor_defense : public SceneTriggerScript
{
public:
    scene_karabor_defense() : SceneTriggerScript("scene_karabor_defense") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        if (event != "complete")
            return true;
        if (auto* defense = GetProgress(*player))
        {
            if (scene->MiscValue == TriumphScene && scene->SceneScriptPackageID == TriumphPackage)
                defense->FinishTriumph(*player);
            else if (scene->MiscValue == DepartureScene && scene->SceneScriptPackageID == DeparturePackage)
                defense->FinishDeparture(*player);
        }
        return true;
    }
};

class player_karabor_defense_return : public PlayerScript
{
public:
    player_karabor_defense_return() : PlayerScript("player_karabor_defense_return") { }

    void OnMapChanged(Player* player) override
    {
        Receipt receipt;
        {
            std::lock_guard lock(ReturnsMutex);
            auto it = Returns.find(player->GetGUID());
            if (it == Returns.end())
                return;
            receipt = std::move(it->second);
            Returns.erase(it);
        }
        if (receipt->load() || receipt != player->GetQuestCancellationReceipt(QuestId) || player->GetMapId() != 1116 ||
            player->GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE ||
            player->GetExactDist(942.743f, -824.516f, -28.8338f) >= 8.0f)
            return;

        player->UnbindInstance(MapId, DIFFICULTY_N_SCENARIO);
        player->CastSpell(player, Celebration, true);
        player->CastSpell(player, CelebrationConversation, true);
    }

    void OnLogout(Player* player) override
    {
        std::lock_guard lock(ReturnsMutex);
        Returns.erase(player->GetGUID());
    }
};

class npc_karabor_defense_akama : public CreatureScript
{
public:
    npc_karabor_defense_akama() : CreatureScript("npc_karabor_defense_akama") { }

    bool OnQuestAccept(Player* player, Creature* akama, Quest const* quest) override
    {
        if (quest->GetQuestId() != QuestId)
            return false;
        if (auto* defense = GetProgress(*akama))
            defense->OnAkamaAcceptance(*player, *akama);
        if (CanEnter(*player, *akama))
            Enter(*player);
        return true;
    }

    bool OnGossipHello(Player* player, Creature* akama) override
    {
        if (!CanEnter(*player, *akama))
            return false;
        if (auto const* text = sBroadcastTextStore.LookupEntry(82581))
        {
            player->PlayerTalkClass->ClearMenus();
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None,
                sDB2Manager.GetBroadcastTextValue(text, player->GetSession()->GetSessionDbcLocale(), player->getGender()),
                GOSSIP_SENDER_MAIN, 1);
            player->SendPreparedGossip(akama);
            return true;
        }
        return false;
    }

    bool OnGossipSelect(Player* player, Creature* akama, uint32, uint32 option) override
    {
        if (!CanEnter(*player, *akama) || option != 0)
            return false;
        player->PlayerTalkClass->SendCloseGossip();
        return Enter(*player);
    }

private:
    static bool CanEnter(Player const& player, Creature const& akama)
    {
        return player.GetMapId() == 1116 && player.GetTeam() == ALLIANCE && player.IsAlive() &&
            akama.GetDBTableGUIDLow() == OutdoorAkama && player.IsActiveQuest(QuestId) &&
            !player.GetQuestObjectiveData(QuestId, DefenseCredit) &&
            player.IsWithinDistInMap(&akama, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&akama);
    }
};

void Register()
{
    RegisterAuraScript(spell_karabor_kara_energy);
    RegisterSpellScript(spell_karabor_kara_defense);
    RegisterSpellScript(spell_karabor_defense_scenes);
    RegisterSpellScript(spell_karabor_defense_departure);
    RegisterCreatureAI(npc_karabor_defense_enemy);
    new scene_karabor_defense();
    new player_karabor_defense_return();
    new npc_karabor_defense_akama();
}
}

#endif
