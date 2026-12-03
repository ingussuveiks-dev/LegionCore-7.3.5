#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

void AddSC_event_tarecgosa();

namespace
{
constexpr uint32 AnachronosEntry = 15192;
constexpr uint32 AnachronosSpawn = 109547;
constexpr uint32 CThunEntry = 15727;
constexpr uint32 FrameQuest = 9250;
constexpr uint32 HeadAndBaseQuest = 9251;
constexpr uint32 StaffHead = 22733;
constexpr uint32 StaffBase = 22734;

void LoadAtiesh()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(9250,9251,9257,9269,9270,9271,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(9250,9251,9257,9269,9270,9271,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=109547");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(9250,9251,9257,9269,9270,9271)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(9250,9251,9257,9269,9270,9271)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=15727");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE reference_loot_template AS SELECT * FROM legion_world.reference_loot_template WHERE Entry=21596");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    Require((LootTemplates_Reference.*Access(LoadLootTableTag{}))() &&
        (LootTemplates_Creature.*Access(LoadLootTableTag{}))(), "C'Thun's original loot table and reference must load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_event_tarecgosa();
    sScriptMgr->SwapScriptContext(true);
}

void CheckBaseLoot(LootPlayer& player, bool expected, bool take)
{
    CreatureTemplate const* cthun = sObjectMgr->GetCreatureTemplate(CThunEntry);
    Require(cthun && cthun->lootid == CThunEntry, "Use the real C'Thun loot template");
    Loot loot;
    Require(loot.FillLoot(cthun->lootid, LootTemplates_Creature, &player, true), "C'Thun loot generation failed");
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto drop = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& entry) { return entry.Loot.ItemID == StaffBase; });
    Require((drop != response.Items.end()) == expected, "Original C'Thun must offer the base only while the real objective needs it");
    if (take)
    {
        Require(drop->Quantity == 1, "C'Thun must offer exactly one quest base");
        player.StoreLootItem(drop->LootListID - 1, &loot);
        Require(player.GetItemCount(StaffBase) == 1, "The native loot store must place one base in the player's bags");
    }
}

void CheckLegacyQuest()
{
    constexpr uint32 Kalimdor = 1;
    Map tanaris(Kalimdor, 300, 0, DIFFICULTY_NONE);
    Creature& anachronos = PlacedCreature(tanaris, AnachronosEntry, AnachronosSpawn);
    LootPlayer player(Session(), tanaris, 925100, anachronos.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetClass(CLASS_MAGE);
    auto const* brood = sFactionStore.LookupEntry(910);
    Require(brood, "Original Brood of Nozdormu faction is missing");
    player.GetReputationMgr().SetReputation(brood, 0);

    Accept(player, anachronos, HeadAndBaseQuest);
    Require(player.GetQuestStatus(HeadAndBaseQuest) == QUEST_STATUS_NONE, "A fresh player must still require the historical Frame of Atiesh turn-in");
    CheckBaseLoot(player, false, false);

    // Fixture input represents a character who already returned the original frame.
    player.SetRewardedQuest(FrameQuest);
    Accept(player, anachronos, HeadAndBaseQuest);
    Require(player.GetQuestStatus(HeadAndBaseQuest) == QUEST_STATUS_INCOMPLETE &&
        player.HasQuestForItem(StaffHead) && player.HasQuestForItem(StaffBase), "The original continuation must require both components");
    Require(sQuestDataStore->GetQuestTemplate(HeadAndBaseQuest)->IsAllowedInRaid(DIFFICULTY_40),
        "The original quest must remain eligible inside a raid");
    CheckBaseLoot(player, true, true);
    ChooseReward(player, anachronos, HeadAndBaseQuest);
    Require(!player.GetQuestRewardStatus(HeadAndBaseQuest), "C'Thun's base alone must not qualify for the turn-in");
    CheckBaseLoot(player, false, false);
    Require(player.AddItem(StaffHead, 1), "Could not seed the historical Staff Head into the fixture's bags");
    Reward(player, anachronos, HeadAndBaseQuest);
    Require(!player.HasItemCount(StaffHead) && !player.HasItemCount(StaffBase), "The actual turn-in must consume both original items");
    Require(anachronos.hasQuest(9270) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(9270), false),
        "The original Mage continuation must become available");
    CheckBaseLoot(player, false, false);
    std::cout << "PASS 9251 fresh player denied, legacy quest-only C'Thun base and actual Anachronos turn-in with both pieces\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false;
    bool charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Atiesh quest databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login database failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character database failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        LoadAtiesh();
        CheckLegacyQuest();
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
