#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "../../src/server/scripts/Outland/TempestKeep/botanica/the_botanica.h"
#undef DataHeader
#include "../../src/server/scripts/Outland/TempestKeep/mechanar/mechanar.h"

void AddSC_boss_warp_splinter();
void AddSC_boss_pathaleon_the_calculator();
void AddSC_instance_the_botanica();
void AddSC_instance_mechanar();

namespace
{
constexpr uint32 KeyQuest = 10704, Delivery = 10280, Bottom = 31085, Top = 31086;

struct FragmentSource
{
    uint32 Map, Entry, Spawn, Encounter, Item;
    float OriginalChance;
};

constexpr FragmentSource WarpSplinter{553, 17977, 34336, DATA_WARP_SPLINTER, Bottom, 4.042f};
constexpr FragmentSource Pathaleon{554, 19220, 34585, DATA_PATHALEON_THE_CALCULATOR, Top, 4.3907f};

void LoadArcatrazKey(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10205,10262,10263,10264,10265,10266,10267,10268,10269,10275,10276,10280,10308,10704,30052)";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("creature", "guid IN(20375,34336,34585)");
    ShadowQuestLootTable("creature_loot_template", "Entry IN(17977,19220) OR Item IN(31085,31086)");
    ShadowQuestLootTable("instance_template", "map IN(553,554)");
    ShadowQuestLootTable("instance_encounters", "creditEntry IN(17977,19220)");
    ShadowQuestLootTable("creature_text", "CreatureID IN(17977,19220)");

    if (migration)
        ApplyQuestLootMigration(migration);
    auto drop = WorldDatabase.Query("SELECT ItemDrop1,ItemDropQuantity1,ItemDrop2,ItemDropQuantity2 FROM quest_template WHERE ID=10704");
    auto sources = WorldDatabase.Query("SELECT Entry,Item,Chance,QuestRequired,LootMode,MinCount,MaxCount FROM creature_loot_template "
        "WHERE Item IN(31085,31086) ORDER BY Entry");
    Require(drop && sources && sources->GetRowCount() == 2, "Both original bosses must have a unique fragment source");
    for (auto const& expected : {WarpSplinter, Pathaleon})
    {
        auto* row = sources->Fetch();
        Require(row[0].GetUInt32() == expected.Entry && row[1].GetUInt32() == expected.Item &&
            row[2].GetFloat() == (migration ? 100.0f : expected.OriginalChance) &&
            row[3].GetBool() && row[4].GetUInt16() == 3 && row[5].GetUInt32() == 1 && row[6].GetUInt32() == 1,
            "Each fragment must have its original boss, difficulty mask and quest loot quantity");
        sources->NextRow();
    }
    auto* items = drop->Fetch();
    Require(items[0].GetUInt32() == (migration ? Bottom : 0u) && items[1].GetUInt32() == (migration ? 1u : 0u) &&
        items[2].GetUInt32() == (migration ? Top : 0u) && items[3].GetUInt32() == (migration ? 1u : 0u),
        "The original fragments must both be registered for abandonment cleanup in the repaired state");
    if (!migration)
        WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item IN(31085,31086)");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadInstanceEncounters();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_warp_splinter();
    AddSC_boss_pathaleon_the_calculator();
    AddSC_instance_the_botanica();
    AddSC_instance_mechanar();
    sScriptMgr->SwapScriptContext(true);
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Both original boss loot tables must load");
}

void CollectFragment(FragmentSource const& source, LootPlayer& player, Difficulty difficulty, uint32 instanceId,
    bool eligible, bool petFinisher)
{
    MapInstanced parent(source.Map, 300);
    InstanceMap dungeon(source.Map, 300, instanceId, difficulty, &parent);
    dungeon.CreateInstanceData(nullptr);
    auto* script = dungeon.GetInstanceScript();
    Require(script && script->GetBossState(source.Encounter) == NOT_STARTED, "The original dungeon encounter must load");
    Require(sInstanceSaveMgr->AddInstanceSave(source.Map, instanceId, difficulty, 0, {}, 0, true, true),
        "The original encounter needs a native save");

    auto const* placement = sObjectMgr->GetCreatureData(source.Spawn);
    Require(placement && placement->id == source.Entry && placement->mapid == source.Map, "Missing original end boss placement");
    struct ReturnToShattrath
    {
        LootPlayer& Player;
        Map& City;
        Position ReturnPosition;
        uint32 Dungeon;
        Difficulty Mode;
        ~ReturnToShattrath()
        {
            PlacePlayer(Player, City, ReturnPosition);
            Player.UnbindInstance(Dungeon, Mode, true);
        }
    } restore{player, *player.GetMap(), player.GetPosition(), source.Map, difficulty};
    PlacePlayer(player, dungeon, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});

    std::list<Creature*> targets;
    player.GetCreatureListWithEntryInGrid(targets, source.Entry, 6.0f);
    auto const placed = std::find_if(targets.begin(), targets.end(), [&](Creature const* boss)
        { return boss->GetDBTableGUIDLow() == source.Spawn; });
    Require(placed != targets.end(), "The real boss must enter its dungeon in each difficulty");
    auto& boss = **placed;
    Require(boss.AI() && boss.GetCreatureTemplate()->lootid == source.Entry, "The original boss must own the correct loot table");
    boss.AI()->AttackStart(&player);
    boss.SetInCombatWith(&player);
    player.SetInCombatWith(&boss);
    if (petFinisher)
    {
        ResearchPet pet(player, dungeon);
        pet.setFaction(player.getFaction());
        Defeat(boss, player, pet);
    }
    else
        Defeat(boss, player, player);
    Require(script->GetBossState(source.Encounter) == DONE && !player.HasItemCount(source.Item),
        "The native boss death must leave the fragment on the original corpse");
    Require(LootQuestItem(player, boss, source.Item) == eligible && player.GetItemCount(source.Item) == uint32(eligible),
        "Only an eligible player should take their fragment from the corpse");
    Require(!LootQuestItem(player, boss, source.Item), "Repeated requests must not duplicate the fragment");
    player.CombatStop(true);
}

void CheckArcatrazKey(Difficulty difficulty, bool baseline)
{
    Map shattrath(MapId, 300, 0, DIFFICULTY_NONE);
    auto& adal = PlacedCreature(shattrath, 18481, 20375);
    uint32 const seed = 1070400 + difficulty * 20;
    LootPlayer player(Session(), shattrath, seed, adal.GetPosition());
    InitializePlayer(player, difficulty == DIFFICULTY_NORMAL ? RACE_HUMAN : RACE_ORC);
    player.SetLevel(70);
    Accept(player, adal, KeyQuest);
    Require(player.GetQuestStatus(KeyQuest) == QUEST_STATUS_NONE, "A'dal must require the real delivery before the key quest");
    CollectFragment(WarpSplinter, player, difficulty, seed + 1, false, false);
    CollectFragment(Pathaleon, player, difficulty, seed + 2, false, false);
    player.SetRewardedQuest(Delivery);
    Accept(player, adal, KeyQuest);
    Require(player.GetQuestStatus(KeyQuest) == QUEST_STATUS_INCOMPLETE, "A'dal must offer the original two-fragment quest");
    CollectFragment(WarpSplinter, player, difficulty, seed + 3, true, true);
    Require(player.GetQuestStatus(KeyQuest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Top), "Only the bottom fragment must remain incomplete");
    CollectFragment(Pathaleon, player, difficulty, seed + 4, true, false);
    Require(player.GetQuestStatus(KeyQuest) == QUEST_STATUS_COMPLETE, "The genuine second fragment must complete the original quest");
    Abandon(player, KeyQuest);
    if (baseline)
    {
        Require(player.GetItemCount(Bottom) == 1 && player.GetItemCount(Top) == 1, "The original quest must leave both fragments after abandonment");
        std::cout << "COUNTERFACTUAL original Arcatraz key " << unsigned(difficulty) << " retained both fragments after abandonment\n";
        return;
    }
    Require(!player.HasItemCount(Bottom, 1, true) && !player.HasItemCount(Top, 1, true), "Abandonment must remove both native fragments");
    Accept(player, adal, KeyQuest);
    CollectFragment(Pathaleon, player, difficulty, seed + 5, true, true);
    Require(player.GetQuestStatus(KeyQuest) == QUEST_STATUS_INCOMPLETE, "The top fragment alone must remain incomplete");
    CollectFragment(WarpSplinter, player, difficulty, seed + 6, true, false);
    Reward(player, adal, KeyQuest);
    Require(!player.HasItemCount(Bottom, 1, true) && !player.HasItemCount(Top, 1, true),
        "A'dal's native reward must consume both fragments");
    std::cout << "PASS Arcatraz key " << unsigned(difficulty) << " native bosses, both fragments, abandonment, retry and turn-in\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Arcatraz key databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}},{553,{}},{554,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}},{553,{}},{554,{}}});
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto migration = std::getenv("LEGION_ARCATRAZ_KEY_MIGRATION");
        LoadArcatrazKey(migration);
        CheckArcatrazKey(DIFFICULTY_NORMAL, migration == nullptr);
        CheckArcatrazKey(DIFFICULTY_HEROIC, migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
