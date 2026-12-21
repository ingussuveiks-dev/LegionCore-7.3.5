#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "PlayerDefines.h"
#include "QuestPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"
#include <fstream>

void AddSC_azshara_blacken_command_post();
void AddSC_SmartScripts();

namespace
{
constexpr uint32 QuestId = 24430;
constexpr uint32 Credit = 36906;

void ApplyBlackenMigration(char const* migration)
{
    std::ifstream input(migration);
    Require(bool(input), "The staged Blacken the Skies migration is required");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        input.clear();
        input.seekg(0);
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
}

Quest const* LoadBlackenTheSkies(bool checkAdmission, char const* migration, char const* commandPostMigration)
{
    std::string query =
#include "NativeBlackenTheSkies.inc"
        ;
    if (checkAdmission)
        query.replace(query.find(" WHERE ID="), std::string::npos, " WHERE ID IN(14477,24430,24433)");
    auto row = WorldDatabase.Query(query.c_str());
    Require(bool(row), "Blacken the Skies is unavailable");
    Quest* quest = nullptr;
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(checkAdmission ? 50000 : QuestId + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto* loaded = new Quest(row->Fetch());
        quests[loaded->GetQuestId()] = loaded;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(loaded->GetQuestId(), loaded);
        if (loaded->GetQuestId() == QuestId)
            quest = loaded;
    } while (row->NextRow());
    Require(quest, "The original bombing quest must load");
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=24430 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2, "Expected the original Glaive Thrower and Command Post objectives");
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(98560,98563,97958,98078,97988,97989,98035,98038,98039,98040)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(36654,36793,36890,36900)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=36900");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=36900) OR (SourceTypeOrReferenceId=22 AND SourceEntry=36654) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=24430)");
    if (checkAdmission)
    {
        for (auto const* table : {"creature_queststarter", "creature_questender"})
            WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + table + " SELECT * FROM legion_world." + table + " WHERE quest=24430").c_str());
    }
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE conditions");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Only isolated quest conditions may be migrated");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
            "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        ApplyBlackenMigration(migration);
    }
    if (commandPostMigration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        for (auto const* name : {"creature_template", "smart_scripts"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Only isolated command-post rows may be migrated");
        }
        ApplyBlackenMigration(commandPostMigration);
        sObjectMgr->LoadScriptNames();
        sObjectMgr->LoadCreatureTemplates();
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (checkAdmission)
    {
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
    }
    return quest;
}

Creature& LoadActor(Map& map, uint32 entry, uint64 guid)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->id == entry, "A required original Azshara placement is missing");
    map.LoadGrid(data->posX, data->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, guid));
    Require(actor && actor->IsAIEnabled, "An original Azshara actor did not spawn");
    return *actor;
}

void Board(LootPlayer& player, Creature const& grounded)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = grounded.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    Tick(player, 1000);
}

void StartBombing(LootPlayer& player, Creature const& hackel)
{
    WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    packet.QuestID = QuestId;
    packet.QuestGiverGUID = hackel.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(packet);
}

void CheckBombing(Quest const* quest, bool baseline, bool checkAdmission, bool repairedAdmission)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto& grounded = LoadActor(map, 36900, 98563);
    auto session = new WorldSession(0, "Native Blacken the Skies", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, checkAdmission ? 361445 : 244301, grounded.GetNearPosition(1.0f, 0.0f));
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(20);
    player.InitDisplayIds();
    if (checkAdmission)
    {
        auto& hackel = LoadActor(map, 36903, 98560);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        Board(player, grounded);
        Require(!player.GetVehicleBase(), "Grounded Wind Rider must refuse a player with no bombing quest");
        StartBombing(player, hackel);
        if (!repairedAdmission)
        {
            Require(player.IsActiveQuest(QuestId), "The original data must allow the early Hackel offer");
            std::cout << "EXPECTED COUNTERFACTUAL Hackel offers Blacken the Skies before both previous rewards\n";
            return;
        }
        Require(!player.IsActiveQuest(QuestId), "Hackel must deny the quest before either prerequisite");
        player.SetRewardedQuest(14477);
        StartBombing(player, hackel);
        Require(!player.IsActiveQuest(QuestId), "Push the Button alone must not open the bombing mission");
        auto secondSession = new WorldSession(0, "Native Blacken alternate", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        LootPlayer alternate(secondSession, map, 361446, grounded.GetNearPosition(1.0f, 0.0f));
        alternate.SetRace(RACE_ORC);
        alternate.setFactionForRace(RACE_ORC);
        alternate.SetLevel(20);
        alternate.InitDisplayIds();
        secondSession->SetServerControlledPlayer();
        alternate.SetRewardedQuest(24433);
        StartBombing(alternate, hackel);
        Require(!alternate.IsActiveQuest(QuestId), "Let Them Feast on Fear alone must not open the bombing mission");
        player.SetRewardedQuest(24433);
        StartBombing(player, hackel);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Hackel must accept the player with both previous rewards");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(QuestId);
        session->HandleQuestLogRemoveQuest(abandon);
        Require(!player.IsActiveQuest(QuestId), "The player must be able to abandon the original quest");
        Board(player, grounded);
        Require(!player.GetVehicleBase(), "An abandoned mission cannot start the Wind Rider");
        StartBombing(player, hackel);
        Require(player.IsActiveQuest(QuestId), "Hackel must allow an eligible player to retry");
    }
    else
        player.AddQuestAndCheckCompletion(quest, nullptr);

    Board(player, grounded);
    auto ride = player.GetVehicleBase();
    Require(ride && ride->GetEntry() == 36793 && ride->GetVehicleKit()->GetVehicleInfo()->ID == 549,
        "The original spell click did not board the Valormok Wind Rider");
    auto dropBomb = [&](Creature& target)
    {
        map.CreatureRelocation(ride->ToCreature(), target.GetPositionX(), target.GetPositionY(), target.GetPositionZ() + 12.0f, 0.0f);
        map.MoveAllCreaturesInMoveList();
        auto cast = ride->CastSpell(target.GetPosition(), 69435, true);
        Require(cast == SPELL_CAST_OK, "The authentic Bomb Toss failed to launch");
        for (uint32 elapsed = 0; elapsed < 2000; elapsed += 50)
        {
            ride->Update(50);
            player.Unit::Update(50);
        }
    };
    auto& tower = LoadActor(map, 36654, 98078);
    dropBomb(tower);
    int32 towerCredit = player.GetQuestObjectiveData(QuestId, Credit);
    std::cout << "CASE wind rider 36793, tower credit=" << towerCredit << '\n';
    Require(towerCredit == (baseline ? 1 : 0), "A bomb hit the wrong quest target or did not reach the tower");
    if (baseline)
        player.SetQuestObjectiveData(quest, &quest->GetObjectives().back(), 0);
    auto& commandPost = LoadActor(map, 36654, 97958);
    dropBomb(commandPost);
    std::cout << "CASE command post script=" << commandPost.GetCreatureTemplate()->ScriptID
              << " alive after impact=" << commandPost.IsAlive() << '\n';
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 1, "The command-post impact did not credit the pilot");
    dropBomb(commandPost);
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 1, "A repeat impact overcounted the command post");
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Bombing bypassed the separate Glaive Thrower objective");
    if (!baseline)
    {
        for (uint64 spawn : {97988, 97989, 98035, 98038, 98039, 98040})
        {
            auto& thrower = LoadActor(map, 36890, spawn);
            if (thrower.IsAlive())
                dropBomb(thrower);
        }
        std::cout << "CASE Glaive Thrower credit=" << player.GetQuestObjectiveData(QuestId, 36890) << '\n';
        Require(player.GetQuestObjectiveData(QuestId, 36890) == 6 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
            "The native Glaive Thrower kills did not complete the separate objective");
    }
    player.ExitVehicle();
    if (checkAdmission)
    {
        auto& hackel = LoadActor(map, 36903, 98560);
        auto const point = hackel.GetNearPosition(1.0f, 0.0f);
        map.PlayerRelocation(&player, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestID = QuestId;
        reward.QuestGiverGUID = hackel.GetGUID();
        session->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestRewardStatus(QuestId), "Hackel must accept the genuine completed bombing quest");
        Board(player, grounded);
        Require(!player.GetVehicleBase(), "A rewarded bombing quest must not board the original Wind Rider again");
        std::cout << "PASS Hackel admission, original boarding, bombing objectives and reward\n";
    }
    std::cout << (baseline ? "EXPECTED_BROKEN the Talrendis tower count also completed the command-post objective\n" :
        "PASS mounted Bomb Toss credits the correct command post only\n");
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
        bool baseline = sConfigMgr->GetBoolDefault("NativeBlackenTheSkies.Baseline", false);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto characters = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            characters.substr(characters.find_last_of(';') + 1) == "fixture_char", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(characters, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        GameTime::UpdateGameTimers();
        bool const checkAdmission = std::getenv("LEGION_AZSHARA_BLACKEN_ADMISSION");
        auto const* migration = std::getenv("LEGION_AZSHARA_BLACKEN_MIGRATION");
        auto const* retained = std::getenv("LEGION_AZSHARA_BLACKEN_COMMAND_POST_MIGRATION");
        HashMapHolder<Player>::SetSize(checkAdmission ? 361499 : 32);
        auto const* quest = LoadBlackenTheSkies(checkAdmission, migration, retained);
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        if (!baseline)
            AddSC_azshara_blacken_command_post();
        sScriptMgr->SwapScriptContext(true);
        CheckBombing(quest, baseline, checkAdmission, migration != nullptr);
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
