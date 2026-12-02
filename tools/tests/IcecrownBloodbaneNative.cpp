#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_icecrown();
void AddSC_boss_yoggsaron();

namespace
{
constexpr uint32 IcecrownMap = 571;

void LoadBloodbane()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(13143,13145,13146,13147,13160,13161,13162,13163,13164,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(13143,13145,13146,13147,13160,13161,13162,13163,13164,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(67443,391164)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 13161 AND 13164");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 13161 AND 13164");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry BETWEEN 13161 AND 13164");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=31283");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(31283,31290,3128300,3129000,3129001)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID=13143");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=13143");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(31283,31290)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_icecrown();
    AddSC_boss_yoggsaron();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Bloodbane loot must load");
}

void CheckBloodbane(bool original)
{
    Map map(IcecrownMap, 300, 0, DIFFICULTY_NONE);
    auto& vereth = PlacedCreature(map, 30944, 67443);
    LootPlayer player(Session(), map, 13164001, vereth.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    for (uint32 prerequisite : {13161, 13162})
        player.SetRewardedQuest(prerequisite);
    Accept(player, vereth, 13164);
    Require(player.GetQuestStatus(13164) == QUEST_STATUS_NONE, "Two Rider rewards must not unlock the finale");
    player.SetRewardedQuest(13163);
    Accept(player, vereth, 13164);
    Require(player.GetQuestStatus(13164) == QUEST_STATUS_INCOMPLETE, "Vereth must offer the original finale");
    if (original)
    {
        map.LoadGrid(5826.424f, 2029.934f);
        Require(!sObjectMgr->GetCreatureData(391164) && !map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(571,31283,391164)),
            "The original Citadel placement must be absent");
        std::cout << "EXPECTED_BROKEN 13164 the actual quest opens without Orbaz in the Citadel\n";
        return;
    }

    auto& orbaz = PlacedCreature(map, 31283, 391164);
    Require(dynamic_cast<SmartAI*>(orbaz.AI()), "The original boss must load the restored authored AI");
    Require(orbaz.GetAreaId() == 4522 && orbaz.GetZoneId() == 210, "Bloodbane must be placed in the Heart of the Citadel");
    player.SetMaxHealth(10000000);
    player.SetFullHealth();
    MovePlayer(player, orbaz);
    orbaz.AI()->AttackStart(&player);
    player.DealDamage(&orbaz, uint32(orbaz.GetHealth(&player) * 3 / 5));
    Require(orbaz.IsAlive() && orbaz.GetHealthPct() < 50.0f, "The true nonlethal hit must enter the half-health phase");
    Creature* darion = nullptr;
    bool foundCloud = false, darionJoined = false;
    for (uint32 step = 0; step < 300; ++step)
    {
        Tick(player, 100);
        orbaz.Update(100);
        if (!darion)
            darion = orbaz.FindNearestCreature(31290, 45.0f);
        if (darion)
        {
            darion->Update(100);
            darionJoined |= darion->getVictim() == &orbaz;
        }
        std::list<Creature*> clouds;
        orbaz.GetCreatureListWithEntryInGrid(clouds, 32406, 45.0f);
        for (Creature* cloud : clouds)
        {
            cloud->Update(100);
            if (cloud->HasAura(60977) && cloud->HasAura(60984))
            {
                cloud->AI()->MoveInLineOfSight_Safe(&player);
                foundCloud = true;
            }
        }
        if (darionJoined && foundCloud)
            break;
    }
    bool const ownedDarion = darion && darion->ToTempSummon() && darion->ToTempSummon()->GetSummonerGUID() == orbaz.GetGUID();
    Require(ownedDarion && darionJoined, Trinity::StringFormat(
        "The native half-health summon must bring Darion into the actual fight: actor=%u owned=%u joined=%u cloud=%u",
        unsigned(darion != nullptr), unsigned(ownedDarion), unsigned(darionJoined), unsigned(foundCloud)).c_str());
    Require(foundCloud && !orbaz.FindNearestCreature(33136, 45.0f), "The Icecrown cloud must use its own spells without an Ulduar guardian");
    Require(player.GetQuestStatus(13164) == QUEST_STATUS_INCOMPLETE, "Only the actual death must count");
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    pet.DealDamage(&orbaz, std::max(orbaz.GetHealth(), orbaz.GetHealth(&pet)));
    Tick(player, 150);
    Require(!orbaz.IsAlive() && player.GetQuestStatus(13164) == QUEST_STATUS_COMPLETE, "The pet's actual Bloodbane kill must count");
    Reward(player, vereth, 13164);
    auto darionAI = dynamic_cast<SmartAI*>(darion->AI());
    Require(darionAI && darionAI->GetScript()->HasRunEvent(2, SMART_EVENT_DATA_SET),
        "The original death link must start Darion's farewell");
    ObjectGuid darionGuid = darion->GetGUID();
    for (uint32 step = 0; step < 240 && !darion->IsDespawn(); ++step)
        darion->Update(100);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(darionGuid), "The farewell must remove the actual summoned Darion");
    std::cout << "PASS 13164 actual Orbaz, half-health Darion, Icecrown cloud, pet death, farewell and turn-in\n";
}

void CheckUnrelatedCloud()
{
    Map map(IcecrownMap, 300, 0, DIFFICULTY_NONE);
    auto& vereth = PlacedCreature(map, 30944, 67443);
    LootPlayer player(Session(), map, 13164002, vereth.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    Require(player.CastSpell(&player, 60987, true) == SPELL_CAST_OK, "Native cloud creation must remain available outside the world encounter");
    Tick(player, 200);
    auto cloud = player.FindNearestCreature(32406, 30.0f);
    Require(cloud && cloud->HasAura(63084) && !cloud->HasAura(60977) && !cloud->HasAura(60984),
        "A cloud without the Icecrown encounter owner must retain the Ulduar visual");
    std::cout << "PASS unrelated cloud retains Ulduar visual and avoids Icecrown auras\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Bloodbane fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{IcecrownMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{IcecrownMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadBloodbane();
        bool const original = sConfigMgr->GetBoolDefault("NativeIcecrownBloodbane.Original", false);
        CheckBloodbane(original);
        if (!original)
            CheckUnrelatedCloud();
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
