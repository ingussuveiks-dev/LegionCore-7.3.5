#define IRON_DOCKS_NATIVE_SUPPORT_ONLY
#include "NativeIronDocksFinder.cpp"
#undef IRON_DOCKS_NATIVE_SUPPORT_ONLY

#include "LFGPackets.h"
#include "OpenSSLCrypto.h"
#include "WorldSocket.h"

struct FinderSessionSockets
{
    using Type = std::shared_ptr<WorldSocket> (WorldSession::*)[MAX_CONNECTION_TYPES];
    friend Type Access(FinderSessionSockets);
};
template struct FixtureAccess<FinderSessionSockets, &WorldSession::m_Socket>;

struct FinderOutgoingPackets
{
    using Type = MPSCQueue<EncryptablePacket> WorldSocket::*;
    friend Type Access(FinderOutgoingPackets);
};
template struct FixtureAccess<FinderOutgoingPackets, &WorldSocket::_bufferQueue>;

struct FinderSetCooldown
{
    using Type = void (Player::*)(uint32, uint32);
    friend Type Access(FinderSetCooldown);
};
template struct FixtureAccess<FinderSetCooldown, &Player::SetLfgCooldown>;

namespace
{
constexpr uint32 HeroicQueue = DraenorNumismatics::DraenorRandomHeroic;
constexpr uint32 NormalQueue = 788;

using Currency = std::pair<uint32, uint32>;

struct Preview
{
    uint32 Money = 0;
    uint32 XP = 0;
    bool First = false;
    std::vector<Currency> Currencies;
};

LONG WINAPI FinderPreviewCrashTrace(EXCEPTION_POINTERS* error)
{
    auto const base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
    std::cerr << "Finder preview fault RVA " << std::hex << (address >= base ? address - base : address)
        << std::dec << std::endl;
    return CrashTrace(error);
}

Preview ReadPreviewReward(WorldPacket& packet)
{
    Preview preview;
    uint32 mask, items, currencies, bonus;
    packet >> mask >> preview.Money >> preview.XP >> items >> currencies >> bonus;
    Require(items <= QUEST_ITEM_COUNT && currencies <= QUEST_REWARD_CURRENCY_COUNT && bonus == 0,
        "Malformed Finder preview reward counts");
    packet.read_skip(items * 2 * sizeof(uint32));
    for (uint32 i = 0; i < currencies; ++i)
    {
        uint32 id, amount;
        packet >> id >> amount;
        preview.Currencies.emplace_back(id, amount);
    }

    bool const spell = packet.ReadBit();
    bool const unused1 = packet.ReadBit();
    bool const unused2 = packet.ReadBit();
    bool const honor = packet.ReadBit();
    packet.ResetBitPos();
    if (spell)
        packet.read_skip<uint32>();
    if (unused1)
        packet.read_skip<uint32>();
    if (unused2)
        packet.read_skip<uint64>();
    if (honor)
        packet.read_skip<uint32>();
    return preview;
}

std::map<uint32, Preview> RequestPreviews(WorldSession& session)
{
    boost::asio::io_context context;
    using boost::asio::ip::tcp;
    tcp::acceptor acceptor(context, {boost::asio::ip::address_v4::loopback(), 0});
    tcp::socket client(context);
    client.connect(acceptor.local_endpoint());
    auto socket = std::make_shared<WorldSocket>(acceptor.accept());

    WorldPacket request(CMSG_DF_GET_SYSTEM_INFO);
    request.WriteBit(true);
    request << uint8(0);
    auto& realmSocket = (session.*Access(FinderSessionSockets{}))[CONNECTION_TYPE_REALM];
    Require(!realmSocket, "The fixture must own the preview socket");
    realmSocket = socket;
    opcodeTable[static_cast<OpcodeClient>(request.GetOpcode())]->Call(&session, request);
    realmSocket.reset();

    EncryptablePacket* sent = nullptr;
    Require((socket.get()->*Access(FinderOutgoingPackets{})).Dequeue(sent), "The lock-info request sent no response");
    std::unique_ptr<EncryptablePacket> packet(sent);
    Require(packet->GetOpcode() == SMSG_LFG_PLAYER_INFO, "The lock-info request returned the wrong opcode");
    auto const count = packet->read<uint32>();
    bool const hasPlayer = packet->ReadBit();
    packet->ResetBitPos();
    auto const locks = packet->read<uint32>();
    ObjectGuid recipient;
    Require(hasPlayer, "The Finder lock-info packet omitted its recipient");
    *packet >> recipient;
    Require(recipient == session.GetPlayer()->GetGUID(), "The Finder preview has the wrong recipient");
    packet->read_skip(locks * 4 * sizeof(uint32));

    std::map<uint32, Preview> result;
    for (uint32 i = 0; i < count; ++i)
    {
        auto const slot = packet->read<uint32>();
        packet->read_skip(14 * sizeof(uint32));
        auto const shortage = packet->read<uint32>();
        bool const first = packet->ReadBit();
        packet->ReadBit(); // Shortage eligibility.
        packet->ResetBitPos();
        auto preview = ReadPreviewReward(*packet);
        preview.First = first;
        Require(result.emplace(slot, std::move(preview)).second, "Duplicate Finder preview slot");
        for (uint32 bonus = 0; bonus < shortage; ++bonus)
            ReadPreviewReward(*packet);
    }
    Require(packet->rpos() == packet->size(), "Unexpected trailing bytes in Finder player info");
    return result;
}

void CheckFinderPreview()
{
    SetUnhandledExceptionFilter(FinderPreviewCrashTrace);
    auto const* migration = std::getenv("LEGION_IRON_DOCKS_MIGRATION");
    Require(migration, "The fixture needs the released Iron Docks encounter migration");
    LoadDocks(migration);
    sWorld->setIntConfig(CONFIG_MAX_PLAYER_LEVEL, 110);
    sWorld->setRate(RATE_DROP_MONEY, 1.0f);
    sWorld->setRate(RATE_XP_QUEST, 1.0f);

    Map city(0, 321, 0, DIFFICULTY_NONE);
    auto const& curator = Curator(city, RACE_HUMAN);
    LootPlayer player(KeepSession(city, "Draenor Finder preview"), city, 6601991, curator.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(100);
    auto const firstQuest = sQuestDataStore->GetQuestTemplate(37333);
    auto const repeatQuest = sQuestDataStore->GetQuestTemplate(37334);
    Require(firstQuest && repeatQuest, "The original Heroic reward quests are missing");
    auto const firstMoney = player.GetQuestMoneyReward(firstQuest);
    auto const repeatMoney = player.GetQuestMoneyReward(repeatQuest);
    Require(firstMoney > 0 && repeatMoney > 0, "Both native Heroic quests must pay copper at level 100");

    auto const heroicSlot = sLFGMgr->GetLFGDungeonEntry(HeroicQueue);
    auto const normalSlot = sLFGMgr->GetLFGDungeonEntry(NormalQueue);
    auto const initial = RequestPreviews(*player.GetSession());
    Require(initial.contains(heroicSlot) && initial.contains(normalSlot), "The level 100 Finder list omitted Draenor queues");
    auto const& first = initial.at(heroicSlot);
    Require(first.First && first.Currencies == std::vector<Currency>{{824, 200}, {1191, 100}},
        "The first Heroic preview must contain 100 Valor and 200 Garrison Resources");
    Require(first.XP == player.GetQuestXPReward(firstQuest) && first.XP > 0, "The first Heroic preview lost its quest XP");
    Require(initial.at(normalSlot).Currencies.empty(), "The normal preview offered an unintended currency");

    if (std::getenv("LEGION_DRAENOR_FINDER_PREVIEW_BASELINE"))
    {
        Require(first.Money == 0, "The original Finder preview did not reproduce the missing money");
        std::cout << "EXPECTED COUNTERFACTUAL the level 100 preview omitted " << firstMoney << " copper\n";
        return;
    }

    Require(first.Money == firstMoney, "The Heroic Finder preview did not show the actual first quest copper");
    player.AddLfgCooldown(HeroicQueue);
    auto const repeat = RequestPreviews(*player.GetSession()).at(heroicSlot);
    Require(!repeat.First && repeat.Currencies == std::vector<Currency>{{824, 50}} && repeat.Money == repeatMoney &&
        repeat.XP == player.GetQuestXPReward(repeatQuest), "The Heroic preview did not switch to the actual repeat reward");

    (player.*Access(FinderSetCooldown{}))(HeroicQueue, GameTime::GetGameTime() - 1);
    auto const reopened = RequestPreviews(*player.GetSession()).at(heroicSlot);
    Require(reopened.First && reopened.Money == firstMoney && reopened.Currencies == first.Currencies,
        "An expired receipt did not restore the first Heroic preview");
    Require(player.GetCurrency(1191) == 0, "Requesting Finder previews awarded Valor");
    std::cout << "PASS first, repeat and reopened Heroic previews show the actual copper, XP and currencies\n";
}
}

int main(int argc, char** argv)
{
    OpenSSLCrypto::threadsSetup(".");
    int const status = RunBarrensNativeProbe(argc, argv, CheckFinderPreview, false);
    OpenSSLCrypto::threadsCleanup();
    return status;
}
