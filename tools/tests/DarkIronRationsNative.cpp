#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "GameObjectPackets.h"
#include "MapInstanced.h"
#include "SpellPackets.h"

void AddSC_instance_blackrock_depths();

namespace
{
constexpr uint32 Depths = 230, Rations = 207165, Poison = 64341, UsePoison = 90417;

void LoadRations()
{
    auto quests = WorldDatabase.Query(
#include "NativeDarkIronRations.inc"
    );
    Require(quests && quests->GetRowCount() == 4, "Both faction quests and their prerequisites must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28465);
    sQuestDataStore->*Access(QuestMaxTag{}) = 28464;
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "The original Dark Iron quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->Id != 28406 && quest->Id != 28463)
            continue;
        quest->prevQuests.push_back(quest->PrevQuestID);
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", quest->Id);
        Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Rations &&
            objective->Fetch()[5].GetUInt32() == 6 && quest->SourceItemId == Poison, "The original six ration goals and poison must load");
        quest->LoadQuestObjective(objective->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(265949,264093)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=207165 AND map=230");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28406,28463)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(28406,28463)");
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

void ExamineRations(bool horde, bool original)
{
    uint32 const questId = horde ? 28463 : 28406;
    Map city(horde ? 1 : 0, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(Depths, 300);
    InstanceMap dungeon(Depths, 300, questId, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    Require(dungeon.GetInstanceScript(), "Rations must run in an actual Blackrock Depths instance");
    auto const spawn = horde ? 264093u : 265949u;
    auto data = sObjectMgr->GetCreatureData(spawn);
    Require(data && data->mapid == city.GetId(), "The real faction trainer must exist");
    city.LoadGrid(data->posX, data->posY);
    auto trainer = city.GetCreature(ObjectGuid::Create<HighGuid::Creature>(city.GetId(), data->id, spawn));
    Require(trainer, "An original Rogue trainer must publish");
    auto makeSession = [] { return new WorldSession(0, "Rations probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer player(makeSession(), city, uint64(questId) * 100 + 1, trainer->GetPosition());
    auto race = horde ? RACE_ORC : RACE_HUMAN;
    player.SetLevel(50);
    player.SetRace(race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto session = player.GetSession();
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    player.SetRewardedQuest(quest->PrevQuestID);
    if (!horde)
        player.SetPhaseId(trainer->GetPhases(), false);
    Require(trainer->hasQuest(questId) && player.CanInteractWithQuestGiver(trainer) && player.CanTakeQuest(quest, false),
        "The original faction offer, phase and prerequisite must be eligible");
    auto accept = [&]
    {
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestGiverGUID = trainer->GetGUID();
        request.QuestID = questId;
        session->HandleQuestGiverAcceptQuest(request);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Poison) == 1,
            "The original Rogue trainer must offer the quest and genuine poison");
    };
    accept();
    auto rows = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z,orientation FROM gameobject WHERE id=207165 AND map=230 ORDER BY guid");
    Require(rows && rows->GetRowCount() == 26, "All original East and West Garrison grain sacks must exist");
    auto target = [&]()
    {
        auto fields = rows->Fetch();
        Position pos{fields[1].GetFloat(),fields[2].GetFloat(),fields[3].GetFloat(),fields[4].GetFloat()};
        player.SetPhaseId({}, false);
        PlacePlayer(player, dungeon, pos);
        std::list<GameObject*> candidates;
        player.GetGameObjectListWithEntryInGrid(candidates, Rations, 12.0f);
        for (auto sack : candidates)
            if (sack->GetDBTableGUIDLow() == fields[0].GetUInt32())
            {
                PlacePlayer(player, dungeon, sack->GetNearPosition(1.0f, 0.0f));
                sack->Update(15000);
                Require(sack->getLootState() == GO_READY && sack->GetGOInfo()->GetLockId() == 1941,
                    "The original sack must be ready with its authored poison lock");
                return sack;
            }
        throw std::runtime_error("The original ration could not publish in the instance");
    };
    auto current = target();
    auto count = [&] { return player.GetQuestObjectiveData(questId, Rations); };
    current->Use(&player);
    if (original)
    {
        Require(count() == 1, "The original ordinary GO interaction must reproduce poison-free credit");
        PlacePlayer(player, city, trainer->GetPosition());
        std::cout << "PASS expected-broken Dark Iron Rations baseline without the authentic poison\n";
        return;
    }
    Require(!count(), "A bare object call must not count without completing the original item cast");
    auto use = [&]
    {
        player.RemoveSpellCooldown(UsePoison);
        player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(UsePoison));
        WorldPackets::GameObject::GameObjectUse action{WorldPacket(CMSG_GAME_OBJ_USE)};
        action.Guid = current->GetGUID();
        session->HandleGameObjectUse(action);
        Tick(player, 2400);
    };
    player.CastSpell(current, UsePoison, true);
    Require(!count(), "Casting the spell without the genuine poison item must not count");
    WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    report.Guid = current->GetGUID();
    session->HandleGameobjectReportUse(report);
    Require(!count(), "A bare report use must not substitute for the carried poison");
    player.DestroyItemCount(Poison, 1, true);
    use();
    Require(!count() && current->getLootState() == GO_READY, "A player who no longer carries the poison must leave the sack unchanged");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(questId);
    session->HandleQuestLogRemoveQuest(abandon);
    use();
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_NONE && current->getLootState() == GO_READY,
        "An abandoned quest must not change the sack");
    PlacePlayer(player, city, trainer->GetPosition());
    if (!horde)
        player.SetPhaseId(trainer->GetPhases(), false);
    accept();
    current = target();
    for (uint32 expected = 1; expected <= 6; ++expected)
    {
        if (expected % 2)
            use();
        else
        {
            auto item = player.GetItemByEntry(Poison);
            Require(item && item->IsInWorld(), "The carried poison must exist");
            player.RemoveSpellCooldown(UsePoison);
            player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(UsePoison));
            WorldPackets::Spells::ItemUse cast{WorldPacket(CMSG_USE_ITEM)};
            cast.itemGUID = item->GetGUID();
            cast.bagIndex = item->GetBagSlot();
            cast.slot = item->GetSlot();
            cast.Cast.SpellID = UsePoison;
            cast.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
            cast.Cast.Target.Unit = current->GetGUID();
            session->HandleUseItemOpcode(cast);
            Tick(player, 2400);
        }
        Require(count() == int32(expected) && current->getLootState() == GO_ACTIVATED,
            "One actual carried poison cast must affect exactly one original sack");
        use();
        Require(count() == int32(expected), "An already poisoned sack cannot be immediately reused");
        if (expected < 6)
        {
            Require(rows->NextRow(), "The real garrison should have more valid crates");
            current = target();
        }
    }
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "Six actual sacks must finish the faction quest");
    PlacePlayer(player, city, trainer->GetPosition());
    if (!horde)
        player.SetPhaseId(trainer->GetPhases(), false);
    WorldPackets::Quest::QuestGiverChooseReward response{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    response.QuestGiverGUID = trainer->GetGUID();
    response.QuestID = questId;
    session->HandleQuestGiverChooseReward(response);
    Require(player.GetQuestRewardStatus(questId) && !player.GetItemCount(Poison),
        "The original Rogue trainer must turn in the task and remove its poison");
    std::cout << "PASS original Dark Iron Rations, six actual lock and spell receipts, duplicate rejection and faction reward\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{Depths,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{Depths,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(150000);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeDarkIronRations.Baseline", false);
        LoadRations();
        ExamineRations(false, original);
        ExamineRations(true, original);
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
