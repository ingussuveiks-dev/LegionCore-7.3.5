#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "SpellAuras.h"

void AddSC_azshara();

namespace
{
constexpr uint32 QuestId = 14300;
constexpr uint32 Credit = 34773;
constexpr uint32 Controller = 146770988;
constexpr uint32 Warning = 66189;
constexpr uint32 Dancing = 66212;
constexpr uint32 Spawns[] = {146770976, 146770977, 146770984, 146770985, 146770986, 146770987, Controller,
    146770989, 146770990, 146770991, 146770992, 146770993, 146770994};

struct Rune : Creature
{
    Rune() : Creature(false) { }

    ~Rune()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

Quest const* LoadTrial()
{
    auto row = WorldDatabase.Query(
#include "NativeTrialOfFire.inc"
    );
    Require(bool(row), "Trial of Fire quest is missing");
    auto* quest = new Quest(row->Fetch());
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE ID=266688 AND QuestID=14300 AND ObjectID=34773 AND Amount=10");
    Require(bool(objective), "The ten-burst objective is missing");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 1);
    quests[QuestId] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE id=34774");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(66190,71233)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN(66212,66222)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sConditionMgr->LoadConditions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadCreatures();
    return quest;
}

void CheckTrial(Quest const* quest)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    std::vector<std::unique_ptr<Rune>> actors;
    std::vector<Creature*> runes;
    Creature* controller = nullptr;
    for (uint32 guid : Spawns)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn && spawn->id == 34774, "The original rune is missing");
        sObjectMgr->RemoveCreatureFromGrid(guid, spawn);
    }
    for (uint32 guid : Spawns)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        map.LoadGrid(spawn->posX, spawn->posY);
        auto* rune = actors.emplace_back(std::make_unique<Rune>()).get();
        Require(rune->LoadCreatureFromDB(guid, &map, true) && rune->IsAIEnabled && rune->GetCreatureData(),
            "The original rune was not loaded in the trial");
        runes.push_back(rune);
        if (guid == Controller)
            controller = rune;
    }
    Require(controller, "The fire controller is missing");

    auto session = [] { return new WorldSession(0, "Fire Trial native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start = controller->GetPosition();
    LootPlayer dancer(session(), map, 143001, start), second(session(), map, 143002, start), outsider(session(), map, 143003, start);
    for (auto* player : {&dancer, &second, &outsider})
    {
        player->SetRace(RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(15);
        player->SetMaxHealth(100000);
        player->SetHealth(100000);
        player->UpdateZone(16, 4799);
    }
    dancer.AddQuestAndCheckCompletion(quest, nullptr);
    second.AddQuestAndCheckCompletion(quest, nullptr);
    // A partially saved counter from the old implementation has no streak.
    dancer.SetQuestObjectiveData(quest, &quest->GetObjectives()[0], 9);

    auto move = [&](Player& player, Creature const& rune)
    {
        map.PlayerRelocation(&player, rune.GetPositionX(), rune.GetPositionY(), rune.GetPositionZ(), rune.GetOrientation());
    };
    auto burst = [&](bool stepIntoFire)
    {
        controller->AI()->UpdateAI(2000);
        Creature* safe = nullptr;
        Creature* flame = nullptr;
        unsigned warnings = 0;
        for (Creature* rune : runes)
            if (rune->HasAura(Warning))
            {
                flame = rune;
                ++warnings;
            }
            else
                safe = rune;
        Require(safe && flame && warnings == 8, "A burst must warn on eight of the actual runes and leave five safe");
        move(dancer, stepIntoFire ? *flame : *safe);
        move(second, *safe);
        move(outsider, *safe);
        std::list<Player*> visiblePlayers;
        controller->GetPlayerListInGrid(visiblePlayers, 55.0f);
        Require(visiblePlayers.size() == 3, "The fixture's three players are not in the native grid visitor");
        uint64 const health = dancer.GetHealth();
        bool const trialPending = dancer.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
        controller->AI()->UpdateAI(4000);
        for (Creature* rune : runes)
            rune->Unit::Update(100);
        Tick(dancer, 100);
        Tick(second, 100);
        Tick(outsider, 100);
        for (Creature* rune : runes)
            rune->RemoveAurasDueToSpell(Warning);
        Require(!outsider.HasAura(Dancing) && outsider.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Fizzle granted an outsider a trial stack");
        if (stepIntoFire)
        {
            std::cout << "CASE flame healthBefore=" << health << " healthAfter=" << dancer.GetHealth()
                << " strike=" << (dancer.HasAura(66190) || dancer.HasAura(71233)) << " dancing=" << dancer.HasAura(Dancing) << '\n';
            Require((dancer.GetHealth() < health || dancer.HasAura(66190) || dancer.HasAura(71233)) &&
                (!trialPending || !dancer.HasAura(Dancing)),
                "The real Flame Strike must hit the dancer and clear the streak");
        }
    };
    burst(false);
    std::cout << "CASE first burst objective=" << dancer.GetQuestObjectiveData(QuestId, Credit)
        << " aura=" << dancer.HasAura(Dancing) << " second=" << second.GetQuestObjectiveData(QuestId, Credit)
        << " status=" << dancer.GetQuestStatus(QuestId) << '\n';
    Require(dancer.GetQuestObjectiveData(QuestId, Credit) == 1, "A stale saved counter carried over into a new run");
    burst(false);
    Require(dancer.GetQuestObjectiveData(QuestId, Credit) == 2, "Expected two consecutive safe bursts");
    burst(true);
    Require(dancer.GetQuestObjectiveData(QuestId, Credit) == 0 && second.GetQuestObjectiveData(QuestId, Credit) == 3,
        "Flame strike must reset only the player in the flame");
    burst(false);
    Tick(dancer, 12500);
    Require(dancer.GetQuestObjectiveData(QuestId, Credit) == 0, "An expired Fire Dancing streak persisted");

    burst(false);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = dancer.FindQuestSlot(QuestId);
    dancer.GetSession()->HandleQuestLogRemoveQuest(abandon);
    dancer.AddQuestAndCheckCompletion(quest, nullptr);
    burst(false);
    Require(dancer.GetQuestObjectiveData(QuestId, Credit) == 1 && dancer.GetAura(Dancing) &&
        dancer.GetAura(Dancing)->GetStackAmount() == 1, "An earlier attempt carried its Fire Dancing stack into a new quest");
    burst(true);

    for (int count = 1; count <= 10; ++count)
    {
        burst(false);
        auto* aura = dancer.GetAura(Dancing);
        Require(aura && aura->GetStackAmount() == count && dancer.GetQuestObjectiveData(QuestId, Credit) == count,
            "Each safe burst must grant one native aura stack and credit");
        Require(dancer.GetQuestStatus(QuestId) == (count == 10 ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE),
            "Completion must wait for ten consecutive safe bursts");
    }
    burst(true);
    Require(dancer.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        dancer.GetQuestObjectiveData(QuestId, Credit) == 10 && dancer.CanRewardQuest(quest, false), "A completed trial lost its turn-in");
    std::cout << "PASS actual rune warnings, Flame Strike, personal reset, expiry, reaccept, and ten consecutive safe bursts.\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int result = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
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
        GameTime::UpdateGameTimers();
        HashMapHolder<Player>::SetSize(32);
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_azshara();
        sScriptMgr->SwapScriptContext(true);
        CheckTrial(LoadTrial());
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return result;
}
