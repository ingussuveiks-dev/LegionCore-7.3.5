#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "TaxiPackets.h"
#include "TaxiPathGraph.h"

namespace
{
constexpr uint32 Bundle = 6361, Ride = 6362, LeatherGoods = 6363, ReturnToVarg = 6364;
constexpr uint32 Hides = 16282, Goods = 16283;
constexpr uint32 BloodhoofVillage = 402, ThunderBluffNode = 22;

void LoadHidesRoute()
{
    std::string const quests = "(6361,6362,6363,6364,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(93445,93443,93363,94317)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(6361,6362,6363,6364))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(2940,2956)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    sTaxiPathGraph.Initialize();
}

void Receive(LootPlayer& player, Creature& giver, uint32 quest, uint32 item)
{
    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(item) == 1,
        "The original provider must issue exactly one real delivery item");
}

void Deliver(LootPlayer& player, Creature& receiver, uint32 quest, uint32 item)
{
    VisitMulgore(player, receiver);
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.GetItemCount(item), "The original receiver must accept and consume the delivery item");
}

void FlyWithDelivery(LootPlayer& player, Creature& vendor, uint32 origin, uint32 destination, uint32 expectedPath)
{
    VisitMulgore(player, vendor);
    auto const initialMoney = player.GetMoney();
    uint32 path = 0, cost = 0;
    sObjectMgr->GetTaxiPath(origin, destination, path, cost);
    Require(path == expectedPath && !cost, "Both original local taxi paths must use their native route and fare");
    WorldPackets::Taxi::ActivateTaxi flight{WorldPacket(CMSG_ACTIVATE_TAXI)};
    flight.Vendor = vendor.GetGUID();
    flight.Node = destination;
    player.GetSession()->HandleActivateTaxi(flight);
    if (!player.isInFlight() || player.m_taxi.GetTaxiSource() != origin || player.m_taxi.GetTaxiDestination() != destination)
    {
        auto const closest = sObjectMgr->GetNearestTaxiNode(vendor.GetPositionX(), vendor.GetPositionY(), vendor.GetPositionZ(), vendor.GetMap()->GetParentMap(), &player);
        std::vector<uint32> nodes;
        if (auto* from = sTaxiNodesStore.LookupEntry(closest))
            if (auto* to = sTaxiNodesStore.LookupEntry(destination))
                sTaxiPathGraph.GetCompleteNodeRoute(from, to, &player, nodes);
        std::cout << "POINT taxi vendor=" << vendor.GetEntry() << " interact=" << bool(player.GetNPCIfCanInteractWith(vendor.GetGUID(), UNIT_NPC_FLAG_FLIGHTMASTER))
                  << " closest=" << closest << " requested=" << destination << " route nodes=" << nodes.size()
                  << " started=" << player.isInFlight() << " source=" << player.m_taxi.GetTaxiSource()
                  << " destination=" << player.m_taxi.GetTaxiDestination() << " money=" << player.GetMoney() << std::endl;
    }
    Require(player.isInFlight() && player.m_taxi.GetTaxiSource() == origin && player.m_taxi.GetTaxiDestination() == destination && player.GetMoney() == initialMoney,
        "The original flight master must start the native taxi leg with its original fare");
    for (uint32 step = 0; step < 600 && player.isInFlight(); ++step)
        player.Unit::Update(1000);
    auto const* arrival = sTaxiNodesStore.LookupEntry(destination);
    Require(arrival && !player.isInFlight() && player.m_taxi.empty()
        && !player.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL | UNIT_FLAG_TAXI_FLIGHT)
        && player.IsWithinDist3d(arrival->Pos.X, arrival->Pos.Y, arrival->Pos.Z, 15.f),
        "The taxi must land at the original native destination");
}

void CheckHidesRoute()
{
    LoadHidesRoute();
    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* varg = Spawn(map, 3079, 93445);
    auto* tak = Spawn(map, 40809, 93443);
    auto* ahanu = Spawn(map, 8359, 93363);
    auto* tal = Spawn(map, 2995, 94317);
    LootPlayer player(KeepSession(map, "Mulgore flight deliveries"), map, 361410, varg->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetMoney(1000);
    player.InitTaxiNodesForLevel();
    Require(player.m_taxi.IsTaximaskNodeKnown(BloodhoofVillage) && player.m_taxi.IsTaximaskNodeKnown(ThunderBluffNode),
        "The native beginning Tauren must know both original local taxi nodes");

    VisitMulgore(player, *tak);
    Accept(player, *tak, Ride);
    Require(!player.IsActiveQuest(Ride), "Tak must wait for Varg's real delivery");
    Receive(player, *varg, Bundle, Hides);
    Deliver(player, *tak, Bundle, Hides);
    Receive(player, *tak, Ride, Hides);
    Abandon(player, Ride);
    Require(!player.GetItemCount(Hides), "Abandoning the second leg must take back the supplied hides");
    Receive(player, *tak, Ride, Hides);
    FlyWithDelivery(player, *tak, BloodhoofVillage, ThunderBluffNode, 1957);
    Deliver(player, *ahanu, Ride, Hides);
    Receive(player, *ahanu, LeatherGoods, Goods);
    Deliver(player, *tal, LeatherGoods, Goods);
    Receive(player, *tal, ReturnToVarg, Goods);
    Abandon(player, ReturnToVarg);
    Require(!player.GetItemCount(Goods), "Abandoning the return must take back the supplied leather goods");
    Receive(player, *tal, ReturnToVarg, Goods);
    FlyWithDelivery(player, *tal, ThunderBluffNode, BloodhoofVillage, 2085);
    Deliver(player, *varg, ReturnToVarg, Goods);
    std::cout << "PASS all four Mulgore flight deliveries, both native taxi legs, abandonment and rewards" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHidesRoute, false); }
