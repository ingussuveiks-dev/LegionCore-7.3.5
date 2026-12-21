#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GossipData.h"
#include "ItemPackets.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Kezan = 648, News = 24520, BankTeller = 35120;
constexpr uint32 Macaroons = 47044;
constexpr uint32 MaleShop = 14109, FemaleShop = 14110;
constexpr uint32 MaleParty = 14113, FemaleParty = 14153;

struct Branch
{
    uint8 Gender;
    uint32 Bank;
    uint32 Shopping;
    uint32 Party;
    uint32 OtherShopping;
    uint32 Partner;
    uint32 Spawn;
};

constexpr Branch Branches[] = {
    {GENDER_MALE, 26712, MaleShop, MaleParty, FemaleShop, 35053, 189795},
    {GENDER_FEMALE, 26711, FemaleShop, FemaleParty, MaleShop, 35054, 189796},
};

struct Shop
{
    uint32 Entry;
    uint32 Spawn;
    uint32 Item;
    uint32 Menu;
    uint32 Price;
};

constexpr Shop Shops[] = {
    {35126, 190789, 47045, 10620, 5},
    {35128, 189664, 47046, 10622, 3},
    {35130, 190792, 47047, 10624, 2},
};

void LoadNewYou()
{
    std::string const quests = "(24520,26711,26712,14109,14110,14113,14153,14115)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(189645,189795,189796,190789,189664,190792,189797)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_vendor SELECT * FROM legion_world.npc_vendor "
        "WHERE entry IN(35126,35128,35130) OR (entry=103792 AND item=27940)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID BETWEEN 10619 AND 10624");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID BETWEEN 10619 AND 10624");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID BETWEEN 14695 AND 14705");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35126,35128,35130)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId IN(14,15) AND SourceGroup BETWEEN 10619 AND 10624) OR "
        "(SourceTypeOrReferenceId=22 AND SourceEntry IN(35126,35128,35130))").c_str());
    for (auto const* name : {"quest_template_addon", "creature", "creature_template", "npc_vendor", "gossip_menu_option", "conditions"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Kezan migration needs isolated data");
    }
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY "
        "(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    if (auto const* path = std::getenv("LEGION_KEZAN_NEW_YOU_MIGRATION"))
    {
        std::ifstream input(path);
        Require(bool(input), "The Kezan migration file must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 8);
    for (uint32 id : {News, 26711u, 26712u, MaleShop, FemaleShop, MaleParty, FemaleParty, 14115u})
    {
        auto& quest = *const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        if (quest.PrevQuestID && sQuestDataStore->GetQuestTemplate(std::abs(quest.PrevQuestID)))
            quest.prevQuests.push_back(quest.PrevQuestID);
        if (quest.ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest.ExclusiveGroup, id);
    }
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sObjectMgr->LoadVendors();
    Require(sObjectMgr->GetNpcVendorItemList(103792) != nullptr, "Unrelated original vendor stock must still load");
    sSmartScriptMgr->LoadSmartAIFromDB();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Kezan, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Kezan, {}}});
}

bool OffersKezanQuest(LootPlayer& player, Creature& giver, uint32 quest)
{
    VisitMulgore(player, giver);
    player.PrepareQuestMenu(giver.GetGUID());
    return player.PlayerTalkClass->GetQuestMenu().HasItem(quest);
}

bool OffersExchange(LootPlayer& player, Creature& merchant, Shop const& shop)
{
    VisitMulgore(player, merchant);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = merchant.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == shop.Menu && menu.GetItem(0);
}

void ExchangeOutfitPiece(LootPlayer& player, Creature& merchant, Shop const& shop)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = merchant.GetGUID();
    select.GossipID = shop.Menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Advance(player, 1500);
}

void TryCoinPurchase(LootPlayer& player, Creature& merchant, uint32 item)
{
    VisitMulgore(player, merchant);
    WorldPackets::Item::BuyItem buy{WorldPacket(CMSG_BUY_ITEM)};
    buy.Item.ItemID = item;
    buy.VendorGUID = merchant.GetGUID();
    buy.Muid = 1;
    buy.Slot = NULL_SLOT;
    buy.ItemType = ITEM_VENDOR_TYPE_ITEM;
    buy.Quantity = 1;
    player.GetSession()->HandleBuyItemOpcode(buy);
}

void CheckFullBags(LootPlayer& player, Creature& merchant, Shop const& shop)
{
    constexpr uint32 Filler = 117;
    std::vector<uint8> filled;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
    {
        if (player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            continue;
        ItemPosCountVec position;
        Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, Filler, 1) == EQUIP_ERR_OK &&
            player.StoreNewItem(position, Filler, true), "The probe must fill each empty backpack slot");
        filled.push_back(slot);
    }

    ItemPosCountVec result;
    Require(!filled.empty() && player.CanStoreNewItem(NULL_BAG, NULL_SLOT, result, shop.Item, 1) != EQUIP_ERR_OK,
        "The original wardrobe piece must have no storage destination for the failed exchange");
    auto const balance = player.GetItemCount(Macaroons);
    Require(OffersExchange(player, merchant, shop), "The merchant may still offer an exchange to a funded player");
    ExchangeOutfitPiece(player, merchant, shop);
    Require(!player.HasItemCount(shop.Item) && player.GetItemCount(Macaroons) == balance,
        "The native reagent cast must preserve the buyer's macaroons when the item cannot fit");
    for (uint8 slot : filled)
        player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
}

void CheckBranch(Map& map, Branch const& branch, uint32 playerGuid, bool oldBranches, bool oldShop)
{
    auto& partner = *Spawn(map, branch.Partner, branch.Spawn);
    auto& teller = *Spawn(map, BankTeller, 189645);
    LootPlayer player(KeepSession(map, "Kezan bank and wardrobe"), map, playerGuid, partner.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetGender(branch.Gender);
    player.SetLevel(4);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.SetRewardedQuest(News);
    player.SetMoney(5 * GOLD);

    if (!oldBranches)
        Require(!OffersKezanQuest(player, teller, branch.Shopping), "Sassy's news alone must not replace the bank visit");
    Require(OffersKezanQuest(player, partner, branch.Bank), "The original partner must send the right player to the bank");
    Accept(player, partner, branch.Bank);
    VisitMulgore(player, teller);
    Reward(player, teller, branch.Bank);
    Require(player.GetQuestRewardStatus(branch.Bank) && player.GetItemCount(Macaroons) == 10,
        "The original Bank Teller must reward ten real stacks of macaroons");

    if (oldBranches)
    {
        Require(!OffersKezanQuest(player, teller, branch.Shopping) && OffersKezanQuest(player, teller, branch.OtherShopping),
            "The original bank handoff must demonstrate the crossed wardrobe offers");
        std::cout << "EXPECTED COUNTERFACTUAL Kezan bank offers the other wardrobe branch for gender " << int32(branch.Gender) << std::endl;
        return;
    }

    Require((player.IsActiveQuest(branch.Shopping) || OffersKezanQuest(player, teller, branch.Shopping)) &&
        !player.IsActiveQuest(branch.OtherShopping) && !OffersKezanQuest(player, teller, branch.OtherShopping),
        "The Bank Teller must offer the correct wardrobe branch alone");
    if (!player.IsActiveQuest(branch.Shopping))
        Accept(player, teller, branch.Shopping);
    Require(player.GetQuestStatus(branch.Shopping) == QUEST_STATUS_INCOMPLETE, "The original wardrobe quest must start with empty objectives");
    if (oldShop)
    {
        auto& merchant = *Spawn(map, Shops[0].Entry, Shops[0].Spawn);
        Require(!OffersExchange(player, merchant, Shops[0]), "The original condition and spawn data must demonstrate the blocked gossip route");
        TryCoinPurchase(player, merchant, Shops[0].Item);
        Require(player.HasItemCount(Shops[0].Item, 1) && player.GetItemCount(Macaroons) == 10,
            "The old vendor slot must demonstrate a purchase that skips the authored macaroon exchange");
        std::cout << "EXPECTED COUNTERFACTUAL The original shop sells the outfit item through the vendor without spending macaroons" << std::endl;
        return;
    }

    auto const money = player.GetMoney();
    uint32 remaining = 10;
    for (Shop const& shop : Shops)
    {
        auto& merchant = *Spawn(map, shop.Entry, shop.Spawn);
        TryCoinPurchase(player, merchant, shop.Item);
        Require(!player.HasItemCount(shop.Item), "The old vendor purchase must not bypass the macaroon exchange");
        if (shop.Entry == Shops[0].Entry)
            CheckFullBags(player, merchant, shop);
        Require(OffersExchange(player, merchant, shop), "The original seller must offer the exchange for this wardrobe branch");
        ExchangeOutfitPiece(player, merchant, shop);
        remaining -= shop.Price;
        Require(player.GetItemCount(shop.Item) == 1 && player.GetItemCount(Macaroons) == remaining && player.GetMoney() == money,
            "The native exchange must consume the exact macaroon price and create the real piece");
        Require(!OffersExchange(player, merchant, shop), "The same clothing exchange must no longer appear");
        ExchangeOutfitPiece(player, merchant, shop);
        Require(player.GetItemCount(shop.Item) == 1 && player.GetItemCount(Macaroons) == remaining,
            "A repeated request must consume no currency and store no duplicate");
    }
    Require(player.GetQuestStatus(branch.Shopping) == QUEST_STATUS_COMPLETE && !remaining,
        "The three real exchanges must complete the original wardrobe objectives");
    VisitMulgore(player, partner);
    Reward(player, partner, branch.Shopping);
    Require(player.GetQuestRewardStatus(branch.Shopping) &&
        (player.IsActiveQuest(branch.Party) || OffersKezanQuest(player, partner, branch.Party)),
        "The correct original partner must reward the wardrobe and offer the matching party quest");
    for (Shop const& shop : Shops)
        Require(!player.GetItemCount(shop.Item), "The original clothing turn-in must consume every wardrobe piece");
    std::cout << "PASS Kezan branch " << int32(branch.Gender) << " bank, three unique native exchanges and party offer" << std::endl;
}

void CheckNewYou()
{
    LoadNewYou();
    Map map(Kezan, 398, 0, DIFFICULTY_NONE);
    auto const oldBranches = std::getenv("LEGION_KEZAN_OLD_BRANCHES");
    auto const oldShops = std::getenv("LEGION_KEZAN_OLD_SHOPS");
    for (uint32 i = 0; i < std::size(Branches); ++i)
        CheckBranch(map, Branches[i], 361410 + i, oldBranches, oldShops);
    if (oldBranches || oldShops)
        return;

    for (uint32 i = 0; i < std::size(Branches); ++i)
    {
        auto const& branch = Branches[i];
        auto& partner = *Spawn(map, branch.Partner, branch.Spawn);
        auto& teller = *Spawn(map, BankTeller, 189645);
        LootPlayer visitor(KeepSession(map, "Kezan saved wardrobe branch"), map, 361412 + i, partner.GetPosition());
        PrepareVisitor(visitor, RACE_GOBLIN);
        visitor.SetGender(branch.Gender);
        visitor.SetLevel(4);
        visitor.SetRewardedQuest(News);
        visitor.SetRewardedQuest(branch.Bank);
        visitor.SetRewardedQuest(branch.OtherShopping);
        Require(OffersKezanQuest(visitor, partner, branch.Party) && !OffersKezanQuest(visitor, teller, branch.Shopping),
            "The original saved shopping reward must permit the right party without a second wardrobe quest");
    }
    std::cout << "PASS Previously rewarded crossed wardrobe branches reach the correct party offer" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckNewYou, false); }
