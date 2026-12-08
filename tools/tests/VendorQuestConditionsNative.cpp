#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "ItemPackets.h"

namespace
{
constexpr uint32 DalaranMap = 1220, Griftah = 103792;
constexpr uint64 GriftahSpawn = 273038;
constexpr uint32 VendorSpecificItem = 27940, SharedItem = 27941, UnrestrictedItem = 27944;

void LoadVendor()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("creature", "guid=273038");
    ShadowWorldTable("npc_vendor", "entry=103792 AND item IN(27940,27941,27944)");
    ShadowWorldTable("conditions", "SourceTypeOrReferenceId=25 AND SourceEntry IN(27940,27941,27944)");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ScriptName,Comment) VALUES "
        "(25,103792,27940,15,8,'','Native fixture: Griftah offers the vendor-specific item to Rogues'),"
        "(25,0,27941,27,100,'','Native fixture: shared item only at level 100')");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 273039);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadVendors();
    sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DalaranMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DalaranMap,{}}});
}

void Buy(LootPlayer& player, Creature const& vendor, uint32 item, bool succeeds)
{
    auto inventory = vendor.GetVendorItems();
    Require(inventory, "Griftah's ordinary stock did not load");
    auto const money = player.GetMoney();
    auto const count = player.GetItemCount(item);
    for (uint32 slot = 0; slot < inventory->GetItemCount(); ++slot)
    {
        auto const* row = inventory->GetItem(slot);
        if (!row || row->item != int32(item))
            continue;
        WorldPackets::Item::BuyItem packet{WorldPacket(CMSG_BUY_ITEM)};
        packet.Item.ItemID = item;
        packet.VendorGUID = vendor.GetGUID();
        packet.Muid = slot + 1;
        packet.Slot = NULL_SLOT;
        packet.ItemType = ITEM_VENDOR_TYPE_ITEM;
        packet.Quantity = 1;
        player.GetSession()->HandleBuyItemOpcode(packet);
        Require(player.GetItemCount(item) == count + (succeeds ? 1 : 0), "Native purchase did not enforce the vendor item's availability");
        Require(succeeds ? player.GetMoney() < money : player.GetMoney() == money, "Native purchase charged the wrong player state");
        return;
    }
    throw std::runtime_error("Expected vendor stock item is absent");
}

void CheckVendor()
{
    LoadVendor();
    Map map(DalaranMap, 25279, 0, DIFFICULTY_NONE);
    auto const* spawn = sObjectMgr->GetCreatureData(GriftahSpawn);
    Require(spawn && spawn->id == Griftah, "Original Griftah placement missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* vendor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DalaranMap, Griftah, GriftahSpawn));
    Require(vendor, "Original Griftah did not load");
    LootPlayer player(KeepSession(map, "Vendor conditions test"), map, 252794, vendor->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(99);
    player.SetMoney(20000 * GOLD);
    auto const specific = sConditionMgr->GetConditionsForNpcVendorEvent(Griftah, VendorSpecificItem);
    auto const shared = sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_NPC_VENDOR, SharedItem);
    Require(!specific.empty() && !shared.empty() && !sConditionMgr->IsObjectMeetToConditions(&player, vendor, specific) &&
        !sConditionMgr->IsObjectMeetToConditions(&player, vendor, shared), "Both native list filters must reject the initial player's state");
    bool const baseline = sConfigMgr->GetBoolDefault("VendorQuestConditions.OldLink", false);
    Buy(player, *vendor, VendorSpecificItem, baseline);
    Buy(player, *vendor, SharedItem, baseline);
    if (baseline)
    {
        std::cout << "BASELINE original purchase omitted the two active native list conditions\n";
        return;
    }
    Buy(player, *vendor, UnrestrictedItem, true);
    player.SetClass(CLASS_ROGUE);
    Buy(player, *vendor, VendorSpecificItem, true);
    Buy(player, *vendor, SharedItem, false);
    player.SetLevel(100);
    Buy(player, *vendor, SharedItem, true);
    std::cout << "PASS native vendor-specific and item-wide conditions, rejection cost and ordinary stock\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckVendor, false); }
