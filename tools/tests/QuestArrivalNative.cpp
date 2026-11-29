#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "AreaTriggerData.h"
#include "GameObjectModel.h"
#include "MiscPackets.h"
#include "QuestPackets.h"

void AddSC_areatrigger_scripts();

namespace
{
void LoadInputs()
{
    auto rows = WorldDatabase.Query(
#include "NativeQuestArrival.inc"
    );
    Require(rows && rows->GetRowCount() == 7, "The original arrival and follow-up quests are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(28637);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());

    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(25621,25930,25931,28635)");
    Require(objectives && objectives->GetRowCount() == 4, "Three native arrival objectives and the egg objective are required");
    do
    {
        auto row = objectives->Fetch();
        auto quest = quests[row[1].GetUInt32()];
        if (quest->Id == 25931)
        {
            Require(row[2].GetUInt8() == QUEST_OBJECTIVE_GAMEOBJECT && row[4].GetInt32() == 203384 && row[5].GetInt32() == 5,
                "Brood of Seldarria must use five original eggs");
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
        }
        else
            Require(row[2].GetUInt8() == QUEST_OBJECTIVE_AREATRIGGER && row[4].GetInt32() == -1,
                "The native arrival objective type or entry changed");
        quest->LoadQuestObjective(row);
    } while (objectives->NextRow());
    for (auto [quest, previous] : {std::pair{25622u, 25621u}, {25930u, 25925u}, {25931u, 25930u}, {28636u, 28635u}})
    {
        auto addon = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", quest);
        Require(addon && addon->Fetch()[0].GetUInt32() == previous, "The original follow-up lost its prerequisite");
        quests[quest]->prevQuests.push_back(addon->Fetch()[0].GetInt32());
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry IN(5881,5940,6571)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=203384");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=203384 AND map=1 ORDER BY guid LIMIT 5");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
}

void Check(uint32 triggerId, uint32 questId, uint32 receiverId, Races race)
{
    auto trigger = sAreaTriggerStore.LookupEntry(triggerId);
    Require(trigger && sAreaTriggerDataStore->GetAreaTriggerScriptId(triggerId) == sObjectMgr->GetScriptId("at_quest_arrival"),
        "The original Legion trigger did not select the repaired script");
    auto receiver = WorldDatabase.PQuery("SELECT c.guid,c.position_x,c.position_y,c.position_z,c.orientation FROM creature c "
        "JOIN creature_questender r ON r.id=c.id WHERE r.quest=%u AND c.id=%u AND c.map=%u", questId, receiverId, trigger->ContinentID);
    Require(receiver && receiver->GetRowCount() == 1, "The original reward receiver is unavailable");
    auto row = receiver->Fetch();
    Position const receiverPos(row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat());
    Position const arrival(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z);
    Map map(trigger->ContinentID, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Quest arrival native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, questId + 700, arrival);
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetLevel(28);
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    auto followUp = sQuestDataStore->GetQuestTemplate(questId + 1);
    auto const& objective = quest->GetObjectives().front();
    auto enter = [&]
    {
        WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
        packet.AreaTriggerID = triggerId;
        packet.Entered = true;
        session->HandleAreaTrigger(packet);
    };
    Require(player.IsInAreaTriggerRadius(trigger), "The player is not inside the original trigger volume");
    enter();
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_NONE, "Walking through before acceptance created a quest");
    if (questId == 25930)
    {
        Require(!player.CanTakeQuest(quest, false), "The volcano quest bypassed Thal'darah's Vengeance");
        player.SetRewardedQuest(25925);
    }
    Require(player.CanTakeQuest(quest, false) && !player.CanTakeQuest(followUp, false), "The actual faction or follow-up admission changed");
    player.AddQuestAndCheckCompletion(quest, nullptr);
    Require(!player.CanRewardQuest(quest, false) && !player.HasQuestObjectiveComplete(quest, objective), "Placement granted credit before actual arrival");
    enter();
    enter();
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, objective.StorageIndex) == 1 &&
        player.CanRewardQuest(quest, false) && !player.CanTakeQuest(followUp, false), "Native entry failed to store exactly one receipt");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(questId);
    session->HandleQuestLogRemoveQuest(abandon);
    player.AddQuestAndCheckCompletion(quest, nullptr);
    Require(!player.HasQuestObjectiveComplete(quest, objective), "Reacceptance inherited the canceled attempt's arrival");
    enter();
    Require(player.CanRewardQuest(quest, false), "A new accepted attempt could not complete after arrival");
    Actor npc(&map, receiverId, row[0].GetUInt32(), receiverPos);
    map.LoadGrid(receiverPos.GetPositionX(), receiverPos.GetPositionY());
    Require(map.AddToMap(static_cast<Creature*>(&npc)), "Actual receiver failed to publish");
    if (questId == 25930)
    {
        Require(player.GetItemCount(56221) == 1, "The quest did not provide the original rocket pack");
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestID = questId;
        reward.QuestGiverGUID = player.GetGUID();
        reward.ItemChoiceID = 0;
        session->HandleQuestGiverChooseReward(reward);
        Require(player.GetPopupQuestId() == followUp->Id, "The Gnomecorder did not offer Brood of Seldarria in the crater");
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestID = followUp->Id;
        accept.QuestGiverGUID = player.GetGUID();
        session->HandleQuestGiverAcceptQuest(accept);
        Require(player.GetQuestStatus(followUp->Id) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(56221) == 1,
            "The original remote follow-up did not begin with a rocket pack");

        auto eggs = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z FROM gameobject WHERE id=203384 ORDER BY guid");
        Require(eggs && eggs->GetRowCount() == 5, "Five original egg placements are required");
        do
        {
            auto egg = eggs->Fetch();
            auto x = egg[1].GetFloat(), y = egg[2].GetFloat(), z = egg[3].GetFloat();
            map.LoadGrid(x, y);
            auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 203384, egg[0].GetUInt32()));
            Require(object, "An original egg did not publish");
            map.PlayerRelocation(&player, x, y, z, 0.0f);
            Require(object->GetGOInfo()->GetLockId() == 99 && player.CastSpell(object, 8386, false) == SPELL_CAST_OK,
                "The normal Opening Attacking spell did not start on the original egg");
            Tick(player, 6000);
        } while (eggs->NextRow());
        Require(player.GetQuestObjectiveData(followUp->Id, 203384) == 5 && player.CanRewardQuest(followUp, false), "Five real eggs did not complete the follow-up");
        map.PlayerRelocation(&player, receiverPos.GetPositionX(), receiverPos.GetPositionY(), receiverPos.GetPositionZ(), receiverPos.GetOrientation());
        player.RewardQuest(followUp, 0, &npc, false);
        Require(player.GetQuestRewardStatus(followUp->Id) && !player.GetItemCount(56221), "The follow-up did not return the rocket pack");
        std::cout << "PASS crater entry, native Gnomecorder offer, five original eggs and Malyk reward\n";
        return;
    }
    map.PlayerRelocation(&player, receiverPos.GetPositionX(), receiverPos.GetPositionY(), receiverPos.GetPositionZ(), receiverPos.GetOrientation());
    player.RewardQuest(quest, 0, &npc, false);
    Require(player.GetQuestRewardStatus(questId) && player.CanTakeQuest(followUp, false), "Reward did not unlock the actual follow-up");
    std::cout << "PASS real area entry, reacceptance, reward and follow-up for quest " << questId << '\n';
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
        LoadGameObjectModelList(argv[2]);
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_areatrigger_scripts();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Reward requires private test databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadInputs();
        Check(5881, 25621, 40895, RACE_HUMAN);
        Check(5940, 25930, 41487, RACE_HUMAN);
        Check(6571, 28635, 49240, RACE_UNDEAD_PLAYER);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
