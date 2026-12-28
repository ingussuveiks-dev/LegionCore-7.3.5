#define HIGHMAUL_RING_NATIVE_SUPPORT_ONLY
#include "NativeHighmaulRingLoot.cpp"
#undef HIGHMAUL_RING_NATIVE_SUPPORT_ONLY
#include "DraenorRingBlessing.h"
#include "DraenorRingInfusion.h"
#include "GossipDef.h"
#include "ItemPackets.h"
#include "NPCPackets.h"
#include "SpellPackets.h"

namespace
{
using DraenorRingInfusion::Crystal;
using DraenorRingInfusion::SpellId;
constexpr uint32 Krisek = 95424, Zooti = 86949, Jungle = 1464, Cost = 5953, Valor = 1191, Price = 1250;
constexpr uint64 LionsWatch = 14640045, Volmar = 375175, Zangarra = 338166;
constexpr uint32 FirstBuyer = 402590;

LONG WINAPI FelVendorCrashTrace(EXCEPTION_POINTERS* error)
{
    auto const imageBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
    std::cerr << "Native vendor fault RVA " << std::hex << (address >= imageBase ? address - imageBase : address);
    if (error->ExceptionRecord->NumberParameters >= 2)
        std::cerr << " accessed address " << error->ExceptionRecord->ExceptionInformation[1];
    std::cerr << std::dec << std::endl;
    return CrashTrace(error);
}

void LoadFelVendors(char const* update, char const* ringUpdate = nullptr)
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37839,37840)");
    LoadBarrensQuests(sql.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature (PRIMARY KEY(guid)) SELECT * FROM legion_world.creature WHERE id IN(86949,95424)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_vendor (PRIMARY KEY(entry,item,ExtendedCost,type)) "
        "SELECT * FROM legion_world.npc_vendor WHERE entry IN(86949,95424)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions "
        "(PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,"
        "ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition)) SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=25 AND (SourceGroup IN(86949,95424) OR SourceEntry=127785)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option "
        "WHERE (MenuID=0 AND OptionNpc=1) OR MenuID=18599");
    if (update)
    {
        for (auto const* name : {"creature", "npc_vendor", "conditions"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The vendor migration requires private temporary tables");
        }
        ApplyHighmaulMigration(update);
        ApplyHighmaulMigration(update);
        auto counts = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM creature WHERE id=95424),"
            "(SELECT COUNT(*) FROM npc_vendor WHERE item=127785), (SELECT COUNT(*) FROM conditions WHERE SourceEntry=127785)");
        Require(counts && counts->Fetch()[0].GetUInt32() == 2 && counts->Fetch()[1].GetUInt32() == 2 && counts->Fetch()[2].GetUInt32() == 8,
            "The staging migration did not produce two Krisek actors, two offers and eight conditions exactly once");
        if (ringUpdate)
        {
            ApplyHighmaulMigration(ringUpdate);
            ApplyHighmaulMigration(ringUpdate);
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original NPC text");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadVendors();
    if (update)
        sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Player, FirstBuyer + 4);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, LionsWatch + 1);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(402590000);
    std::unordered_map<uint32, std::vector<uint32>> maps{{Jungle,{}},{Talador,{}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& Vendor(Map& map, uint32 entry, uint64 spawn, uint32 area)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId() && placement->areaId == area,
        "An expected vendor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* vendor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(vendor && vendor->IsAlive(), "The real vendor did not publish");
    return *vendor;
}

uint32 CrystalSlot(Creature const& vendor)
{
    auto const* inventory = vendor.GetVendorItems();
    for (uint32 slot = 0; inventory && slot < inventory->GetItemCount(); ++slot)
        if (auto const* row = inventory->GetItem(slot); row && row->item == Crystal)
        {
            Require(row->ExtendedCost == Cost && !row->maxcount && !row->Money && row->Type == ITEM_VENDOR_TYPE_ITEM,
                "The native stock is missing the exact unlimited Valor offer");
            return slot + 1;
        }
    return 0;
}

void OpenVendor(LootPlayer& player, Creature const& vendor)
{
    Require(vendor.IsAIEnabled && vendor.AI(), "The vendor's native gossip AI was not loaded");
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = vendor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    auto option = std::find_if(menu.GetMenuItems().begin(), menu.GetMenuItems().end(), [](auto const& entry) {
        return entry.second.OptionNpc == GossipOptionNpc::Vendor;
    });
    Require(option != menu.GetMenuItems().end(), "The native NPC dialogue does not reach the vendor list");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = vendor.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = option->first;
    player.GetSession()->HandleGossipSelectOption(select);
}

void BuyFel(LootPlayer& player, Creature const& vendor, uint32 slot, uint32 count, uint32 expectedCount)
{
    uint32 const before = player.GetItemCount(Crystal);
    uint32 const valor = player.GetCurrency(Valor);
    uint32 const apexis = player.GetCurrency(823);
    auto const gold = player.GetMoney();
    WorldPackets::Item::BuyItem packet{WorldPacket(CMSG_BUY_ITEM)};
    packet.VendorGUID = vendor.GetGUID();
    packet.Item.ItemID = Crystal;
    packet.Muid = slot;
    packet.Slot = NULL_SLOT;
    packet.ItemType = ITEM_VENDOR_TYPE_ITEM;
    packet.Quantity = count;
    player.GetSession()->HandleBuyItemOpcode(packet);
    bool const matches = player.GetItemCount(Crystal) == before + expectedCount &&
        player.GetCurrency(Valor) == valor - expectedCount * Price &&
        player.GetCurrency(823) == apexis && player.GetMoney() == gold;
    if (!matches)
        std::cerr << "Vendor " << vendor.GetDBTableGUIDLow() << " requested " << count << " expected delivery " << expectedCount
                  << ", crystals " << before << " -> " << player.GetItemCount(Crystal)
                  << ", Valor " << valor << " -> " << player.GetCurrency(Valor) << '\n';
    Require(matches,
        "The native purchase did not enforce admission, exact Valor price and atomic inventory delivery");
}

void CheckBuyer(Map& map, Creature& vendor, uint8 race, uint32 guid, bool fixed)
{
    std::cout << "POINT preparing buyer at vendor " << vendor.GetDBTableGUIDLow() << std::endl;
    LootPlayer player(KeepSession(map, "Crystallized Fel vendor buyer"), map, guid, vendor.GetPosition());
    PrepareHighmaul(player, race);
    player.InitBrackets(); // Extended-cost vendors consult the brackets initialized at character login.
    uint32 const slot = CrystalSlot(vendor);
    Require(slot && player.GetNPCIfCanInteractWith(vendor.GetGUID(), UNIT_NPC_FLAG_VENDOR) == &vendor,
        "The real vendor is inaccessible at the tested location");
    player.ModifyCurrency(823, 2200, false, true);
    auto const* cost = sItemExtendedCostStore.LookupEntry(Cost);
    Require(cost && std::count_if(std::begin(cost->CurrencyID), std::end(cost->CurrencyID), [](uint16 id) { return id != 0; }) == 1 &&
        cost->CurrencyID[0] == Valor && cost->CurrencyCount[0] == Price &&
        std::all_of(std::begin(cost->ItemID), std::end(cost->ItemID), [](int32 item) { return !item; }),
        "The native extended cost is not exactly 1250 Valor");
    auto const conditions = sConditionMgr->GetConditionsForNpcVendorEvent(vendor.GetEntry(), Crystal);
    auto visible = [&] { return sConditionMgr->IsObjectMeetToConditions(&player, &vendor, conditions); };
    player.ModifyCurrency(Valor, Price + 17, false, true);
    Require(player.GetCurrency(Valor) == Price + 17 && visible() == !fixed, "The original vendor-list gate was not reproduced");
    std::cout << "POINT opening vendor dialogue" << std::endl;
    OpenVendor(player, vendor);
    std::cout << "POINT sending native buy packet" << std::endl;
    BuyFel(player, vendor, slot, 1, fixed ? 0 : 1);
    if (!fixed)
        return;

    bool const horde = race == RACE_ORC;
    player.SetRewardedQuest(horde ? DraenorRingBlessing::LightBeWithYou : DraenorRingBlessing::DraenorsBlessing);
    Require(player.AddItem(124634, 1) && !visible(), "Owning a ring or receiving the other ceremony opened the vendor offer");
    BuyFel(player, vendor, slot, 1, 0);
    player.SetRewardedQuest(horde ? DraenorRingBlessing::DraenorsBlessing : DraenorRingBlessing::LightBeWithYou);
    Require(visible(), "The matching ceremony reward did not unlock the original offer");
    player.ModifyCurrency(Valor, -18, false, true);
    BuyFel(player, vendor, slot, 1, 0);
    player.ModifyCurrency(Valor, int32(2 * Price + 1), false, true);

    Position outOfRange = vendor.GetPosition();
    outOfRange.m_positionX += 60.f;
    Move(player, outOfRange);
    BuyFel(player, vendor, slot, 1, 0);
    Move(player, vendor.GetPosition());
    OpenVendor(player, vendor);
    FillCoinBags(player);
    BuyFel(player, vendor, slot, 1, 0);
    player.DestroyItemCount(25, player.GetItemCount(25), true);

    BuyFel(player, vendor, slot, 2, 1); // The core clamps the request to this item's native stack size.
    BuyFel(player, vendor, slot, 1, 1);
    Require(!player.IsPlayerLootCooldown(SpellId, TYPE_SPELL, DIFFICULTY_NONE), "A purchase spent Archimonde's weekly drop opportunity");
    player.AddPlayerLootCooldown(SpellId, 0, TYPE_SPELL, false, DIFFICULTY_NONE);
    BuyFel(player, vendor, slot, 1, 1);
    BuyFel(player, vendor, slot, 1, 0);
    Require(player.IsPlayerLootCooldown(SpellId, TYPE_SPELL, DIFFICULTY_NONE), "Buying reset an already spent raid receipt");

    auto* purchased = player.GetItemByEntry(Crystal);
    auto* ring = player.GetItemByEntry(124634);
    Require(purchased && purchased->IsSoulBound() && !purchased->HasFlag(ITEM_FIELD_DYNAMIC_FLAGS, ITEM_FLAG_BOP_TRADEABLE) &&
        ring && ring->GetItemLevel() == 735, "The purchased crystal or target ring does not have the original item properties");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = purchased->GetGUID();
    use.bagIndex = purchased->GetBagSlot();
    use.slot = purchased->GetSlot();
    use.Cast.SpellID = SpellId;
    use.Cast.Target.Flags = TARGET_FLAG_ITEM;
    use.Cast.Target.Item = ring->GetGUID();
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 7000);
    Require(ring->GetItemLevel() == 738 && player.GetItemCount(Crystal) == 2 && player.GetCurrency(Valor) == 0,
        "A crystal purchased through the native packet did not upgrade its ring or preserve exact payment");

    auto transaction = CharacterDatabase.BeginTransaction();
    player.SaveInventoryAndGoldToDB(transaction);
    CharacterDatabase.CommitTransaction(transaction);
    std::cout << "PASS vendor " << vendor.GetDBTableGUIDLow() << " faction " << player.GetTeam()
              << " dialogue, ceremony, Valor, remote and full-bag denial, repeated purchase, raid independence and item use\n";
}

void CheckFelVendors()
{
    SetUnhandledExceptionFilter(FelVendorCrashTrace);
    auto const* update = std::getenv("LEGION_FEL_VENDOR_UPDATE");
    LoadFelVendors(update);
    Map jungle(Jungle, 324, 0, DIFFICULTY_NONE);
    Map talador(Talador, 324, 0, DIFFICULTY_NONE);
    auto& horde = Vendor(jungle, Krisek, Volmar, 7523);
    auto& zooti = Vendor(talador, Zooti, Zangarra, 7157);
    if (!update)
    {
        Require(!CrystalSlot(zooti) && !sObjectMgr->GetCreatureData(LionsWatch),
            "The earlier world data did not reproduce both missing vendor routes");
        CheckBuyer(jungle, horde, RACE_ORC, FirstBuyer, false);
        std::cout << "EXPECTED COUNTERFACTUAL the existing Krisek offer sold without a ceremony; the other two routes were absent\n";
        return;
    }
    auto& alliance = Vendor(jungle, Krisek, LionsWatch, 7522);
    auto const point = alliance.GetPosition();
    float const floor = jungle.GetHeight(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ() + 2.0f, true, 5.0f);
    Require(std::abs(floor - point.GetPositionZ()) < 0.8f, "The reconstructed Lion's Watch placement is outside its original terrain surface");
    Require(sConditionMgr->GetConditionsForNpcVendorEvent(Krisek, 128450).empty(), "The new gate affected unrelated Krisek stock");
    CheckBuyer(jungle, alliance, RACE_HUMAN, FirstBuyer, true);
    CheckBuyer(jungle, horde, RACE_ORC, FirstBuyer + 1, true);
    CheckBuyer(talador, zooti, RACE_HUMAN, FirstBuyer + 2, true);
    CheckBuyer(talador, zooti, RACE_ORC, FirstBuyer + 3, true);
}
}

#ifndef CRYSTALLIZED_FEL_VENDOR_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFelVendors, false); }
#endif
