#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "QueryCallback.h"
#include "SealingFate.h"
#include <thread>

struct LoadSealWeeklyTag
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(LoadSealWeeklyTag);
};
template struct FixtureAccess<LoadSealWeeklyTag, &Player::_LoadWeeklyQuestStatus>;

namespace
{
constexpr uint32 AshranMap = 1116;
constexpr uint32 TemperedSeal = 994;
constexpr uint32 Timewalking = 39020;
constexpr std::array<uint32, 3> Payments{0, 823, 824};
constexpr std::array<std::array<uint32, 3>, 3> Tiers{{
    {36054, 37454, 37455}, {36055, 37452, 37453}, {36056, 37456, 37457}
}};
constexpr std::array<std::array<uint32, 3>, 3> Prices{{
    {500 * GOLD, 1000 * GOLD, 2000 * GOLD}, {500, 1000, 2000}, {1000, 2000, 4000}
}};
constexpr std::array<uint64, 2> Spawns{257334, 257862};
constexpr std::array<uint32, 2> Entries{87391, 88570};

void LoadAshran()
{
    LoadBarrensQuests(
#include "NativeSealingFate.inc"
        , 15);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(257334,257862)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id IN(87391,88570)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id IN(87391,88570)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 "
        "AND SourceEntry IN(13410,36054,36055,36056,36057,36058,37452,37453,37454,37455,37456,37457,37458,37459)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_vendor AS SELECT * FROM legion_world.npc_vendor WHERE entry IN(87391,88570)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "The original Ashran strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sObjectMgr->LoadVendors();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{AshranMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{AshranMap,{}}});
}

Creature& Vendor(Map& map, std::size_t faction)
{
    auto placement = sObjectMgr->GetCreatureData(Spawns[faction]);
    Require(placement && placement->id == Entries[faction] && placement->mapid == AshranMap, "Original Ashran vendor placement missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(AshranMap, placement->id, Spawns[faction]));
    Require(actor && actor->IsAlive(), "The original Ashran vendor did not publish");
    return *actor;
}

WorldSession* VisitorSession(Map& map, uint32 id)
{
    auto session = new WorldSession(id, "Ashran test visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    return session;
}

void Prepare(LootPlayer& player, std::size_t faction)
{
    PrepareVisitor(player, faction ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.SetMoney(4000 * GOLD);
    player.SetCurrency(823, 4000);
    player.SetCurrency(824, 8000);
}

Quest const* Info(uint32 id)
{
    auto quest = sQuestDataStore->GetQuestTemplate(id);
    Require(quest && quest->IsWeekly(), "Missing original weekly quest");
    return quest;
}

uint64 Balance(Player& player, uint32 currency)
{
    return currency ? player.GetCurrency(currency) : player.GetMoney();
}

void SetBalance(Player& player, uint32 currency, uint32 balance)
{
    if (currency)
        player.SetCurrency(currency, balance);
    else
        player.SetMoney(balance);
}

void RequestReward(Player& player, Creature const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverRequestReward packet{WorldPacket(CMSG_QUEST_GIVER_REQUEST_REWARD)};
    packet.QuestID = quest;
    packet.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverRequestReward(packet);
}

void Buy(Player& player, Creature const& giver, std::size_t payment, std::size_t tier)
{
    uint32 const id = Tiers[payment][tier], currency = Payments[payment], cost = Prices[payment][tier];
    auto quest = Info(id);
    auto const seals = player.GetCurrency(SealingFate::Seal);
    Require(giver.hasQuest(id) && giver.hasInvolvedQuest(id), "Missing paid starter or receiver");
    Require(quest->GetObjectives().size() == 1 && uint32(quest->GetObjectives()[0].Amount) == cost &&
        uint32(quest->GetObjectives()[0].ObjectID) == currency &&
        quest->GetObjectives()[0].Type == (currency ? QUEST_OBJECTIVE_CURRENCY : QUEST_OBJECTIVE_MONEY), "Paid objective has the wrong price");
    Require(player.CanSeeStartQuest(quest) && player.CanTakeQuest(quest, false), "The current paid tier is unavailable");
    SetBalance(player, currency, cost - 1);
    Accept(player, giver, id);
    Require(player.IsActiveQuest(id), "The original accept packet failed");
    RequestReward(player, giver, id);
    Reward(player, giver, id);
    Require(!player.IsQuestWeekRewarded(id) && Balance(player, currency) == cost - 1 &&
        player.GetCurrency(SealingFate::Seal) == seals, "An unaffordable purchase changed the player's balance");
    SetBalance(player, currency, cost);
    RequestReward(player, giver, id);
    Require(player.GetQuestStatus(id) == QUEST_STATUS_COMPLETE, "The native reward request did not complete the funded payment");
    Reward(player, giver, id);
    Require(player.IsQuestWeekRewarded(id) && !player.IsActiveQuest(id) && Balance(player, currency) == 0 &&
        player.GetCurrency(SealingFate::Seal) == seals + 1 && !player.GetCurrency(TemperedSeal), "The native reward did not make exactly one purchase");
    Reward(player, giver, id);
    Require(Balance(player, currency) == 0 && player.GetCurrency(SealingFate::Seal) == seals + 1, "Duplicate reward changed the balance");
}

void ReloadWeekly(Player& player, std::array<uint32, 3> const& route)
{
    auto const account = player.GetSession()->GetAccountId();
    auto const guid = player.GetGUIDLow();
    uint64 count = 0;
    for (unsigned attempt = 0; attempt < 75 && count != route.size(); ++attempt)
    {
        auto saved = CharacterDatabase.PQuery("SELECT COUNT(*) FROM character_queststatus_weekly WHERE account=%u AND guid=%llu",
            account, static_cast<unsigned long long>(guid));
        count = saved ? saved->Fetch()[0].GetUInt64() : 0;
        if (count != route.size())
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    Require(count == route.size(), "The reward transactions did not persist the weekly receipts");
    player.ResetWeeklyQuestStatus();
    auto query = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_WEEKLYQUESTSTATUS);
    query->setUInt32(0, account);
    query->setUInt64(1, guid);
    auto load = CharacterDatabase.AsyncQuery(query).WithPreparedCallback([&player](PreparedQueryResult rows)
    {
        Require(bool(rows), "The native weekly login reader did not find the reward rows");
        (player.*Access(LoadSealWeeklyTag{}))(rows);
    });
    bool loaded = false;
    for (unsigned attempt = 0; attempt < 75 && !(loaded = load.InvokeIfReady()); ++attempt)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    Require(loaded && std::all_of(route.begin(), route.end(), [&player](uint32 id) { return player.IsQuestWeekRewarded(id); }),
        "Native login did not restore the weekly receipts");
}

void CheckTierRoute(Map& map, Creature& giver, Creature& foreign, std::size_t faction, std::size_t payment)
{
    uint32 const id = 2777300 + uint32(faction * 10 + payment);
    LootPlayer player(VisitorSession(map, id), map, id, giver.GetPosition());
    Prepare(player, faction);
    if (!payment)
    {
        player.SetLevel(99);
        Accept(player, giver, Tiers[0][0]);
        Require(!player.IsActiveQuest(Tiers[0][0]), "A level-99 character accepted a paid Seal");
        player.SetLevel(100);
        Move(player, foreign.GetPosition());
        Accept(player, foreign, Tiers[0][0]);
        Require(!player.IsActiveQuest(Tiers[0][0]), "Opposing faction vendor offered a paid Seal");
        Move(player, giver.GetPosition());
    }
    auto const& route = Tiers[payment];
    Require(!player.CanTakeQuest(Info(route[1]), false) && !player.CanTakeQuest(Info(route[2]), false), "An upper tier skipped its predecessor");
    for (std::size_t tier = 0; tier < route.size(); ++tier)
        Buy(player, giver, payment, tier);
    ReloadWeekly(player, route);
    auto other = Info(Tiers[(payment + 1) % Tiers.size()][0]);
    Require(!player.CanSeeStartQuest(other) && !player.CanTakeQuest(other, false), "A restart reopened the shared vendor limit");
    player.ResetWeeklyQuestStatus();
    Require(player.CanTakeQuest(Info(route[0]), false) && !player.CanTakeQuest(Info(route[1]), false), "The reset did not restart the price ladder");
}

void CheckLimits(Map& map, Creature& giver, std::size_t faction)
{
    uint32 const id = 2777303 + uint32(faction * 10);
    LootPlayer player(VisitorSession(map, id), map, id, giver.GetPosition());
    Prepare(player, faction);
    player.SetWeeklyQuestStatus(SealingFate::ArmoryTracker);
    player.SetWeeklyQuestStatus(Timewalking);
    player.SetCurrency(SealingFate::Seal, 4); // Includes existing holdings and a separate Timewalking earning.
    Accept(player, giver, Tiers[1][0]);
    Accept(player, giver, Tiers[2][0]);
    RequestReward(player, giver, Tiers[1][0]);
    RequestReward(player, giver, Tiers[2][0]);
    Buy(player, giver, 0, 0);
    SetBalance(player, 0, Prices[0][1]);
    Accept(player, giver, Tiers[0][1]);
    RequestReward(player, giver, Tiers[0][1]);
    player.SetCurrency(SealingFate::Seal, 20);
    Reward(player, giver, Tiers[1][0]);
    Require(player.GetCurrency(823) == 4000 && player.GetCurrency(SealingFate::Seal) == 20 &&
        !player.IsQuestWeekRewarded(Tiers[1][0]), "A full wallet consumed payment for an unreceived Seal");
    player.SetCurrency(SealingFate::Seal, 19);
    Reward(player, giver, Tiers[1][0]);
    Require(player.GetCurrency(823) == 3500 && player.GetCurrency(SealingFate::Seal) == 20 &&
        player.IsQuestWeekRewarded(Tiers[1][0]), "Spending a Seal did not make room for an allowed purchase");
    player.SetCurrency(SealingFate::Seal, 18);
    Reward(player, giver, Tiers[2][0]);
    Reward(player, giver, Tiers[0][1]);
    Require(player.GetCurrency(824) == 8000 && player.GetMoney() == Prices[0][1] && player.GetCurrency(SealingFate::Seal) == 18 &&
        !player.IsQuestWeekRewarded(Tiers[2][0]) && !player.IsQuestWeekRewarded(Tiers[0][1]), "An accepted quest bypassed the shared limit");

    player.ResetWeeklyQuestStatus();
    RequestReward(player, giver, Tiers[0][1]);
    Reward(player, giver, Tiers[0][1]);
    Require(player.GetMoney() == Prices[0][1] && !player.IsQuestWeekRewarded(Tiers[0][1]),
        "A saved upper-tier quest skipped this week's earlier price");
    Buy(player, giver, 0, 0);
    SetBalance(player, 0, Prices[0][1]);
    RequestReward(player, giver, Tiers[0][1]);
    Reward(player, giver, Tiers[0][1]);
    Require(!player.GetMoney() && player.GetCurrency(SealingFate::Seal) == 20 && player.IsQuestWeekRewarded(Tiers[0][1]),
        "A saved upper-tier quest did not recover after the new week's first purchase");

    player.SetMoney(300 * GOLD);
    Require(player.BuyCurrencyFromVendorSlot(giver.GetGUID(), 0, TemperedSeal, 1) &&
        !player.GetMoney() && player.GetCurrency(TemperedSeal) == 1 && player.GetCurrency(SealingFate::Seal) == 20,
        "The original 300-gold Tempered Seal vendor was changed");
}

void CheckAshran()
{
    LoadAshran();
    Map map(AshranMap, 610, 0, DIFFICULTY_NONE);
    std::array<Creature*, 2> vendors{&Vendor(map, 0), &Vendor(map, 1)};
    if (std::getenv("SEALING_FATE_BASELINE"))
    {
        LootPlayer player(VisitorSession(map, 2777309), map, 2777309, vendors[0]->GetPosition());
        Prepare(player, 0);
        Require(!vendors[1]->hasQuest(Tiers[0][0]) && !vendors[0]->hasQuest(Tiers[1][0]) &&
            !vendors[0]->hasQuest(Tiers[2][0]), "The original missing offers did not reproduce");
        Buy(player, *vendors[0], 0, 0);
        Require(!player.CanTakeQuest(Info(Tiers[0][1]), false), "The original weekly prerequisite failure did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL: missing vendor offers and Gold tier 2 remains blocked after a real tier 1 reward\n";
        return;
    }
    for (std::size_t faction : {0, 1})
    {
        auto& giver = *vendors[faction];
        for (auto retired : {36057u, 37458u, 37459u})
            Require(!giver.hasQuest(retired) && !giver.hasInvolvedQuest(retired), "A retired Honor quest was exposed");
        for (std::size_t payment = 0; payment < Payments.size(); ++payment)
            CheckTierRoute(map, giver, *vendors[1 - faction], faction, payment);
        CheckLimits(map, giver, faction);
        std::cout << "PASS faction " << faction << ": nine paid tiers, exact prices, reward replay, login/reset, shared limits and original Tempered Seal vendor\n";
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAshran, false); }
