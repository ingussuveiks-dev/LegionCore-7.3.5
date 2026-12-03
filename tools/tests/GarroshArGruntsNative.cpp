#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 30069, Grunt = 66282, GearGreaser = 66290;
constexpr std::array<uint32, 6> Grunts{480450, 480451, 480452, 480453, 480454, 480455};
constexpr std::array<uint32, 4> GearGreasers{229709, 229721, 229735, 229737};

void LoadGarroshQuest()
{
    auto quests = WorldDatabase.Query(
#include "NativeGarroshQuest.inc"
    );
    Require(quests && quests->GetRowCount() == 1, "Missing original No Plan Survives quest");
    auto quest = new Quest(quests->Fetch());
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(QuestId + 1);
    indexed[QuestId] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=30069 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2, "Missing the original two combat objectives");
    do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=870 AND "
        "guid IN(229359,369643,229709,229721,229735,229737,480450,480451,480452,480453,480454,480455)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=30069");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=30069");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(66282,66290)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(66282,66290)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The two original combat loot tables must load");
}

template <size_t Count>
void CheckKills(Map& map, LootPlayer& player, ResearchPet& pet, uint32 entry, std::array<uint32, Count> const& spawns)
{
    uint32 count = 0;
    for (uint32 spawn : spawns)
    {
        Creature& target = PlacedCreature(map, entry, spawn);
        MovePlayer(player, target);
        Unit* killer = &player;
        if (count % 2)
        {
            pet.NearTeleportTo(player.GetPosition(), false, true);
            killer = &pet;
        }
        Require(target.IsAlive() && target.GetHealth(killer) > 0 && dynamic_cast<SmartAI*>(target.AI()),
            "The original combat record must be alive, scaled and running SmartAI");
        killer->DealDamage(&target, std::max(target.GetHealth(), target.GetHealth(killer)));
        Tick(player, 150);
        Require(!target.IsAlive() && player.GetQuestObjectiveData(QuestId, entry) == int32(++count),
            "The real final blow did not award exactly one credit to the player");
    }
}

void CheckGarrosh(bool original)
{
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, 54616, 229359);
    Creature& receiver = PlacedCreature(map, 54617, 369643);
    LootPlayer player(Session(), map, QuestId, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(80);
    Accept(player, giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original Alliance offer was unavailable");
    if (original)
    {
        for (uint32 spawn : Grunts)
            Require(!sObjectMgr->GetCreatureData(spawn), "Unexpected original Grunt spawn");
        std::cout << "EXPECTED_BROKEN: the accepted quest has no placed Grunts for its required objective.\n";
        return;
    }
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    CheckKills(map, player, pet, Grunt, Grunts);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Grunts alone completed the second objective");
    CheckKills(map, player, pet, GearGreaser, GearGreasers);
    Reward(player, receiver, QuestId);
    std::cout << "PASS: original offer, six restored Grunts, four retained Gear-Greasers, player and pet kills, and Rell's reward.\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Garrosh-area database fixtures");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria, {}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadGarroshQuest();
        CheckGarrosh(sConfigMgr->GetBoolDefault("NativeGarroshGrunts.Original", false));
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
