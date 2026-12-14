#define DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
#include "NativeDraenorLevelingCombat.cpp"

#include "AchievementMgr.h"
#include "AreaTriggerData.h"
#include "ConversationData.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "MapManager.h"
#include "MoveSpline.h"
#include "ScenarioMgr.h"
#include "TaxiPackets.h"
#include "Vehicle.h"
#include <thread>

void AddSC_wod_gorgrond();

namespace
{
void UpdateIronApproachPhase(DungeonPlayer& player, Map& map, Creature& actor)
{
    Approach(player, map, actor);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void LoadIronApproachFixture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1402 OR guid IN(301425,383460,383479,343562,343563,383486)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1402");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE scenario_data AS SELECT * FROM legion_world.scenario_data WHERE MapID=1402");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6721");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6721) OR (SourceTypeOrReferenceId IN(15,19,20) AND (SourceEntry BETWEEN 36573 AND 36576 OR SourceGroup=16707))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(74594,75127,7459400,7459401,81074)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(171589,171593,172103,172674)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(100005,16707,17104)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(100005,16707,17104)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 36573 AND 36576");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 36573 AND 36576");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_data AS SELECT * FROM legion_world.conversation_data WHERE entry IN(114,115,117)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_creature AS SELECT * FROM legion_world.conversation_creature WHERE entry IN(114,115,117)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_actor AS SELECT * FROM legion_world.conversation_actor WHERE entry IN(114,115,117)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=85580");
    if (auto* migration = std::getenv("LEGION_IRON_APPROACH_SQL"))
    {
        for (auto table : {"creature", "creature_template", "instance_template", "smart_scripts", "spell_script_names"})
        {
            auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Iron Approach candidate requires private SQL shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The Iron Approach candidate was missing");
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
    ObjectAccessor::SetGuidSize(HighGuid::Conversation, 2000000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sGossipDataStore->LoadGossipMenuItems();
    sGossipDataStore->LoadGossipMenu();
    sConditionMgr->LoadConditions();
    sConversationDataStore->LoadConversationData();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCompletedAchievements();
    sAchievementMgr->LoadRewards();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_gorgrond();
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckIronApproach()
{
    struct Variant
    {
        uint32 Quest;
        uint32 Required;
        Races Race;
        uint64 Giver;
        uint64 FlightMaster;
        uint32 Credit;
        uint32 Commander;
        uint32 Primal;
        uint32 Destination;
    };
    Variant constexpr variants[] =
    {
        {36573, 35136, RACE_ORC, 343563, 383460, 81055, 86401, 85636, 1442},
        {36574, 35416, RACE_ORC, 343563, 383460, 81055, 86401, 85637, 1442},
        {36575, 35255, RACE_DRAENEI, 383486, 383479, 81074, 85619, 85637, 1519},
        {36576, 35702, RACE_DRAENEI, 383486, 383479, 81074, 85619, 85636, 1519},
    };
    uint32 const selected = std::stoul(std::getenv("LEGION_IRON_APPROACH_QUEST"));
    auto const* route = std::find_if(std::begin(variants), std::end(variants), [selected](auto const& variant)
    { return variant.Quest == selected; });
    Require(route != std::end(variants), "Select a real Iron Approach variant");
    auto loginSchema = LoginDatabase.Query("SELECT DATABASE()");
    Require(loginSchema && loginSchema->Fetch()[0].GetString() == "fixture_auth",
        "Use an isolated login database for the map acknowledgement");
    LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    LoginDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    LoadIronApproachFixture();
    uint32 constexpr MapId = 1402;
    std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}, {MapId, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    for (uint32 id : {Draenor, MapId})
    {
        sMapMgr->CreateBaseMap(id)->SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[id];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
    }
    auto& source = *sMapMgr->FindBaseMap(Draenor);
    auto& giver = FindEnemy(source, route->Giver);
    auto& master = FindEnemy(source, route->FlightMaster);
    DungeonPlayer player(source, route->Race, 2877000 + selected - 36573);
    auto& session = *player.GetSession();
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    struct Registration
    {
        WorldSession& Session;
        SessionMap& Sessions;
        Map& Source;
        Map* Approach = nullptr;

        ~Registration()
        {
            for (auto* map : {&Source, Approach})
                if (map)
                {
                    WorldSessionPtr queued;
                    while (map->addSessQueue.next(queued))
                        queued.reset();
                    map->m_sessions.erase(Session.GetAccountId());
                }
            Sessions.erase(Session.GetAccountId());
            Session.SetMap(nullptr);
        }
    } registration{session, sessions, source};
    Prepare(player);
    player.GetAchievementMgr()->m_canUpdateAchiev = 1; // The fixture omits the character login packet sequence.
    player.SetLevel(94);
    player.SetMoney(2000000);
    player.SetRewardedQuest(route->Race == RACE_ORC ? 35151 : 35063);
    player.SetRewardedQuest(route->Required);
    UpdateIronApproachPhase(player, source, giver);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = selected;
    session.HandleQuestGiverAcceptQuest(accept);
    Require(player.IsActiveQuest(selected) && !player.GetQuestObjectiveData(selected, route->Credit),
        "The original outpost giver did not offer the quest or granted travel early");
    auto const* quest = sQuestDataStore->GetQuestTemplate(selected);
    player.CompleteQuest(selected);
    Require(!player.CanRewardQuest(quest, false), "A legacy completion without the victory criterion could be rewarded");
    player.IncompleteQuest(selected);
    Require(sessions.emplace(session.GetAccountId(), WorldSessionPtr(&session, [](WorldSession*) {})).second,
        "Could not register the isolated travel session");
    session.SetMap(&source);
    auto gossip = [&](Creature& actor, uint32 expectedAction)
    {
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = actor.GetGUID();
        session.HandleGossipHelloOpcode(hello);
        auto const& menu = player.PlayerTalkClass->GetGossipMenu();
        for (uint32 index = 0; index < 60; ++index)
            if (auto const* item = menu.GetItem(index); item && item->Action == expectedAction)
            {
                WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
                select.GossipUnit = actor.GetGUID();
                select.GossipID = menu.GetMenuId();
                select.GossipIndex = index;
                session.HandleGossipSelectOption(select);
                return;
            }
        throw std::runtime_error("The expected Iron Approach gossip option was not published");
    };
    UpdateIronApproachPhase(player, source, master);
    gossip(master, 91001);
    for (uint32 t = 0; t < 3000 && !player.GetVehicleBase(); t += 50)
        player.Update(50);
    auto* mount = player.GetVehicleBase() ? player.GetVehicleBase()->ToCreature() : nullptr;
    Require(mount && mount->GetVehicleKit()->GetPassenger(0) == &player && !player.HasPendingTeleport(),
        "The departure did not board the original private flight mount");
    for (uint32 t = 0; t < 240000 && !player.HasPendingTeleport(); t += 100)
    {
        mount->Update(100);
        source.MoveAllCreaturesInMoveList();
        player.Update(100);
    }
    std::cout << "OPEN Iron Approach flight endpoint " << mount->GetPositionX() << '/' << mount->GetPositionY()
        << '/' << mount->GetPositionZ() << " spline=" << mount->movespline->GetId()
        << '/' << mount->movespline->Finalized() << " player vehicle=" << bool(player.GetVehicle())
        << " destination=" << player.GetTeleportDest().GetMapId() << '\n';
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == MapId &&
        !player.GetQuestObjectiveData(selected, route->Credit), "The flight did not end at the actual scenario entrance");
    session.HandleWorldPortAck();
    auto& approach = *player.GetMap();
    registration.Approach = &approach;
    Require(approach.GetId() == MapId && player.GetQuestObjectiveData(selected, route->Credit) == 1,
        "Map acknowledgement did not grant the one travel objective");
    auto* scenario = sScenarioMgr->GetScenario(player.GetInstanceId());
    auto* instance = player.GetInstanceScript();
    Require(scenario && instance && scenario->GetScenarioId() == 723 && scenario->GetCurrentStep() == 0,
        "The original 723 stage tree was not active");
    auto locate = [&](Creature& actor)
    {
        approach.PlayerRelocation(&player, actor.GetPositionX() + 1.0f, actor.GetPositionY(),
            actor.GetPositionZ(), actor.GetOrientation());
        player.UpdateObjectVisibility(true);
    };
    auto tick = [&](uint32 duration)
    {
        for (uint32 t = 0; t < duration; t += 100)
        {
            player.Update(100);
            instance->Update(100);
            approach.MoveAllCreaturesInMoveList();
        }
    };
    auto loadAround = [&](float x, float y, float z)
    {
        approach.PlayerRelocation(&player, x, y, z, 0.2f);
        player.UpdateObjectVisibility(true);
    };
    loadAround(8618.28f, 1413.0f, 64.9727f);
    tick(500);
    auto* commander = player.FindNearestCreature(route->Commander, 20.0f);
    std::cout << "OPEN Iron Approach briefing owner=" << instance->GetData(723)
        << " indexed=" << bool(ObjectAccessor::FindPlayer(&approach, player.GetGUID()))
        << " live=" << player.IsInWorld() << " alive=" << player.IsAlive() << " contact=" << player.CanContact()
        << " quest=" << player.GetQuestStatus(selected) << " commander=" << bool(commander)
        << " pos=" << player.GetPositionX() << '/' << player.GetPositionY() << '/' << player.GetPositionZ() << '\n';
    Require(commander, "The variant commander did not appear at the original briefing");
    locate(*commander);
    Require(player.CastSpell(&player, 172103, false) != SPELL_CAST_OK && scenario->GetCurrentStep() == 0,
        "The advance spell accepted an external cast before the briefing");
    gossip(*commander, 91002);
    tick(30000);
    Require(scenario->GetCurrentStep() == 1 && player.HasAura(172875),
        "The briefing did not publish the real artifact override");
    Require(player.CastSpell(&player, 172674, false) == SPELL_CAST_OK,
        "The real artifact button could not be activated");
    tick(1000);
    loadAround(8655.93f, 1409.55f, 67.6166f);
    Require(player.FindNearestCreature(route->Primal, 20.0f), "The quest variant summoned the wrong primal");
    Require(!player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(selected), false), "A partial scenario could be rewarded");
    CombatGuardian guardian(player, approach);
    auto defeat = [&](Creature& target, bool withGuardian)
    {
        locate(target);
        Unit& killer = withGuardian ? static_cast<Unit&>(guardian) : static_cast<Unit&>(player);
        uint64 const hit = uint64(std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer))) + 1;
        Require(hit <= std::numeric_limits<uint32>::max(), "Scenario target health exceeds the combat representation");
        killer.DealDamage(&target, uint32(hit));
        Require(!target.IsAlive(), "The real combat path did not kill a staged enemy");
    };
    auto sweep = [&](std::initializer_list<uint32> entries)
    {
        uint32 kills = 0;
        for (auto entry : entries)
        {
            std::list<Creature*> targets;
            player.GetCreatureListWithEntryInGrid(targets, entry, 185.0f);
            for (auto* target : targets)
                if (target->IsAlive())
                {
                    defeat(*target, kills % 2 == 0);
                    ++kills;
                }
        }
        tick(500);
        return kills;
    };
    Require(sweep({85641}) == 5 && scenario->GetCurrentStep() == 2, "Stage two did not require all five enemy deaths");
    loadAround(8730.97f, 1461.99f, 69.9398f);
    Require(sweep({85641,85643,85644}) == 6 && scenario->GetCurrentStep() == 2,
        "The first reinforcement group skipped the gronnlings");
    Require(sweep({85643,85646,85653}) == 6 && scenario->GetCurrentStep() == 3,
        "Stage three did not require both groups of incoming enemies");
    loadAround(8797.03f, 1462.51f, 81.3797f);
    Require(sweep({85580}) == 1 && scenario->GetCurrentStep() == 4 && !player.HasAura(172875),
        "Goc's real death did not begin Gar and remove the artifact power");
    loadAround(8730.97f, 1461.99f, 69.9398f);
    uint32 const finalKills = sweep({85571});
    tick(1500);
    std::cout << "OPEN Iron Approach finale " << finalKills << " step=" << scenario->GetCurrentStep()
        << " quest=" << player.GetQuestStatus(selected) << '\n';
    Require(finalKills == 1 && scenario->IsCompleted(false) && player.GetQuestStatus(selected) == QUEST_STATUS_COMPLETE,
        "Gar's real death did not complete the matching quest branch");
    loadAround(8487.96f, 1546.84f, 79.2427f);
    auto* nisha = player.FindNearestCreature(84700, 12.0f);
    Require(nisha && nisha->GetDBTableGUIDLow() == 1009530, "The original Nisha exit spawn was not published");
    locate(*nisha);
    gossip(*nisha, 91003);
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Draenor,
        "Nisha's selected departure did not request the outdoor flight point");
    session.HandleWorldPortAck();
    player.Update(150);
    Require(player.GetMap() == &source && player.m_taxi.IsTaximaskNodeKnown(1524), "Nisha's return point was not discovered");
    auto& outdoor = FindEnemy(source, 301425);
    Require(player.m_taxi.IsTaximaskNodeKnown(route->Destination), "The original departure flight master did not teach its outpost node");
    WorldPackets::Taxi::ActivateTaxi travel{WorldPacket(CMSG_ACTIVATE_TAXI)};
    travel.Vendor = outdoor.GetGUID();
    travel.Node = route->Destination;
    session.HandleActivateTaxi(travel);
    Require(player.isInFlight(), "Nisha did not start the native return taxi");
    for (uint32 t = 0; t < 240000 && player.isInFlight(); t += 100)
        player.Update(100);
    Require(!player.isInFlight() && player.GetExactDist(&master) < 20.0f,
        "The native return taxi did not land back at the original outpost");
    UpdateIronApproachPhase(player, source, giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = selected;
    reward.QuestGiverGUID = giver.GetGUID();
    reward.ItemChoiceID = ChooseReward(player, *quest);
    session.HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(selected) && (!reward.ItemChoiceID || player.HasItemCount(reward.ItemChoiceID, 1)),
        "The original outpost giver did not deliver the selected reward");
    uint64 const money = player.GetMoney();
    session.HandleQuestGiverChooseReward(reward);
    Require(player.GetMoney() == money, "Repeating the native reward packet duplicated the reward");
    for (uint32 item : quest->RewardItemId)
        if (item && player.GetItemCount(item))
            player.DestroyItemCount(item, player.GetItemCount(item), true);
    if (reward.ItemChoiceID && player.GetItemCount(reward.ItemChoiceID))
        player.DestroyItemCount(reward.ItemChoiceID, player.GetItemCount(reward.ItemChoiceID), true);
    std::cout << "PASS Iron Approach " << selected << " flight, five stages, native Nisha taxi and outpost reward\n";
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
        CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE iron_approach_achievement_seed LIKE fixture_char.character_achievement");
        CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE character_achievement LIKE iron_approach_achievement_seed");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        CheckIronApproach();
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
