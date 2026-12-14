#define DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
#include "NativeDraenorLevelingCombat.cpp"

#include "AchievementMgr.h"
#include "AreaTriggerData.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "MapManager.h"
#include "MiscPackets.h"
#include "ScenarioMgr.h"
#include <thread>

void AddSC_wod_nagrand();

struct GrommasharFixtureAccount
{
    using Type = uint32 WorldSession::*;
    friend Type Access(GrommasharFixtureAccount);
};
template struct FixtureAccess<GrommasharFixtureAccount, &WorldSession::_accountId>;

namespace
{
constexpr uint32 Battlefield = 1329;

struct Branch
{
    uint32 Quest;
    Races Race;
    uint64 Giver;
    uint64 Receiver;
    uint32 ScenarioId;
    uint32 Commander;
    uint32 Scout;
    uint32 Introduction;
    std::array<uint32, 3> Prerequisites;
};

constexpr Branch AllianceBranch{35169, RACE_DRAENEI, 376904, 376891, 508, 81404, 81405, 165550, {35062, 0, 0}};
constexpr Branch HordeBranch{35171, RACE_ORC, 315595, 376889, 509, 81414, 81416, 165552, {34918, 35098, 35158}};

void LoadFixture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* statement :
    {
        "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1329 OR guid IN(376904,315595,376891,376889)",
        "CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1329",
        "CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1329",
        "CREATE TEMPORARY TABLE scenario_data AS SELECT * FROM legion_world.scenario_data WHERE MapID=1329",
        "CREATE TEMPORARY TABLE lfg_entrances AS SELECT * FROM legion_world.lfg_entrances",
        "CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6755",
        "CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6755) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(35169,35171))",
        "CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(79576,80003)",
        "CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(164204,164208,165550,165552)",
        "CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN(164204,164208,165550,165552)",
        "CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35169,35171)",
        "CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(35169,35171)"
    })
        WorldDatabase.DirectExecute(statement);
    if (auto* migration = std::getenv("LEGION_GROMMASHAR_SQL"))
    {
        for (auto table : {"gameobject", "creature_template", "instance_template", "scenario_data",
            "lfg_entrances", "spell_script_names", "spell_target_position", "smart_scripts"})
        {
            auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Grommashar migration requires private SQL shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The Grommashar candidate was missing");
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
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 2000000);
    ObjectAccessor::SetGuidSize(HighGuid::Conversation, 2000000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenuItems();
    sGossipDataStore->LoadGossipMenu();
    sConditionMgr->LoadConditions();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCompletedAchievements();
    sAchievementMgr->LoadRewards();
    sSpellMgr->LoadSpellTargetPositions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_nagrand();
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckBranch(Branch const& route)
{
    std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}, {Battlefield, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    for (uint32 id : {Draenor, Battlefield})
    {
        sMapMgr->CreateBaseMap(id)->SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[id];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
    }
    auto& source = *sMapMgr->FindBaseMap(Draenor);
    auto& giver = FindEnemy(source, route.Giver);
    DungeonPlayer player(source, route.Race, 2877020 + (route.Race == RACE_ORC));
    std::unique_ptr<DungeonPlayer> member;
    std::unique_ptr<Group, decltype([](Group* group) { group->Disband(true); })> party;
    if (std::getenv("LEGION_GROMMASHAR_PARTY"))
    {
        member = std::make_unique<DungeonPlayer>(source, route.Race, 2877022);
        member->GetSession()->*Access(GrommasharFixtureAccount{}) = 2877022;
        player.SetName("GrommasharLead");
        member->SetName("GrommasharMember");
        for (auto* subject : {&player, member.get()})
            sWorld->AddCharacterInfo(subject->GetGUID(), subject->GetSession()->GetAccountId(), subject->GetName(),
                GENDER_MALE, subject->getRace(), subject->getClass(), 98);
        auto fresh = std::make_unique<Group>();
        Require(fresh->Create(&player), "Could not create the isolated Grommashar party");
        sGroupMgr->AddGroup(fresh.get());
        party.reset(fresh.release());
        Require(party->AddMember(member.get()), "Could not add the second player to the isolated party");
    }
    auto& session = *player.GetSession();
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    struct Registration
    {
        WorldSession& Session;
        SessionMap& Sessions;
        Map& Source;
        Map* Scenario = nullptr;

        ~Registration()
        {
            for (auto* map : {&Source, Scenario})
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
    std::unique_ptr<Registration> memberRegistration;
    if (member)
        memberRegistration.reset(new Registration{*member->GetSession(), sessions, source});
    auto prepare = [&](DungeonPlayer& subject)
    {
        Prepare(subject);
        subject.GetAchievementMgr()->m_canUpdateAchiev = 1;
        subject.SetLevel(98);
        subject.SetMoney(2000000);
        for (auto id : route.Prerequisites)
            if (id)
                subject.SetRewardedQuest(id);
        auto* subjectSession = subject.GetSession();
        Require(sessions.emplace(subjectSession->GetAccountId(), WorldSessionPtr(subjectSession, [](WorldSession*) {})).second,
            "Could not register the isolated travel session");
        subjectSession->SetMap(&source);
    };
    prepare(player);
    if (member)
        prepare(*member);
    auto moveSubject = [](Player& subject, Map& map, Position const& position)
    {
        map.PlayerRelocation(&subject, position.GetPositionX(), position.GetPositionY(),
            position.GetPositionZ(), position.GetOrientation());
        uint32 zone = 0, area = 0;
        subject.GetZoneAndAreaId(zone, area);
        subject.UpdateZone(zone, area);
        subject.GetPhaseMgr().Recalculate();
        subject.GetPhaseMgr().Update();
        subject.UpdateObjectVisibility(true);
    };
    auto move = [&](Map& map, Position const& position) { moveSubject(player, map, position); };
    auto approach = [&](Creature& actor)
    {
        move(*actor.GetMap(), Position(actor.GetPositionX() + 1.0f, actor.GetPositionY(),
            actor.GetPositionZ(), actor.GetOrientation()));
        if (member && actor.GetMapId() == Battlefield)
            moveSubject(*member, *actor.GetMap(), Position(actor.GetPositionX() + 2.0f, actor.GetPositionY(),
                actor.GetPositionZ(), actor.GetOrientation()));
    };
    auto tick = [&](uint32 duration)
    {
        for (uint32 t = 0; t < duration; t += 100)
        {
            player.Update(100);
            if (member)
                member->Update(100);
            auto* map = player.GetMap();
            if (auto* instance = player.GetInstanceScript())
                instance->Update(100);
            map->MoveAllCreaturesInMoveList();
            map->RemoveAllObjectsInRemoveList();
        }
    };
    Position const entrance{2288.731f, 5077.1392f, 207.2354f, 2.556544f};
    move(source, entrance);
    tick(200);
    Require(!player.HasPendingTeleport(), "An unaccepted quest started the scenario");
    approach(giver);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = route.Quest;
    session.HandleQuestGiverAcceptQuest(accept);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest && player.IsActiveQuest(route.Quest) && !player.GetQuestObjectiveData(route.Quest, route.Commander) &&
        !player.GetQuestObjectiveData(route.Quest, 82133), "Quest acceptance pre-awarded scenario credit or failed");
    if (member)
    {
        moveSubject(*member, source, Position(giver.GetPositionX() + 1.0f, giver.GetPositionY(),
            giver.GetPositionZ(), giver.GetOrientation()));
        member->GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(member->IsActiveQuest(route.Quest), "The matching party member could not accept");
    }
    move(source, entrance);
    tick(300);
    std::cout << "OPEN Grommashar entrance quest=" << route.Quest << " area=" << player.GetAreaId()
        << " map=" << player.GetMapId() << " pending=" << player.HasPendingTeleport()
        << " destination=" << player.GetTeleportDest().GetMapId() << '\n';
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Battlefield,
        "The outdoor gate did not request the scenario transfer");
    session.HandleWorldPortAck();
    auto& map = *player.GetMap();
    registration.Scenario = &map;
    if (member)
    {
        moveSubject(*member, source, entrance);
        tick(300);
        Require(member->IsBeingTeleportedFar() && member->GetTeleportDest().GetMapId() == Battlefield,
            "The party member could not enter Grommashar");
        member->GetSession()->HandleWorldPortAck();
        memberRegistration->Scenario = member->GetMap();
        Require(member->GetMap() == &map, "Party members received different scenarios");
    }
    auto* scenario = sScenarioMgr->GetScenario(player.GetInstanceId());
    Require(map.GetId() == Battlefield && scenario && scenario->GetScenarioId() == route.ScenarioId &&
        scenario->GetCurrentStep() == 0, "The original faction stage tree was not active after map acknowledgement");

    auto actorAt = [&](uint32 entry, Position const& position)
    {
        move(map, position);
        tick(400);
        auto* actor = player.FindNearestCreature(entry, 20.0f);
        Require(actor, ("Missing staged actor " + std::to_string(entry)).c_str());
        return actor;
    };
    auto talk = [&](Creature& actor, uint32 next)
    {
        approach(actor);
        if (member && next == 1)
        {
            std::cout << "OPEN party briefing grouped=" << (player.GetGroup() == party.get()) << '/'
                << (member->GetGroup() == party.get()) << " distance=" << player.GetExactDist(member.get())
                << " eligible=" << member->IsAtGroupRewardDistance(&player)
                << " alive=" << member->IsAlive() << " contact=" << member->CanContact()
                << " credit=" << member->GetQuestObjectiveData(route.Quest, route.Commander) << '\n';
        }
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = actor.GetGUID();
        session.HandleGossipHelloOpcode(hello);
        auto const& menu = player.PlayerTalkClass->GetGossipMenu();
        auto const* item = menu.GetItem(0);
        Require(item && item->Action == GOSSIP_ACTION_INFO_DEF + 1, "The real gossip packet did not publish the stage option");
        WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        select.GossipUnit = actor.GetGUID();
        select.GossipID = menu.GetMenuId();
        select.GossipIndex = 0;
        session.HandleGossipSelectOption(select);
        tick(400);
        std::cout << "OPEN Grommashar gossip next=" << next << " actual=" << scenario->GetCurrentStep()
            << " introduction=" << player.GetQuestObjectiveData(route.Quest, route.Commander) << '\n';
        Require(scenario->GetCurrentStep() == next, "The selected option did not advance exactly one stage");
    };
    auto defeat = [&](Creature& actor, bool useGuardian)
    {
        approach(actor);
        auto damage = [&](Unit& killer)
        {
            uint64 const hit = uint64(std::ceil(double(actor.GetHealth(&killer)) * actor.GetHealthMultiplierForTarget(&killer))) + 1;
            Require(hit <= std::numeric_limits<uint32>::max(), "Scenario target health exceeds the combat representation");
            killer.DealDamage(&actor, uint32(hit));
        };
        if (useGuardian)
        {
            CombatGuardian guardian(player, map);
            damage(guardian);
        }
        else
            damage(player);
    };
    auto gateState = [&](uint32 entry, GOState state, Position const& position)
    {
        move(map, position);
        auto* gate = player.FindNearestGameObject(entry, 18.0f);
        Require(gate && gate->GetGoState() == state, "The staged gate was missing or had the wrong state");
    };

    Position const firstGate{2255.55f, 5098.76f, 204.716f, 2.71914f};
    Position const innerGate{2021.73f, 5060.96f, 191.753f, 3.10669f};
    Position const throneGate{1816.6f, 5187.12f, 208.76f, 2.26893f};
    gateState(233945, GO_STATE_READY, firstGate);
    talk(*actorAt(route.Commander, {2270.5f, 5088.4f, 205.8f, 5.85f}), 1);
    gateState(233945, GO_STATE_ACTIVE, firstGate);
    Require(player.GetQuestObjectiveData(route.Quest, route.Commander) == 1, "The real introductory spell did not count");
    if (member)
        Require(member->GetQuestObjectiveData(route.Quest, route.Commander) == 1,
            "The original introduction did not count for the nearby party member");
    talk(*actorAt(route.Scout, {2171.12f, 5110.22f, 205.864f, 6.0859f}), 2);
    defeat(*actorAt(82131, {2136.58f, 5124.22f, 205.913f, 4.61327f}), route.Race == RACE_ORC);
    tick(400);
    Require(scenario->GetCurrentStep() == 3, "The Packmaster's real death did not resume the assault");
    gateState(235995, GO_STATE_ACTIVE, innerGate);
    talk(*actorAt(route.Commander, {1979.361f, 5044.759f, 195.425f, 6.184f}), 4);
    gateState(235995, GO_STATE_ACTIVE, innerGate);
    defeat(*actorAt(82132, {1936.356f, 5211.723f, 183.74f, 5.67f}), route.Race != RACE_ORC);
    tick(400);
    Require(scenario->GetCurrentStep() == 5, "Durn's real death did not unlock the final gate");
    gateState(233648, GO_STATE_READY, throneGate);
    talk(*actorAt(route.Commander, {1826.0f, 5180.0f, 208.7f, 2.27f}), 6);
    gateState(233648, GO_STATE_ACTIVE, throneGate);
    auto* garrosh = actorAt(82133, {1743.731f, 5233.914f, 221.992f, 5.576f});
    Require(player.CastSpell(&player, 164204, false) != SPELL_CAST_OK &&
        player.CastSpell(&player, 164208, false) != SPELL_CAST_OK && !player.GetQuestObjectiveData(route.Quest, 82133),
        "An external cast bypassed the staged duel");
    defeat(*garrosh, route.Race == RACE_ORC);
    std::cout << "OPEN Grommashar duel alive=" << garrosh->IsAlive() << " AI=" << typeid(*garrosh->AI()).name()
        << " condition=" << player.GetQuestStatus(route.Quest) << " credit=" << player.GetQuestObjectiveData(route.Quest, 82133)
        << " reward=" << player.CanRewardQuest(quest, false) << '\n';
    Require(garrosh->IsAlive(), "A one-hit blow killed Garrosh before the scripted duel");
    Require(!player.GetQuestObjectiveData(route.Quest, 82133) && !player.CanRewardQuest(quest, false),
        "A one-hit blow awarded the quest before the scripted duel");
    for (uint32 t = 0; t < 30000 && !player.isWatchingMovie(); t += 100)
        tick(100);
    std::cout << "OPEN Grommashar finale step=" << scenario->GetCurrentStep() << " done=" << scenario->IsCompleted(false)
        << " movie=" << player.isWatchingMovie() << " credit=" << player.GetQuestObjectiveData(route.Quest, 82133) << '\n';
    Require(player.isWatchingMovie() && scenario->IsCompleted(false) && player.GetQuestObjectiveData(route.Quest, 82133) == 1,
        "The staged duel did not dispatch the original cinematic and exactly one victory");
    if (member)
        Require(member->isWatchingMovie() && member->GetQuestObjectiveData(route.Quest, 82133) == 1,
            "The nearby party member did not receive their own movie and one victory credit");
    Require(!player.IsBeingTeleportedFar(), "The outdoor return began before the client finished the cinematic");
    WorldPackets::Misc::CompleteMovie movie{WorldPacket(CMSG_COMPLETE_MOVIE)};
    session.HandleCompleteMovie(movie);
    tick(2200);
    auto const& returnPoint = player.GetTeleportDest();
    std::cout << "OPEN Grommashar return pending=" << player.HasPendingTeleport() << " far=" << player.IsBeingTeleportedFar()
        << " map=" << player.GetMapId() << " destination=" << returnPoint.GetMapId() << '@'
        << returnPoint.GetPositionX() << '/' << returnPoint.GetPositionY() << '/' << returnPoint.GetPositionZ()
        << " watching=" << player.isWatchingMovie() << " credit=" << player.GetQuestObjectiveData(route.Quest, 82133) << '\n';
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Draenor,
        "The cinematic acknowledgement did not release the return");
    if (member)
    {
        Require(!member->HasPendingTeleport(), "The other member's movie was skipped by the leader's acknowledgement");
        member->GetSession()->HandleCompleteMovie(movie);
        tick(2200);
        Require(member->IsBeingTeleportedFar() && member->GetTeleportDest().GetMapId() == Draenor,
            "The other member's acknowledgement did not release their own return");
        member->GetSession()->HandleWorldPortAck();
    }
    session.HandleWorldPortAck();
    auto& receiver = FindEnemy(source, route.Receiver);
    auto claim = [&](Player& subject)
    {
        Require(subject.GetMap() == &source && subject.GetExactDist(&receiver) < 6.0f,
            "The return did not land beside the matching quest receiver");
        moveSubject(subject, source, Position(receiver.GetPositionX() + 1.0f, receiver.GetPositionY(),
            receiver.GetPositionZ(), receiver.GetOrientation()));
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestID = route.Quest;
        reward.QuestGiverGUID = receiver.GetGUID();
        reward.ItemChoiceID = ChooseReward(subject, *quest);
        subject.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(subject.GetQuestRewardStatus(route.Quest) && (!reward.ItemChoiceID || subject.HasItemCount(reward.ItemChoiceID, 1)),
            "The matching outdoor receiver did not grant the native quest reward");
        uint64 const money = subject.GetMoney();
        subject.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(subject.GetMoney() == money, "Repeating the reward packet duplicated the reward");
        for (uint32 item : quest->RewardItemId)
            if (item && subject.GetItemCount(item))
                subject.DestroyItemCount(item, subject.GetItemCount(item), true);
        if (reward.ItemChoiceID && subject.GetItemCount(reward.ItemChoiceID))
            subject.DestroyItemCount(reward.ItemChoiceID, subject.GetItemCount(reward.ItemChoiceID), true);
    };
    claim(player);
    if (member)
        claim(*member);
    std::cout << "PASS Grommashar " << route.Quest << (member ? " party" : " solo")
        << " accepted, seven native stages, movie acknowledgement and native reward\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto characters = CharacterDatabase.Query("SELECT DATABASE()");
        auto login = LoginDatabase.Query("SELECT DATABASE()");
        Require(characters && characters->Fetch()[0].GetString() == "fixture_char" &&
            login && login->Fetch()[0].GetString() == "fixture_auth", "Use isolated character and login schemas");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        LoginDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        LoadFixture();
        auto const* quest = std::getenv("LEGION_GROMMASHAR_QUEST");
        Require(quest, "Select a real Grommashar quest");
        auto const id = std::stoul(quest);
        Require(id == AllianceBranch.Quest || id == HordeBranch.Quest, "Invalid Grommashar quest");
        CheckBranch(id == AllianceBranch.Quest ? AllianceBranch : HordeBranch);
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
