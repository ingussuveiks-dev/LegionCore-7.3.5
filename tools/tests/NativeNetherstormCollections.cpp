#define NATIVE_NETHERSTORM_CUBES_SUPPORT_ONLY
#include "NativeNetherstormCubes.cpp"

namespace
{
struct CollectionRoute
{
    uint32 Quest, Previous, Next, Item, Giver, GiverSpawn, PrimaryObject, SecondaryObject, Loot, SpawnCount;
    float OriginalChance;
};

constexpr CollectionRoute EtherealTechnology{10206, 10265, 10333, 28457, 19645, 23743, 183813, 183814, 20035, 28, 99.5249f};
constexpr CollectionRoute FelReaverParts{10234, 10333, 10235, 28551, 19728, 24081, 183935, 0, 20050, 16, 99.4418f};
constexpr CollectionRoute SurveyingEquipment{10267, 10266, 10268, 28913, 20066, 25160, 184031, 0, 20076, 23, 99.3906f};

void LoadCollectionFixture(CollectionRoute const& route, char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = route.Quest == SurveyingEquipment.Quest ?
        "(10205,10262,10263,10264,10265,10266,10267,10268,10269,10275,10276,10308,30052)" :
        "(10206,10234,10235,10237,10247,10248,10249,10262,10263,10264,10265,10308,10333,30052)";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature", route.Quest == SurveyingEquipment.Quest ? "guid IN(24647,25160,25178)" : "guid IN(23743,24081)");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    auto const objects = Trinity::StringFormat("IN(%u,%u)", route.PrimaryObject, route.SecondaryObject);
    ShadowQuestLootTable("gameobject", "map=530 AND zoneId=3523 AND id " + objects);
    ShadowQuestLootTable("gameobject_template", "entry " + objects);
    ShadowQuestLootTable("gameobject_loot_template", Trinity::StringFormat("Entry=%u OR Item=%u", route.Loot, route.Item));
    ShadowQuestLootTable("conditions", Trinity::StringFormat("SourceTypeOrReferenceId=4 AND SourceEntry=%u", route.Item));

    if (migration)
        ApplyQuestLootMigration(migration);

    auto const odds = WorldDatabase.Query(Trinity::StringFormat("SELECT Chance FROM gameobject_loot_template WHERE Entry=%u AND Item=%u", route.Loot, route.Item).c_str());
    Require(odds && odds->GetRowCount() == 1 && std::abs(odds->Fetch()[0].GetFloat() - (migration ? 100.0f : route.OriginalChance)) < 0.00005f,
        "The original or restored shared loot chance must remain on the linked table");
    auto const alternative = WorldDatabase.Query(Trinity::StringFormat("SELECT COUNT(*) FROM gameobject_loot_template WHERE Entry<>%u AND Item=%u", route.Loot, route.Item).c_str());
    Require(alternative && alternative->Fetch()[0].GetUInt32() == (!migration && route.SecondaryObject ? 1u : 0u),
        "The duplicate Ethereal Technology row belongs only to the baseline");
    auto const drop = WorldDatabase.Query(Trinity::StringFormat("SELECT ItemDrop1,ItemDropQuantity1 FROM quest_template WHERE ID=%u", route.Quest).c_str());
    Require(drop && drop->Fetch()[0].GetUInt32() == (migration ? route.Item : 0u) &&
        drop->Fetch()[1].GetUInt32() == (migration ? 10u : 0u), "The repaired quest must clean up precisely ten parts");
    if (!migration)
    {
        // The baseline already verified the historical live chance. Make the later abandonment case deterministic.
        WorldDatabase.DirectExecute(Trinity::StringFormat("UPDATE gameobject_loot_template SET Chance=100 WHERE Entry=%u AND Item=%u", route.Loot, route.Item).c_str());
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
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() > 0, "The original quest objects must have loaded loot");
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

void RewardRequestForAssistance(LootPlayer& player, Map& map, Creature& gahruj)
{
    auto& khayji = PlacedCreature(map, 19880, 24647);
    Accept(player, khayji, 10266);
    Require(player.GetQuestStatus(10266) == QUEST_STATUS_NONE, "Khay'ji must enforce the Warp-Raider Nesaad prerequisite");
    player.SetRewardedQuest(10205);
    Accept(player, khayji, 10266);
    Reward(player, gahruj, 10266);
}

void CheckSurveyingDelivery(LootPlayer& player, Map& map, Creature& gahruj)
{
    constexpr uint32 Audience = 10268, SurveyingEquipmentPackage = 28934;
    auto& haramad = PlacedCreature(map, 20084, 25178);
    Accept(player, gahruj, Audience);
    Require(player.GetItemCount(SurveyingEquipmentPackage) == 1, "Gahruj must issue the delivery item after repossession");
    Abandon(player, Audience);
    Require(!player.HasItemCount(SurveyingEquipmentPackage, 1, true), "Abandonment must remove the original delivery item");
    Accept(player, gahruj, Audience);
    Require(player.GetItemCount(SurveyingEquipmentPackage) == 1, "Reacceptance must provide precisely one replacement delivery item");
    Reward(player, haramad, Audience);
    Require(!player.HasItemCount(SurveyingEquipmentPackage, 1, true) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(10269), false),
        "The original prince must consume the delivery and offer Triangulation Point One");
    Accept(player, haramad, 10269);
    Require(player.GetQuestStatus(10269) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(28962) == 1,
        "The next quest must begin with the original first triangulation device");
}

void CheckCollection(CollectionRoute const& route, bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, route.Giver, route.GiverSpawn);
    LootPlayer player(Session(), map, 10206001, giver.GetPosition());
    LootPlayer visitor(Session(), map, 10206002, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    InitializePlayer(visitor, RACE_ORC);
    player.SetLevel(68);
    visitor.SetLevel(68);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The questgiver must enforce the original preceding quest");
    if (route.Quest == SurveyingEquipment.Quest)
        RewardRequestForAssistance(player, map, giver);
    else
        player.SetRewardedQuest(route.Previous);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The questgiver must offer the original collection quest");

    std::vector<uint32> placements;
    auto rows = WorldDatabase.Query(Trinity::StringFormat("SELECT guid FROM gameobject WHERE id IN(%u,%u) ORDER BY id,guid",
        route.PrimaryObject, route.SecondaryObject).c_str());
    Require(rows && rows->GetRowCount() == route.SpawnCount, "The original collection sites must be available");
    do
        placements.push_back(rows->Fetch()[0].GetUInt32());
    while (rows->NextRow());

    size_t index = 0;
    auto& first = PlacedObject(map, placements[index++]);
    Require(first.GetEntry() == route.PrimaryObject && first.GetGOInfo()->GetLockId() == 1690 && first.GetGOInfo()->GetLootId() == route.Loot &&
        first.ActivateToQuest(&player) && !first.ActivateToQuest(&visitor), "The original object must advertise the quest to its active player");
    if (baseline)
    {
        Require(OpenLoot(visitor, first) && !TakeItem(visitor, first, route.Item), "The original server let an ineligible player activate the object");
        ReleaseLoot(visitor, first.GetGUID());
    }
    else
    {
        Require(!OpenLoot(visitor, first) && first.getLootState() == GO_READY, "An ineligible player must leave the shared object available");
        Require(OpenLoot(player, first) && TakeItem(player, first, route.Item), "An eligible player must collect the same shared object");
        ReleaseLoot(player, first.GetGUID());
    }

    auto gather = [&](uint32 amount)
    {
        for (uint32 count = 0; count < amount; ++count)
        {
            Require(index < placements.size(), "The fixture exhausted the real collection sites");
            auto& object = PlacedObject(map, placements[index++]);
            Require(object.GetGOInfo()->GetLockId() == 1690 && object.GetGOInfo()->GetLootId() == route.Loot &&
                OpenLoot(player, object) && TakeItem(player, object, route.Item),
                "The original collection site must grant exactly one quest item");
            ReleaseLoot(player, object.GetGUID());
        }
    };

    gather(1);
    Abandon(player, route.Quest);
    if (baseline)
    {
        Require(player.GetItemCount(route.Item) == 1, "The original absence of drop metadata left the item after abandoning");
        std::cout << "COUNTERFACTUAL Netherstorm collection quest " << route.Quest << " let an ineligible player open a chest and retained its item after abandonment\n";
        return;
    }
    Require(!player.HasItemCount(route.Item, 1, true), "Abandonment must remove the partial stack");
    Accept(player, giver, route.Quest);
    gather(10);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(route.Item) == 10,
        "Only real storage of ten parts must complete the original quest");
    auto& spare = PlacedObject(map, placements.at(index));
    Require(!OpenLoot(player, spare) && spare.getLootState() == GO_READY, "A completed player must leave a shared chest for others");
    if (route.SecondaryObject)
        Require(spare.GetEntry() == route.SecondaryObject, "The second Ethereal Technology model must follow the same admission rule");
    Reward(player, giver, route.Quest);
    Require(!player.HasItemCount(route.Item, 1, true) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false),
        "The original turn-in must consume the parts and unlock the next quest");
    if (route.Quest == SurveyingEquipment.Quest)
        CheckSurveyingDelivery(player, map, giver);
    std::cout << "PASS Netherstorm collection quest " << route.Quest << " checked placement, admission, abandonment and native turn-in\n";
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
        HashMapHolder<GameObject>::SetSize(1024);
        LoadGameObjectModelList(argv[2]);
        GameTime::UpdateGameTimers();
        sWorld->setRate(RATE_DROP_ITEM_POOR, 1.0f);
        sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.0f);
        sWorld->setRate(RATE_DROP_ZONE_LOOT, 1.0f);
        auto route = std::getenv("LEGION_NETHERSTORM_COLLECTION");
        Require(route, "Choose one original Netherstorm collection quest");
        std::string_view const name = route;
        auto const* selected = name == "ethereal" ? &EtherealTechnology : name == "reaver" ? &FelReaverParts : name == "survey" ? &SurveyingEquipment : nullptr;
        Require(selected, "Unknown Netherstorm collection quest");
        auto migration = std::getenv("LEGION_NETHERSTORM_COLLECTION_MIGRATION");
        LoadCollectionFixture(*selected, migration);
        CheckCollection(*selected, migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
