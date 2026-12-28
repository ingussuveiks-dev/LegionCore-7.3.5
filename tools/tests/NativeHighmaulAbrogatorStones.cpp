#define main RetainedHighmaulEmpireMain
#include "NativeHighmaulRingLoot.cpp"
#undef main
#include "HighmaulRingLoot.h"
#include "SpellPackets.h"

struct LoadStoneAccountQuests
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(LoadStoneAccountQuests);
};
template struct FixtureAccess<LoadStoneAccountQuests, &Player::_LoadAccountQuest>;

namespace
{
using HighmaulRingLoot::AbrogatorCluster;
using HighmaulRingLoot::ImperatorMarGok;
using HighmaulRingLoot::KoRagh;
using HighmaulRingLoot::Phemos;
using HighmaulRingLoot::Pol;
using HighmaulRingLoot::Source;

struct StoneRaidGroup
{
    Group Party;
    std::array<LootPlayer*, 3> Members;

    explicit StoneRaidGroup(std::array<LootPlayer*, 3> members) : Members(members)
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Members.front()->GetGUID().GetCounter(), 0);
        sGroupMgr->AddGroup(&Party);
        Party.ConvertToRaid(false);
        Party.SetLootMethod(PERSONAL_LOOT);
        for (auto* player : Members)
        {
            player->SetGroup(&Party, 0);
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
        }
    }

    ~StoneRaidGroup()
    {
        for (auto* player : Members)
            player->SetGroup(nullptr, 0);
        sGroupMgr->RemoveGroup(&Party);
    }
};

void UseAbrogatorCluster(LootPlayer& player)
{
    auto* cluster = player.GetItemByEntry(AbrogatorCluster);
    Require(cluster, "The genuine Highmaul cluster did not reach inventory");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = cluster->GetGUID();
    use.bagIndex = cluster->GetBagSlot();
    use.slot = cluster->GetSlot();
    use.Cast.SpellID = 170648;
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 3000);
}

void OpenAbrogatorCluster(LootPlayer& player)
{
    uint32 const before = player.GetItemCount(Stone);
    uint32 const clusters = player.GetItemCount(AbrogatorCluster);
    UseAbrogatorCluster(player);
    Require(player.GetItemCount(Stone) == before + 5 && player.GetItemCount(AbrogatorCluster) == clusters - 1,
        "Native item use did not exchange one Abrogator Cluster for exactly five stones");
}

void CheckClusterSpace(LootPlayer& player, bool baseline)
{
    auto const* stone = sObjectMgr->GetItemTemplate(Stone);
    Require(stone && stone->GetMaxStackSize() > player.GetItemCount(Stone) + 1,
        "The fixture needs an existing stone stack with room for one more item");
    uint32 const extra = stone->GetMaxStackSize() - 1 - player.GetItemCount(Stone);
    Require(player.AddItem(Stone, extra), "Could not fill the original stone stack");
    FillCoinBags(player);

    ItemPosCountVec destinations;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, Stone, 1) == EQUIP_ERR_OK,
        "The full backpack must allow one additional stone in the existing stack");
    destinations.clear();
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, Stone, 5) == EQUIP_ERR_INV_FULL,
        "The full backpack must refuse the complete cluster payout");
    uint32 const stones = player.GetItemCount(Stone);
    uint32 const clusters = player.GetItemCount(AbrogatorCluster);
    UseAbrogatorCluster(player);
    if (baseline)
    {
        Require(player.GetItemCount(AbrogatorCluster) == clusters - 1 && player.GetItemCount(Stone) == stones + 1,
            "The previous build did not reproduce consumption with an incomplete payout");
        std::cout << "EXPECTED COUNTERFACTUAL the full backpack consumed a cluster and stored one of its five stones\n";
        return;
    }
    Require(player.GetItemCount(Stone) == stones && player.GetItemCount(AbrogatorCluster) == clusters,
        "A full backpack partially paid out or consumed the original cluster");
    player.DestroyItemCount(25, 1, true);
    OpenAbrogatorCluster(player);
    player.DestroyItemCount(25, player.GetItemCount(25), true);
    player.DestroyItemCount(Stone, extra, true);
    std::cout << "PASS full bags preserve the cluster, then one free slot allows all five stones on retry\n";
}

Creature& KillStoneBoss(InstanceMap& raid, Source const& source, LootPlayer& killer, std::span<LootPlayer*> players, bool pet)
{
    auto const* placement = sObjectMgr->GetCreatureData(source.Spawn);
    Require(placement, "Missing original Highmaul stone boss placement");
    for (auto* player : players)
        Visit(*player, raid, Location(*placement));
    auto* boss = killer.FindNearestCreature(source.Entry, 10.0f);
    Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == source.Spawn, "Original Highmaul stone boss did not publish");
    boss->SetLootRecipient(&killer);
    boss->LowerPlayerDamageReq(boss->GetHealth());
    if (pet)
    {
        LootPet guardian(killer, raid);
        guardian.*Access(CoinPetOwner{}) = true;
        Require(guardian.GetCharmerOrOwnerPlayerOrPlayerItself() == &killer, "Lost the original companion owner");
        guardian.Kill(boss, false);
    }
    else
        killer.Kill(boss, false);
    Require(!boss->IsAlive(), "The Highmaul boss did not die through the native encounter path");
    return *boss;
}

void CheckStoneMode(Map& tower, Creature& khadgar, size_t index, bool fixed, bool forceCluster)
{
    auto const difficulty = Difficulties[index];
    uint32 const firstGuid = 360080 + 4 * index;
    LootPlayer traveler(KeepSession(tower, "Highmaul stone recipient"), tower, firstGuid, khadgar.GetPosition());
    LootPlayer member(KeepSession(tower, "Highmaul stone raid member"), tower, firstGuid + 1, khadgar.GetPosition());
    LootPlayer late(KeepSession(tower, "Highmaul raid member without Legacy"), tower, firstGuid + 2, khadgar.GetPosition());
    LootPlayer outsider(KeepSession(tower, "Highmaul stranger with Legacy"), tower, firstGuid + 3, khadgar.GetPosition());
    std::array<LootPlayer*, 4> players{&traveler, &member, &late, &outsider};
    for (auto* player : players)
    {
        PrepareHighmaul(*player, index % 2 ? RACE_ORC : RACE_HUMAN);
        player->SetRewardedQuest(Upgrade);
        if (player != &late)
        {
            Accept(*player, khadgar, Legacy);
            Require(player->IsActiveQuest(Legacy), "Missing authentic Khadgar quest acceptance");
        }
    }

    StoneRaidGroup party({&traveler, &member, &late});
    MapInstanced host(Highmaul, 324);
    uint32 const instance = firstGuid * 100 + difficulty;
    InstanceMap raid(Highmaul, 324, instance, difficulty, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(Highmaul, instance, difficulty, 0, {}, 0, true, true);
    Require(save, "Missing isolated Highmaul raid save");
    raid.CreateInstanceData(save);
    RaidVisit visit{raid, tower, khadgar.GetPosition(), players};
    auto& first = index % 2 ? Phemos : Pol;
    auto& second = index % 2 ? Pol : Phemos;

    auto verifyLoot = [&](Creature& boss, Source const& source) {
        for (auto* visitor : {&late, &outsider})
            Require(!ContainsQuestLoot(*visitor, boss, Stone) && !ContainsQuestLoot(*visitor, boss, AbrogatorCluster),
                "A visitor without kill and quest eligibility received an Abrogator item");
        for (auto* player : {&traveler, &member})
        {
            bool const stones = ContainsQuestLoot(*player, boss, Stone);
            bool const cluster = ContainsQuestLoot(*player, boss, AbrogatorCluster);
            if (!fixed)
            {
                Require(!stones && !cluster, "The pre-fix raid unexpectedly produced Abrogator loot");
                continue;
            }
            if (source.Entry == first.Entry)
            {
                Require(!stones && !cluster, "One Twin Ogron death spent the shared raid loot opportunity");
                continue;
            }
            Require(stones != cluster, "Each weekly boss must produce exactly one of the intended drops");
            if (source.Entry == ImperatorMarGok.Entry)
                Require(stones, "Imperator Mar'gok did not drop his guaranteed six stones");
            else if (forceCluster)
                Require(cluster, "The isolated alternate roll did not yield the actual cluster item");

            uint32 const prior = player->GetItemCount(Stone);
            uint32 const received = stones ? Stone : AbrogatorCluster;
            Require(ContainsQuestLoot(*player, boss, received, true, source.Entry == 78714 && player == &traveler),
                "The first raid recipient consumed the independent loot slot or native retry failed");
            if (cluster)
                OpenAbrogatorCluster(*player);
            uint32 const delta = player->GetItemCount(Stone) - prior;
            Require(cluster ? delta == 5 : source.Entry == ImperatorMarGok.Entry ? delta == 6 : delta >= 1 && delta <= 2,
                "The encounter produced an unexpected Abrogator Stone quantity");
        }
    };

    for (auto const* source : {&HighmaulRingLoot::Sources[0], &HighmaulRingLoot::Sources[1], &HighmaulRingLoot::Sources[2],
        &HighmaulRingLoot::Sources[3], &first, &second, &KoRagh, &ImperatorMarGok})
    {
        if (fixed && source->Entry == ImperatorMarGok.Entry)
            for (auto* player : {&traveler, &member})
            {
                // Start close to the threshold, then finish it with the original last boss's real loot.
                Require(player->AddItem(Stone, 119 - player->GetItemCount(Stone)) &&
                    player->GetQuestStatus(Legacy) == QUEST_STATUS_INCOMPLETE, "Could not set up the final native quest collection");
            }
        auto& boss = KillStoneBoss(raid, *source, traveler, players, source->Entry == KoRagh.Entry);
        verifyLoot(boss, *source);
        if (fixed && source->Entry == second.Entry)
            Require(traveler.IsPlayerLootCooldown(Pol.Entry, TYPE_CREATURE, difficulty) &&
                !traveler.IsPlayerLootCooldown(Phemos.Entry, TYPE_CREATURE, difficulty), "The Twins recorded two separate weekly encounter keys");
    }
    visit.Leave();
    if (!fixed)
        return;

    for (auto* player : {&traveler, &member})
    {
        Require(player->GetItemCount(Stone) == 125 && player->GetQuestStatus(Legacy) == QUEST_STATUS_COMPLETE,
            "The real final boss loot did not finish the original 125-stone objective");
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = khadgar.GetGUID();
        reward.QuestID = Legacy;
        player->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player->GetQuestRewardStatus(Legacy) && !player->GetItemCount(Stone), "Khadgar did not consume the 125 Abrogator Stones");
    }

    auto const repeatMode = Difficulties[(index + 1) % Difficulties.size()];
    InstanceMap repeat(Highmaul, 324, instance + 50, repeatMode, &host);
    Require(sInstanceSaveMgr->AddInstanceSave(Highmaul, repeat.GetInstanceId(), repeatMode, 0, {}, 0, true, true), "Missing repeat raid save");
    repeat.CreateInstanceData(sInstanceSaveMgr->GetInstanceSave(repeat.GetInstanceId()));
    RaidVisit revisit{repeat, tower, khadgar.GetPosition(), players};
    Accept(late, khadgar, Legacy);
    Require(late.IsActiveQuest(Legacy), "A qualifying raid member could not accept Legacy after the earlier first kill");
    auto& repeatBoss = KillStoneBoss(repeat, KoRagh, traveler, players, false);
    Require(!ContainsQuestLoot(late, repeatBoss, Stone) && !ContainsQuestLoot(late, repeatBoss, AbrogatorCluster),
        "Re-entering the same encounter in a different difficulty reopened the weekly quest loot");
    std::cout << "PASS Abrogator Stone modes and twin order for difficulty " << unsigned(difficulty)
              << (forceCluster ? " with isolated cluster rolls" : " with production rates") << '\n';
}

WorldSession* StoneAccountSession(Map& map, uint32 account, char const* name)
{
    auto* session = new WorldSession(account, name, {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    return session;
}

void ReadStoneAccountQuests(LootPlayer& player)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_ACCOUNT_QUEST);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&](PreparedQueryResult rows)
    {
        (player.*Access(LoadStoneAccountQuests{}))(std::move(rows));
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "The native account quest lookup did not finish");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void CheckStoneCatchup(Map& tower, Creature& khadgar, bool fixed, bool capacityBaseline)
{
    constexpr uint32 CompletedAccount = 862011, FreshAccount = 862012;
    {
        LootPlayer donor(StoneAccountSession(tower, CompletedAccount, "Highmaul earlier character"), tower, 360096, khadgar.GetPosition());
        PrepareHighmaul(donor, RACE_HUMAN);
        donor.SetRewardedQuest(Upgrade);
        Accept(donor, khadgar, Legacy);
        Require(donor.IsActiveQuest(Legacy) && donor.AddItem(Stone, 125) && donor.GetQuestStatus(Legacy) == QUEST_STATUS_COMPLETE,
            "The prior character must actually complete the collection");
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = khadgar.GetGUID();
        reward.QuestID = Legacy;
        donor.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(donor.GetQuestRewardStatus(Legacy) && !donor.GetItemCount(Stone), "The native reward must consume the stones before persisting account eligibility");
        auto transaction = CharacterDatabase.BeginTransaction();
        donor.SaveGarrisonQuestProgress(transaction);
        CharacterDatabase.CommitTransaction(transaction);
    }

    LootPlayer alt(StoneAccountSession(tower, CompletedAccount, "Highmaul alternate character"), tower, 360097, khadgar.GetPosition());
    LootPlayer first(StoneAccountSession(tower, FreshAccount, "Highmaul first character"), tower, 360098, khadgar.GetPosition());
    LootPlayer late(StoneAccountSession(tower, CompletedAccount, "Highmaul late acceptance"), tower, 360099, khadgar.GetPosition());
    LootPlayer outsider(StoneAccountSession(tower, CompletedAccount, "Highmaul untapped alternate"), tower, 360100, khadgar.GetPosition());
    std::array<LootPlayer*, 4> players{&alt, &first, &late, &outsider};
    for (auto* player : players)
    {
        PrepareHighmaul(*player, RACE_ORC);
        ReadStoneAccountQuests(*player);
        Require(player->HasAccountQuest(Legacy) == (player != &first) && !player->GetQuestRewardStatus(Legacy),
            "The native login query must match the donor's account and keep individual reward status separate");
        player->SetRewardedQuest(Upgrade);
        if (player != &late)
        {
            Accept(*player, khadgar, Legacy);
            Require(player->IsActiveQuest(Legacy), "The qualifying character could not accept Legacy from Khadgar");
        }
    }

    StoneRaidGroup party({&alt, &first, &late});
    MapInstanced host(Highmaul, 324);
    auto openRaid = [](InstanceMap& raid) {
        auto* save = sInstanceSaveMgr->AddInstanceSave(Highmaul, raid.GetInstanceId(), raid.GetDifficultyID(), 0, {}, 0, true, true);
        Require(save, "Missing a private mixed-account Highmaul save");
        raid.CreateInstanceData(save);
    };
    auto noLoot = [](LootPlayer& player, Creature& boss) {
        return !ContainsQuestLoot(player, boss, Stone) && !ContainsQuestLoot(player, boss, AbrogatorCluster);
    };
    uint32 const extra = fixed ? 1 : 0;
    {
        InstanceMap raid(Highmaul, 324, 36009701, DIFFICULTY_NORMAL_RAID, &host);
        openRaid(raid);
        RaidVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto& imperator = KillStoneBoss(raid, ImperatorMarGok, alt, players, true);
        Require(noLoot(late, imperator) && noLoot(outsider, imperator), "The bonus bypassed quest or native tap eligibility");
        Require(ContainsQuestLoot(alt, imperator, Stone, true, true) && ContainsQuestLoot(first, imperator, Stone, true) &&
            alt.GetItemCount(Stone) == 6 + extra && first.GetItemCount(Stone) == 6 && noLoot(alt, imperator) && noLoot(first, imperator),
            "The Imperator's stones must form exactly one claimable personalized stack, including a retry after full bags");

        auto& pol = KillStoneBoss(raid, Pol, alt, players, false);
        Require(noLoot(alt, pol) && noLoot(first, pol), "The first Twin cannot grant a cluster or bonus");
        auto& phemos = KillStoneBoss(raid, Phemos, alt, players, false);
        Require(noLoot(late, phemos) && noLoot(outsider, phemos), "The shared Twin drop or bonus bypassed eligibility");
        Require(ContainsQuestLoot(first, phemos, AbrogatorCluster, true) && ContainsQuestLoot(alt, phemos, AbrogatorCluster, true),
            "Both eligible raiders must separately claim the alternate cluster roll");
        Require(ContainsQuestLoot(alt, phemos, Stone, fixed) == fixed && !ContainsQuestLoot(first, phemos, Stone) &&
            noLoot(alt, phemos) && noLoot(first, phemos), "Only the alternate may claim the one loose bonus stone alongside the cluster");
        if (fixed)
            CheckClusterSpace(alt, capacityBaseline);
        else
            OpenAbrogatorCluster(alt);
        if (capacityBaseline)
            return;
        OpenAbrogatorCluster(first);
        Require(alt.GetItemCount(Stone) == 11 + 2 * extra && first.GetItemCount(Stone) == 11,
            "The twin cluster must still contain five stones for both recipients");
    }

    Accept(late, khadgar, Legacy);
    Require(late.IsActiveQuest(Legacy), "The late raid member could not take the quest after the first kills");
    InstanceMap repeat(Highmaul, 324, 36009702, DIFFICULTY_HEROIC_RAID, &host);
    openRaid(repeat);
    RaidVisit revisit{repeat, tower, khadgar.GetPosition(), players};
    auto& repeatBoss = KillStoneBoss(repeat, ImperatorMarGok, alt, players, false);
    Require(noLoot(alt, repeatBoss) && noLoot(first, repeatBoss) && noLoot(late, repeatBoss),
        "Changing difficulty or accepting after the kill reopened a spent weekly quest roll");
    std::cout << (fixed ? "PASS Highmaul account bonus grants one additional stone per weekly boss, including alongside the native cluster\n" :
        "EXPECTED COUNTERFACTUAL the native account receipt grants no additional stones with the previous LootMgr\n");
}

void CheckAbrogatorStones()
{
    auto const* empire = std::getenv("LEGION_HIGHMAUL_RING_UPDATE");
    auto const* legacy = std::getenv("LEGION_HIGHMAUL_STONE_UPDATE");
    auto const* forced = std::getenv("LEGION_HIGHMAUL_FORCE_CLUSTER");
    bool const fixed = legacy && *legacy;
    bool const forceCluster = forced && *forced;
    Require(empire && *empire, "Missing the released Highmaul quest gates");
    LoadHighmaulRing(empire, true, fixed ? legacy : nullptr, forceCluster);
    for (auto const& [id, quantity] : {std::pair{403u, 3u}, std::pair{404u, 3u}, std::pair{405u, 3u},
        std::pair{406u, 3u}, std::pair{407u, 3u}, std::pair{549u, 10u}, std::pair{550u, 8u},
        std::pair{551u, 15u}, std::pair{552u, 12u}})
    {
        auto const* mission = sGarrMissionStore.LookupEntry(id);
        auto const* reward = sGarrisonMgr.GetMissionRewardByRecID(id);
        Require(mission && reward && reward->RewardItemID == Stone && reward->ItemAmount == quantity,
            "An original Garrison or naval Abrogator mission is missing its native reward");
    }
    (*sWorld).*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing original Zangarra Khadgar");
    Map tower(Talador, 324, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "Zangarra Khadgar did not publish");
    if (auto const* catchup = std::getenv("LEGION_HIGHMAUL_STONE_CATCHUP"); catchup && *catchup)
    {
        Require(fixed && forceCluster, "The focused account probe requires the released loot tables with the alternate cluster roll");
        CheckStoneCatchup(tower, *khadgar, std::string_view(catchup) == "fixed",
            std::getenv("LEGION_HIGHMAUL_CLUSTER_SPACE_BASELINE") != nullptr);
        return;
    }
    for (size_t index = 0; index < (fixed && !forceCluster ? Difficulties.size() : 1); ++index)
        CheckStoneMode(tower, *khadgar, index, fixed, forceCluster);
    if (!fixed)
        std::cout << "EXPECTED COUNTERFACTUAL all original Highmaul bosses lack Abrogator Stone and cluster loot\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAbrogatorStones, false); }
