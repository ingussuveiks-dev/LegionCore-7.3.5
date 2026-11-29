#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_azshara();

namespace
{
constexpr uint32 QuestId = 24430;
constexpr uint32 Credit = 36906;

Quest const* LoadBlackenTheSkies()
{
    auto row = WorldDatabase.Query(
#include "NativeBlackenTheSkies.inc"
    );
    Require(bool(row), "Blacken the Skies is unavailable");
    auto quest = new Quest(row->Fetch());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=24430 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2, "Expected the original Glaive Thrower and Command Post objectives");
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 1);
    quests[QuestId] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(98563,97958,98078,97988,97989,98035,98038,98039,98040)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(36654,36793,36890,36900)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=36900");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=36900) OR (SourceTypeOrReferenceId=22 AND SourceEntry=36654)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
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

void CheckBombing(Quest const* quest, bool baseline)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto& grounded = LoadActor(map, 36900, 98563);
    auto session = new WorldSession(0, "Native Blacken the Skies", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, 244301, grounded.GetNearPosition(1.0f, 0.0f));
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(20);
    player.InitDisplayIds();
    player.AddQuestAndCheckCompletion(quest, nullptr);

    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = grounded.GetGUID();
    session->HandleSpellClick(packet);
    Tick(player, 1000);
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
        if (!baseline)
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_azshara();
            sScriptMgr->SwapScriptContext(true);
        }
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
        HashMapHolder<Player>::SetSize(32);
        CheckBombing(LoadBlackenTheSkies(), baseline);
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
