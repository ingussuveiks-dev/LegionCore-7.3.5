#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"
#include "SpellPackets.h"

namespace
{
constexpr uint32 TurningPoint = 10507, BoundForGlory = 10509, Scryers = 934;
constexpr uint32 Vorenthal = 18530, VorenthalSpawn = 20461;
constexpr uint32 Package = 30260, Presence = 30259, Stone = 29796;

void LoadPackage(char const* migration, char const* creatureSpawns = "guid=20461")
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10189,10193,10194,10197,10198,10200,10202,10328,10329,10330,10338,10341,"
        "10365,10380,10381,10407,10409,10410,10431,10432,10507,10508,10509,10652,11039,30052)";
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("creature", creatureSpawns);
    ShadowQuestLootTable("item_loot_template", "Entry=30260");
    if (migration)
        ApplyQuestLootMigration(migration);

    auto rows = WorldDatabase.Query("SELECT Item,Chance,QuestRequired,LootMode,MinCount,MaxCount FROM item_loot_template "
        "WHERE Entry=30260 ORDER BY Item");
    Require(rows && rows->GetRowCount() == 2, "The original package must contain two slots");
    for (uint32 id : {Stone, Presence})
    {
        auto* row = rows->Fetch();
        auto const chance = migration ? 100.0f : id == Stone ? 98.4164f : 98.0059f;
        Require(row[0].GetUInt32() == id && std::abs(row[1].GetFloat() - chance) < 0.00005f &&
            row[2].GetBool() == (migration || id == Presence) && row[3].GetUInt16() == 1 &&
            row[4].GetUInt32() == 1 && row[5].GetUInt32() == 1, "Unexpected package loot data or quantity");
        rows->NextRow();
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
    std::set<uint32> lootIds;
    LootTemplates_Item.LoadAndCollectLootIds(lootIds);
    Require(LootTemplates_Item.HaveLootFor(Package), "The item-loot loader must retain the original package");
}

void OpenPackage(LootPlayer& player, bool expectItems, bool stoneFirst)
{
    Item* package = player.GetItemByEntry(Package);
    Require(package && (package->GetTemplate()->GetFlags() & ITEM_FLAG_HAS_LOOT), "An original openable package is required");
    auto const guid = package->GetGUID();
    player.SetClientControl(&player, true);
    WorldPacket raw(CMSG_OPEN_ITEM);
    raw << package->GetBagSlot() << package->GetSlot();
    WorldPackets::Spells::OpenItem open{std::move(raw)};
    open.Read();
    player.GetSession()->HandleOpenItem(open);

    WorldPackets::Loot::LootResponse response;
    ObjectGuid lootGuid;
    if (Loot* loot = player.GetPersonalLoot(guid); loot && player.GetLootGUID() == guid)
    {
        loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
        lootGuid = loot->GetGUID();
    }
    if (response.Items.size() != (expectItems ? 2 : 0))
    {
        std::cerr << "Package owner=" << player.GetGUIDLow() << " quest=" << player.GetQuestStatus(TurningPoint)
            << " active item objectives=" << player.HasQuestForItem(Stone) << '/' << player.HasQuestForItem(Presence)
            << " open=" << (player.GetLootGUID() == guid) << " expected=" << (expectItems ? 2 : 0) << '\n';
        for (auto const& slot : response.Items)
            std::cerr << "Package slot item=" << slot.Loot.ItemID << " quantity=" << slot.Quantity << '\n';
        throw std::runtime_error("The native loot window must show only the expected contents");
    }

    if (expectItems)
    {
        std::array<uint32, 2> order{Presence, Stone};
        if (stoneFirst)
            std::swap(order[0], order[1]);
        for (auto id : order)
        {
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [id](auto const& item) { return item.Loot.ItemID == id; });
            Require(slot != response.Items.end() && slot->Quantity == 1, "Expected one of each original item");
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.emplace_back(lootGuid, slot->LootListID);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            Require(player.GetItemCount(id) == 1, "The same loot slot must grant only one item");
        }
    }
    if (player.GetLootGUID() == guid)
        player.GetSession()->DoLootRelease(guid);
    if (expectItems)
        Require(!player.GetItemByGuid(guid), "The fully looted package must be consumed");
}

void CheckPackage(bool baseline)
{
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC, RATE_DROP_ITEM_LEGENDARY})
        sWorld->setRate(rate, 0.0f);

    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, Vorenthal, VorenthalSpawn);
    LootPlayer player(Session(), map, 10507001, giver.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(70);
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(Scryers), 9000);
    Accept(player, giver, TurningPoint);
    Require(!player.HasItemCount(Package), "The package must require the original Scryer prerequisite");
    player.SetRewardedQuest(BoundForGlory);
    Accept(player, giver, TurningPoint);
    Require(player.GetQuestStatus(TurningPoint) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Package) == 1,
        "Voren'thal must supply the actual package only on acceptance");
    OpenPackage(player, !baseline, true);

    if (baseline)
    {
        Require(!player.HasItemCount(Stone) && !player.HasItemCount(Presence), "Expected both original random slots to be able to fail");
        std::cout << "COUNTERFACTUAL original package can yield neither of the mandatory items\n";
        return;
    }
    Require(player.GetQuestStatus(TurningPoint) == QUEST_STATUS_INCOMPLETE,
        "The two real package items must not satisfy the missing Socrethar kill");

    LootPlayer visitor(Session(), map, 10507002, giver.GetPosition());
    InitializePlayer(visitor, RACE_ORC);
    visitor.SetLevel(70);
    Require(visitor.AddItem(Package, 1), "The fixture needs an unrelated character with the same package");
    OpenPackage(visitor, false, false);
    Require(!visitor.HasItemCount(Stone) && !visitor.HasItemCount(Presence), "Neither item may leak to an unrelated owner");

    LootPlayer second(Session(), map, 10507003, giver.GetPosition());
    InitializePlayer(second, RACE_HUMAN);
    second.SetLevel(70);
    second.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(Scryers), 9000);
    second.SetRewardedQuest(BoundForGlory);
    Accept(second, giver, TurningPoint);
    OpenPackage(second, true, false);
    std::cout << "PASS Socrethar package original acceptance, both loot orders, one of each and quest-only admission\n";
}
}

#ifndef NETHERSTORM_SOCRETHAR_PACKAGE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = EXIT_SUCCESS;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native strings did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private package databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto migration = std::getenv("LEGION_SOCRETHAR_PACKAGE_MIGRATION");
        LoadPackage(migration);
        CheckPackage(!migration);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
#endif
