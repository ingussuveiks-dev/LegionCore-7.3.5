#define LOST_ISLES_KEYS_COLA_SUPPORT_ONLY
#include "NativeLostIslesKeysAndCola.cpp"
#undef LOST_ISLES_KEYS_COLA_SUPPORT_ONLY

#include "MovementPackets.h"
#include "MoveSpline.h"

namespace
{
constexpr uint32 Meet = 14326, Revenge = 14243, Farewell = 14445;
constexpr uint32 Cyclone = 36178, Sailor = 36176, Lightning = 68445;

void TickCyclone(Map& map, LootPlayer& player, ObjectGuid const& ride, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        Advance(player, 100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        if (auto* creature = map.GetCreature(ride))
            creature->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

uint32 Destination(Creature const& cyclone, ScriptPointVector const& points)
{
    if (cyclone.movespline->Finalized())
        return 0;
    auto const destination = cyclone.movespline->FinalDestination();
    for (auto const& point : points)
        if (std::abs(destination.x - point.fX) < 0.1f &&
            std::abs(destination.y - point.fY) < 0.1f && std::abs(destination.z - point.fZ) < 0.1f)
            return point.uiPointId;
    return 0;
}

void CheckCyclone()
{
    LoadKeysAndCola(LostIslesFixture::UpperDeck);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& below = *Spawn(map, 36145, 190106);
    auto& upper = *Spawn(map, 36161, 190107);
    auto& landing = *Spawn(map, 36188, 190064);
    LootPlayer player(KeepSession(map, "Lost Isles cyclone rider"), map, 361410, below.GetPosition());
    PrepareQuestVisitor(player);
    for (uint32 quest : {14237u, ToTheCliffs, GetToTheGyrochoppa, PreciousCargo})
        player.SetRewardedQuest(quest);
    VisitMulgore(player, below);
    Require(below.InSamePhase(&player) && !upper.InSamePhase(&player), "Before Meet Me Up Top only the below-deck Thrall must share the player's phase");
    Accept(player, below, Meet);
    TickCyclone(map, player, ObjectGuid::Empty, 1500);
    VisitMulgore(player, upper);
    std::cout << "POINT Deck status=" << unsigned(player.GetQuestStatus(Meet)) << " phase=" << player.GetPhaseMask()
        << " aura=" << player.HasAura(68421) << " upper=" << upper.InSamePhase(&player)
        << " narrator=" << player.GetSummonList(36622)->size() << std::endl;
    Require(player.HasAura(68421) && upper.InSamePhase(&player) && !below.InSamePhase(&player) &&
        player.GetSummonList(36622)->size() == 1, "Meet Me Up Top must summon Thrall's narrator and reveal the upper-deck questgiver");
    Reward(player, upper, Meet);
    Require(player.GetQuestRewardStatus(Meet), "The real upper-deck Thrall must reward Meet Me Up Top");
    Accept(player, upper, Revenge);
    TickCyclone(map, player, ObjectGuid::Empty, 1500);
    auto* ride = player.GetVehicleCreatureBase();
    Require(ride && ride->GetEntry() == Cyclone && ride->ToTempSummon() &&
        ride->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "Warchief's Revenge acceptance must board the original cyclone");
    auto const rideGuid = ride->GetGUID();
    auto const& points = sScriptSystemMgr->GetPointMoveList(Cyclone);
    Require(points.size() == 34 && ride->HasSpell(Lightning), "The original route and vehicle ability must load");
    Require(player.GetUnitBeingMoved() == ride && ride->GetVehicleKit() &&
        ride->GetVehicleKit()->GetPassenger(0) == &player, "The original driver must control the cyclone from seat zero");
    bool const baseline = std::getenv("LEGION_LOST_ISLES_CYCLONE_BASELINE");
    if (std::getenv("LEGION_LOST_ISLES_CYCLONE_ABORT_PROBE"))
    {
        Position const launch = ride->GetHomePosition();
        TickCyclone(map, player, rideGuid, 5000);
        Require(player.GetDistance(launch) > 5.f, "The driver must actually leave the launch position before abandonment");
        Abandon(player, Revenge);
        TickCyclone(map, player, rideGuid, 2000);
        if (baseline)
        {
            Require(player.GetVehicleCreatureBase() == ride && map.GetCreature(rideGuid) && player.GetUnitBeingMoved() == ride,
                "The old canceled attempt must still keep the player in the cyclone");
            std::cout << "EXPECTED COUNTERFACTUAL abandoning in flight retains the old cyclone and its controls" << std::endl;
            return;
        }
        Require(!player.GetVehicle() && !map.GetCreature(rideGuid) && player.GetUnitBeingMoved() == &player &&
            player.GetDistance(launch) < 3.f && !player.GetQuestObjectiveData(Revenge, Sailor),
            "Abandonment must restore the driver at the original launch without retaining the cyclone or credit");
        VisitMulgore(player, upper);
        Accept(player, upper, Revenge);
        TickCyclone(map, player, ObjectGuid::Empty, 1500);
        auto* retry = player.GetVehicleCreatureBase();
        Require(retry && retry->GetEntry() == Cyclone && retry->GetGUID() != rideGuid &&
            player.GetQuestStatus(Revenge) == QUEST_STATUS_INCOMPLETE &&
            player.GetQuestObjectiveData(Revenge, Sailor) == 0,
            "Reaccepting from the original deck Thrall must board a fresh, empty attempt");
        ObjectGuid const retryGuid = retry->GetGUID();
        Abandon(player, Revenge);
        TickCyclone(map, player, retryGuid, 1000);
        Require(!player.GetVehicle() && !map.GetCreature(retryGuid), "The second test attempt must clean up through the same cancellation");
        std::cout << "PASS abandonment restores the real launch point and reacceptance boards a fresh cyclone" << std::endl;
        return;
    }

    uint32 previous = 0, firstAfterLoop = 0;
    for (uint32 elapsed = 0; elapsed < 180000 && !firstAfterLoop; elapsed += 100)
    {
        TickCyclone(map, player, rideGuid, 100);
        Require(player.GetVehicleCreatureBase() == ride, "Incomplete revenge must leave the rider on the original cyclone");
        uint32 const point = Destination(*ride, points);
        if (point && point != previous)
        {
            if (previous == 25)
                firstAfterLoop = point;
            previous = point;
        }
    }
    Require(firstAfterLoop, "The original cyclone must complete a patrol loop");

    auto const sailors = WorldDatabase.Query("SELECT guid FROM creature WHERE map=648 AND areaId=4784 AND id=36176 ORDER BY guid");
    Require(sailors && sailors->GetRowCount() >= 50, "At least fifty original sailors must be available to the route");
    std::vector<Creature*> targets;
    do
    {
        auto* sailor = Spawn(map, Sailor, sailors->Fetch()[0].GetUInt64());
        Require(sailor->InSamePhase(ride), "Each sailor must share the actual cyclone's active phase");
        targets.push_back(sailor);
    } while (sailors->NextRow());

    auto const* lightning = sSpellMgr->GetSpellInfo(Lightning);
    Require(lightning && lightning->GetRecoveryTime() == 1500, "The original vehicle ability must retain its cooldown");
    uint32 casts = 0;
    for (uint32 elapsed = 0; elapsed < 300000 && player.IsActiveQuest(Revenge); elapsed += 100)
    {
        Require(player.GetVehicleCreatureBase() == ride && player.GetUnitBeingMoved() == ride,
            "The original driver must retain the vehicle spell while the patrol is incomplete");
        Creature const* target = nullptr;
        float distance = lightning->GetMaxRange(false);
        for (auto* sailor : targets)
            if (sailor->IsAlive() && sailor->GetDistance(ride) < distance && ride->IsWithinLOSInMap(sailor))
            {
                target = sailor;
                distance = sailor->GetDistance(ride);
            }
        if (target)
        {
            WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
            packet.Cast.SpellID = Lightning;
            packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(LostIsles, Lightning, ++casts, SPELL_CAST_TYPE_NORMAL);
            packet.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
            packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target->GetPosition()};
            player.GetSession()->HandleCastSpellOpcode(packet);
        }
        TickCyclone(map, player, rideGuid, 100);
        if (player.GetQuestStatus(Revenge) == QUEST_STATUS_COMPLETE)
            break;
        if (target)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(lightning->GetRecoveryTime() + 50));
            GameTime::UpdateGameTimers();
        }
    }
    auto const deaths = std::count_if(targets.begin(), targets.end(), [](auto* sailor) { return !sailor->IsAlive(); });
    std::cout << "POINT Cyclone casts=" << casts << " deaths=" << deaths << " credit=" << player.GetQuestObjectiveData(Revenge, Sailor) << std::endl;
    Require(casts > 0 && deaths >= 50 && player.GetQuestStatus(Revenge) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(Revenge, Sailor) == 50, "The original vehicle spell must kill actual sailors and credit their rider through the fiftieth objective");

    uint32 firstExit = 0;
    for (uint32 elapsed = 0; elapsed < 180000 && player.GetVehicle(); elapsed += 100)
    {
        TickCyclone(map, player, rideGuid, 100);
        if (auto* cyclone = map.GetCreature(rideGuid))
        {
            uint32 const point = Destination(*cyclone, points);
            if (point && point != previous)
            {
                if (!firstExit && point >= 26)
                    firstExit = point;
                previous = point;
            }
        }
    }
    std::cout << "POINT Cyclone patrol restart=" << firstAfterLoop << " extraction start=" << firstExit << std::endl;
    Require(firstAfterLoop == (baseline ? 6u : 4u) && firstExit == (baseline ? 28u : 26u),
        "The looping and extraction paths must take the expected actual spline destinations");
    Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player && player.IsWithinDistInMap(&landing, 15.f),
        "The actual exit spline must land and restore control beside Thrall at the Wild Overlook");
    VisitMulgore(player, landing);
    Reward(player, landing, Revenge);
    Require(player.GetQuestRewardStatus(Revenge), "Wild Overlook Thrall must reward Warchief's Revenge");
    Accept(player, landing, Farewell);
    Require(player.IsActiveQuest(Farewell), "The original Wild Overlook Thrall must offer Farewell, For Now");
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL the native patrol skips points 4 and 5 and the return skips points 26 and 27" << std::endl;
    else
        std::cout << "PASS original deck handoff, cyclone patrol, fifty deaths, completed extraction and Farewell offer" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCyclone, false); }
