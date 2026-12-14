#define KARABOR_VISION_SUPPORT_ONLY
#include "NativeKaraborVision.cpp"

void AddSC_wod_shadowmoon_valley();

namespace
{
void LoadKaraborDefenseFixture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1277 OR guid IN(357510,11253203,357427,352280)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719) OR SourceEntry IN(33255,33256)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE lfg_entrances AS SELECT * FROM legion_world.lfg_entrances");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE scenario_data AS SELECT * FROM legion_world.scenario_data WHERE MapID=1277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(720,864,877,878,880)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(149625,160909,161115,161154,173681,173752)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(74715,75358,72413,73395,79664,75145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=75358");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(72413,75145,7514500) AND source_type IN(0,9)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=80300");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=16292");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16292");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33255,33256)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33255,33256)");
    if (auto* migration = std::getenv("LEGION_KARABOR_DEFENSE_SQL"))
    {
        for (auto table : {"creature", "creature_template", "smart_scripts", "npc_spellclick_spells",
            "spell_scene", "spell_script_names", "spell_target_position", "conditions"})
        {
            auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The defense candidate requires isolated shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The defense candidate was missing");
        std::stringstream sql;
        for (std::string line; std::getline(input, line);)
            if (!line.starts_with("--"))
                sql << line << '\n';
        for (std::string statement; std::getline(sql, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadScenarioData();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPhaseDefinitions();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons();
    sMapMgr->InitInstanceIds();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 2000000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 2000000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCSpellClickSpells();
    sGossipDataStore->LoadGossipMenuItems();
    sGossipDataStore->LoadGossipMenu();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    (LootTemplates_Creature.*Access(BonusLootTableTag{}))();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellScene();
    sWaypointMgr->Load();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_shadowmoon_valley();
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckKaraborDefense()
{
    constexpr uint32 March = 33255, Quest = 33256, MapId = 1277;
    constexpr uint64 Arnokk = 385218, Kara = 357545, Yrel = 357767, Vorka = 357555, Raindash = 358020;
    auto loginSchema = LoginDatabase.Query("SELECT DATABASE()");
    Require(loginSchema && loginSchema->Fetch()[0].GetString() == "fixture_auth",
        "Use an isolated login database for the map acknowledgement");
    LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    LoginDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    LoadKaraborDefenseFixture();
    std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}, {MapId, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    auto pauseMapThread = [](Map& map)
    {
        map.SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[map.GetId()];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
    };
    auto& source = *sMapMgr->CreateBaseMap(Draenor);
    pauseMapThread(source);
    auto& parent = *sMapMgr->CreateBaseMap(MapId);
    pauseMapThread(parent);
    auto& maraad = FindEnemy(source, 357510);
    DungeonPlayer player(source, RACE_DRAENEI, 2876901);
    auto& session = *player.GetSession();
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    struct ProbeCleanup
    {
        DungeonPlayer& Player;
        WorldSession& Session;
        SessionMap& Sessions;
        Map& Source;
        Map* Defense = nullptr;
        std::set<ObjectGuid::LowType> Kills;
        bool Registered = false;

        ~ProbeCleanup()
        {
            if (Defense)
                for (auto spawn : Kills)
                    Defense->RemoveCreatureRespawnTime(spawn);
            if (!Registered)
                return;
            for (Map* map : {&Source, Defense})
            {
                if (!map)
                    continue;
                WorldSessionPtr queued;
                while (map->addSessQueue.next(queued))
                    queued.reset();
                map->m_sessions.erase(Session.GetAccountId());
            }
            Sessions.erase(Session.GetAccountId());
            Session.SetMap(nullptr);
        }
    } cleanup{player, session, sessions, source};
    Prepare(player);
    player.SetLevel(94);
    player.SetRewardedQuest(33837);
    UpdateQuestPhase(player, source, maraad);
    AcceptAt(player, source, maraad, March);
    Require(player.IsActiveQuest(March), "Maraad did not offer The Righteous March");
    Require(sessions.emplace(session.GetAccountId(), WorldSessionPtr(&session, [](WorldSession*) {})).second,
        "The defense probe cannot register the isolated travel session");
    cleanup.Registered = true;
    session.SetMap(&source);
    SelectQuestDialogue(player, maraad, 16292, 0);
    for (uint32 t = 0; t < 1000; t += 50)
    {
        maraad.Update(50);
        player.Update(50);
    }
    auto findScene = [&](uint32 expected)
    {
        uint32 active = 0;
        for (auto const& [instance, scene] : player.*Access(CostOfWarSceneInstancesTag{}))
            if (scene == expected)
                active = std::max(instance, active);
        return active;
    };
    auto trigger = [&](uint32 instance, std::string event)
    {
        WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
        packet.SceneInstanceID = instance;
        packet.Event = std::move(event);
        session.HandleSceneTriggerEvent(packet);
    };
    auto finishScene = [&](uint32 instance)
    {
        WorldPackets::Scene::SceneInstance playback{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
        playback.SceneInstanceID = instance;
        session.HandleScenePlaybackComplete(playback);
    };
    uint32 const flight = findScene(720);
    Require(flight && !player.GetQuestObjectiveData(March, 72458), "The original flight did not start");
    trigger(flight, "Teleport");
    Require(!player.HasPendingTeleport(), "Landing occurred before the flight combat event");
    trigger(flight, "Credit");
    trigger(flight, "Teleport");
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == MapId &&
        player.GetQuestObjectiveData(March, 72458) == 1, "The original landing did not select Defense of Karabor");
    session.HandleWorldPortAck();
    Require(player.IsInWorld() && player.GetMapId() == MapId, "The normal far acknowledgement did not enter the defense");
    auto& defense = *player.GetMap();
    cleanup.Defense = &defense;
    defense.SetMapStop();
    for (auto const& [area, thread] : static_cast<MapInstanced&>(parent)._zoneThreads)
        if (thread && thread->joinable())
            thread->join();
    auto* instance = defense.ToInstanceMap()->GetInstanceScript();
    auto* scenario = sScenarioMgr->GetScenario(defense.GetInstanceId());
    finishScene(flight);
    for (uint32 t = 0; t < 700; t += 50)
        player.Update(50);
    Require(scenario && instance && scenario->GetScenarioId() == 449 && scenario->GetCurrentStep() == 0 &&
        player.HasPhaseId(3460) && !player.HasPhaseId(3420), "The landing did not select the original defense phase");
    std::vector<Creature*> tracked;
    auto actor = [&](ObjectGuid::LowType spawn) -> Creature&
    {
        auto const* placement = sObjectMgr->GetCreatureData(spawn);
        Require(placement && placement->mapid == MapId, "Missing defense placement");
        defense.LoadGrid(placement->posX, placement->posY);
        auto match = [spawn](Creature const* npc)
        {
            return npc->GetDBTableGUIDLow() == spawn;
        };
        Creature* found = nullptr;
        Trinity::CreatureSearcher<decltype(match)> search(&player, found, match);
        defense.VisitGrid(placement->posX, placement->posY, 8.0f, search);
        if (!found)
            throw std::runtime_error("Original defense actor did not publish: " + std::to_string(spawn));
        if (std::ranges::find(tracked, found) == tracked.end())
            tracked.push_back(found);
        return *found;
    };
    auto locate = [&](Creature const& target)
    {
        defense.PlayerRelocation(&player, target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
    };
    auto tick = [&](uint32 duration)
    {
        for (uint32 t = 0; t < duration; t += 50)
        {
            GameTime::UpdateGameTimers();
            player.Update(50);
            instance->Update(50);
            for (auto* npc : tracked)
                npc->Update(50);
            defense.MoveAllCreaturesInMoveList();
        }
    };
    auto kill = [&](Creature& target, bool guardian)
    {
        Require(target.IsAlive(), "The private fixture reused a dead defense actor");
        CombatGuardian pet(player, defense);
        Unit& killer = guardian ? static_cast<Unit&>(pet) : static_cast<Unit&>(player);
        auto const damage = std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer)) + 1;
        Require(damage <= std::numeric_limits<uint32>::max(), "Defense fixture damage exceeded native representation");
        cleanup.Kills.insert(target.GetDBTableGUIDLow());
        auto dealt = killer.DealDamage(&target, uint32(damage));
        (player.*Access(BonusKillQueueTag{})).Update(100);
        std::cout << "OPEN defense kill " << target.GetDBTableGUIDLow() << " step " << scenario->GetCurrentStep()
            << " dealt " << dealt << " health " << target.GetHealth(&killer) << " flags "
            << target.GetUInt32Value(UNIT_FIELD_FLAGS) << " eligible " << (killer.GetCharmerOrOwnerPlayerOrPlayerItself() == &player)
            << " quest " << player.GetQuestStatus(Quest) << " prior " << player.GetQuestStatus(March) << '\n';
        Require(!target.IsAlive(), "One native lethal hit did not kill a defense actor");
    };
    auto& akama = actor(357516);
    RewardKarabor(player, defense, akama, *sQuestDataStore->GetQuestTemplate(March));
    AcceptAt(player, defense, akama, Quest);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Quest);
    Require(quest && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(quest, false) &&
        !player.HasPendingTeleport() && !findScene(878),
        "Akama did not start the fight inside the scenario");
    player.CompleteQuest(Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && !player.CanRewardQuest(quest, false),
        "A saved complete quest without the victory receipt could be rewarded");
    instance->OnPlayerEnter(&player);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE,
        "The old complete quest could not resume at the defense stage");
    std::cout << "OPEN defense after acceptance actor " << akama.GetScriptName() << " phase " << player.HasPhaseId(3460)
        << " indexed " << bool(ObjectAccessor::FindPlayer(&defense, player.GetGUID())) << " in world " << player.IsInWorld()
        << " alive " << player.IsAlive() << " spectator " << player.IsSpectator() << '\n';
    tick(1500);
    auto& arnokk = actor(Arnokk);
    locate(arnokk);
    bool const guardianFinisher = !std::getenv("LEGION_KARABOR_DEFENSE_PLAYER_KILL");
    kill(arnokk, guardianFinisher);
    Require(scenario->GetCurrentStep() == 1, "Arnokk's actual death did not unlock the harbor");
    for (auto spawn : {357564,357676,357677,357678,357679})
    {
        auto& reinforcement = actor(spawn);
        locate(reinforcement);
        kill(reinforcement, false);
    }
    Require(scenario->GetCurrentStep() == 1, "The five original grunts skipped meeting Yrel");
    auto& anchor = actor(Yrel);
    auto& kara = actor(Kara);
    auto& vorka = actor(Vorka);
    auto& dragon = actor(Raindash);
    auto& firstWave = actor(357825);
    std::array<ObjectGuid::LowType, 24> const waveSpawns{
        357825,357826,357827,357846,357801,357802,357803,357869,357828,357829,357847,357848,
        357804,357805,357870,357871,357849,357852,357853,357824,357854,357855,357857,357865};
    cleanup.Kills.insert(waveSpawns.begin(), waveSpawns.end());
    std::vector<Creature*> waves;
    for (auto spawn : waveSpawns)
        waves.push_back(&actor(spawn));
    locate(dragon);
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = dragon.GetGUID();
    session.HandleSpellClick(click);
    Require(!findScene(877) && !player.HasPendingTeleport(), "Raindash was available before the battle");
    locate(anchor);
    tick(3500);
    Require(scenario->GetCurrentStep() == 2 && kara.HasAura(160909) && player.GetMaxPower(POWER_ALTERNATE) == 100 &&
        firstWave.IsVisible() && firstWave.isInCombat(), "Yrel did not start the real energy aura and first attackers");
    std::cout << "OPEN defense energy " << player.GetPower(POWER_ALTERNATE) << '\n';
    for (uint32 t = 0; t < 120000 && scenario->GetCurrentStep() == 2 && player.IsAlive(); t += 500)
        try
        {
            tick(500);
            if (t % 1500 == 0 && player.GetPower(POWER_ALTERNATE) < 70)
                for (auto* wave : waves)
                    if (wave->IsAlive() && wave->IsVisible() && wave->isInCombat())
                        kill(*wave, true);
        }
        catch (...)
        {
            std::cout << "OPEN defense energy interruption at " << player.GetPower(POWER_ALTERNATE)
                << " after " << t << " ms\n";
            throw;
        }
    std::cout << "OPEN defense after energy stage " << scenario->GetCurrentStep() << " power "
        << player.GetPower(POWER_ALTERNATE) << " alive " << player.IsAlive() << " aura "
        << player.HasAura(160936) << " kara " << kara.IsAlive() << '\n';
    Require(player.IsAlive() && scenario->GetCurrentStep() == 3 && !player.HasAura(160936) && !findScene(864),
        "K'ara did not empower before the real Vorka combat");
    tick(8000);
    locate(vorka);
    Require(!vorka.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE), "Vorka was never made attackable");
    kill(vorka, guardianFinisher);
    tick(1000);
    uint32 const triumph = findScene(864);
    Require(scenario->IsCompleted(false) && triumph && !player.GetQuestObjectiveData(Quest, 73772),
        "Vorka's death should first publish the Triumph scene");
    finishScene(triumph);
    Require(player.GetQuestObjectiveData(Quest, 73772) == 1 && player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE,
        "The Triumph scene did not make the defense ready to turn in");
    locate(dragon);
    session.HandleSpellClick(click);
    tick(500);
    uint32 const departure = findScene(877);
    Require(departure && !player.HasPendingTeleport(), "The real dragon click did not publish the flight alone");
    finishScene(departure);
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Draenor,
        "The original flight acknowledgement did not request Embaari Village");
    session.HandleWorldPortAck();
    Require(player.GetMap() == &source && findScene(878), "The return acknowledgement did not publish the Embaari celebration");
    auto& yrel = FindEnemy(source, 357427);
    UpdateQuestPhase(player, source, yrel);
    Require(player.HasPhaseId(4996) && player.InSamePhase(&yrel), "The completed defense did not expose Embaari Yrel");
    RewardKarabor(player, source, yrel, *quest);
    finishScene(departure);
    Require(player.GetQuestRewardStatus(Quest) && !player.HasPendingTeleport(),
        "Repeating the departure scene changed the rewarded attempt");
    std::cout << "PASS quest 33256 actual landing, waves, Vorka, both final scenes and Yrel reward\n";
}

}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        CheckKaraborDefense();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
