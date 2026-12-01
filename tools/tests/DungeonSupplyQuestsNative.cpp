#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "MapInstanced.h"

void AddSC_instance_blackrock_depths();
void AddSC_instance_stratholme();

namespace
{
struct SupplyRoute
{
    uint32 Quest, Map, Giver, Race, Class, Container, Lock, LootTable, LootItem, Amount, Reward;
};

constexpr SupplyRoute SupplyRoutes[] = {
    {27352, 329, 252830, RACE_HUMAN, CLASS_WARRIOR, 181085, 57, 17899, 13180, 1, 0},
    {27352, 329, 252830, RACE_ORC, CLASS_WARRIOR, 181085, 57, 17899, 13180, 1, 0},
    {28399, 230, 265178, RACE_HUMAN, CLASS_WARLOCK, 207145, 1691, 35948, 64308, 6, 65621},
    {28459, 230, 264108, RACE_ORC, CLASS_WARLOCK, 207145, 1691, 35948, 64308, 6, 65627}
};

void LoadSupplyQuests()
{
    auto quests = WorldDatabase.Query(
#include "NativeDungeonSupplyQuests.inc"
    );
    Require(quests && quests->GetRowCount() == 5, "All three dungeon collection quests and introductions must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28460);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original dungeon quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        auto route = std::find_if(std::begin(SupplyRoutes), std::end(SupplyRoutes), [&](SupplyRoute const& route) { return route.Quest == quest->Id; });
        if (route == std::end(SupplyRoutes))
            continue;
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", quest->Id);
        Require(objectives && objectives->GetRowCount() == 1 && objectives->Fetch()[4].GetUInt32() == route->LootItem &&
            objectives->Fetch()[5].GetUInt32() == route->Amount, "Original item objective changed");
        quest->LoadQuestObjective(objectives->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(252830,265178,264108)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE (id=181085 AND map=329) OR (id=207145 AND map=230)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27352,28399,28459)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27352,28399,28459)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map IN(230,329)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE (Entry=17899 AND Item=13180) OR (Entry=35948 AND Item=64308)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 2, "Original crate and stone loot must load");
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sWorld->setRate(RATE_DROP_ITEM_POOR, 1.0f);
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.0f);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_blackrock_depths();
    AddSC_instance_stratholme();
    sScriptMgr->SwapScriptContext(true);
}

void CheckSupplyQuest(SupplyRoute const& route)
{
    auto data = sObjectMgr->GetCreatureData(route.Giver);
    Require(data, "The original questgiver placement is missing");
    Map city(data->mapid, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(route.Map, 300);
    InstanceMap dungeon(route.Map, 300, route.Quest, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    Require(dungeon.GetInstanceScript(), "The original dungeon instance script must load");
    Map& giverMap = data->mapid == route.Map ? static_cast<Map&>(dungeon) : city;
    auto session = new WorldSession(0, "Dungeon collection probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, giverMap, uint64(route.Quest) * 100 + route.Race, {data->posX, data->posY, data->posZ, data->orientation});
    player.SetLevel(50);
    player.SetRace(Races(route.Race));
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.Class);
    player.setFactionForRace(Races(route.Race));
    player.InitDisplayIds();
    auto giver = player.FindNearestCreature(data->id, 5.0f);
    Require(giver && giver->GetDBTableGUIDLow() == route.Giver, "The original questgiver did not enter its map");
    player.GetReputationMgr().LoadFromDB({});
    for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    if (quest->PrevQuestID)
    {
        Require(!player.CanTakeQuest(quest, false), "The collection quest must require its original introduction");
        player.SetRewardedQuest(quest->PrevQuestID);
    }
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver->GetGUID();
    accept.QuestID = route.Quest;
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(quest, false),
        "The original collector must offer the quest and require the gathered item");

    auto spawns = WorldDatabase.PQuery("SELECT guid,position_x,position_y,position_z,orientation FROM gameobject WHERE id=%u AND map=%u ORDER BY guid", route.Container, route.Map);
    Require(spawns && spawns->GetRowCount() == (route.Map == 329 ? 3 : 31), "Original containers must exist in the actual dungeon");
    do
    {
        auto row = spawns->Fetch();
        Position pos{row[1].GetFloat(),row[2].GetFloat(),row[3].GetFloat(),row[4].GetFloat()};
        PlacePlayer(player, dungeon, pos);
        std::list<GameObject*> objects;
        player.GetGameObjectListWithEntryInGrid(objects, route.Container, 5.0f);
        auto found = std::find_if(objects.begin(), objects.end(), [&](GameObject const* container) { return container->GetDBTableGUIDLow() == row[0].GetUInt32(); });
        Require(found != objects.end(), "The original dungeon container did not enter its grid");
        auto container = *found;
        container->Update(10000);
        Require(container->GetGOInfo()->GetLockId() == route.Lock && container->GetGOInfo()->GetLootId() == route.LootTable &&
            container->ActivateToQuest(&player), "The native quest marker, lock and loot table must match");
        Require(player.CastSpell(container, 3365, false) == SPELL_CAST_OK, "The original container must accept the client opening spell");
        Tick(player, 6000);
        Require(player.GetLootGUID() == container->GetGUID(), "The original container must open its actual loot");
        TakeLoot(*session, player, container->loot, route.LootItem);
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = container->GetGUID();
        session->HandleLootRelease(close);
    } while (player.GetItemCount(route.LootItem, false) < route.Amount && spawns->NextRow());

    auto collected = player.GetItemCount(route.LootItem, false);
    Require(collected >= route.Amount && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.CanRewardQuest(quest, false),
        "Native packets must collect the actual items and complete the quest");
    PlacePlayer(player, giverMap, giver->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver->GetGUID();
    reward.QuestID = route.Quest;
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(route.LootItem, false) == collected - route.Amount &&
        (!route.Reward || player.HasItemCount(route.Reward)), "The actual giver must exchange the required quantity for the original reward");
    std::cout << "PASS " << route.Quest << " race " << route.Race << " original chest, lock, item packets, and native reward\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native reward requires an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{230,{}},{329,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{230,{}},{329,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(150000);
        GameTime::UpdateGameTimers();
        LoadSupplyQuests();
        for (auto const& route : SupplyRoutes)
            CheckSupplyQuest(route);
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
