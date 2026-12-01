#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"

#include "GameObjectPackets.h"
#include "QuestPackets.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 Dousing = 28126, DyingKnowledge = 29029, Water = 12906, Sprinkle = 17155;
constexpr uint32 Andalar = 51664, AndalarSpawn = 172183, Greta = 10922, GretaSpawn = 171001;
constexpr uint32 Braziers[][2] = {{176158, 52745}, {176159, 52637}, {176160, 52640}, {176161, 52747}};

Quest* LoadDousing()
{
    auto quests = WorldDatabase.Query(
#include "NativeShadowHoldBraziers.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Shadow Hold native quests must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(DyingKnowledge + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original Shadow Hold quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
    } while (quests->NextRow());
    auto quest = indexed[Dousing];
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=28126 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 4 && quest->SourceItemId == Water, "The four original braziers and water are required");
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(172183,171001)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(52745,52637,52640,52747)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28126,29029)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(28126,29029)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    return quest;
}

void CheckDousing(Races race, Quest& quest, bool original)
{
    Map felwood(1, 300, 0, DIFFICULTY_NONE);
    auto actor = [&](uint32 entry, uint32 spawn)
    {
        auto data = sObjectMgr->GetCreatureData(spawn);
        Require(data && data->id == entry && data->mapid == 1, "Original Shadow Hold quest actor is missing");
        felwood.LoadGrid(data->posX, data->posY);
        auto result = felwood.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, spawn));
        Require(result && result->GetZoneId() == 361, "Original Shadow Hold quest actor did not publish in Felwood");
        return result;
    };
    auto giver = actor(Andalar, AndalarSpawn);
    auto receiver = actor(Greta, GretaSpawn);
    auto session = new WorldSession(0, "Shadow Hold probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, felwood, Dousing * 100 + race, giver->GetPosition());
    player.SetLevel(46);
    player.SetRace(race);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto move = [&](WorldObject& target)
    {
        auto position = target.GetNearPosition(1.0f, 0.0f);
        felwood.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), target.GetOrientation());
    };
    auto accept = [&]
    {
        move(*giver);
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestGiverGUID = giver->GetGUID();
        request.QuestID = Dousing;
        session->HandleQuestGiverAcceptQuest(request);
    };
    accept();
    if (original)
    {
        Require(player.GetQuestStatus(Dousing) == QUEST_STATUS_NONE && quest.PrevQuestID == DyingKnowledge,
            "Old data must reproduce rejection of the authentic active offer");
        // Isolate the separate bare-click fault under the old GO path once the log entry exists.
        quest.prevQuests.clear();
        accept();
        quest.prevQuests.push_back(DyingKnowledge);
    }
    Require(player.GetQuestStatus(Dousing) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Water) == 1,
        "Andalar must offer the real quest and give the original Purified Moonwell Water");
    auto open = [&](GameObject& brazier)
    {
        WorldPackets::GameObject::GameObjectUse request{WorldPacket(CMSG_GAME_OBJ_USE)};
        request.Guid = brazier.GetGUID();
        session->HandleGameObjectUse(request);
        Tick(player, 4000);
    };
    auto sprinkle = [&](GameObject& brazier)
    {
        Item* item = player.GetItemByEntry(Water);
        Require(item && item->IsInWorld(), "The real water item must be carried for an item-use packet");
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = item->GetGUID();
        use.bagIndex = item->GetBagSlot();
        use.slot = item->GetSlot();
        use.Cast.SpellID = Sprinkle;
        use.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
        use.Cast.Target.Unit = brazier.GetGUID();
        session->HandleUseItemOpcode(use);
        Tick(player, 4000);
    };
    for (unsigned index = 0; index < std::size(Braziers); ++index)
    {
        auto [entry, spawn] = Braziers[index];
        auto data = sObjectMgr->GetGOData(spawn);
        Require(data && data->id == entry && data->mapid == 1, "Original Shadow Hold brazier placement missing");
        felwood.LoadGrid(data->posX, data->posY);
        auto brazier = felwood.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
        Require(brazier && brazier->GetZoneId() == 361 && brazier->GetGOInfo()->GetLockId() == 999,
            "Each real brazier must retain the native moonwell-water lock");
        move(*brazier);
        brazier->Update(15000);
        Require(brazier->getLootState() == GO_READY, "An untouched original brazier must be ready");
        if (!index)
        {
            player.DestroyItemCount(Water, 1, true);
            open(*brazier);
            if (original)
            {
                Require(player.GetQuestObjectiveData(Dousing, entry) == 1, "Counterfactual must reproduce quest credit without the water");
                std::cout << "PASS expected-broken baseline: Andalar blocked by an unavailable quest and direct use credits without water\n";
                return;
            }
            Require(!player.GetQuestObjectiveData(Dousing, entry) && brazier->getLootState() == GO_READY,
                "Using the real brazier without water must leave it untouched");
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(Dousing);
            session->HandleQuestLogRemoveQuest(abandon);
            accept();
            Require(player.GetItemCount(Water) == 1, "Reacceptance must reissue the native water");
            move(*brazier);
        }
        if (index % 2)
            open(*brazier);
        else
            sprinkle(*brazier);
        Require(player.GetQuestObjectiveData(Dousing, entry) == 1 && brazier->getLootState() == GO_ACTIVATED,
            "The water cast must activate the native brazier and grant its own credit");
        open(*brazier);
        Require(player.GetQuestObjectiveData(Dousing, entry) == 1, "Repeat use must not duplicate native progress");
    }
    auto choices = sDB2Manager.GetQuestPackageItems(quest.PackageID);
    Require(choices && player.GetQuestStatus(Dousing) == QUEST_STATUS_COMPLETE && receiver->hasInvolvedQuest(Dousing),
        "Four authentic braziers must finish the quest for Greta with its original reward");
    move(*receiver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = receiver->GetGUID();
    reward.QuestID = Dousing;
    for (auto item : *choices)
        if (player.CanSelectQuestPackageItem(item))
        {
            reward.ItemChoiceID = item->ItemID;
            break;
        }
    Require(reward.ItemChoiceID != 0, "The native selectable reward must load");
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Dousing) && player.GetItemCount(reward.ItemChoiceID) == 1,
        "Greta must exchange completion for the original reward");
    std::cout << "PASS 28126 Andalar, four authentic locked braziers and actual Greta reward for race " << unsigned(race) << '\n';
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        auto quest = LoadDousing();
        bool const original = sConfigMgr->GetBoolDefault("NativeShadowHoldBraziers.Baseline", false);
        CheckDousing(RACE_HUMAN, *quest, original);
        CheckDousing(RACE_ORC, *quest, original);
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
