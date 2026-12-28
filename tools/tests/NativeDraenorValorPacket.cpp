#define IRON_DOCKS_NATIVE_SUPPORT_ONLY
#include "NativeIronDocksFinder.cpp"
#undef IRON_DOCKS_NATIVE_SUPPORT_ONLY

#include <optional>
#include <tuple>

namespace
{
constexpr uint32 HeroicQueue = DraenorNumismatics::DraenorRandomHeroic;
constexpr uint32 NormalQueue = 788;
constexpr uint32 HeroicDocks = 857;
constexpr uint32 NormalDocks = 821;
using RewardRecord = std::tuple<uint32, uint32, uint32, bool>;

struct FinderReward
{
    uint32 Queued = 0;
    uint32 Actual = 0;
    std::vector<RewardRecord> Rewards;
};

FinderReward ReadReward(LootPlayer& player)
{
    std::optional<WorldPacket> received;
    auto& outgoing = player.m_updatePacket;
    while (!outgoing.empty())
    {
        if (outgoing.front().GetOpcode() == SMSG_LFG_PLAYER_REWARD)
        {
            Require(!received, "Expected only one reward packet for a single completion");
            received.emplace(std::move(outgoing.front()));
        }
        outgoing.pop();
    }
    Require(bool(received), "The native completion sent no reward packet");

    FinderReward result;
    uint32 money, xp, count;
    received->rpos(0);
    *received >> result.Queued >> result.Actual >> money >> xp >> count;
    Require(count <= QUEST_ITEM_COUNT + QUEST_REWARD_CURRENCY_COUNT, "The reward count exceeds native quest capacity");
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 id, quantity, bonus;
        *received >> id >> quantity >> bonus;
        bool const isCurrency = received->ReadBit();
        received->ResetBitPos();
        result.Rewards.emplace_back(id, quantity, bonus, isCurrency);
    }
    Require(received->rpos() == received->size(), "Unexpected trailing bytes in the completion reward");
    return result;
}

void RequireSlots(FinderReward const& result, uint32 queued, uint32 actual)
{
    Require(result.Queued == sLFGMgr->GetLFGDungeonEntry(queued) && result.Actual == sLFGMgr->GetLFGDungeonEntry(actual),
        "The serialized slot pair does not identify the selected queue and the assigned dungeon");
}

void CheckHeroicPacket(LootPlayer& player, InstanceMap& map, ObjectGuid party)
{
    auto const first = ReadReward(player);
    Require(player.GetCurrency(1191) == 100, "The native first Heroic reward did not award 100 Valor");
    if (std::getenv("LEGION_DRAENOR_VALOR_PACKET_BASELINE"))
    {
        RequireSlots(first, HeroicDocks, HeroicDocks);
        Require(first.Rewards.size() == 4 && first.Rewards[1] == RewardRecord{0, 100, 1191, true},
            "The original packet did not reproduce the missing queue and misplaced Valor currency");
        std::cout << "EXPECTED COUNTERFACTUAL the native payout succeeded while its packet lost the random queue and put Valor in the bonus field\n";
        return;
    }

    RequireSlots(first, HeroicQueue, HeroicDocks);
    Require(first.Rewards == std::vector<RewardRecord>{{824, 200, 0, true}, {1191, 100, 0, true}},
        "The first Heroic reward omitted a currency ID, amount or entry boundary");

    sLFGMgr->FinishDungeon(party, HeroicDocks, &map);
    for (auto packets = player.m_updatePacket; !packets.empty(); packets.pop())
        Require(packets.front().GetOpcode() != SMSG_LFG_PLAYER_REWARD, "Duplicate completion sent another reward packet");

    (sLFGMgr->*Access(CoinSelection{}))(player.GetGUID(), { HeroicQueue }, HeroicQueue);
    (sLFGMgr->*Access(CoinQueueState{}))(player.GetGUID(), lfg::LFG_STATE_DUNGEON, HeroicQueue);
    (sLFGMgr->*Access(CoinQueueState{}))(party, lfg::LFG_STATE_DUNGEON, HeroicQueue);
    sLFGMgr->FinishDungeon(party, HeroicDocks, &map);
    Tick(player, 200);
    auto const repeat = ReadReward(player);
    RequireSlots(repeat, HeroicQueue, HeroicDocks);
    Require(repeat.Rewards == std::vector<RewardRecord>{{824, 50, 0, true}} && player.GetCurrency(1191) == 100,
        "The same-day repeat did not describe the ordinary reward correctly");
    std::cout << "PASS queued and actual Heroic slots, first 100 Valor and same-day repeat wire records\n";
}

void CheckNormalPacket(LootPlayer& player, InstanceMap&, ObjectGuid)
{
    auto const normal = ReadReward(player);
    RequireSlots(normal, NormalQueue, NormalDocks);
    Require(normal.Rewards.empty() && player.GetCurrency(1191) == 0, "Normal Iron Docks unexpectedly sent item or currency records");
    std::cout << "PASS Normal queue and assigned slots with zero item or currency entries\n";
}

void CheckDraenorPackets()
{
    if (std::getenv("LEGION_VALOR_PACKET_MIXED"))
    {
        LoadNumismatics();
        Map city(0, 320, 0, DIFFICULTY_NONE);
        auto const& curator = Curator(city, RACE_HUMAN);
        LootPlayer player(KeepSession(city, "Legion mixed Finder rewards"), city, 6601997, curator.GetPosition());
        PrepareVisitor(player, RACE_HUMAN);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        CompleteRun(city, Eye, {{&player, Eye.RandomId}});
        auto const result = ReadReward(player);
        RequireSlots(result, Eye.RandomId, Eye.DungeonId);
        auto const* quest = sQuestDataStore->GetQuestTemplate(Eye.FirstReward);
        Require(quest && quest->RewardItemId[0] && quest->RewardCurrencyId[0],
            "The original Legion reward must contain a mixed item and currency");

        std::vector<RewardRecord> expected;
        for (uint32 i = 0; i < QUEST_ITEM_COUNT; ++i)
            if (quest->RewardItemId[i])
                expected.emplace_back(quest->RewardItemId[i], quest->RewardItemCount[i], 0, false);
        for (uint32 i = 0; i < QUEST_REWARD_CURRENCY_COUNT; ++i)
            if (quest->RewardCurrencyId[i])
                expected.emplace_back(quest->RewardCurrencyId[i], quest->RewardCurrencyCount[i], 0, true);
        Require(result.Rewards == expected, "The native Legion packet lost or combined an item and currency record");
        std::cout << "PASS native Eye of Azshara packet carried separate item and currency records\n";
        return;
    }

    auto const* migration = std::getenv("LEGION_IRON_DOCKS_MIGRATION");
    Require(migration, "The fixture needs the released Iron Docks encounter migration");
    LoadDocks(migration);
    Map city(0, 320, 0, DIFFICULTY_NONE);
    CheckDocks(city, 6601991, RACE_HUMAN, true, true, false, CheckHeroicPacket);
    if (!std::getenv("LEGION_DRAENOR_VALOR_PACKET_BASELINE"))
    {
        CheckDocks(city, 6601992, RACE_ORC, true, true, true, CheckHeroicPacket);
        CheckDocks(city, 6601996, RACE_HUMAN, false, true, true, CheckNormalPacket);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDraenorPackets, false); }
