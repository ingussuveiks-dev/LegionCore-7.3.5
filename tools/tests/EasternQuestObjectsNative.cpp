#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "GameObjectPackets.h"

namespace
{
struct Route
{
    uint32 Quest;
    uint32 Actor;
    uint32 ActorSpawn;
    uint32 Object;
    uint32 Zone;
    uint32 Area;
    uint32 Required;
    uint32 Next;
    Races Race;
};

constexpr Route Routes[] = {
    {26304, 52980, 5298000, 204247, 33, 103, 8, 0, RACE_ORC},
    {26780, 44043, 145644, 204247, 33, 103, 8, 0, RACE_HUMAN},
    {26717, 43738, 125051, 204777, 10, 245, 1, 26719, RACE_HUMAN},
    {26723, 43861, 215838, 204816, 10, 243, 1, 26724, RACE_HUMAN}
};

class PlacedClue : public GameObject
{
public:
    PlacedClue(Map& map, uint32 entry, Field* row)
    {
        m_DBTableGuid = row[0].GetUInt32();
        Position pos{row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat()};
        G3D::Quat rotation{row[5].GetFloat(), row[6].GetFloat(), row[7].GetFloat(), row[8].GetFloat()};
        map.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
        Require(Create(m_DBTableGuid, entry, &map, 1, pos, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "Could not publish the genuine shared quest object");
        Update(10000);
        Require(GetGoType() == GAMEOBJECT_TYPE_GOOBER && getLootState() == GO_READY && !GetGOInfo()->GetLockId(),
            "The original object no longer uses direct interaction");
    }

    ~PlacedClue() override
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

void LoadRoutes()
{
    auto rows = WorldDatabase.Query(
#include "NativeEasternQuestObjects.inc"
    );
    Require(rows && rows->GetRowCount() == 6, "The original quest and next-quest records are missing");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(26782);
    sQuestDataStore->*Access(QuestMaxTag{}) = 26781;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    for (auto const& route : Routes)
    {
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", route.Quest);
        Require(objective && objective->GetRowCount() == 1, "The original object quest should have one objective");
        auto row = objective->Fetch();
        Require(row[2].GetUInt8() == QUEST_OBJECTIVE_GAMEOBJECT && row[4].GetUInt32() == route.Object && row[5].GetUInt32() == route.Required,
            "The original object or objective count changed");
        quests[route.Quest]->LoadQuestObjective(row);
        quests[route.Quest]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(5298000,145644,125051,215838)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(26304,26717,26719,26723,26724,26780)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(26304,26717,26723,26780)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadGameObjectForQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

void Check(Route const& route, bool baseline)
{
    auto data = sObjectMgr->GetCreatureData(route.ActorSpawn);
    Require(data && data->mapid == 0 && data->id == route.Actor, "The original quest giver and receiver are missing");
    Map map(0, 300, 0, DIFFICULTY_NONE);
    Position camp{data->posX, data->posY, data->posZ, data->orientation};
    LootPlayer player(SupplySession(), map, route.Quest, camp), outsider(SupplySession(), map, route.Quest + 100000, camp);
    for (auto actor : {&player, &outsider})
    {
        actor->SetRace(route.Race);
        actor->setFactionForRace(route.Race);
        actor->SetLevel(30);
        actor->InitDisplayIds();
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        actor->GetReputationMgr().LoadFromDB({});
    }
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, route.Actor, route.ActorSpawn));
    Require(giver && giver->hasQuest(route.Quest) && giver->hasInvolvedQuest(route.Quest), "The active route lacks its real giver or receiver");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = route.Quest;
    accept.QuestGiverGUID = giver->GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The real giver did not open the quest log entry");
    auto quest = sQuestDataStore->GetQuestTemplate(route.Quest);

    auto rows = WorldDatabase.PQuery("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE id=%u AND map=0 AND zoneId=%u AND areaId=%u AND phaseMask=1 ORDER BY guid", route.Object, route.Zone, route.Area);
    Require(rows && rows->GetRowCount() >= route.Required, "The original objective placements are missing");
    auto click = [](LootPlayer& actor, GameObject const& object)
    {
        WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
        use.Guid = object.GetGUID();
        actor.GetSession()->HandleGameObjectUse(use);
    };
    auto count = [&] { return player.GetQuestObjectiveData(route.Quest, route.Object); };
    for (uint32 prior = 0; prior < route.Required; ++prior)
    {
        PlacedClue object(map, route.Object, rows->Fetch());
        SupplyMove(player, object.GetPosition());
        SupplyMove(outsider, object.GetPosition());
        click(outsider, object);
        if (baseline)
        {
            Require(object.ActivateToQuest(&player) && !object.ActivateToQuest(&outsider) && object.getLootState() == GO_ACTIVATED && !count(),
                "The old nonparticipant activation did not reproduce despite the correct quest marker");
            click(player, object);
            Require(!count(), "The nonparticipant no longer temporarily blocked the accepted player");
            std::cout << "EXPECTED_BROKEN outsider activated placed quest object " << route.Object << " before " << route.Quest << '\n';
            return;
        }
        Require(object.ActivateToQuest(&player) && !object.ActivateToQuest(&outsider) && object.getLootState() == GO_READY,
            "The shared object did not reflect quest admission, or an outsider changed it");
        Require(count() == prior && !player.CanRewardQuest(quest, false), "The objective credited before the actual interaction");
        click(player, object);
        Require(count() == prior + 1 && object.getLootState() == GO_ACTIVATED, "The original interaction did not credit exactly once");
        click(player, object);
        Require(count() == prior + 1, "An already activated shared object granted duplicate credit");
        Require(prior + 1 == route.Required || rows->NextRow(), "The actual object population could not supply the quest");
    }
    SupplyMove(player, camp);
    Require(player.CanRewardQuest(quest, false), "The original receiver cannot take the finished objective");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = giver->GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest), "The real quest reward did not succeed");
    if (route.Next)
        Require(player.GetNextQuest(giver->GetGUID(), quest) == sQuestDataStore->GetQuestTemplate(route.Next), "The original Duskwood follow-up did not appear");
    std::cout << "PASS quest " << route.Quest << ", " << route.Required << " real objects, native turn-in and retained next quest\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        LoadRoutes();
        for (auto const& route : Routes)
            Check(route, sConfigMgr->GetBoolDefault("NativeEasternQuestObjects.Baseline", false));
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
