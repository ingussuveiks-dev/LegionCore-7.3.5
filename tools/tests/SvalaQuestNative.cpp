#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "CreatureTextMgr.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "../../src/server/scripts/Northrend/UtgardeKeep/UtgardePinnacle/utgarde_pinnacle.h"

void AddSC_boss_svala();
void AddSC_instance_utgarde_pinnacle();

struct SvalaMoveQueueTag { using Type = void (Map::*)(); friend Type Access(SvalaMoveQueueTag); };
template struct FixtureAccess<SvalaMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;

namespace
{
constexpr uint32 MapId = 575, SourceQuest = 29864, Confessor = 56072;
constexpr uint32 Svala = 29281, Sorrowgrave = 26668, ArthasImage = 29280;

void LoadSvala()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(29861,29864,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(29861,29864,30052)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=29861");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=575 AND id IN(29281,26667,56072)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=575 AND id=191745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(29280,29281,26668,26667)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=29864");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=29864");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=575");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(26668,29281)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Svala loot must load");
    Require((LootTemplates_Reference.*Access(LoadLootTableTag{}))() > 0, "Original loot references must load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_svala();
    AddSC_instance_utgarde_pinnacle();
    sScriptMgr->SwapScriptContext(true);
}

void CheckSvala(Difficulty difficulty, Races race, bool petKill)
{
    MapInstanced parent(MapId, 300);
    InstanceMap dungeon(MapId, 300, 2986400 + unsigned(race) + unsigned(difficulty), difficulty, &parent);
    dungeon.CreateInstanceData(nullptr);
    auto* instance = dungeon.GetInstanceScript();
    Require(instance != nullptr, "The actual Utgarde Pinnacle instance script must load");
    auto const* placement = sObjectMgr->GetCreatureData(260754);
    Require(placement && placement->id == Confessor, "Missing original Argent Confessor placement");
    LootPlayer player(Session(), dungeon, 31 + unsigned(race) + unsigned(difficulty),
        Position(placement->posX, placement->posY, placement->posZ, placement->orientation));
    InitializePlayer(player, race);
    player.SetLevel(difficulty == DIFFICULTY_HEROIC ? 80 : 77);
    std::list<Creature*> contacts;
    player.GetCreatureListWithEntryInGrid(contacts, Confessor, 12.0f);
    if (difficulty == DIFFICULTY_NORMAL)
    {
        Require(contacts.empty(), "The current data spawns the questgiver in Heroic only");
        std::cout << "PASS 29864 normal entrance preserves the original difficulty-specific questgiver placement\n";
        return;
    }
    Require(contacts.size() == 1 && contacts.front()->GetDBTableGUIDLow() == 260754,
        "The original Confessor must offer the quest at the selected dungeon entrance");
    auto& questgiver = *contacts.front();
    Accept(player, questgiver, SourceQuest);
    Require(player.GetQuestStatus(SourceQuest) == QUEST_STATUS_INCOMPLETE, "The original Paletress must accept the bounty");

    auto const* bossPosition = sObjectMgr->GetCreatureData(68764);
    Require(bossPosition && bossPosition->id == Svala, "Missing original Svala placement");
    dungeon.LoadGrid(bossPosition->posX, bossPosition->posY);
    auto* boss = dungeon.GetCreature(instance->GetGuidData(DATA_SVALA));
    Require(boss && boss->GetEntry() == Svala && boss->GetDBTableGUIDLow() == 68764, "The encounter must start with the actual untransformed Svala");
    ObjectGuid const originalGuid = boss->GetGUID();
    MovePlayer(player, *boss);
    boss->AI()->MoveInLineOfSight_Safe(&player);
    Require(boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && !player.GetQuestObjectiveData(SourceQuest, Sorrowgrave),
        "The living pre-transformation actor must remain protected and cannot credit the bounty");
    auto* image = boss->FindNearestCreature(ArthasImage, 50.0f, true);
    Require(image && image->GetEntry() == ArthasImage, "The real intro must summon Arthas's image");
    for (uint32 elapsed = 0; elapsed < 75000 && (boss->GetEntry() != Sorrowgrave || boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE)); elapsed += 100)
    {
        boss->Update(100);
        if (!image->IsDespawn())
            image->Update(100);
        (dungeon.*Access(SvalaMoveQueueTag{}))();
        Tick(player, 100);
    }
    Require(boss->GetEntry() == Sorrowgrave && boss->GetGUID() == originalGuid && !boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "Svala's actual native intro must transform the original placed actor and enable combat");
    Require(!player.GetQuestObjectiveData(SourceQuest, Sorrowgrave), "The transformation alone may not credit Paletress's quest");
    MovePlayer(player, *boss);
    boss->AI()->AttackStart(&player);
    if (petKill)
    {
        ResearchPet pet(player, dungeon);
        pet.setFaction(player.getFaction());
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The owned pet must resolve its actual player from the map");
        pet.DealDamage(boss, std::max(boss->GetHealth(), boss->GetHealth(&pet)));
    }
    else
        player.DealDamage(boss, std::max(boss->GetHealth(), boss->GetHealth(&player)));
    Tick(player, 150);
    std::cout << "CASE Svala difficulty=" << unsigned(difficulty) << " entry=" << boss->GetEntry()
              << " alive=" << boss->IsAlive() << " encounter=" << instance->GetData(DATA_SVALA_SORROWGRAVE_EVENT)
              << " credit=" << player.GetQuestObjectiveData(SourceQuest, Sorrowgrave) << " hp=" << boss->GetHealth()
              << " damage_eligible=" << boss->IsDamageEnoughForLootingAndReward() << " state=" << player.GetQuestStatus(SourceQuest) << '\n';
    Require(!boss->IsAlive() && instance->GetData(DATA_SVALA_SORROWGRAVE_EVENT) == DONE &&
        player.GetQuestObjectiveData(SourceQuest, Sorrowgrave) == 1,
        "Only the transformed Svala's actual death may complete the encounter and credit the quest");
    Reward(player, questgiver, SourceQuest);
    std::cout << "PASS 29864 difficulty=" << unsigned(difficulty) << " race=" << unsigned(race)
              << " pet=" << petKill << " original Svala intro, actual death and Paletress turn-in\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    bool loginOpen = false, charOpen = false;
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Utgarde Pinnacle databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool did not open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements did not prepare");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool did not open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements did not prepare");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        LoadSvala();
        CheckSvala(DIFFICULTY_HEROIC, RACE_ORC, true);
        CheckSvala(DIFFICULTY_HEROIC, RACE_HUMAN, false);
        CheckSvala(DIFFICULTY_NORMAL, RACE_HUMAN, false);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
