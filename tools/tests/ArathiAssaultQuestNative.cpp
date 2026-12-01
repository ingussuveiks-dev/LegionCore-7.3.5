#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "BattlegroundArathiBasin.h"
#include "BattlegroundMap.h"
#include "MapInstanced.h"

namespace
{
constexpr uint32 ArathiBasinMap = 529;
constexpr uint32 AllianceQuest = 8105;
constexpr uint32 HordeQuest = 8120;

struct TestBasin : BattlegroundArathiBasin
{
    ~TestBasin() override
    {
        if (auto map = GetBgMap())
            map->SetBG(nullptr);
    }

    GameObject* Banner(unsigned node)
    {
        return GetBgMap()->GetGameObject(BgObjects[node]);
    }

    void Track(LootPlayer& player, Team team)
    {
        player.SetBGTeam(team);
        auto& members = const_cast<std::map<ObjectGuid, BattlegroundPlayer>&>(GetPlayers());
        members[player.GetGUID()].Team = team;
    }
};

void LoadAssaultData()
{
    auto quests = WorldDatabase.Query(
#include "NativeArathiAssaultQuests.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Both original Arathi Basin assault quests are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(HordeQuest + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        Require(objectives && objectives->GetRowCount() == 4, "Each faction must retain its four authored objectives");
        do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(97467,97143)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(8105,8120)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(8105,8120)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

void CheckAssault(Team team)
{
    Team const opponent = team == ALLIANCE ? HORDE : ALLIANCE;
    uint32 const accepted = team == ALLIANCE ? AllianceQuest : HordeQuest;
    uint32 const homeNode = team == ALLIANCE ? BG_AB_NODE_STABLES : BG_AB_NODE_FARM;
    auto const location = [](Team faction)
    {
        auto data = sObjectMgr->GetCreatureData(faction == ALLIANCE ? 97467 : 97143);
        Require(data, "The original Arathi questgiver's placement is required");
        return Position(data->posX, data->posY, data->posZ, data->orientation);
    };
    auto makeSession = [] { return new WorldSession(0, "Arathi Basin probe", {}, SEC_PLAYER, 6, 0, "Win",
       LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Map arathi(0, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(ArathiBasinMap, 300);
    BattlegroundMap basin(ArathiBasinMap, 300, 8105000 + team, &parent, DIFFICULTY_NONE);
    TestBasin match;
    basin.SetBG(&match);
    match.SetBgMap(&basin);
    match.Reset();
    LootPlayer main(makeSession(), arathi, 810501, location(team)), nearby(makeSession(), arathi, 810502, location(team)),
        distant(makeSession(), arathi, 810503, location(team)), enemy(makeSession(), arathi, 810504, location(opponent));
    for (LootPlayer* player : {&main, &nearby, &distant, &enemy})
    {
        Team const faction = player == &enemy ? opponent : team;
        uint32 const quest = faction == ALLIANCE ? AllianceQuest : HordeQuest;
        player->SetRace(faction == ALLIANCE ? RACE_HUMAN : RACE_ORC);
        player->setFactionForRace(player->getRace());
        player->SetLevel(50);
        player->InitDisplayIds();
        player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player->GetReputationMgr().LoadFromDB({});
        auto giver = player->FindNearestCreature(faction == ALLIANCE ? 14983 : 15021, 4.0f);
        Require(giver && giver->hasQuest(quest) && giver->hasInvolvedQuest(quest), "The original faction offer must be present");
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestID = quest;
        accept.QuestGiverGUID = giver->GetGUID();
        player->GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original faction quest did not activate");
        match.Track(*player, faction);
        player->SetBattlegroundId(basin.GetInstanceId(), 3);
    }
    Require(match.SetupBattleground(), "The real Arathi Basin control objects must spawn");
    match.StartingEventOpenDoors();
    match.SetStatus(STATUS_IN_PROGRESS);

    auto move = [&](LootPlayer& player, Position const& position)
    {
        if (player.GetMap() != &basin)
            PlacePlayer(player, basin, position);
        else
            basin.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    };
    auto click = [&](LootPlayer& player, GameObject* banner)
    {
        bool consume = false;
        match.EventPlayerClickedOnFlag(&player, banner, consume);
    };
    constexpr uint32 credit[BG_AB_DYNAMIC_NODES_COUNT] = {15001, 15002, 15003, 15004, 15005};
    for (unsigned node = 0; node < BG_AB_DYNAMIC_NODES_COUNT; ++node)
    {
        GameObject* flag = match.Banner(node);
        Require(flag && flag->GetGoType() == GAMEOBJECT_TYPE_CAPTURE_POINT, "Each of the five real flags is required");
        move(main, flag->GetPosition());
        Position distantPosition = flag->GetPosition();
        distantPosition.m_positionX += 122.0f;
        move(nearby, flag->GetNearPosition(14.0f, 0.0f));
        move(distant, distantPosition);
        move(enemy, flag->GetPosition());
        Require(!distant.IsAtGroupRewardDistance(flag), "Fixture distant teammate must stand outside the native reward radius");

        click(enemy, flag);
        Require(enemy.GetQuestObjectiveData(opponent == ALLIANCE ? AllianceQuest : HordeQuest, credit[node]) == 0,
            "A neutral flag must not satisfy the enemy-held assault objective");
        match.PostUpdateImpl(Milliseconds(flag->GetGOInfo()->capturePoint.CaptureTime + 1));
        click(distant, flag);
        Require(!main.GetQuestObjectiveData(accepted, credit[node]), "An out-of-range banner claim started the objective");
        click(main, flag);
        int32 const expected = node == homeNode ? 0 : 1;
        std::cout << "CASE team " << team << " node " << node << " status " << match.GetStatus()
            << " enemy held " << unsigned(match._GetCapturedNodesForTeam(enemy.GetBGTeamId()))
            << " team ids " << unsigned(main.GetBGTeamId()) << '/' << unsigned(enemy.GetBGTeamId())
            << " cast range " << main.IsWithinDistInMap(flag, 10.0f)
            << " reward range " << main.IsAtGroupRewardDistance(flag) << '/' << nearby.IsAtGroupRewardDistance(flag)
            << " faction receipts " << main.GetQuestObjectiveData(accepted, credit[node])
            << '/' << nearby.GetQuestObjectiveData(accepted, credit[node])
            << " expected " << expected << std::endl;
        Require(main.GetQuestObjectiveData(accepted, credit[node]) == expected &&
            nearby.GetQuestObjectiveData(accepted, credit[node]) == expected && !distant.GetQuestObjectiveData(accepted, credit[node]),
            "The enemy-held flag must credit eligible nearby teammates and the correct faction objective");
        click(main, flag);
        click(enemy, flag);
        Require(main.GetQuestObjectiveData(accepted, credit[node]) == expected,
            "Repeated clicking or an enemy defense modified the existing credit");
    }
    Require(main.GetQuestStatus(accepted) == QUEST_STATUS_COMPLETE && nearby.GetQuestStatus(accepted) == QUEST_STATUS_COMPLETE &&
        distant.GetQuestStatus(accepted) == QUEST_STATUS_INCOMPLETE, "Four native node objectives must complete for the correct nearby faction");
    PlacePlayer(main, arathi, location(team));
    auto receiver = main.FindNearestCreature(team == ALLIANCE ? 14983 : 15021, 4.0f);
    Require(receiver && receiver->hasInvolvedQuest(accepted), "The original Arathi quest receiver was not found");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = accepted;
    reward.QuestGiverGUID = receiver->GetGUID();
    main.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(main.GetQuestRewardStatus(accepted), "The original faction receiver did not reward the four assaults");
    const_cast<std::map<ObjectGuid, BattlegroundPlayer>&>(match.GetPlayers()).clear();
    std::cout << "PASS " << accepted << " original faction acceptance, five real flags, four enemy-held assaults, range and reward\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native turn-in requires isolated character data");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{ArathiBasinMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{ArathiBasinMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        GameTime::UpdateGameTimers();
        LoadAssaultData();
        CheckAssault(ALLIANCE);
        CheckAssault(HORDE);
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
