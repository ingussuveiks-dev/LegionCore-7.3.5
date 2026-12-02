#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_storm_peaks();

namespace
{
constexpr uint32 StormPeaksMap = 571;
constexpr uint32 Drakkensryd = 12886, Gretta = 29796, TrialDrake = 29679, Harpoon = 41058;

void LoadStormPeaksDrakkensryd(bool original)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12886,13062,13064,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12886,13062,13064,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(50072,42783,57746,57747,57748,57749,57763,57764,57765,57766,57767,57768)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12886,13064)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12886,13064)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=17 AND SourceEntry=54933 OR SourceTypeOrReferenceId IN(19,20) AND SourceEntry=12886");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(29625,29679,29694,29796,29445)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(13062,13064)");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(13062,13064)");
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
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (!original)
        AddSC_storm_peaks();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void CheckStormPeaksDrakkensryd(bool original)
{
    Map map(StormPeaksMap, 300, 0, DIFFICULTY_NONE);
    auto& gretta = PlacedCreature(map, Gretta, 50072);
    LootPlayer player(Session(), map, 12886001, gretta.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    Require(player.CastSpell(&player, 55012, true) == SPELL_CAST_OK, "The original Lok'lira disguise must cast");
    Tick(player, 200);
    Require(player.HasAura(55012) && !gretta.IsHostileTo(&player), "Gretta's genuine disguise must permit interaction");
    Accept(player, gretta, Drakkensryd);
    Require(player.GetQuestStatus(Drakkensryd) == QUEST_STATUS_NONE, "Gretta must require the previous Hyldsmeet quest first");
    player.SetRewardedQuest(13062);
    Accept(player, gretta, Drakkensryd);
    Require(player.GetQuestStatus(Drakkensryd) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Harpoon),
        Trinity::StringFormat("Gretta: status=%u harpoon=%u hostile=%u eligible=%u", player.GetQuestStatus(Drakkensryd),
            unsigned(player.HasItemCount(Harpoon)), unsigned(gretta.IsHostileTo(&player)),
            unsigned(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Drakkensryd), false))).c_str());
    Tick(player, 2000);
    Creature* drake = gretta.FindNearestCreature(TrialDrake, 85.0f);
    if (original)
    {
        Require(!drake && !player.GetVehicle(), "The original acceptance must reproduce the missing ride");
        std::cout << "EXPECTED_BROKEN 12886 accepting from Gretta grants the native harpoon without the starting trial drake\n";
        return;
    }
    Require(drake && drake->ToTempSummon() && drake->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "The original quest acceptance must produce the player-owned drake");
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private StormPeaksDrakkensryd fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{StormPeaksMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{StormPeaksMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();

        bool const original = sConfigMgr->GetBoolDefault("NativeStormPeaksDrakkensryd.Original", false);
        LoadStormPeaksDrakkensryd(original);
        CheckStormPeaksDrakkensryd(original);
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
