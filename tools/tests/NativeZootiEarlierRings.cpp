#define ZOOTI_LEGENDARY_RING_NATIVE_SUPPORT_ONLY
#include "NativeZootiLegendaryRings.cpp"
#undef ZOOTI_LEGENDARY_RING_NATIVE_SUPPORT_ONLY

namespace
{
struct EarlierRingStage
{
    uint32 Quest;
    uint32 Package;
    uint32 FirstItem;
    uint32 ItemLevel;
    uint64 Price;
};

constexpr std::array EarlierStages{
    EarlierRingStage{35989, 607, 118290, 640, 500 * GOLD},
    EarlierRingStage{36004, 606, 118295, 680, 1000 * GOLD},
    EarlierRingStage{36007, 605, 118300, 690, 1500 * GOLD},
    EarlierRingStage{36016, 604, 118305, 715, 2000 * GOLD}
};
constexpr uint32 ChoicesPerStage = 5, FirstEarlierRing = EarlierStages.front().FirstItem;

void LoadEarlierRingQuests()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35989,36004,36007,36016)");
    LoadBarrensQuests(sql.c_str(), EarlierStages.size());
}

void RequireRingCatalog()
{
    for (auto const& stage : EarlierStages)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(stage.Quest);
        auto const* package = sDB2Manager.GetQuestPackageItems(stage.Package);
        Require(quest && quest->PackageID == stage.Package && package && package->size() == ChoicesPerStage,
            "The original five-choice ring reward package is missing");
        for (uint32 id = stage.FirstItem; id < stage.FirstItem + ChoicesPerStage; ++id)
        {
            Require(std::count_if(package->begin(), package->end(), [id](auto const* choice) {
                return choice->ItemID == id && choice->ItemQuantity == 1;
            }) == 1, "The original package did not offer this vendor ring");
            auto const* item = sObjectMgr->GetItemTemplate(id);
            Require(item && item->GetBaseItemLevel() == stage.ItemLevel && uint64(item->GetBuyPrice()) == stage.Price,
                "The source ring has an unexpected native item level or price");
        }
    }
}

void CheckStockThroughStage(Stock const& stock, uint32 unlocked)
{
    Require(stock.size() == unlocked, "The vendor listed an offer beyond the buyer's rewarded stages");
    for (uint32 id = FirstEarlierRing; id < FirstEarlierRing + unlocked; ++id)
        Require(stock.contains(id), "The vendor stopped selling an earlier unlocked ring");
}

void CheckEarlierBuyer(Map& map, Creature& vendor, uint8 race, bool fixed)
{
    bool const horde = race == RACE_ORC;
    LootPlayer player(KeepSession(map, "Zooti earlier ring buyer"), map, FirstBuyer + horde, vendor.GetPosition());
    PrepareHighmaul(player, race);
    player.InitBrackets();
    player.SetMoney(40000 * GOLD);
    CheckStockThroughStage(ReadZootiStock(player, vendor), 0);

    uint32 unlocked = 0;
    for (auto const& stage : EarlierStages)
    {
        player.SetQuestStatus(stage.Quest, QUEST_STATUS_COMPLETE);
        CheckStockThroughStage(ReadZootiStock(player, vendor), unlocked);
        if (fixed)
        {
            uint32 const vendorSlot = 7 + stage.FirstItem - FirstEarlierRing;
            BuyRing(player, vendor, stage.FirstItem, vendorSlot, 0, stage.ItemLevel);
        }
        player.RemoveActiveQuest(stage.Quest);
        player.SetRewardedQuest(stage.Quest);
        auto const stock = ReadZootiStock(player, vendor);
        if (!fixed)
        {
            CheckStockThroughStage(stock, 0);
            continue;
        }
        unlocked += ChoicesPerStage;
        CheckStockThroughStage(stock, unlocked);

        auto const& offer = stock.at(stage.FirstItem);
        auto const money = player.GetMoney();
        player.SetMoney(stage.Price - 1);
        BuyRing(player, vendor, stage.FirstItem, offer.MuID, 0, stage.ItemLevel);
        player.SetMoney(money);
        if (stage.Quest == EarlierStages.front().Quest)
        {
            FillCoinBags(player);
            BuyRing(player, vendor, stage.FirstItem, offer.MuID, 0, stage.ItemLevel);
            player.DestroyItemCount(25, player.GetItemCount(25), true);
            auto* bag = Item::CreateItem(21841, 1, &player);
            Require(bag && bag->IsBag(), "The fixture needs an ordinary bag for twenty ring purchases");
            ItemPosCountVec position;
            position.emplace_back((INVENTORY_SLOT_BAG_0 << 8) | INVENTORY_SLOT_BAG_START, 1);
            Require(player.StoreItem(position, bag, true), "The fixture could not equip its ordinary bag");
        }

        for (uint32 id = stage.FirstItem; id < stage.FirstItem + ChoicesPerStage; ++id)
        {
            auto const& row = stock.at(id);
            Require(row.Price == stage.Price && row.ExtendedCostID == 0 && row.StackCount == 1 && row.Quantity == -1,
                "The displayed price or stock did not match the original item and gold-only offer");
            BuyRing(player, vendor, id, row.MuID, row.Price, stage.ItemLevel);
        }
    }

    if (!fixed)
    {
        std::cout << "EXPECTED COUNTERFACTUAL all four rewarded stages still lacked earlier rings\n";
        return;
    }

    player.SetRewardedQuest(horde ? DraenorRingBlessing::DraenorsBlessing : DraenorRingBlessing::LightBeWithYou);
    auto const allStock = ReadZootiStock(player, vendor);
    Require(allStock.size() == 26 && allStock.contains(Crystal) && allStock.at(Crystal).ExtendedCostID == Cost &&
        allStock.at(Crystal).Price == 0, "Earlier rings changed the final ring or crystal catalog");
    for (uint32 id = FirstRing; id <= LastRing; ++id)
        Require(allStock.contains(id) && allStock.at(id).Price == GoldPrice, "A final ring offer changed");
    for (uint32 id = FirstEarlierRing; id < FirstEarlierRing + unlocked; ++id)
        Require(allStock.contains(id) && player.GetItemCount(id, true) == 1, "An original earlier ring is missing after the final ceremony");

    auto const& first = EarlierStages.front();
    ObjectGuid const removedRing = player.GetItemByEntry(first.FirstItem)->GetGUID();
    player.DestroyItemCount(first.FirstItem, 1, true);
    Position distant = vendor.GetPosition();
    distant.m_positionX += 60.0f;
    Move(player, distant);
    BuyRing(player, vendor, first.FirstItem, allStock.at(first.FirstItem).MuID, 0, first.ItemLevel);
    Move(player, vendor.GetPosition());
    BuyRing(player, vendor, first.FirstItem, allStock.at(first.FirstItem).MuID, first.Price, first.ItemLevel);
    Require(player.GetItemByEntry(first.FirstItem)->GetGUID() != removedRing, "The earlier ring was not replaced with a new item");
    Require(player.GetMoney() == 14500 * GOLD, "Buying twenty rings and one replacement did not deduct exactly 25,500 gold");

    auto transaction = CharacterDatabase.BeginTransaction();
    player.SaveInventoryAndGoldToDB(transaction);
    CharacterDatabase.CommitTransaction(transaction);
    std::cout << "PASS faction " << player.GetTeam() << ", four quest gates, prices, all twenty purchases and one replacement\n";
}

void CheckEarlierRings()
{
    SetUnhandledExceptionFilter(FelVendorCrashTrace);
    auto const* crystal = std::getenv("LEGION_FEL_VENDOR_UPDATE");
    auto const* rings = std::getenv("LEGION_ZOOTI_RING_UPDATE");
    Require(crystal && rings, "The fixture must include the already released Zooti stock");
    LoadEarlierRingQuests();
    LoadFelVendors(crystal, rings);
    RequireRingCatalog();

    bool const fixed = !std::getenv("LEGION_ZOOTI_EARLIER_BASELINE");
    Map talador(Talador, 324, 0, DIFFICULTY_NONE);
    auto& vendor = Vendor(talador, Zooti, Zangarra, 7157);
    CheckEarlierBuyer(talador, vendor, RACE_HUMAN, fixed);
    CheckEarlierBuyer(talador, vendor, RACE_ORC, fixed);
}

void CheckRetainedFinalRings()
{
    LoadEarlierRingQuests();
    CheckZootiRings();
}
}

int main(int argc, char** argv)
{
    OpenSSLCrypto::threadsSetup(".");
    int const status = RunBarrensNativeProbe(argc, argv,
        std::getenv("LEGION_ZOOTI_EARLIER_RETAIN_FINAL") ? CheckRetainedFinalRings : CheckEarlierRings, false);
    OpenSSLCrypto::threadsCleanup();
    return status;
}
