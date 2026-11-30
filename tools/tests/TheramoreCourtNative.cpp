#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "MapManager.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "ScriptedGossip.h"
#include "SmartScriptMgr.h"

void AddSC_dustwallow_marsh();

namespace
{
constexpr uint32 Proof = 27240;
constexpr uint32 Return = 27241;
constexpr uint32 ReturnSpell = 6719;
constexpr uint32 Jaina = 4968;
constexpr uint32 Anduin = 107574;
constexpr uint32 Malin = 2708;
constexpr uint32 JainaSpawn = 93014;
constexpr uint32 AnduinSpawn = 265840;
constexpr uint32 MalinSpawn = 265100;

void LoadCourt()
{
    auto quests = WorldDatabase.Query(
#include "NativeTheramoreCourt.inc"
    );
    Require(quests && quests->GetRowCount() == 7, "Both travel quests and the original Anduin phase references are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(46283);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (quests->NextRow());
    auto data = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=27241");
    Require(data && data->Fetch()[0].GetUInt32() == Proof, "The original reward prerequisite must be preserved");
    indexed[Return]->prevQuests.push_back(Proof);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(93014,265840,265100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27240,27241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27240,27241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=107574");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=6719");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=1519 AND entry=12");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=23 AND SourceGroup=1519 AND SourceEntry=12");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void Move(Player& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation());
}

void Accept(Player& player, Creature& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestID = quest;
    request.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
}

void Reward(Player& player, Creature& receiver, uint32 questId)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = questId;
    reward.QuestGiverGUID = receiver.GetGUID();
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    if (quest->m_rewChoiceItemsCount)
        reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    if (!reward.ItemChoiceID)
        if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto item : *choices)
                if (player.CanSelectQuestPackageItem(item))
                {
                    reward.ItemChoiceID = item->ItemID;
                    break;
                }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

uint32 Speak(Player& player, Creature& guide, bool expectTravel)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    auto const row = std::find_if(menu.GetMenuItems().begin(), menu.GetMenuItems().end(),
        [](auto const& item) { return item.second.Sender == GOSSIP_SENDER_MAIN && item.second.Action == Proof; });
    Require((row != menu.GetMenuItems().end()) == expectTravel, "The ship-to-court option contradicted quest admission");
    return expectTravel ? row->first : 0;
}

void Select(Player& player, Creature& guide, uint32 index)
{
    WorldPackets::NPC::GossipSelectOption option{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    option.GossipUnit = guide.GetGUID();
    option.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    option.GossipIndex = index;
    player.GetSession()->HandleGossipSelectOption(option);
}

void Acknowledge(Player& player, Map& destination)
{
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == destination.GetId(),
        "The genuine transfer selected the wrong destination map");
    // The map worker normally switches the session association before the client's acknowledgement.
    player.GetSession()->SetMap(&destination);
    player.GetSession()->HandleWorldPortAck();
    Require(player.GetMap() == &destination && player.IsInWorld() && !player.IsBeingTeleportedFar(),
        "The standard cross-map acknowledgement did not arrive");
}

void CheckCourt()
{
    auto theramore = sMapMgr->CreateBaseMap(1);
    auto stormwind = sMapMgr->CreateBaseMap(0);
    auto start = sObjectMgr->GetCreatureData(JainaSpawn);
    Require(theramore && stormwind && start && start->id == Jaina, "The original outbound guide is missing");
    auto session = new WorldSession(0, "Court native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetServerControlledPlayer();
    session->SetMap(theramore);
    LootPlayer player(session, *theramore, 2724001, {start->posX, start->posY, start->posZ, start->orientation});
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetLevel(38);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto jaina = theramore->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Jaina, JainaSpawn));
    Require(jaina && jaina->hasQuest(Proof) && jaina->hasInvolvedQuest(Return), "Jaina's native quest relations are missing");
    Speak(player, *jaina, false);
    Accept(player, *jaina, Proof);
    Require(player.GetQuestStatus(Proof) == QUEST_STATUS_COMPLETE && !player.HasPendingTeleport(),
        "Accepting Proof of Treachery must wait for actual travel selection");
    auto option = Speak(player, *jaina, true);
    Move(player, jaina->GetNearPosition(25.0f, 0.0f));
    Select(player, *jaina, option);
    Require(!player.HasPendingTeleport(), "A distant stale gossip selection caused a teleport");
    Move(player, jaina->GetPosition());
    Select(player, *jaina, Speak(player, *jaina, true));
    Require(!player.GetQuestRewardStatus(Proof), "Travel itself rewarded Proof of Treachery");
    Acknowledge(player, *stormwind);
    auto king = stormwind->GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Anduin, AnduinSpawn));
    Require(king && king->hasInvolvedQuest(Proof) && king->hasQuest(Return), "King Anduin's Legion travel relations are missing");
    Require(player.GetAreaId() == 6292 && player.GetDistance(king) < 8.0f && player.IsWithinLOSInMap(king) &&
        player.canSeeOrDetect(king), "Court arrival did not reach the real, visible King Anduin");
    Move(player, king->GetPosition());
    Accept(player, *king, Return);
    Require(player.GetQuestStatus(Return) == QUEST_STATUS_NONE, "Anduin offered the return early");
    Reward(player, *king, Proof);
    Require(player.GetQuestRewardStatus(Proof), "King Anduin did not accept the report");
    Accept(player, *king, Return);
    Require(player.GetQuestStatus(Return) == QUEST_STATUS_COMPLETE, "Anduin did not offer Return to Jaina after the reward");
    auto malinData = sObjectMgr->GetCreatureData(MalinSpawn);
    Require(malinData && malinData->id == Malin, "The original Archmage Malin is missing");
    Move(player, {malinData->posX,malinData->posY,malinData->posZ,malinData->orientation});
    auto malin = stormwind->GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Malin, MalinSpawn));
    Require(malin, "Malin's original quest travel spawn did not load");
    Select(player, *malin, Speak(player, *malin, true));
    Tick(player, 1000);
    auto teleport = sSpellMgr->GetSpellTargetPosition(ReturnSpell);
    Require(teleport && teleport->target_mapId == 1 && player.GetTeleportDest().GetExactDist(teleport->target_X,
        teleport->target_Y, teleport->target_Z) < 0.02f && !player.GetQuestRewardStatus(Return),
        "The native Theramore spell did not preserve its original destination");
    Acknowledge(player, *theramore);
    Move(player, jaina->GetPosition());
    Reward(player, *jaina, Return);
    Require(player.GetQuestRewardStatus(Return) && !player.HasPendingTeleport(), "The real return to Jaina did not reward");
    Speak(player, *jaina, false);
    std::cout << "PASS Theramore departure, actual court acknowledgement, Anduin reward and offer, native reverse trip and Jaina reward\n";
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
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_dustwallow_marsh();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Theramore fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadCourt();
        CheckCourt();
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
