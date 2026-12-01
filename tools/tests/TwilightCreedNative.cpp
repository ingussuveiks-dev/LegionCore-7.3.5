#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "GameObjectPackets.h"
#include "MapInstanced.h"
#include "SpellPackets.h"

void AddSC_instance_blackrock_depths();

namespace
{
constexpr uint32 Depths = 230, Creed = 207088, Flames = 207087, Torch = 63428, Burn = 89777;
constexpr uint32 Books[] = {104019, 104020, 104021, 104022, 104023, 104024, 104025, 104056};
struct PriestRoute
{
    Races Race;
    Classes WrongClass;
    uint32 Introduction, Quest, Starter, Trainer, Reward;
};
constexpr PriestRoute TwilightRoutes[] = {
    {RACE_DWARF, CLASS_WARRIOR, 28285, 28328, 82258, 266130, 65616},
    {RACE_UNDEAD_PLAYER, CLASS_WARRIOR, 28304, 28474, 135108, 264522, 65633},
    {RACE_BLOODELF, CLASS_PALADIN, 28307, 28475, 11520, 264545, 65634},
    {RACE_TAUREN, CLASS_WARRIOR, 28308, 28476, 94366, 264117, 65635},
    {RACE_TROLL, CLASS_WARRIOR, 28309, 28477, 135108, 264278, 65636},
    {RACE_GOBLIN, CLASS_WARRIOR, 28323, 28478, 94366, 14208075, 65637},
};

void LoadCreed()
{
    auto quests = WorldDatabase.Query(
#include "NativeTwilightCreed.inc"
    );
    Require(quests && quests->GetRowCount() == 12, "All six original Twilight Scheming routes must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28479);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original priest quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
        {
            quest->prevQuests.push_back(quest->PrevQuestID);
            auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=%u", quest->Id);
            Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Creed &&
                objective->Fetch()[5].GetUInt32() == 8 && quest->SourceItemId == Torch, "Original eight-book objective and torch are required");
            quest->LoadQuestObjective(objective->Fetch());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
        }
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(82258,266130,135108,264522,11520,264545,94366,264117,264278,350875,14208075)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=207088");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28285,28304,28307,28308,28309,28323,28328,28474,28475,28476,28477,28478)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(28285,28304,28307,28308,28309,28323,28328,28474,28475,28476,28477,28478)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=230");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_blackrock_depths();
    sScriptMgr->SwapScriptContext(true);
}

void CheckCreed(PriestRoute const& route, bool original)
{
    Map kalimdor(1, 300, 0, DIFFICULTY_NONE);
    Map eastern(0, 300, 0, DIFFICULTY_NONE);
    Map outland(530, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(Depths, 300);
    InstanceMap dungeon(Depths, 300, route.Quest, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    Require(dungeon.GetInstanceScript(), "Blackrock Depths must be a genuine instance");
    auto actor = [&](uint32 spawn)
    {
        auto data = sObjectMgr->GetCreatureData(spawn);
        Require(bool(data), "Original priest trainer placement is missing");
        Map& map = data->mapid == 1 ? kalimdor : (data->mapid == 0 ? eastern : outland);
        map.LoadGrid(data->posX, data->posY);
        auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(data->mapid, data->id, spawn));
        Require(creature && creature->GetDBTableGUIDLow() == spawn, "The original priest trainer did not publish");
        return creature;
    };
    auto starter = actor(route.Starter);
    auto trainer = actor(route.Trainer);
    auto session = new WorldSession(0, "Twilight Creed probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, *starter->GetMap(), route.Quest, starter->GetPosition());
    player.SetLevel(50);
    player.SetRace(route.Race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.WrongClass);
    player.setFactionForRace(route.Race);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto intro = sQuestDataStore->GetQuestTemplate(route.Introduction);
    bool const missingIntroClass = route.Introduction == 28308 || route.Introduction == 28309 || route.Introduction == 28323;
    Require(player.CanTakeQuest(intro, false) == (original && missingIntroClass), "Priest-only introduction admission must match the test state");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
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
        response.QuestGiverGUID = trainer->GetGUID();
        response.QuestID = quest;
        session->HandleQuestGiverChooseReward(response);
    };
    accept(*starter, route.Introduction);
    Require(player.GetQuestStatus(route.Introduction) == QUEST_STATUS_COMPLETE, "The real priest introduction should enter the log");
    PlacePlayer(player, *trainer->GetMap(), trainer->GetPosition());
    reward(route.Introduction);
    auto task = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(player.GetQuestRewardStatus(route.Introduction) && player.GetNextQuest(trainer->GetGUID(), intro) == task,
        "The real priest trainer should offer the next quest on actual turn-in");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.WrongClass);
    bool const missingTaskClass = route.Quest == 28476 || route.Quest == 28478;
    Require(player.CanTakeQuest(task, false) == (original && missingTaskClass), "Priest-only class quest admission must match the test state");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
    accept(*trainer, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Torch) == 1,
        "The original priest trainer must provide the Glowing Torch");
    auto count = [&] { return player.GetQuestObjectiveData(route.Quest, Creed); };
    auto open = [&](GameObject& book)
    {
        WorldPackets::GameObject::GameObjectUse request{WorldPacket(CMSG_GAME_OBJ_USE)};
        request.Guid = book.GetGUID();
        session->HandleGameObjectUse(request);
        Tick(player, 2000);
    };
    auto castTorch = [&](GameObject& book)
    {
        auto item = player.GetItemByEntry(Torch);
        Require(item && item->IsInWorld(), "The real carried torch must exist");
        player.RemoveSpellCooldown(Burn);
        player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Burn));
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = item->GetGUID();
        use.bagIndex = item->GetBagSlot();
        use.slot = item->GetSlot();
        use.Cast.SpellID = Burn;
        use.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
        use.Cast.Target.Unit = book.GetGUID();
        session->HandleUseItemOpcode(use);
        Tick(player, 2000);
    };
    for (unsigned index = 0; index < std::size(Books); ++index)
    {
        auto data = sObjectMgr->GetGOData(Books[index]);
        Require(data && data->id == Creed && data->mapid == Depths, "Original Twilight Creed placement is missing");
        PlacePlayer(player, dungeon, {data->posX, data->posY, data->posZ, data->orientation});
        std::list<GameObject*> copies;
        player.GetGameObjectListWithEntryInGrid(copies, Creed, 5.0f);
        auto found = std::find_if(copies.begin(), copies.end(), [&](GameObject* copy) { return copy->GetDBTableGUIDLow() == Books[index]; });
        Require(found != copies.end(), "An original book must appear in the instance grid");
        auto book = *found;
        PlacePlayer(player, dungeon, book->GetNearPosition(1.0f, 0.0f));
        book->Update(15000);
        Require(book->getLootState() == GO_READY && book->GetGOInfo()->GetLockId() == 1940 && book->GetGOInfo()->goober.spell == 89779,
            "Each real book must retain its authored lock and fire spell");
        if (!index)
        {
            player.DestroyItemCount(Torch, 1, true);
            open(*book);
            if (original)
            {
                Require(count() == 1, "Counterfactual must reproduce burn credit without a torch");
                std::cout << "PASS expected-broken baseline: bare use burns a book for " << route.Quest << '\n';
                return;
            }
            Require(!count() && book->getLootState() == GO_READY && !player.FindNearestGameObject(Flames, 7.0f),
                "Bare use must give no progress or flame");
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(route.Quest);
            session->HandleQuestLogRemoveQuest(abandon);
            PlacePlayer(player, *trainer->GetMap(), trainer->GetPosition());
            accept(*trainer, route.Quest);
            Require(player.HasItemCount(Torch), "Reacceptance must reissue the native torch");
            PlacePlayer(player, dungeon, book->GetNearPosition(1.0f, 0.0f));
        }
        if (index % 2)
        {
            player.RemoveSpellCooldown(Burn);
            player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Burn));
            open(*book);
        }
        else
            castTorch(*book);
        Require(count() == index + 1 && book->getLootState() == GO_ACTIVATED, "The native torch must burn the real book and count it once");
        auto flames = player.FindNearestGameObject(Flames, 7.0f);
        Require(flames && flames->GetSpellId() == 89779 && flames->GetDistance(book) < 3.0f,
            "The authored burn spell must publish its fire at the actual book");
        open(*book);
        Require(count() == index + 1, "A burning book must not give duplicate progress");
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && trainer->hasInvolvedQuest(route.Quest),
        "Eight real books must finish the original priest quest");
    PlacePlayer(player, *trainer->GetMap(), trainer->GetPosition());
    reward(route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(route.Reward) == 1 && !player.HasItemCount(Torch),
        "The real priest trainer must exchange completion for its native reward and collect the torch");
    std::cout << "PASS " << route.Quest << " priest introduction, issued torch, eight real fires and reward " << route.Reward << '\n';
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{230,{}},{530,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{230,{}},{530,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadCreed();
        bool const original = sConfigMgr->GetBoolDefault("NativeTwilightCreed.Baseline", false);
        for (auto const& route : TwilightRoutes)
            CheckCreed(route, original);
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
