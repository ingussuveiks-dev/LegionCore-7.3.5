#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

namespace
{
constexpr uint32 Ravandwyr = 19217, Image = 19644, Staff = 28455, ContactSpell = 34372, ReissueMenu = 7981;
constexpr uint32 Curse = 10174, Guardian = 10176, Compendium = 10301, Rebuilding = 10300;
constexpr uint32 Vargoth = 19481, VargothSpawn = 23414, Arkelos = 19494, ArkelosSpawn = 23529;
constexpr LootRoute Kanthin{10209,10301,Ravandwyr,22481,19657,23811,28479,49.5732f,false,
    "10173,10174,10176,10188,10192,10209,10300,10301,30052","34372"};

void LoadVargothStaff(char const* migration)
{
    auto const& shadow = ShadowQuestLootTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("creature_template", "entry IN(19217,19657)");
    shadow("smart_scripts", "source_type=0 AND entryorguid=19217");
    shadow("gossip_menu", "MenuID=7981");
    shadow("gossip_menu_option", "MenuID=7981");
    shadow("npc_text", "ID IN(9826,9828)");
    LoadQuestLootFixture(Kanthin, migration, " OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup=7981)"
        " OR (SourceTypeOrReferenceId=22 AND SourceEntry=19217)",
        Trinity::StringFormat(",%u,%u", VargothSpawn, ArkelosSpawn), Arkelos);
    auto const scriptName = WorldDatabase.Query("SELECT AIName FROM creature_template WHERE entry=19217");
    auto* ravandwyr = const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(Ravandwyr));
    Require(scriptName && ravandwyr, "The original Ravandwyr template must exist");
    ravandwyr->AIName = scriptName->Fetch()[0].GetString();
    Require(ravandwyr->AIName == (migration ? "SmartAI" : ""), "The installed Ravandwyr must use the corresponding baseline or restored AI");
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
        sSmartScriptMgr->LoadSmartAIFromDB();
    }
    sConditionMgr->LoadConditions();
}

bool OpenStaffReissue(LootPlayer& player, Creature& ravandwyr)
{
    MovePlayer(player, ravandwyr);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = ravandwyr.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& gossip = player.PlayerTalkClass->GetGossipMenu();
    return gossip.GetMenuId() == ReissueMenu && gossip.GetItem(0);
}

void SelectStaffReissue(LootPlayer& player, Creature& ravandwyr)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = ravandwyr.GetGUID();
    select.GossipID = ReissueMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

Creature& ContactVargoth(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Staff);
    auto const* spell = sSpellMgr->GetSpellInfo(ContactSpell);
    Require(item && item->IsInWorld() && spell, "The actual staff and native image spell are required");
    // The test resumes after the previous invocation's cooldown.
    player.RemoveSpellCooldown(ContactSpell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(spell);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = ContactSpell;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, spell->CalcCastTime(&player) + 600);
    auto const& summons = *player.GetSummonList(Image);
    Require(summons.size() == 1, "The real staff use must summon one Vargoth image");
    auto* actor = player.GetMap()->GetCreature(summons.front());
    Require(actor && actor->ToTempSummon() && actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "The Vargoth image must come from the actual staff holder");
    return *actor;
}

void DismissImage(LootPlayer& player, Creature& image)
{
    image.DespawnOrUnsummon();
    player.GetMap()->RemoveAllObjectsInRemoveList();
    Require(player.GetSummonList(Image)->empty(), "The prior image must no longer be available");
}

void LootStone(LootPlayer& player, Creature& kanthin, bool petFinisher)
{
    MovePlayer(player, kanthin);
    if (petFinisher)
    {
        ResearchPet pet(player, *player.GetMap());
        pet.setFaction(player.getFaction());
        Defeat(kanthin, player, pet);
    }
    else
        Defeat(kanthin, player, player);
    Require(!player.HasItemCount(Kanthin.Item) && LootQuestItem(player, kanthin, Kanthin.Item) &&
        player.GetItemCount(Kanthin.Item) == 1 && player.GetQuestStatus(Kanthin.Quest) == QUEST_STATUS_COMPLETE,
        "Only taking the real stone from Kanthin must complete his quest");
    Require(!LootQuestItem(player, kanthin, Kanthin.Item), "The corpse cannot be looted for another stone");
}

void CheckVargothStaff(bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& ravandwyr = PlacedCreature(map, Ravandwyr, Kanthin.GiverSpawn);
    auto& kanthin = PlacedCreature(map, Kanthin.Creature, Kanthin.CreatureSpawn);
    LootPlayer player(Session(), map, 10209001, ravandwyr.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(68);
    Require(OpenStaffReissue(player, ravandwyr) == baseline, "Only the original menu shows reissue without eligibility");
    SelectStaffReissue(player, ravandwyr);
    Require(!player.HasItemCount(Staff, 1, true), "The unqualified player cannot receive a staff");

    player.SetRewardedQuest(Rebuilding);
    Accept(player, ravandwyr, Curse);
    Require(player.GetItemCount(Staff) == 1, "Ravandwyr must issue the staff through the original quest");
    auto& image = ContactVargoth(player);
    Reward(player, image, Curse);
    Accept(player, image, Kanthin.Quest);
    Require(player.GetQuestStatus(Kanthin.Quest) == QUEST_STATUS_NONE, "The real image must check the compendium prerequisite");
    MovePlayer(player, kanthin);
    Defeat(kanthin, player, player);
    Require(!LootQuestItem(player, kanthin, Kanthin.Item) && !player.HasItemCount(Kanthin.Item, 1, true),
        "An ineligible player must not receive the stone");
    Respawn(kanthin);

    player.SetRewardedQuest(Compendium);
    Accept(player, image, Kanthin.Quest);
    Require(player.GetQuestStatus(Kanthin.Quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Staff) == 1,
        "The genuine image must issue one staff for the accepted Kanthin quest");
    if (!baseline)
    {
        Require(!OpenStaffReissue(player, ravandwyr), "The replacement option must be hidden while the player has a staff");
        SelectStaffReissue(player, ravandwyr);
        Require(player.GetItemCount(Staff) == 1, "A selection with a staff in inventory must not duplicate it");
    }
    LootStone(player, kanthin, true);
    Abandon(player, Kanthin.Quest);
    Require(!player.HasItemCount(Staff, 1, true), "The ordinary quest abandon removes that attempt's supplied staff");
    DismissImage(player, image);

    Require(OpenStaffReissue(player, ravandwyr), "An eligible missing-staff player must have the replacement option");
    SelectStaffReissue(player, ravandwyr);
    if (baseline)
    {
        Require(!player.HasItemCount(Staff, 1, true) && player.HasItemCount(Kanthin.Item),
            "The original option must fail to return a staff and the original stone must remain");
        std::cout << "COUNTERFACTUAL Kanthin abandonment keeps the stone and leaves the replacement dialogue inert\n";
        return;
    }
    Require(player.GetItemCount(Staff) == 1 && !player.HasItemCount(Kanthin.Item, 1, true),
        "Ravandwyr must reissue one staff while abandonment removes only the old quest progress items");
    auto& restoredImage = ContactVargoth(player);
    Accept(player, restoredImage, Kanthin.Quest);
    Require(player.GetQuestStatus(Kanthin.Quest) == QUEST_STATUS_INCOMPLETE, "The replacement staff must reopen the real offer");
    Respawn(kanthin);
    LootStone(player, kanthin, false);
    Reward(player, restoredImage, Kanthin.Quest);
    Require(!player.HasItemCount(Kanthin.Item, 1, true) && !player.HasItemCount(Staff, 1, true),
        "The native reward must consume the new stone and the supplied staff once");
    DismissImage(player, restoredImage);

    Require(OpenStaffReissue(player, ravandwyr), "Missing the final image offer must still allow recovery");
    SelectStaffReissue(player, ravandwyr);
    auto& finalImage = ContactVargoth(player);
    Accept(player, finalImage, Guardian);
    Require(player.GetQuestStatus(Guardian) == QUEST_STATUS_INCOMPLETE, "The recovered image must offer Ar'kelos the Guardian");
    DismissImage(player, finalImage);
    SelectStaffReissue(player, ravandwyr);
    Require(player.GetItemCount(Staff) == 1, "A repeated selection cannot duplicate the staff");
    auto& arkelos = PlacedCreature(map, Arkelos, ArkelosSpawn);
    MovePlayer(player, arkelos);
    Defeat(arkelos, player, player);
    auto& vargoth = PlacedCreature(map, Vargoth, VargothSpawn);
    MovePlayer(player, vargoth);
    Reward(player, vargoth, Guardian);
    player.DestroyItemCount(Staff, 1, true);
    Require(!OpenStaffReissue(player, ravandwyr), "The recovery window must end after the last image quest");
    SelectStaffReissue(player, ravandwyr);
    Require(!player.HasItemCount(Staff, 1, true), "A completed story cannot award another staff through recovery");
    std::cout << "PASS Kanthin pet and player loot, abandonment, native staff reissue and the recovered Ar'kelos offer\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Vargoth databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        auto const* migration = std::getenv("LEGION_VARGOTH_STAFF_MIGRATION");
        LoadVargothStaff(migration);
        CheckVargothStaff(migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
