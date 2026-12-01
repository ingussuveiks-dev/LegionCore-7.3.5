#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"

namespace
{
constexpr uint32 ZulDrakMap = 571, ProphetQuest = 12516, TaintedMojo = 38332, TaintedMojoSpell = 50706;

void LoadProphet()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12514,12516,12623,30052)",
            table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12514,12516,12623,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(55238,55848)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12516,12623)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=12516");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=28068");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=50706");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=28068");
    // The test begins after the prior herbalism chain and ends at the next offer.
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=12623");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=12514");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=12623");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void CheckProphet()
{
    Map map(ZulDrakMap, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 28062, 55238);
    LootPlayer player(Session(), map, 12516001, giver.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(75);
    Accept(player, giver, ProphetQuest);
    Require(player.GetQuestStatus(ProphetQuest) == QUEST_STATUS_NONE, "Mushroom Mixer must gate the next offer");
    player.SetRewardedQuest(12514);
    Accept(player, giver, ProphetQuest);
    Require(player.GetQuestStatus(ProphetQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(TaintedMojo) == 1,
        "Ubungo must give the original tainted mojo");
    auto& prophet = PlacedCreature(map, 28068, 55848);
    MovePlayer(player, prophet);
    Require(dynamic_cast<SmartAI*>(prophet.AI()) != nullptr, "The original Prophet SmartAI must run");
    UseToTransform(player, prophet, TaintedMojo, TaintedMojoSpell);
    Require(prophet.GetEntry() == 28068 && player.GetQuestStatus(ProphetQuest) == QUEST_STATUS_INCOMPLETE,
        "The original Prophet must finish his first line before mutating");
    for (unsigned elapsed = 0; elapsed < 6000; elapsed += 100)
    {
        Tick(player, 100);
        prophet.Update(100);
    }
    Require(prophet.GetEntry() == 28151 && prophet.IsAlive() && player.GetQuestStatus(ProphetQuest) == QUEST_STATUS_INCOMPLETE,
        "The original mojo and text sequence must mutate the Prophet before combat credit");
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    pet.DealDamage(&prophet, std::max(prophet.GetHealth(), prophet.GetHealth(&pet)));
    Tick(player, 150);
    Require(!prophet.IsAlive() && player.GetQuestStatus(ProphetQuest) == QUEST_STATUS_COMPLETE,
        "The controlled pet last hit must count the actual mutated Prophet");
    Reward(player, giver, ProphetQuest);
    Require(!player.HasItemCount(TaintedMojo) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(12623), false),
        "Ubungo must take the quest item and open the next route");
    std::cout << "PASS 12516 offer gate, native mojo cast and transformation, pet kill, reward and next offer\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Prophet fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{ZulDrakMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{ZulDrakMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadProphet();
        CheckProphet();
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
