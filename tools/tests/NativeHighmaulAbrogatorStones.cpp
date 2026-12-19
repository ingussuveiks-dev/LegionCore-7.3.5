#define main RetainedHighmaulEmpireMain
#include "NativeHighmaulRingLoot.cpp"
#undef main
#include "HighmaulRingLoot.h"
#include "SpellPackets.h"

namespace
{
using HighmaulRingLoot::AbrogatorCluster;
using HighmaulRingLoot::ImperatorMarGok;
using HighmaulRingLoot::KoRagh;
using HighmaulRingLoot::Phemos;
using HighmaulRingLoot::Pol;
using HighmaulRingLoot::Source;

void OpenAbrogatorCluster(LootPlayer& player)
{
    auto* cluster = player.GetItemByEntry(AbrogatorCluster);
    Require(cluster, "The genuine Highmaul cluster did not reach inventory");
    uint32 const before = player.GetItemCount(Stone);
    uint32 const clusters = player.GetItemCount(AbrogatorCluster);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = cluster->GetGUID();
    use.bagIndex = cluster->GetBagSlot();
    use.slot = cluster->GetSlot();
    use.Cast.SpellID = 170648;
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 3000);
    Require(player.GetItemCount(Stone) == before + 5 && player.GetItemCount(AbrogatorCluster) == clusters - 1,
        "Native item use did not exchange one Abrogator Cluster for exactly five stones");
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

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(firstGuid, 0);
    sGroupMgr->AddGroup(&party);
    party.ConvertToRaid(false);
    party.SetLootMethod(PERSONAL_LOOT);
    struct Detach
    {
        Group& Party;
        std::array<LootPlayer*, 3> Members;
        ~Detach()
        {
            for (auto* player : Members)
                player->SetGroup(nullptr, 0);
            sGroupMgr->RemoveGroup(&Party);
        }
    } detach{party, {&traveler, &member, &late}};
    for (auto* player : detach.Members)
    {
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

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
    for (size_t index = 0; index < (fixed && !forceCluster ? Difficulties.size() : 1); ++index)
        CheckStoneMode(tower, *khadgar, index, fixed, forceCluster);
    if (!fixed)
        std::cout << "EXPECTED COUNTERFACTUAL all original Highmaul bosses lack Abrogator Stone and cluster loot\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAbrogatorStones, false); }
