#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 HowlingFjordMap = 571, FrostfinQuest = 11410, Frostfin = 24500, BarbfishBait = 34013, SummonBait = 43955;

void LoadFrostfin()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10190,11329,11410,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10190,11329,11410,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid=133423");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND guid=24876");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=11410");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=11410");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id IN(16103,16547)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=24500");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=17 AND SourceEntry IN(34219,43955)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=11329");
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
    sObjectMgr->LoadGameobjects();
    sScriptDataStore->LoadEventScripts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void UseBait(Map& map, LootPlayer& player)
{
    WaitForItem(player, SummonBait);
    auto item = player.GetItemByEntry(BarbfishBait);
    auto info = sSpellMgr->GetSpellInfo(SummonBait);
    Require(item && item->IsInWorld() && info, "Summoning must use the live bait and native spell");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = SummonBait;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
    (map.*Access(BoreanQueueTag{}))();
}

void CheckFrostfin(bool original)
{
    Map map(HowlingFjordMap, 300, 0, DIFFICULTY_NONE);
    auto& sloan = PlacedCreature(map, 24056, 133423);
    LootPlayer player(Session(), map, 11410001, sloan.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(71);
    Accept(player, sloan, FrostfinQuest);
    Require(player.GetQuestStatus(FrostfinQuest) == QUEST_STATUS_NONE, "The original barbfish quest must precede the bait");
    player.SetRewardedQuest(11329);
    Accept(player, sloan, FrostfinQuest);
    Require(player.GetQuestStatus(FrostfinQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(BarbfishBait), "Sloan must provide the original bait");
    UseBait(map, player);
    Require(!player.FindNearestCreature(Frostfin, 50.0f) && player.HasItemCount(BarbfishBait), "The native bait focus must reject Sloan's distant shore");
    auto& boat = PlacedObject(map, 24876);
    Require(boat.GetEntry() == 186770 && boat.GetGOInfo()->spellFocus.spellFocusType == 1476, "The actual Sunken Boat focus must load");
    MovePlayer(player, boat);
    UseBait(map, player);
    auto frostfin = boat.FindNearestCreature(Frostfin, 30.0f);
    if (original)
    {
        Require(!frostfin && player.GetQuestStatus(FrostfinQuest) == QUEST_STATUS_INCOMPLETE, "The original native event must lack Frostfin");
        std::cout << "EXPECTED_BROKEN 11410 the true bait location sends event 16103 without a Frostfin summon\n";
        return;
    }

    Require(frostfin && frostfin->ToTempSummon() && frostfin->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
        dynamic_cast<SmartAI*>(frostfin->AI()) && player.GetQuestStatus(FrostfinQuest) == QUEST_STATUS_INCOMPLETE,
        "The original focus and bait must summon live Frostfin without credit");
    UseBait(map, player);
    std::list<Creature*> targets;
    boat.GetCreatureListWithEntryInGrid(targets, Frostfin, 40.0f);
    Require(targets.size() == 1 && targets.front() == frostfin, "Bait must retain one actual Frostfin until it is defeated");
    MovePlayer(player, *frostfin);
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    pet.DealDamage(frostfin, std::max(frostfin->GetHealth(), frostfin->GetHealth(&pet)));
    Tick(player, 150);
    Require(!frostfin->IsAlive() && player.GetQuestStatus(FrostfinQuest) == QUEST_STATUS_COMPLETE,
        "An actual Frostfin death caused by the player's pet must complete the original quest");
    Reward(player, sloan, FrostfinQuest);
    Require(!player.HasItemCount(BarbfishBait), "Sloan must take the original bait at turn-in");
    std::cout << "PASS 11410 native lake focus, reusable bait, one actual Frostfin, pet kill and turn-in\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Frostfin fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{HowlingFjordMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{HowlingFjordMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadFrostfin();
        CheckFrostfin(sConfigMgr->GetBoolDefault("NativeFrostfinBait.Original", false));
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
