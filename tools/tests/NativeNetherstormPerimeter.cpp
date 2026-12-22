#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

namespace
{
constexpr uint32 PerimeterQuest = 10240, Device = 28725, ActivateRune = 34646;
struct Rune
{
    uint32 Entry, Spawn;
};
constexpr std::array<Rune, 3> Runes{{{19866,24642}, {19867,24643}, {19868,24644}}};

void LoadPerimeterFixture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10173,10174,10176,10188,10192,10209,10239,10240,10300,10301,10343,30052)";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature", "guid IN(23528,24642,24643,24644)");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("conditions", "SourceTypeOrReferenceId=13 AND SourceEntry=34646");
    ShadowQuestLootTable("smart_scripts", "source_type=0 AND entryorguid IN(19866,19867,19868)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void UseDevice(LootPlayer& player)
{
    auto* device = player.GetItemByEntry(Device);
    Require(device && device->IsInWorld(), "Morran's real device must be in the player's inventory");
    WaitForItem(player, ActivateRune);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = device->GetGUID();
    use.bagIndex = device->GetBagSlot();
    use.slot = device->GetSlot();
    use.Cast.SpellID = ActivateRune;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
    GameTime::UpdateGameTimers();
}

void CheckPerimeter()
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 19489, 23528);
    LootPlayer player(Session(), map, 10240001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(68);
    Accept(player, giver, PerimeterQuest);
    Require(player.GetQuestStatus(PerimeterQuest) == QUEST_STATUS_NONE, "Potential Energy Source must precede the rune quest");
    player.SetRewardedQuest(10239);
    Accept(player, giver, PerimeterQuest);
    Require(player.GetQuestStatus(PerimeterQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Device) == 1,
        "Morran must issue the device with the active quest");
    std::array<Creature*, 3> actors{};
    for (size_t i = 0; i < Runes.size(); ++i)
        actors[i] = &PlacedCreature(map, Runes[i].Entry, Runes[i].Spawn);

    Position const distant = actors[0]->GetNearPosition(30.0f, 0.0f);
    map.PlayerRelocation(&player, distant.GetPositionX(), distant.GetPositionY(), distant.GetPositionZ(), distant.GetOrientation());
    UseDevice(player);
    for (auto const& rune : Runes)
        Require(!player.GetQuestObjectiveData(PerimeterQuest, rune.Entry), "Standing away from all three runes cannot activate one");

    MovePlayer(player, *actors[0]);
    UseDevice(player);
    UseDevice(player);
    Require(player.GetQuestObjectiveData(PerimeterQuest, Runes[0].Entry) == 1 &&
        !player.GetQuestObjectiveData(PerimeterQuest, Runes[1].Entry) && !player.GetQuestObjectiveData(PerimeterQuest, Runes[2].Entry),
        "Repeated use of the east rune must never credit a different rune");

    Abandon(player, PerimeterQuest);
    Require(!player.HasItemCount(Device, 1, true), "Abandonment must remove the provided device");
    Accept(player, giver, PerimeterQuest);
    for (size_t index : {2u, 0u, 1u})
    {
        Require(!player.GetQuestObjectiveData(PerimeterQuest, Runes[index].Entry), "The reaccepted rune objectives must start unset");
        MovePlayer(player, *actors[index]);
        UseDevice(player);
        Require(player.GetQuestObjectiveData(PerimeterQuest, Runes[index].Entry) == 1,
            "The original device must activate only the real rune at this position");
    }

    Require(player.GetQuestStatus(PerimeterQuest) == QUEST_STATUS_COMPLETE, "All three activations and the provided device complete the quest");
    Reward(player, giver, PerimeterQuest);
    Require(!player.HasItemCount(Device, 1, true), "Native reward must consume the provided device");
    std::cout << "PASS Building a Perimeter with all three actual runes, rejection outside range, retry and native reward\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private quest databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadPerimeterFixture();
        CheckPerimeter();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
