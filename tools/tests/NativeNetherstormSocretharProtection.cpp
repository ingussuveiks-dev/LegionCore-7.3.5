#define NETHERSTORM_SOCRETHAR_PACKAGE_SUPPORT_ONLY
#include "NativeNetherstormSocretharPackage.cpp"

namespace
{
constexpr uint32 Socrethar = 20132, SocretharSpawn = 25273, SeersPresence = 36314;

LONG WINAPI FinaleCrashTrace(EXCEPTION_POINTERS* exception)
{
    std::cerr << "Exception RVA=0x" << std::hex
        << exception->ContextRecord->Rip - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))
        << " argument=0x" << exception->ExceptionRecord->ExceptionInformation[1] << std::dec << '\n';
    return CrashTrace(exception);
}

void CheckFinale(char const* migration)
{
    LoadPackage(migration, "guid IN(20461,25273)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowQuestLootTable("smart_scripts", "source_type=0 AND entryorguid IN(20132,-25273)");
    ShadowQuestLootTable("conditions", "SourceTypeOrReferenceId=17 AND SourceEntry=36314");
    ShadowQuestLootTable("creature_loot_template", "Entry=20132");
    auto const* finaleMigration = std::getenv("LEGION_SOCRETHAR_FINALE_MIGRATION");
    if (finaleMigration)
        ApplyQuestLootMigration(finaleMigration);
    auto spawnEvent = WorldDatabase.Query("SELECT target_type FROM smart_scripts WHERE entryorguid=20132 AND source_type=0 AND id=0");
    Require(spawnEvent && (*spawnEvent)[0].GetUInt8() == (finaleMigration ? 1 : 0), "The original spawn event was not loaded");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Socrethar corpse loot must load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();

    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, Vorenthal, VorenthalSpawn);
    auto& boss = PlacedCreature(map, Socrethar, SocretharSpawn);
    for (unsigned tick = 0; tick < 40; ++tick)
        boss.Update(100);
    Require(boss.HasAura(37539) == bool(finaleMigration),
        "Nether Protection must be received from the native respawn event exactly on the repaired row");
    LootPlayer player(Session(), map, 10507021, giver.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(70);
    player.SetMaxHealth(100000);
    player.SetHealth(100000);
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(Scryers), 9000);
    player.SetRewardedQuest(BoundForGlory);
    Accept(player, giver, TurningPoint);
    OpenPackage(player, true, true);
    Item* orb = player.GetItemByEntry(Presence);
    Require(orb && player.GetQuestStatus(TurningPoint) == QUEST_STATUS_INCOMPLETE, "Use the real quest and actual container loot");

    MovePlayer(player, boss);
    boss.AI()->MoveInLineOfSight_Safe(&player);
    for (unsigned tick = 0; tick < 30; ++tick)
    {
        boss.Update(100);
        Tick(player, 100);
    }
    player.SetOrientation(player.GetAngle(&boss));
    auto const resultInCombat = player.CastSpell(&boss, SeersPresence, false, orb);
    Tick(player, 1500);
    Require(resultInCombat == SPELL_CAST_OK && boss.getVictim() == &player &&
        player.IsValidAttackTarget(&boss) && boss.HasAura(SeersPresence),
        "The existing Scryer item must actually weaken its intended combat target");
    Defeat(boss, player, player);
    Require(player.GetQuestStatus(TurningPoint) == QUEST_STATUS_COMPLETE, "The native death must satisfy Turning Point");
    Reward(player, giver, TurningPoint);
    Respawn(boss);
    for (unsigned tick = 0; tick < 40; ++tick)
        boss.Update(100);
    Require(!boss.HasAura(SeersPresence) && boss.HasAura(37539) == bool(finaleMigration),
        "Respawn must clear Presence and reapply only the corrected protection");
    if (!finaleMigration)
        std::cout << "COUNTERFACTUAL original Socrethar spawn event has no target and never applies Nether Protection\n";
    else
        std::cout << "PASS Socrethar finale probe received Nether Protection, real Presence, death, turn-in and respawn\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(FinaleCrashTrace);
    int status = EXIT_SUCCESS;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native strings did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private finale databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto const* migration = std::getenv("LEGION_SOCRETHAR_PACKAGE_MIGRATION");
        Require(migration, "The already released package data must be present");
        CheckFinale(migration);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
