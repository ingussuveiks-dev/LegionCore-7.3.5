#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GameObjectPackets.h"
#include "MapInstanced.h"
#include "QuestPackets.h"

void AddSC_scholomance();
void AddSC_instance_scholomance();

namespace
{
constexpr uint32 MapId = 1007;
constexpr uint32 QuestId = 31440;
constexpr uint32 SkullGuid = 200217;
constexpr uint32 Books[][2] = {{214101,25190040}, {214105,72235}, {214106,72215}, {214107,72216}};

Quest* LoadTomes()
{
    auto quests = WorldDatabase.Query(
#include "NativeScholomanceTomes.inc"
    );
    Require(quests && quests->GetRowCount() == 1, "The original level 38 quest is required");
    auto quest = new Quest(quests->Fetch());
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(QuestId + 1);
    indexed[QuestId] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=31440 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 4, "Four original books are required for completion");
    for (auto const& book : Books)
    {
        auto row = objectives->Fetch();
        Require(row[2].GetUInt8() == QUEST_OBJECTIVE_GAMEOBJECT && row[4].GetUInt32() == book[0] && row[5].GetUInt32() == 1,
            "The original quest objective changed");
        quest->LoadQuestObjective(row);
        objectives->NextRow();
    }
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=200217");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1007");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1007 "
        "AND (id IN(214101,214105,214106,214107) OR guid IN(72196,72198,72204,72205,72208,72210,72236))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31440");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31440");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto seasonal = WorldDatabase.Query("SELECT COUNT(*) FROM game_event_gameobject AS e JOIN legion_world.gameobject AS g ON g.guid=e.guid "
        "WHERE g.map=1007 AND e.eventEntry=1");
    Require(seasonal && seasonal->Fetch()[0].GetUInt32() == 0, "Permanent Scholomance objects are still gated by Midsummer");
    return quest;
}

void Setup(LootPlayer& player)
{
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetLevel(38);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

void Move(Map& map, LootPlayer& player, Position const& target)
{
    map.PlayerRelocation(&player, target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
}

void CheckTomes(Quest* quest)
{
    auto start = sObjectMgr->GetCreatureData(SkullGuid);
    Require(start && start->id == 64562 && start->mapid == MapId, "The original Talking Skull is required");
    MapInstanced parent(MapId, 300);
    InstanceMap map(MapId, 300, 9940400, DIFFICULTY_NORMAL, &parent);
    map.CreateInstanceData(nullptr);
    Require(map.GetInstanceScript(), "Real Scholomance instance script did not load");
    auto session = new WorldSession(0, "Scholomance native reader", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    auto visitorSession = new WorldSession(0, "Scholomance visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, 3144001, {start->posX, start->posY, start->posZ, start->orientation});
    LootPlayer visitor(visitorSession, map, 3144002, player.GetPosition());
    Setup(player);
    Setup(visitor);
    auto skull = player.FindNearestCreature(start->id, 4.0f);
    Require(skull && skull->GetDBTableGUIDLow() == SkullGuid && skull->hasQuest(QuestId) && skull->hasInvolvedQuest(QuestId),
        "Talking Skull must offer and receive The Four Tomes");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = skull->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original skull did not admit level 38");

    for (auto const& book : Books)
    {
        auto placement = sObjectMgr->GetGOData(book[1]);
        Require(placement && placement->id == book[0], "One of the four original book entries was not placed");
        Move(map, player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
        map.LoadGrid(placement->posX, placement->posY);
        auto object = player.FindNearestGameObject(book[0], 4.0f);
        Require(object && object->GetDBTableGUIDLow() == book[1] && object->getLootState() != GO_ACTIVATED &&
            object->GetGOInfo()->GetLockId() == 93, "Original placed book lock not found");
        object->Update(10000);
        float const modelHeight = map.GetHeight({}, placement->posX, placement->posY, placement->posZ + 0.6f, true, 6.0f);
        if (book[0] == 214101)
            Require(std::abs(modelHeight - object->GetPositionZ()) < 0.1f, "The restored tome is not on the Reliquary table");

        Position approach;
        bool accessible = false;
        for (float radius : {1.8f, 2.5f, 3.0f})
        {
            for (float angle : {0.0f, 1.57f, 3.14f, 4.71f})
            {
                approach = object->GetNearPosition(radius, angle);
                float const floor = object->GetHeight(approach.GetPositionX(), approach.GetPositionY(), placement->posZ + 0.6f, true, 8.0f);
                if (std::abs(floor - placement->posZ) > 3.0f)
                    continue;
                approach.m_positionZ = floor;
                Move(map, player, approach);
                if (player.IsWithinLOSInMap(object) && object->IsWithinDistInMap(&player, object->GetInteractionDistance()))
                {
                    accessible = true;
                    break;
                }
            }
            if (accessible)
                break;
        }
        std::cout << "CASE Tome " << book[0] << " modelZ=" << modelHeight << " approachZ=" << approach.GetPositionZ()
            << " accessible=" << accessible << std::endl;
        Require(accessible, "A nearby ground position could not reach the book");
        WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
        use.Guid = object->GetGUID();
        Move(map, visitor, approach);
        visitorSession->HandleGameObjectUse(use);
        Require(object->getLootState() == GO_READY, "A character without the quest consumed the book");
        Move(map, player, object->GetNearPosition(25.0f, 0.0f));
        session->HandleGameObjectUse(use);
        Require(object->getLootState() == GO_READY && player.GetQuestObjectiveData(QuestId, book[0]) == 0,
            "Out-of-range use awarded credit");
        Move(map, player, approach);
        if (book[0] == 214101 || book[0] == 214107)
        {
            Require(player.CastSpell(object, 6477, false) == SPELL_CAST_OK, "Native lock-93 Opening rejected the placed tome");
            Tick(player, 5500);
        }
        else
            session->HandleGameObjectUse(use);
        Require(object->getLootState() == GO_ACTIVATED && player.GetQuestObjectiveData(QuestId, book[0]) == 1,
            "A real interaction did not record the correct tome objective");
        session->HandleGameObjectUse(use);
        Require(player.GetQuestObjectiveData(QuestId, book[0]) == 1, "Repeated use credited the same book twice");
        Require(player.CanRewardQuest(quest, false) == (book[0] == 214107), "A partially fulfilled book quest changed the reward gate");
    }

    Move(map, player, skull->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = skull->GetGUID();
    if (quest->m_rewChoiceItemsCount)
        reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(QuestId), "Talking Skull did not deliver the original reward");
    for (uint32 guid : {72196,72198,72204,72205,72208,72210,72236})
    {
        auto placement = sObjectMgr->GetGOData(guid);
        Require(placement, "A reviewed door or alchemy object lost its placement");
        Move(map, visitor, {placement->posX, placement->posY, placement->posZ, placement->orientation});
        map.LoadGrid(placement->posX, placement->posY);
        auto object = visitor.FindNearestGameObject(placement->id, 1.5f);
        Require(object && object->GetDBTableGUIDLow() == guid, "A permanent dungeon object was absent outside Midsummer");
    }
    std::cout << "PASS Scholomance four accessible actual tomes, at-level acceptance, guarded interaction and native reward\n";
}
}

int RunDungeonQuestProbe(int argc, char** argv, uint32 mapId, void (*registerScripts)(), void (*check)())
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        registerScripts();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Scholomance fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{mapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{mapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        check();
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

void RegisterScholomanceProbeScripts()
{
    AddSC_scholomance();
    AddSC_instance_scholomance();
}

#ifndef SCHOLOMANCE_TOMES_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    return RunDungeonQuestProbe(argc, argv, MapId, RegisterScholomanceProbeScripts, [] { CheckTomes(LoadTomes()); });
}
#endif
