#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

namespace
{
constexpr uint32 Opening = 3365;
constexpr uint32 CubeQuest = 10239, Cube = 183945, CubeItem = 28564;

void LoadCubeFixture(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10173,10174,10176,10188,10192,10209,10239,10240,10300,10301,10343,30052)";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature", "guid=23528");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("gameobject", "id=183945 AND map=530");
    ShadowQuestLootTable("gameobject_template", "entry=183945");
    ShadowQuestLootTable("gameobject_loot_template", "Entry=20053");
    ShadowQuestLootTable("conditions", "SourceTypeOrReferenceId=4 AND SourceEntry=28564");

    if (migration)
        ApplyQuestLootMigration(migration);
    auto odds = WorldDatabase.Query("SELECT Chance FROM gameobject_loot_template WHERE Item=28564");
    Require(odds && odds->GetRowCount() == 1 && std::abs(odds->Fetch()[0].GetFloat() - (migration ? 100.0f : 99.2503f)) < 0.00005f,
        "The original or restored loot chance is required");
    if (!migration)
    {
        // Make the original abandonment case deterministic without changing the cleanup data.
        WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET Chance=100 WHERE Item=28564");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() > 0, "The original chest loot must load");
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

bool OpenLoot(LootPlayer& player, GameObject& source)
{
    MovePlayer(player, source);
    for (uint32 i = 0; i < 40 && source.getLootState() == GO_NOT_READY; ++i)
        source.Update(250);
    Require(source.getLootState() == GO_READY, "The original chest must reach its native ready state");
    SpellCastResult const cast = player.CastSpell(&source, Opening, false);
    if (cast != SPELL_CAST_OK)
    {
        std::cout << "Opening cast result " << static_cast<int>(cast) << " for object " << source.GetEntry() << '\n';
        return false;
    }
    Tick(player, 6000);
    bool const opened = player.GetLootGUID() == source.GetGUID();
    if (!opened)
        std::cout << "Opening did not create an active loot view for " << source.GetEntry() << " in state " << source.getLootState() << '\n';
    return opened;
}

void ReleaseLoot(LootPlayer& player, ObjectGuid const& source)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source;
    player.GetSession()->HandleLootRelease(close);
}

bool TakeItem(LootPlayer& player, GameObject& source, uint32 item)
{
    auto const before = player.GetItemCount(item);
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    if (!loot)
        return false;
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const found = std::find_if(response.Items.begin(), response.Items.end(),
        [&](auto const& entry) { return entry.Loot.ItemID == item; });
    if (found == response.Items.end())
    {
        std::cout << "Loot view " << source.GetEntry() << ", personal=" << source.IsPersonal() << ", active quest item="
            << player.HasQuestForItem(item) << ", owner=" << (loot->GetLootOwner() == &player)
            << ", contactable=" << player.CanContact() << ", native loot table=" << source.GetGOInfo()->GetLootId()
            << ", state=" << source.getLootState() << ", visible items=" << response.Items.size() << '\n';
        return false;
    }
    Require(found->Quantity == 1, "The genuine chest must contain a single quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), found->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(item) == before + 1, "The native receipt must store one quest item without replay");
    return true;
}

void CheckCubes(bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 19489, 23528);
    LootPlayer player(Session(), map, 10239001, giver.GetPosition());
    LootPlayer visitor(Session(), map, 10239002, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    InitializePlayer(visitor, RACE_ORC);
    player.SetLevel(68);
    visitor.SetLevel(68);
    Accept(player, giver, CubeQuest);
    Require(player.GetQuestStatus(CubeQuest) == QUEST_STATUS_NONE, "Morran must enforce the original preceding quest");
    player.SetRewardedQuest(10343);
    Accept(player, giver, CubeQuest);
    Require(player.GetQuestStatus(CubeQuest) == QUEST_STATUS_INCOMPLETE, "Morran must give the real collection quest");
    auto spawns = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=183945 AND map=530 ORDER BY guid");
    Require(spawns && spawns->GetRowCount() == 41, "The original cube placements must all be available");

    auto& source = PlacedObject(map, spawns->Fetch()[0].GetUInt64());
    Require(source.GetEntry() == Cube && source.GetGOInfo()->GetLockId() == 57 && source.ActivateToQuest(&player) &&
        !source.ActivateToQuest(&visitor), "The original cube must advertise the quest to its active player");
    bool const wrongOpen = OpenLoot(visitor, source);
    if (wrongOpen)
    {
        Require(!TakeItem(visitor, source, CubeItem), "A player without the quest must not receive the cube");
        ReleaseLoot(visitor, source.GetGUID());
    }
    if (baseline)
        Require(wrongOpen, "The original server opened the cube without the quest");
    else
    {
        Require(!wrongOpen && source.getLootState() == GO_READY, "An inactive player must not activate a consumable cube");
        Require(OpenLoot(player, source) && TakeItem(player, source, CubeItem), "The eligible player must still collect the shared cube");
        ReleaseLoot(player, source.GetGUID());
    }

    auto gather = [&](uint32 count)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            Require(spawns->NextRow(), "The fixture exhausted the real collection sites");
            auto& cube = PlacedObject(map, spawns->Fetch()[0].GetUInt64());
            Require(OpenLoot(player, cube) && TakeItem(player, cube, CubeItem), "Opening the original cube must grant one item");
            ReleaseLoot(player, cube.GetGUID());
        }
    };
    if (baseline)
        gather(1);
    Abandon(player, CubeQuest);
    if (baseline)
    {
        Require(player.GetItemCount(CubeItem) == 1, "The original absence of drop metadata must leave the cube after abandoning");
        std::cout << "COUNTERFACTUAL the original Energy Isolation Cube remained after abandonment\n";
        return;
    }
    Require(!player.HasItemCount(CubeItem, 1, true), "Abandonment must remove a partial stack of cubes");
    Accept(player, giver, CubeQuest);
    gather(10);
    Require(player.GetQuestStatus(CubeQuest) == QUEST_STATUS_COMPLETE && player.GetItemCount(CubeItem) == 10,
        "The native quest must complete with ten actual cubes");
    Require(spawns->NextRow(), "A spare native cube is required to verify admission after completion");
    auto& spare = PlacedObject(map, spawns->Fetch()[0].GetUInt64());
    Require(!OpenLoot(player, spare) && spare.getLootState() == GO_READY,
        "A completed player must not activate a cube another player may still need");
    Abandon(player, CubeQuest);
    Require(!player.HasItemCount(CubeItem, 1, true), "Abandonment must remove the completed stack");
    Accept(player, giver, CubeQuest);
    gather(10);
    Reward(player, giver, CubeQuest);
    Require(!player.HasItemCount(CubeItem, 1, true) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(10240), false),
        "Morran must consume the cubes and offer the original follow-up");
    std::cout << "PASS Energy Isolation Cubes at original spawns, partial and complete abandonment, reacceptance and native reward\n";
}

}

#ifndef NATIVE_NETHERSTORM_CUBES_SUPPORT_ONLY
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private quest object databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        LoadGameObjectModelList(argv[2]);
        GameTime::UpdateGameTimers();
        sWorld->setRate(RATE_DROP_ITEM_POOR, 1.0f);
        sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.0f);
        sWorld->setRate(RATE_DROP_ZONE_LOOT, 1.0f);
        auto migration = std::getenv("LEGION_NETHERSTORM_CUBE_MIGRATION");
        LoadCubeFixture(migration);
        CheckCubes(migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
#endif
