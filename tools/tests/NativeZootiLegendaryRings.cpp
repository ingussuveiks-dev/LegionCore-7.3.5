#define CRYSTALLIZED_FEL_VENDOR_NATIVE_SUPPORT_ONLY
#include "NativeCrystallizedFelVendors.cpp"
#undef CRYSTALLIZED_FEL_VENDOR_NATIVE_SUPPORT_ONLY

#include "OpenSSLCrypto.h"
#include "WorldSocket.h"

struct ZootiOutgoingPackets
{
    using Type = MPSCQueue<EncryptablePacket> WorldSocket::*;
    friend Type Access(ZootiOutgoingPackets);
};
template struct FixtureAccess<ZootiOutgoingPackets, &WorldSocket::_bufferQueue>;

namespace
{
using DraenorRingInfusion::FirstRing;
using DraenorRingInfusion::LastRing;
constexpr uint64 GoldPrice = 2000 * GOLD;

using Stock = std::map<uint32, WorldPackets::NPC::VendorItem>;

Stock ReadZootiStock(LootPlayer& player, Creature const& vendor)
{
    boost::asio::io_context context;
    using boost::asio::ip::tcp;
    tcp::acceptor acceptor(context, {boost::asio::ip::address_v4::loopback(), 0});
    tcp::socket client(context);
    client.connect(acceptor.local_endpoint());
    auto socket = std::make_shared<WorldSocket>(acceptor.accept());
    player.GetSession()->AddInstanceConnection(socket);
    OpenVendor(player, vendor);
    player.GetSession()->AddInstanceConnection(nullptr);

    EncryptablePacket* sent = nullptr;
    std::unique_ptr<EncryptablePacket> inventory;
    auto& outgoing = socket.get()->*Access(ZootiOutgoingPackets{});
    while (outgoing.Dequeue(sent))
    {
        std::unique_ptr<EncryptablePacket> packet(sent);
        if (packet->GetOpcode() == SMSG_VENDOR_INVENTORY)
        {
            Require(!inventory, "Selecting the vendor option sent two inventory packets");
            inventory = std::move(packet);
        }
    }
    Require(bool(inventory), "The original gossip option did not send a vendor inventory packet");

    ObjectGuid recipient;
    uint8 reason;
    uint32 count;
    *inventory >> recipient >> reason >> count;
    Require(recipient == vendor.GetGUID() && !reason && count <= MAX_VENDOR_ITEMS, "Unexpected Zooti vendor response header");
    Stock stock;
    for (uint32 i = 0; i < count; ++i)
    {
        WorldPackets::NPC::VendorItem offer;
        *inventory >> offer.MuID >> offer.Type >> offer.Quantity >> offer.Price >> offer.Durability
            >> offer.StackCount >> offer.ExtendedCostID >> offer.PlayerConditionFailed >> offer.Item;
        offer.DoNotFilterOnVendor = inventory->ReadBit();
        inventory->ResetBitPos();
        Require(stock.emplace(offer.Item.ItemID, std::move(offer)).second, "The vendor listed an item twice");
    }
    Require(inventory->rpos() == inventory->size(), "Unexpected trailing bytes in the vendor list");
    return stock;
}

void BuyRing(LootPlayer& player, Creature const& vendor, uint32 ring, uint32 slot, uint64 expectedCost, uint32 itemLevel = 735)
{
    uint64 const before = player.GetMoney();
    uint32 const owned = player.GetItemCount(ring, true);
    uint32 const valor = player.GetCurrency(Valor);
    WorldPackets::Item::BuyItem packet{WorldPacket(CMSG_BUY_ITEM)};
    packet.VendorGUID = vendor.GetGUID();
    packet.Item.ItemID = ring;
    packet.Muid = slot;
    packet.Slot = NULL_SLOT;
    packet.ItemType = ITEM_VENDOR_TYPE_ITEM;
    packet.Quantity = 1;
    player.GetSession()->HandleBuyItemOpcode(packet);
    Require(player.GetMoney() == before - expectedCost && player.GetCurrency(Valor) == valor &&
        player.GetItemCount(ring, true) == owned + (expectedCost ? 1 : 0),
        "Zooti did not enforce admission, the exact quoted gold cost or inventory delivery");
    if (expectedCost)
    {
        Item const* item = player.GetItemByEntry(ring);
        Require(item && item->GetOwnerGUID() == player.GetGUID() && item->GetItemLevel() == itemLevel &&
            item->IsSoulBound() && !item->IsEquipped(), "The ring must be stored as the original bound item for that stage");
    }
}

void CheckZootiBuyer(Map& map, Creature& vendor, uint8 race, bool fixed)
{
    bool const horde = race == RACE_ORC;
    LootPlayer player(KeepSession(map, "Zooti legendary ring buyer"), map, FirstBuyer + horde, vendor.GetPosition());
    PrepareHighmaul(player, race);
    player.InitBrackets();
    for (uint32 id = FirstRing; id <= LastRing; ++id)
    {
        auto const* item = sObjectMgr->GetItemTemplate(id);
        Require(item && item->GetBaseItemLevel() == 735, "The original 26972 ring template is missing");
        if (!fixed)
            std::cout << "POINT item " << id << " native price " << item->GetBuyPrice() << "\n";
    }
    player.SetMoney(6 * GoldPrice);
    player.ModifyCurrency(Valor, Price + 10, false, true);
    auto const before = ReadZootiStock(player, vendor);
    Require(before.empty(), "Zooti's final ring stock must require the buyer's own ceremony");

    uint32 const wrongCeremony = horde ? DraenorRingBlessing::LightBeWithYou : DraenorRingBlessing::DraenorsBlessing;
    uint32 const ceremony = horde ? DraenorRingBlessing::DraenorsBlessing : DraenorRingBlessing::LightBeWithYou;
    player.SetRewardedQuest(wrongCeremony);
    Require(ReadZootiStock(player, vendor).empty(), "The opposite faction's ceremony unlocked Zooti's rings");
    if (fixed)
        BuyRing(player, vendor, FirstRing, 2, 0);

    player.SetRewardedQuest(ceremony);
    auto const stock = ReadZootiStock(player, vendor);
    Require(stock.contains(Crystal) && stock.at(Crystal).ExtendedCostID == Cost && stock.at(Crystal).Price == 0,
        "Zooti's original Valor offer changed");
    if (!fixed)
    {
        Require(stock.size() == 1, "The old world data unexpectedly contained a ring replacement");
        std::cout << "EXPECTED COUNTERFACTUAL the earned ceremony exposed Crystallized Fel but none of the five rings\n";
        return;
    }

    Require(stock.size() == 6, "The earned ceremony did not expose all five ring choices");
    auto const& first = stock.at(FirstRing);
    player.SetMoney(GoldPrice - 1);
    BuyRing(player, vendor, FirstRing, first.MuID, 0);
    player.SetMoney(5 * GoldPrice);
    Position distant = vendor.GetPosition();
    distant.m_positionX += 60.0f;
    Move(player, distant);
    BuyRing(player, vendor, FirstRing, first.MuID, 0);
    Move(player, vendor.GetPosition());
    FillCoinBags(player);
    BuyRing(player, vendor, FirstRing, first.MuID, 0);
    player.DestroyItemCount(25, player.GetItemCount(25), true);

    for (uint32 id = FirstRing; id <= LastRing; ++id)
    {
        auto const& offer = stock.at(id);
        Require(offer.Price == GoldPrice && offer.ExtendedCostID == 0 && offer.StackCount == 1 && offer.Quantity == -1,
            "The native vendor list quoted a wrong price, stack, stock or currency");
        BuyRing(player, vendor, id, offer.MuID, GoldPrice);
    }
    Require(player.GetMoney() == 0 && !player.IsPlayerLootCooldown(SpellId, TYPE_SPELL, DIFFICULTY_NONE),
        "Ring purchases changed the standing raid receipt or did not use the exact gold balance");

    ObjectGuid const removedRing = player.GetItemByEntry(FirstRing)->GetGUID();
    player.DestroyItemCount(FirstRing, 1, true);
    Require(!player.GetItemCount(FirstRing, true), "The replacement case still has its original ring");
    player.SetMoney(GoldPrice);
    BuyRing(player, vendor, FirstRing, first.MuID, GoldPrice);
    Require(player.GetItemByEntry(FirstRing)->GetGUID() != removedRing, "The lost ring was not replaced with a new item");

    auto transaction = CharacterDatabase.BeginTransaction();
    player.SaveInventoryAndGoldToDB(transaction);
    CharacterDatabase.CommitTransaction(transaction);
    std::cout << "PASS Zooti stock, faction " << player.GetTeam() << ", five original ring purchases and failure retries\n";
}

void CheckZootiRings()
{
    SetUnhandledExceptionFilter(FelVendorCrashTrace);
    auto const* crystalUpdate = std::getenv("LEGION_FEL_VENDOR_UPDATE");
    Require(crystalUpdate, "The fixture requires the released Crystallized Fel vendor data");
    auto const* ringUpdate = std::getenv("LEGION_ZOOTI_RING_UPDATE");
    LoadFelVendors(crystalUpdate, ringUpdate);
    Map talador(Talador, 324, 0, DIFFICULTY_NONE);
    auto& vendor = Vendor(talador, Zooti, Zangarra, 7157);
    CheckZootiBuyer(talador, vendor, RACE_HUMAN, ringUpdate);
    if (ringUpdate)
        CheckZootiBuyer(talador, vendor, RACE_ORC, true);
}
}

#ifndef ZOOTI_LEGENDARY_RING_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    OpenSSLCrypto::threadsSetup(".");
    int const status = RunBarrensNativeProbe(argc, argv,
        std::getenv("LEGION_ZOOTI_RETAIN_CRYSTAL") ? CheckFelVendors : CheckZootiRings, false);
    OpenSSLCrypto::threadsCleanup();
    return status;
}
#endif
