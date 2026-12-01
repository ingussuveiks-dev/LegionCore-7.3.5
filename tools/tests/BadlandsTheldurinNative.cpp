#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"

#include "CreatureTextMgr.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"
#include "QuestPackets.h"
#include "ScriptedGossip.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_badlands();

namespace
{
constexpr uint32 StoryQuest = 27713, DownToScar = 27927, Storyteller = 2785, StorytellerSpawn = 123939;
constexpr uint32 Theldurin = 46466, Elemental = 46467, Deathwing = 46471, Flyby = 46484, Heap = 206108;
constexpr uint32 StoryAura = 86557, Fist = 86561;

struct StoryParty
{
    StoryParty(LootPlayer& rider, LootPlayer& watcher) : Members{&rider, &watcher}
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(StoryQuest, 0);
        for (auto player : Members)
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
            player->SetGroup(&Party, 0);
        }
        sGroupMgr->AddGroup(&Party);
    }

    ~StoryParty()
    {
        for (auto player : Members)
            player->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&Party);
    }

    Group Party;
    std::array<LootPlayer*, 2> Members;
};

void LoadStory(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeBadlandsTheldurin.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "The original Down to the Scar and story must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(DownToScar + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = DownToScar + 1;
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "The original story addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->Id == StoryQuest)
        {
            Require(quest->PrevQuestID == DownToScar, "The original breadcrumb must remain required");
            quest->prevQuests.push_back(DownToScar);
            auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=27713 ORDER BY StorageIndex");
            Require(objectives && objectives->GetRowCount() == 2, "The native two story objectives must load");
            do
                quest->LoadQuestObjective(objectives->Fetch());
            while (objectives->NextRow());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
        }
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(123939,123982,124008)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27713,27927)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27713,27927)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(86561,86563,86564)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=86564");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(2785,46466)");
    if (original)
    {
        for (auto entry : {2785, 46466, 46467, 46471})
            const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(entry))->ScriptID = 0;
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sConditionMgr->LoadConditions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_badlands();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void ExamineStory(Races race, bool original)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto fromSpawn = [&](uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->mapid == 0, "An original Badlands storyteller or breadcrumb giver is missing");
        map.LoadGrid(data->posX, data->posY);
        auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, data->id, guid));
        Require(actor && actor->GetZoneId() == 3, "The real Badlands actor failed to appear");
        return actor;
    };
    auto storyteller = fromSpawn(StorytellerSpawn);
    auto starter = fromSpawn(race == RACE_HUMAN ? 123982 : 124008);
    Require(storyteller->GetEntry() == Storyteller && starter->hasQuest(DownToScar), "The original breadcrumb and narrator must be intact");
    auto makeSession = [] { return new WorldSession(0, "Theldurin probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto session = makeSession();
    LootPlayer rider(session, map, uint64(StoryQuest) * 100 + race, starter->GetPosition());
    LootPlayer watcher(makeSession(), map, uint64(StoryQuest) * 100 + 50 + race, storyteller->GetPosition());
    for (auto player : {&rider, &watcher})
    {
        player->SetLevel(46);
        player->SetRace(race);
        player->setFactionForRace(race);
        player->InitDisplayIds();
        player->GetReputationMgr().LoadFromDB({});
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto accept = [&](Creature& npc, uint32 quest)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestGiverGUID = npc.GetGUID();
        request.QuestID = quest;
        session->HandleQuestGiverAcceptQuest(request);
    };
    auto reward = [&](uint32 quest)
    {
        WorldPackets::Quest::QuestGiverChooseReward response{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        response.QuestGiverGUID = storyteller->GetGUID();
        response.QuestID = quest;
        session->HandleQuestGiverChooseReward(response);
    };
    accept(*starter, DownToScar);
    Require(rider.GetQuestStatus(DownToScar) == QUEST_STATUS_COMPLETE, "The genuine breadcrumb should be accepted and ready for the trip");
    auto approach = storyteller->GetNearPosition(1.0f, 0.0f);
    map.PlayerRelocation(&rider, approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), approach.GetOrientation());
    reward(DownToScar);
    Require(rider.GetQuestRewardStatus(DownToScar), "The real storyteller must receive the breadcrumb");
    accept(*storyteller, StoryQuest);
    Require(rider.GetQuestStatus(StoryQuest) == QUEST_STATUS_INCOMPLETE, "Player must have the actual story in the log");
    Tick(rider, 300);
    if (original)
    {
        Require(!rider.GetVehicle() && !rider.HasAura(StoryAura) && rider.GetSummonList(Theldurin)->empty(),
            "Counterfactual must reproduce accepting the story with no original scene or actors");
        std::cout << "PASS expected-broken baseline: the first tale accepts without publishing its native scene\n";
        return;
    }

    auto vehicle = [&] { return rider.GetVehicleCreatureBase(); };
    auto updatePhase = [&]
    {
        if (rider.NeedPhaseRecalculate)
            rider.GetPhaseMgr().Recalculate();
        if (rider.NeedPhaseUpdate)
            rider.GetPhaseMgr().Update();
    };
    auto checkVehicle = [&]
    {
        updatePhase();
        auto root = vehicle();
        Require(root && root->GetEntry() == Theldurin && root->GetVehicleKit()->GetPassenger(0) == &rider && rider.GetUnitBeingMoved() == root &&
            root->m_templateSpells[0] == Fist && root->HasQuestObjectScope() && rider.HasAura(StoryAura) && rider.GetPhases().count(293),
            "Authentic vehicle, seat, mover, Fist and story phase must be present");
        return root;
    };
    auto root = checkVehicle();
    auto tick = [&](Creature& shell, uint32 elapsed)
    {
        shell.AI()->UpdateAI(elapsed);
        map.MoveAllCreaturesInMoveList();
        Tick(rider, elapsed);
    };
    auto ack = [&]
    {
        WorldPackets::Movement::MoveTeleportAck response{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        response.MoverGUID = rider.GetGUID();
        session->HandleMoveTeleportAck(response);
        updatePhase();
    };
    rider.ExitVehicle();
    tick(*root, 100);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!vehicle() && !rider.HasAura(StoryAura) && !rider.GetPhases().count(293) && !rider.IsBeingTeleported() && rider.GetExactDist2d(storyteller) < 5.0f &&
        rider.GetQuestStatus(StoryQuest) == QUEST_STATUS_INCOMPLETE, "Early dismount must clean up at the real story teller without progress");
    auto restart = [&]
    {
        Require(sScriptMgr->OnGossipHello(&rider, storyteller), "The native retry option must be offered for the actual active quest");
        Require(sScriptMgr->OnGossipSelect(&rider, storyteller, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1), "The exact restart option must begin the genuine route");
        Tick(rider, 300);
        return checkVehicle();
    };
    restart();
    sScriptMgr->OnPlayerBeforeLogout(&rider);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!vehicle() && !rider.HasAura(StoryAura) && !rider.GetPhases().count(293) && rider.GetExactDist2d(storyteller) < 5.0f,
        "Logout cleanup must leave the rider at the quest giver without the story phase");
    root = restart();
    tick(*root, 500);
    tick(*root, 4200);
    Require(!rider.GetQuestObjectiveData(StoryQuest, Deathwing), "The opening flyby must not satisfy the Deathwing objective");
    // The party member represents an accepted player who left their own story.
    watcher.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(StoryQuest), nullptr);
    StoryParty party(rider, watcher);

    auto aim = [&](WorldObject const& target, float distance, float direction)
    {
        float x = target.GetPositionX() + std::cos(direction) * distance;
        float y = target.GetPositionY() + std::sin(direction) * distance;
        float z = map.GetHeight(root->GetPhases(), x, y, target.GetPositionZ() + 8.0f, true, 30.0f, nullptr, root);
        Require(z > INVALID_HEIGHT, "The original canyon floor must support the vehicle");
        root->StopMoving();
        map.LoadGrid(x, y);
        map.CreatureRelocation(root, x, y, z, direction + float(M_PI));
        map.MoveAllCreaturesInMoveList();
        map.PlayerRelocation(&watcher, x + 1.0f, y, z, direction);
    };
    auto punch = [&]
    {
        root->m_CreatureSpellCooldowns.erase(Fist);
        WorldPackets::Spells::CastSpell input{WorldPacket(CMSG_CAST_SPELL)};
        input.Cast.SpellID = Fist;
        session->HandleCastSpellOpcode(input);
        Tick(rider, 500);
        root->Unit::Update(500);
        map.MoveAllCreaturesInMoveList();
        Tick(rider, 200);
        Tick(watcher, 200);
    };
    auto privateSummons = [&](uint32 entry)
    {
        std::list<Creature*> entries;
        for (auto const& guid : *root->GetSummonList(entry))
            if (auto actor = map.GetCreature(guid))
                entries.push_back(actor);
        return entries;
    };
    std::list<GameObject*> rocks;
    root->GetGameObjectListWithEntryInGrid(rocks, Heap, 100.0f);
    Require(!rocks.empty(), "The original rock heaps must publish on the real terrain");
    auto obstacle = rocks.front();
    Require(obstacle->HasQuestObjectScope() && obstacle->CanTargetQuestObject(&rider) && !obstacle->CanTargetQuestObject(&watcher),
        "A real rock heap must be private to the accepted attempt");
    for (auto rock : rocks)
        rock->Update(15000);
    aim(*obstacle, 2.0f, 1.2f);
    punch();
    Require(root->IsAlive() && vehicle() == root, "A Fist cast must preserve the live controlled vehicle");
    Require(obstacle->GetGoState() != GO_STATE_READY || obstacle->getLootState() == GO_ACTIVATED, "Native Fist must open a real rock heap");
    obstacle->Update(10);
    Require(obstacle->getLootState() == GO_ACTIVATED, "The broken barrier must leave the owner's route open");
    aim(*obstacle, 2.0f, 1.2f);
    punch();
    Require(std::count_if(rocks.begin(), rocks.end(), [](GameObject const* rock) { return rock->getLootState() == GO_ACTIVATED; }) == 2,
        "A second real punch must open the next intact heap instead of selecting the open one again");

    auto elements = privateSummons(Elemental);
    Require(elements.size() >= 5, "Five private native story enemies must be available");
    for (auto enemy : elements)
    {
        if (rider.GetQuestObjectiveData(StoryQuest, Elemental) >= 5)
            break;
        if (!enemy->IsAlive())
            continue;
        Require(enemy->CanTargetQuestObject(&rider) && !enemy->CanTargetQuestObject(&watcher), "A native story enemy leaked outside its owner scope");
        aim(*enemy, 4.0f, 2.4f);
        punch();
        Require(!enemy->IsAlive(), "The real vehicle action must knock out the actual rock elemental");
    }
    Require(rider.GetQuestObjectiveData(StoryQuest, Elemental) == 5 && !rider.GetQuestObjectiveData(StoryQuest, Deathwing) &&
        !watcher.GetQuestObjectiveData(StoryQuest, Elemental),
        "The genuine private deaths must count exactly five without skipping Deathwing");
    map.LoadGrid(-6747.0f, -3190.0f);
    map.CreatureRelocation(root, -6762.0f, -3179.0f, 226.0f, 5.6f);
    map.MoveAllCreaturesInMoveList();
    tick(*root, 100);
    auto dragons = privateSummons(Deathwing);
    Require(dragons.size() == 1, "One real Deathwing must publish at the authenticated confrontation");
    auto target = dragons.front();
    aim(*target, 4.0f, 2.4f);
    punch();
    Require(!target->IsAlive() && rider.GetQuestStatus(StoryQuest) == QUEST_STATUS_COMPLETE &&
        rider.GetQuestObjectiveData(StoryQuest, Deathwing) == 1 && !watcher.GetQuestObjectiveData(StoryQuest, Deathwing),
        "The final original actor and actual punch must complete only the rider's quest");
    tick(*root, 100);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!vehicle() && !rider.HasAura(StoryAura) && !rider.GetPhases().count(293) && rider.GetExactDist2d(storyteller) < 5.0f,
        "The native return must restore the correct mover and storyteller position");
    reward(StoryQuest);
    Require(rider.GetQuestRewardStatus(StoryQuest), "The real Theldurin must accept the completed story");
    std::cout << "PASS Theldurin breadcrumb, genuine vehicle, private heap, five actual deaths, Deathwing, retry, return and reward for " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native reward requires the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeBadlandsTheldurin.Baseline", false);
        LoadStory(original);
        ExamineStory(RACE_HUMAN, original);
        ExamineStory(RACE_ORC, original);
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
