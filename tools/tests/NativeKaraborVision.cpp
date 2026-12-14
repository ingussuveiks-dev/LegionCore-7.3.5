#define DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
#include "NativeDraenorLevelingCombat.cpp"

#include "AchievementMgr.h"
#include "AreaTriggerData.h"
#include "GameTime.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "MapManager.h"
#include "ScenarioMgr.h"
#include "WaypointManager.h"
#include <thread>

namespace KaraborVision { void Register(); }

namespace
{
void RewardKarabor(DungeonPlayer& player, Map& map, Creature& at, Quest const& quest)
{
    UpdateQuestPhase(player, map, at);
    Require(player.InSamePhase(&at) && at.hasInvolvedQuest(quest.GetQuestId()),
        "The original reward actor or its phase was unavailable");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest.GetQuestId();
    reward.QuestGiverGUID = at.GetGUID();
    reward.ItemChoiceID = ChooseReward(player, quest);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    for (uint32 item : quest.RewardItemId)
        if (item && player.GetItemCount(item))
            player.DestroyItemCount(item, player.GetItemCount(item), true);
    if (reward.ItemChoiceID && player.GetItemCount(reward.ItemChoiceID))
        player.DestroyItemCount(reward.ItemChoiceID, player.GetItemCount(reward.ItemChoiceID), true);
    Require(player.GetQuestRewardStatus(quest.GetQuestId()) && player.GetMoney() == money,
        "The original actor did not grant one reward");
}

void LoadKaraborVisionFixture()
{
    auto verify = [](char const* table)
    {
        auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "Karabor candidate requires a shadow SQL table");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(355778,11075607) OR map=1277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719) OR (SourceTypeOrReferenceId=19 AND SourceEntry=33059)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE lfg_entrances AS SELECT * FROM legion_world.lfg_entrances");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE scenario_data AS SELECT * FROM legion_world.scenario_data WHERE MapID=1277");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=674");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger IN(161135,161144)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(161135,161144)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(74023,79043,79522,79560)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoint_data AS SELECT * FROM legion_world.waypoint_data WHERE id=356085");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE criteria_id IN(24539,24541,24542,24543)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=33059");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=33059");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon AS SELECT * FROM legion_world.quest_template_addon");
    if (auto* migration = std::getenv("LEGION_KARABOR_VISION_SQL"))
    {
        for (auto table : {"creature", "gameobject", "phase_definitions", "conditions", "creature_template", "instance_template",
            "lfg_entrances", "spell_scene", "spell_linked_spell", "spell_script_names", "quest_template_addon"})
            verify(table);
        std::ifstream input(migration);
        Require(bool(input), "Karabor migration is missing");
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
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellScene();
    sWaypointMgr->Load();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    KaraborVision::Register();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void CheckKaraborVision()
{
    constexpr uint32 Quest = 33059, MapId = 1277;
    LoadKaraborVisionFixture();
    std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}, {MapId, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    auto stopMapThread = [](Map& map)
    {
        map.SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[map.GetId()];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
    };
    auto& source = *sMapMgr->CreateBaseMap(Draenor);
    stopMapThread(source);
    auto& parent = *sMapMgr->CreateBaseMap(MapId);
    stopMapThread(parent);
    auto& originalVelen = FindEnemy(source, 355778);
    DungeonPlayer player(source, RACE_DRAENEI, 2876900);
    auto& session = *player.GetSession();
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    struct ProbeCleanup
    {
        DungeonPlayer& Player;
        WorldSession& Session;
        SessionMap& Sessions;
        Map& Source;
        Map* Vision = nullptr;
        bool Registered = false;

        ~ProbeCleanup()
        {
            if (auto count = Player.GetItemCount(111591))
                Player.DestroyItemCount(111591, count, true);
            if (Vision)
                Vision->RemoveCreatureRespawnTime(356085);
            if (!Registered)
                return;
            for (Map* map : {&Source, Vision})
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
    auto const* quest = sQuestDataStore->GetQuestTemplate(Quest);
    Require(quest && !player.CanTakeQuest(quest, false), "The vision was available before The Clarity Elixir");
    player.SetRewardedQuest(33076);
    UpdateQuestPhase(player, source, originalVelen);
    std::cout << "OPEN vision offer native " << bool(quest) << " phase " << player.InSamePhase(&originalVelen)
              << " active " << player.IsActiveQuest(Quest) << " source item " << quest->SourceItemId
              << " can take " << player.CanTakeQuest(quest, false) << " can add " << player.CanAddQuest(quest, false)
              << " npc flag " << originalVelen.GetUInt32Value(UNIT_FIELD_NPC_FLAGS) << " zone " << player.GetZoneId() << '\n';
    AcceptAt(player, source, originalVelen, Quest);
    Item* elixir = player.GetItemByEntry(111591);
    Require(elixir && player.IsActiveQuest(Quest), "Moonwillow Velen did not issue the original elixir");
    Require(sessions.emplace(session.GetAccountId(), WorldSessionPtr(&session, [](WorldSession*) {})).second,
        "The vision probe cannot register the isolated travel session");
    cleanup.Registered = true;
    session.SetMap(&source);

    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = elixir->GetGUID();
    use.bagIndex = elixir->GetBagSlot();
    use.slot = elixir->GetSlot();
    use.Cast.SpellID = 161135;
    session.HandleUseItemOpcode(use);
    for (uint32 t = 0; t < 3000 && !player.HasPendingTeleport(); t += 50)
        player.Update(50);
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == MapId &&
        !player.GetQuestObjectiveData(Quest, 79803), "The elixir did not request the real vision transfer without premature completion");
    session.HandleWorldPortAck();
    Require(player.IsInWorld() && player.GetMapId() == MapId, "The normal far acknowledgement did not enter Karabor");
    auto& vision = *player.GetMap();
    cleanup.Vision = &vision;
    vision.SetMapStop();
    for (auto const& [area, thread] : static_cast<MapInstanced&>(parent)._zoneThreads)
        if (thread && thread->joinable())
            thread->join();
    auto* scenario = sScenarioMgr->GetScenario(vision.GetInstanceId());
    Require(scenario && scenario->GetScenarioId() == 450 && scenario->GetCurrentStep() == 0 &&
        player.GetQuestObjectiveData(Quest, 79802) == 1, "The actual entry did not select the right scenario and single elixir objective");

    if (std::getenv("LEGION_KARABOR_VISION_ABANDON"))
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = uint8(player.FindQuestSlot(Quest));
        session.HandleQuestLogRemoveQuest(abandon);
        vision.ToInstanceMap()->GetInstanceScript()->Update(1000);
        Require(!player.IsActiveQuest(Quest) && player.IsBeingTeleportedFar() &&
            player.GetTeleportDest().GetMapId() == Draenor, "Abandonment did not start a return without the quest");
        session.HandleWorldPortAck();
        Require(player.GetMap() == &source && !player.GetQuestObjectiveData(Quest, 79803) &&
            !player.GetQuestRewardStatus(Quest) && player.GetExactDist(&originalVelen) < 8.0f,
            "Abandonment did not return to Moonwillow without giving the witness credit");
        std::cout << "PASS quest 33059 native abandonment and acknowledged return without quest credit\n";
        return;
    }

    for (uint32 t = 0; t < 700; t += 50)
        player.Update(50);
    auto findVisionActor = [&](ObjectGuid::LowType spawn) -> Creature&
    {
        auto const* placement = sObjectMgr->GetCreatureData(spawn);
        Require(placement && placement->mapid == MapId, "The original Karabor placement is missing");
        vision.LoadGrid(placement->posX, placement->posY);
        std::list<Creature*> targets;
        player.GetCreatureListWithEntryInGrid(targets, placement->id, 250.0f);
        auto found = std::find_if(targets.begin(), targets.end(), [spawn](Creature const* npc)
        {
            return npc->GetDBTableGUIDLow() == spawn;
        });
        Require(found != targets.end(), "The original Karabor actor was not published on the instance grid");
        return **found;
    };
    auto& velen = findVisionActor(355801);
    auto& krull = findVisionActor(356085);
    auto& vorka = findVisionActor(356284);
    auto& yrel = findVisionActor(355802);
    auto tick = [&](uint32 duration)
    {
        for (uint32 t = 0; t < duration; t += 50)
        {
            GameTime::UpdateGameTimers();
            player.Update(50);
            velen.Update(50);
            krull.Update(50);
            vorka.Update(50);
            yrel.Update(50);
            vision.MoveAllCreaturesInMoveList();
        }
    };
    tick(1500);
    Require(player.HasPhaseId(3420) && !player.HasPhaseId(3460) && player.InSamePhase(&velen),
        "The native phase did not select only the vision population");
    std::cout << "OPEN vision before courtyard step " << scenario->GetCurrentStep() << " player Y " << player.GetPositionY()
              << " Krull Y " << krull.GetPositionY() << " flags " << krull.GetUInt32Value(UNIT_FIELD_FLAGS)
              << " AI " << (krull.IsAIEnabled ? typeid(*krull.AI()).name() : "disabled") << '\n';
    Require(krull.IsAlive() && krull.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "A fresh instance did not start with the live, protected Krull");
    vision.PlayerRelocation(&player, 579.56946f, -3073.7153f, 59.603985f, 4.712389f);
    for (uint32 t = 0; t < 30000 && krull.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE); t += 100)
        tick(100);
    std::cout << "OPEN vision courtyard " << unsigned(scenario->GetCurrentStep()) << " Velen " << velen.GetPositionY()
              << " Krull " << krull.GetPositionY() << " flags " << krull.GetUInt32Value(UNIT_FIELD_FLAGS)
              << " motion " << unsigned(krull.GetMotionMaster()->GetCurrentMovementGeneratorType())
              << " combat " << krull.isInCombat() << " player alive " << player.IsAlive()
              << " colocated " << player.InSamePhase(&krull) << " boss alive " << krull.IsAlive()
              << " world " << krull.IsInWorld() << " evade " << krull.IsInEvadeMode()
              << " viewer " << bool(ObjectAccessor::FindPlayer(player.GetMap(), player.GetGUID()))
              << " player credit " << player.GetQuestObjectiveData(Quest, 79802) << '\n';
    Require(scenario->GetCurrentStep() == 1 && !krull.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "Following Velen did not start Krull's original entrance and combat");
    CombatGuardian guardian(player, vision);
    auto& killer = std::getenv("LEGION_KARABOR_VISION_PLAYER_KILL") ? static_cast<Unit&>(player) : static_cast<Unit&>(guardian);
    auto const damage = std::ceil(double(krull.GetHealth(&killer)) * krull.GetHealthMultiplierForTarget(&killer)) + 1;
    Require(damage <= std::numeric_limits<uint32>::max(), "Krull fixture damage exceeded native representation");
    killer.DealDamage(&krull, uint32(damage));
    (player.*Access(BonusKillQueueTag{})).Update(100);
    tick(16000);
    Require(!krull.IsAlive() && scenario->GetCurrentStep() == 3 && !player.GetQuestObjectiveData(Quest, 79803),
        "The guardian kill and Vorka's actual presentation did not lead to Velen's final dialogue");
    vision.PlayerRelocation(&player, velen.GetPositionX(), velen.GetPositionY(), velen.GetPositionZ(), velen.GetOrientation());
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = velen.GetGUID();
    session.HandleGossipHelloOpcode(hello);
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetItem(0), "Velen's stair dialogue did not open");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = velen.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    session.HandleGossipSelectOption(select);
    uint32 instance = 0;
    for (auto const& [id, scene] : player.*Access(CostOfWarSceneInstancesTag{}))
        if (scene == 674)
            instance = id;
    Require(instance && !player.GetQuestObjectiveData(Quest, 79803), "The real dialogue did not launch the original epilogue alone");
    WorldPackets::Scene::SceneInstance playback{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    playback.SceneInstanceID = instance;
    session.HandleScenePlaybackComplete(playback);
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Draenor &&
        !player.GetQuestObjectiveData(Quest, 79803), "The epilogue did not request the original return before credit");
    Require(scenario->IsCompleted(false), "The real epilogue acknowledgement did not finish the scenario");
    session.HandleWorldPortAck();
    Require(player.GetMap() == &source && player.GetQuestObjectiveData(Quest, 79803) == 1 &&
        player.GetExactDist(&originalVelen) < 8.0f, "The acknowledged return did not credit the original Moonwillow endpoint");
    auto& twilightVelen = FindEnemy(source, 11075607);
    RewardKarabor(player, source, twilightVelen, *quest);
    session.HandleScenePlaybackComplete(playback);
    Require(!player.HasPendingTeleport() && player.GetQuestRewardStatus(Quest), "A repeated epilogue packet changed the rewarded attempt");
    std::cout << "PASS quest 33059 native item, map entry, Velen, Krull, Vorka, scene, acknowledged return and reward\n";
}

}

#ifndef KARABOR_VISION_SUPPORT_ONLY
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
        CheckKaraborVision();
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
#endif
