#define LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "NativeVashjirRescueSupplies.cpp"
#undef LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY

namespace
{
constexpr uint32 Plunder = 56235;
constexpr uint32 PlunderChest = 203387;
constexpr uint32 Head = 56254;
constexpr uint32 Merciless = 41601;
constexpr uint32 DeepfinHunter = 41593;

void LoadDeepfin(char const* migration)
{
    std::string const quests = "(25975,25976,25981,25982,25983,25984,25987,25988)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 8);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE "
        "guid IN(159234,159236,159238,159239) OR (map=0 AND zoneId=5145 AND id IN(41592,41593,41601))");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    // Keep an unrelated original chest so a missing target placement does not empty the map loader's fixture.
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=203387 OR guid=75800");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(41592,41593,41601)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=203387");
    if (migration && *migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE gameobject");
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The Deepfin probe needs a connection-local gameobject table");
        WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY(guid)");
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(DeepfinHunter) && loaded.count(Merciless), "The original creature loot is missing");
    loaded.clear();
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    Require(loaded.count(PlunderChest), "The original chest loot is missing");
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void LootCreatures(LootPlayer& player, Map& map, uint32 entry, uint32 item)
{
    auto rows = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND zoneId=5145 AND id=%u ORDER BY guid", entry);
    Require(rows && rows->GetRowCount() >= 12, "Deepfin Ridge lacks the original collection kills");
    for (uint32 trial = 0; trial < 120 && !player.HasItemCount(item, 6); ++trial)
    {
        Creature& target = Actor(map, entry, rows->Fetch()[0].GetUInt64());
        if (trial % 2)
        {
            CollectionPet pet(player, map);
            pet.Relocate(target.GetPosition());
            KillAndTake(player, pet, target, item);
        }
        else
            KillAndTake(player, player, target, item);
        if (!rows->NextRow())
            rows = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND zoneId=5145 AND id=%u ORDER BY guid", entry);
    }
    Require(player.GetItemCount(item) == 6, "Native player and pet kills did not allow the six real quest items");
}

void CheckDeepfin()
{
    char const* migration = std::getenv("LEGION_VASHJIR_DEEPFIN_MIGRATION");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    LoadDeepfin(migration);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& officer = horde ? Actor(map, 41668, 159238) : Actor(map, 41665, 159234);
    Creature& engineer = horde ? Actor(map, 41669, 159239) : Actor(map, 41666, 159236);
    LootPlayer player(KeepSession(map, "Vashj'ir Deepfin collections"), map, 6601996, officer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    auto const treasureQuest = horde ? 25976 : 25975;
    auto const masksQuest = horde ? 25982 : 25981;
    auto const disguiseQuest = horde ? 25988 : 25987;
    auto const destinationQuest = horde ? 25984 : 25983;
    Require(!LootTemplates_Gameobject.HaveQuestLootForPlayer(PlunderChest, &player) &&
        !LootTemplates_Creature.HaveQuestLootForPlayer(Merciless, &player), "A player without the quests could loot Deepfin quest items");
    Accept(player, officer, treasureQuest);
    Require(player.IsActiveQuest(treasureQuest) && LootTemplates_Gameobject.HaveQuestLootForPlayer(PlunderChest, &player),
        "The original faction officer did not start Treasure Reclamation");
    Move(player, engineer.GetPosition());
    Accept(player, engineer, disguiseQuest);
    Require(!player.IsActiveQuest(disguiseQuest), "Put It On was offered before the true Merciless Heads reward");
    Accept(player, engineer, masksQuest);
    Require(player.IsActiveQuest(masksQuest) && LootTemplates_Creature.HaveQuestLootForPlayer(Merciless, &player),
        "The real faction engineer did not start Those Aren't Masks");

    auto chests = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=203387 ORDER BY guid");
    if (!migration || !*migration)
    {
        Require(!chests, "The original absence of Deepfin Plunder ground chests did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL Deepfin Plunder chests have native loot and no world placements\n";
        LootCreatures(player, map, DeepfinHunter, Plunder);
    }
    else
    {
        Require(chests && chests->GetRowCount() == 26, "The restored Deepfin plunder count differs from the archives");
        do
        {
            auto const guid = chests->Fetch()[0].GetUInt64();
            auto const placement = sObjectMgr->GetGOData(guid);
            Require(placement && placement->id == PlunderChest && placement->mapid == 0, "A restored Deepfin chest did not load");
            map.LoadGrid(placement->posX, placement->posY);
            auto const chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, PlunderChest, guid));
            Require(chest && chest->isSpawned() && chest->GetGOInfo()->GetLockId() == 1691, "The original chest or lock did not load");
            for (uint32 elapsed = 0; chest->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
                chest->Update(1000);
            auto const position = chest->GetPosition();
            auto const x = position.GetPositionX(), y = position.GetPositionY(), z = position.GetPositionZ();
            auto const area = map.GetAreaId(x, y, z);
            auto const floor = map.GetHeight(x, y, z + 4.f, true, 12.f);
            std::cout << "POINT plunder " << guid << " native area=" << area << " depth=" << z << " floor=" << floor << '\n';
            Require((map.getLiquidStatus(x, y, z, MAP_ALL_LIQUIDS) & LIQUID_MAP_UNDER_WATER) && area == 5101,
                "A Deepfin chest is outside the actual underwater ridge");
            if (!player.HasItemCount(Plunder, 6))
                TakeSupplies(player, *chest, Plunder);
        } while (chests->NextRow());
        Require(player.GetItemCount(Plunder) == 6, "The original underwater chests did not supply six genuine quest items");
    }
    Require(player.GetQuestStatus(treasureQuest) == QUEST_STATUS_COMPLETE && !player.GetItemCount(Head),
        "Collecting treasure did not complete its own quest or granted the separate head item");
    Move(player, officer.GetPosition());
    Reward(player, officer, treasureQuest);
    Require(player.GetQuestRewardStatus(treasureQuest) && !player.HasItemCount(Plunder), "The faction officer did not take the six Deepfin Plunder");

    LootCreatures(player, map, Merciless, Head);
    Require(player.GetQuestStatus(masksQuest) == QUEST_STATUS_COMPLETE, "Six actual Merciless drops did not complete Those Aren't Masks");
    Move(player, engineer.GetPosition());
    Reward(player, engineer, masksQuest);
    Require(player.GetQuestRewardStatus(masksQuest) && !player.HasItemCount(Head), "The original engineer did not take the six Merciless Heads");
    Accept(player, engineer, disguiseQuest);
    Require(player.GetQuestStatus(disguiseQuest) == QUEST_STATUS_COMPLETE && player.GetExactDist(&engineer) < 0.1f &&
        !player.HasAura(78004), "The missing disguise sequence did not reproduce on the original faction quest");
    Reward(player, engineer, disguiseQuest);
    Require(player.GetQuestRewardStatus(disguiseQuest) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(destinationQuest), false),
        "The original follow-up was not admitted after the premature disguise reward");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS both native collections and faction rewards\n"
        << "EXPECTED COUNTERFACTUAL the disguise quest can be rewarded immediately without the story\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDeepfin, false); }
