#define LOST_ISLES_KEYS_COLA_SUPPORT_ONLY
#include "NativeLostIslesKeysAndCola.cpp"
#undef LOST_ISLES_KEYS_COLA_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "MovementPackets.h"
#include "MoveSpline.h"
#include "VehiclePackets.h"

namespace
{
constexpr uint32 Farewell = 14445, UpAndAway = 14244, Town = 14245;
constexpr uint32 Rocket = 36505, RideCredit = 50046, TownCredit = 38024, SlingMenu = 10808;
Position const Landing(945.262f, 2396.82f, 4.5857f);

GameObject& FindObject(Map& map, uint32 entry, ObjectGuid::LowType spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "The original Lost Isles object placement is required");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LostIsles, entry, spawn));
    Require(object && object->IsInWorld(), "The original Lost Isles object must enter the map");
    object->Update(1000);
    return *object;
}

void UseObject(LootPlayer& player, GameObject& source)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = source.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

bool OpenSling(LootPlayer& player, GameObject& source)
{
    VisitMulgore(player, source);
    player.PlayerTalkClass->ClearMenus();
    UseObject(player, source);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == SlingMenu && menu.GetItem(0);
}

void TickRocket(Map& map, LootPlayer& player, ObjectGuid const& ride, uint32 duration)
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

Creature* Launch(Map& map, LootPlayer& player, GameObject& source)
{
    Require(OpenSling(player, source), "The original Rocket Sling must offer its route to the active quest");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = source.GetGUID();
    select.GossipID = SlingMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    TickRocket(map, player, ObjectGuid::Empty, 1500);
    auto* ride = player.GetVehicleCreatureBase();
    std::cout << "POINT Rocket ride=" << bool(ride) << " tracked=" << player.GetSummonList(Rocket)->size()
        << " phase=" << player.GetPhaseMask() << std::endl;
    Require(ride && ride->GetEntry() == Rocket && ride->ToTempSummon() &&
        ride->ToTempSummon()->GetSummonerGUID() == player.GetGUID() && ride->GetVehicleKit() &&
        ride->GetVehicleKit()->GetPassenger(0) == &player, "The original sling spell must board the real launcher in the native rocket");
    return ride;
}

void CheckTown(Map& map, LootPlayer& player, Creature& landingDampwick, GameObject& plunger, Creature& townDampwick)
{
    VisitMulgore(player, plunger);
    UseObject(player, plunger);
    TickRocket(map, player, ObjectGuid::Empty, 1000);
    std::cout << "POINT Plunger before acceptance jump=" << player.HasAura(68935) << " credit=" << player.GetQuestObjectiveData(Town, TownCredit)
        << " splining=" << !player.movespline->Finalized() << std::endl;
    bool const baseline = std::getenv("LEGION_LOST_ISLES_PLUNGER_BASELINE");
    Require(player.HasAura(68935) == baseline && !player.GetQuestObjectiveData(Town, TownCredit),
        "Only the old plunger must trigger the jump before the actual quest");
    VisitMulgore(player, landingDampwick);
    Accept(player, landingDampwick, Town);
    Require(player.GetQuestStatus(Town) == QUEST_STATUS_INCOMPLETE, "Dampwick must offer the original Town-In-A-Box");
    VisitMulgore(player, plunger);
    Require(plunger.InSamePhase(&player), "The original plunger must be reachable in the accepted quest phase");
    UseObject(player, plunger);
    TickRocket(map, player, ObjectGuid::Empty, 1500);
    std::cout << "POINT Plunger credit=" << player.GetQuestObjectiveData(Town, TownCredit)
        << " phase=" << player.GetPhaseMask() << " post-phase=" << townDampwick.InSamePhase(&player) << " aura=" << player.HasAura(68750) << std::endl;
    Require(player.GetQuestStatus(Town) == QUEST_STATUS_COMPLETE, "The actual plunger use must complete its original quest");
    VisitMulgore(player, townDampwick);
    Reward(player, townDampwick, Town);
    Require(player.GetQuestRewardStatus(Town), "The original phased town Dampwick must reward Town-In-A-Box");
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL the plunger starts its jump effect before the quest" << std::endl;
}

void CheckSling()
{
    LoadKeysAndCola(LostIslesFixture::Sling);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& thrall = *Spawn(map, 36188, 190064);
    auto& sassy = *Spawn(map, 36425, 190086);
    auto& landingDampwick = *Spawn(map, 36470, 240739);
    auto& townDampwick = *Spawn(map, 36471, 240801);
    auto& sling = FindObject(map, 196439, 101262);
    auto& plunger = FindObject(map, 201938, 63398);
    LootPlayer player(KeepSession(map, "Lost Isles sling rider"), map, 361410, thrall.GetPosition());
    PrepareQuestVisitor(player);
    for (uint32 id : {14237u, 14240u, 14241u, 14242u, 14326u, 14243u})
        player.SetRewardedQuest(id);
    if (std::getenv("LEGION_LOST_ISLES_PLUNGER_PROBE"))
    {
        player.SetRewardedQuest(Farewell);
        player.SetRewardedQuest(UpAndAway);
        CheckTown(map, player, landingDampwick, plunger, townDampwick);
        return;
    }
    VisitMulgore(player, thrall);
    Accept(player, thrall, Farewell);
    Require(player.GetQuestStatus(Farewell) == QUEST_STATUS_COMPLETE, "Wild Overlook Thrall must open Farewell, For Now");
    VisitMulgore(player, sassy);
    std::cout << "POINT Farewell phase=" << player.GetPhaseMask() << " Sassy=" << sassy.InSamePhase(&player) << std::endl;
    Reward(player, sassy, Farewell);
    Require(player.GetQuestRewardStatus(Farewell), "Sassy at Wild Overlook must reward Farewell");
    Require(!OpenSling(player, sling), "Before Up, Up & Away! the ordinary sling menu must omit its route");
    VisitMulgore(player, sassy);
    Accept(player, sassy, UpAndAway);
    Require(player.GetQuestStatus(UpAndAway) == QUEST_STATUS_INCOMPLETE, "Wild Overlook Sassy must accept the original ride quest");
    auto* ride = Launch(map, player, sling);
    auto const guid = ride->GetGUID();
    bool const interrupted = std::getenv("LEGION_LOST_ISLES_SLING_ABORT");
    if (interrupted)
    {
        Position const launch = ride->GetHomePosition();
        TickRocket(map, player, guid, 5000);
        Require(player.GetDistance(launch) > 5.f, "The original sling must leave its launch before the quest is abandoned");
        Abandon(player, UpAndAway);
        TickRocket(map, player, guid, 1500);
        std::cout << "POINT Sling abandon passenger=" << bool(player.GetVehicle()) << " summoned=" << bool(map.GetCreature(guid))
            << " restored=" << (player.GetUnitBeingMoved() == &player) << std::endl;
        if (std::getenv("LEGION_LOST_ISLES_SLING_BASELINE"))
        {
            Require(player.GetVehicleCreatureBase() == ride && map.GetCreature(guid),
                "The old rocket must retain the driver after abandoning the quest");
            std::cout << "EXPECTED COUNTERFACTUAL abandoning the rocket ride leaves its old driver seated" << std::endl;
            return;
        }
        Require(!player.GetVehicle() && !map.GetCreature(guid) && player.GetUnitBeingMoved() == &player &&
            player.GetDistance(launch) < 3.f, "Abandonment must restore movement at the starting point and remove the old rocket");
        VisitMulgore(player, sassy);
        Accept(player, sassy, UpAndAway);
        auto* retry = Launch(map, player, sling);
        Require(retry && retry->GetGUID() != guid && !player.GetQuestObjectiveData(UpAndAway, RideCredit),
            "The original sling must board a fresh attempt after abandonment");
        auto const retryGuid = retry->GetGUID();
        TickRocket(map, player, retryGuid, 5000);
        // Use the ordinary server eject path to represent losing the seat in flight.
        player.ExitVehicle();
        TickRocket(map, player, retryGuid, 1500);
        Require(!player.GetVehicle() && !map.GetCreature(retryGuid) && player.GetUnitBeingMoved() == &player &&
            player.GetQuestStatus(UpAndAway) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(UpAndAway, RideCredit),
            "An early seat loss must clear the empty rocket without awarding landing credit");
        std::cout << "PASS Rocket Sling abandon, fresh boarding and early seat loss" << std::endl;
        return;
    }
    for (uint32 elapsed = 0; elapsed < 180000 && player.GetVehicle(); elapsed += 100)
    {
        TickRocket(map, player, guid, 100);
        Require(!player.GetVehicle() || !player.GetQuestObjectiveData(UpAndAway, RideCredit),
            "The launch and flight visuals must leave the landing objective open");
    }
    TickRocket(map, player, guid, 2500);
    std::cout << "POINT Sling landing distance=" << player.GetDistance(Landing) << " passenger=" << bool(player.GetVehicle())
        << " restored=" << (player.GetUnitBeingMoved() == &player) << " credit=" << player.GetQuestObjectiveData(UpAndAway, RideCredit)
        << " position=" << player.GetPositionX() << ',' << player.GetPositionY() << ',' << player.GetPositionZ() << std::endl;
    if (std::getenv("LEGION_LOST_ISLES_SLING_BASELINE"))
    {
        Require(!player.GetVehicle() && player.GetUnitBeingMoved() != &player && player.GetQuestStatus(UpAndAway) == QUEST_STATUS_COMPLETE,
            "The old rocket must demonstrate completion without restoring the actual mover");
        std::cout << "EXPECTED COUNTERFACTUAL the native landing credits the ride while the player still lacks control" << std::endl;
        return;
    }
    Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player && player.GetDistance(Landing) < 3 &&
        player.GetQuestStatus(UpAndAway) == QUEST_STATUS_COMPLETE, "The native eighth point must land, restore movement and credit the real ride");
    VisitMulgore(player, landingDampwick);
    Reward(player, landingDampwick, UpAndAway);
    Require(player.GetQuestRewardStatus(UpAndAway), "Dampwick on the opposite shore must reward the flight");
    CheckTown(map, player, landingDampwick, plunger, townDampwick);
    std::cout << "PASS Farewell, original sling launch and landing, and Town-In-A-Box plunger and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSling, false); }
