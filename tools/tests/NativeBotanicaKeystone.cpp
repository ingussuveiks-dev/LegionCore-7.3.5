#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "../../src/server/scripts/Outland/TempestKeep/botanica/the_botanica.h"

void AddSC_boss_commander_sarannis();
void AddSC_instance_the_botanica();

namespace
{
constexpr LootRoute Keystone{10257,10256,19481,23414,17976,34332,28769,3.5841f,false,
    "10173,10174,10176,10188,10192,10209,10256,10257,10300,10301,30052","0",0,0,530,70,0,0,0,100.0f,553,3};

void LoadBotanica(char const* migration)
{
    LoadQuestLootFixture(Keystone, migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=553");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE creditEntry=17976");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=17976");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadInstanceEncounters();
    sCreatureTextMgr->LoadCreatureTexts();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_commander_sarannis();
    AddSC_instance_the_botanica();
    sScriptMgr->SwapScriptContext(true);
}

void VisitBotanica(LootPlayer& player, Map& outland, Creature const& giver, Difficulty difficulty, uint32 instanceId,
    bool eligible, bool petFinisher)
{
    MapInstanced parent(Keystone.CreatureMap, 300);
    InstanceMap botanica(Keystone.CreatureMap, 300, instanceId, difficulty, &parent);
    botanica.CreateInstanceData(nullptr);
    auto* script = botanica.GetInstanceScript();
    Require(script && script->GetBossState(DATA_COMMANDER_SARANNIS) == NOT_STARTED, "The original Botanica encounter must load");
    Require(sInstanceSaveMgr->AddInstanceSave(Keystone.CreatureMap, instanceId, difficulty, 0, {}, 0, true, true),
        "The Botanica fixture needs a native save");

    auto const* placement = sObjectMgr->GetCreatureData(Keystone.CreatureSpawn);
    Require(placement && placement->id == Keystone.Creature && placement->mapid == Keystone.CreatureMap,
        "The original Sarannis placement must be used in both difficulties");
    PlacePlayer(player, botanica, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    struct ReturnToVargoth
    {
        LootPlayer& Player;
        Map& Outland;
        Position ReturnPosition;
        Difficulty Mode;
        ~ReturnToVargoth()
        {
            PlacePlayer(Player, Outland, ReturnPosition);
            Player.UnbindInstance(Keystone.CreatureMap, Mode, true);
        }
    } returnToVargoth{player, outland, giver.GetPosition(), difficulty};

    std::list<Creature*> targets;
    player.GetCreatureListWithEntryInGrid(targets, Keystone.Creature, 6.0f);
    auto const placed = std::find_if(targets.begin(), targets.end(),
        [](Creature const* boss) { return boss->GetDBTableGUIDLow() == Keystone.CreatureSpawn; });
    Require(placed != targets.end(), "Sarannis must load from her spawn in the selected difficulty");
    auto& sarannis = **placed;
    Require(sarannis.AI() && sarannis.GetCreatureTemplate()->lootid == Keystone.Creature,
        "Both difficulty routes must use the original Sarannis loot template");
    sarannis.AI()->AttackStart(&player);
    sarannis.SetInCombatWith(&player);
    player.SetInCombatWith(&sarannis);
    if (petFinisher)
    {
        ResearchPet pet(player, botanica);
        pet.setFaction(player.getFaction());
        Defeat(sarannis, player, pet);
    }
    else
        Defeat(sarannis, player, player);
    Require(script->GetBossState(DATA_COMMANDER_SARANNIS) == DONE && !player.HasItemCount(Keystone.Item),
        "Sarannis must finish the native encounter and leave the Keystone on her corpse");
    Require(LootQuestItem(player, sarannis, Keystone.Item) == eligible && player.GetItemCount(Keystone.Item) == uint32(eligible),
        "Only an eligible player should take one Keystone from the real Sarannis corpse");
    if (eligible)
        Require(player.GetQuestStatus(Keystone.Quest) == QUEST_STATUS_COMPLETE && !LootQuestItem(player, sarannis, Keystone.Item),
            "The original objective must complete and a second loot request must not duplicate the Keystone");
    player.CombatStop(true);
}

void CheckKeystone(Difficulty difficulty, bool baseline)
{
    Map outland(Keystone.Map, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(outland, Keystone.Giver, Keystone.GiverSpawn);
    uint32 const firstInstance = 1025700 + difficulty * 10;
    LootPlayer player(Session(), outland, firstInstance, giver.GetPosition());
    InitializePlayer(player, difficulty == DIFFICULTY_HEROIC ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(Keystone.Level);
    Accept(player, giver, Keystone.Quest);
    Require(player.GetQuestStatus(Keystone.Quest) == QUEST_STATUS_NONE, "Vargoth must require Finding the Keymaster");
    VisitBotanica(player, outland, giver, difficulty, firstInstance, false, false);

    player.SetRewardedQuest(Keystone.Prerequisite);
    Accept(player, giver, Keystone.Quest);
    Require(player.GetQuestStatus(Keystone.Quest) == QUEST_STATUS_INCOMPLETE, "Vargoth must offer the original quest after its prerequisite");
    VisitBotanica(player, outland, giver, difficulty, firstInstance + 1, true, true);
    Abandon(player, Keystone.Quest);
    if (baseline)
    {
        Require(player.GetItemCount(Keystone.Item) == 1, "The original quest must leave its looted Keystone on abandonment");
        std::cout << "COUNTERFACTUAL original Keystone " << unsigned(difficulty) << " remained after abandonment\n";
        return;
    }
    Require(!player.HasItemCount(Keystone.Item, 1, true), "Abandonment must remove the actual looted Keystone");
    Accept(player, giver, Keystone.Quest);
    Require(player.GetQuestStatus(Keystone.Quest) == QUEST_STATUS_INCOMPLETE, "A new Keystone attempt must begin without the old item");
    VisitBotanica(player, outland, giver, difficulty, firstInstance + 2, true, false);
    Reward(player, giver, Keystone.Quest);
    Require(!player.HasItemCount(Keystone.Item, 1, true), "Vargoth's native reward must consume the Keystone");
    std::cout << "PASS Keystone " << unsigned(difficulty) << " native encounter, loot, abandonment, retry and reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = EXIT_SUCCESS;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Botanica databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{530,{}},{553,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{530,{}},{553,{}}});
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto const* migration = std::getenv("LEGION_BOTANICA_KEYSTONE_MIGRATION");
        LoadBotanica(migration);
        CheckKeystone(DIFFICULTY_NORMAL, migration == nullptr);
        CheckKeystone(DIFFICULTY_HEROIC, migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
