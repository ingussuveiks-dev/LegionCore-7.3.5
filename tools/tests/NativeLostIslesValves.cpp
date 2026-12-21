#define LOST_ISLES_LUMBER_YARD_SUPPORT_ONLY
#include "NativeLostIslesLumberYardLoot.cpp"
#undef LOST_ISLES_LUMBER_YARD_SUPPORT_ONLY
#include "TemporarySummon.h"
#include "Vehicle.h"

struct SlavePitsScriptTick
{
    using Type = void (Map::*)();
    friend Type Access(SlavePitsScriptTick);
};
template struct FixtureAccess<SlavePitsScriptTick, &Map::ScriptsProcess>;

namespace
{
constexpr uint32 ShredderShutdown = 25200, ReleaseTheValves = 25204, GoodbyeSweetOil = 25207;
constexpr uint32 SteamwheedleShark = 39354;
constexpr uint32 BigRedButton = 205061, PlatformCredit = 39393, ExplosionController = 39383, SlavePits = 25213;
constexpr uint32 Footbomb = 47956;
constexpr uint32 PlatformFire = 202614, FireDetection = 73893;
constexpr uint32 SharkSpawns[] = {242690, 242691, 242697, 242698, 242699, 242702, 242703, 242706};
constexpr SparePartCrate Valves[] = {{202609, 101812}, {202610, 101816}, {202611, 101814}, {202612, 101815}};

void OpenValve(LootPlayer& player, GameObject& valve)
{
    VisitMulgore(player, valve);
    valve.Update(10000);
    Require(valve.InSamePhase(&player) && valve.GetGOInfo()->GetLockId() == 1690 &&
        valve.GetGOInfo()->goober.spell == 73838, "The original valve must retain its phase, lock and steam spell");
    Require(valve.getLootState() == GO_READY && player.CastSpell(&valve, 3365, false) == SPELL_CAST_OK,
        "The native open spell must accept the original valve lock");
    Advance(player, 5000);
}

void ApproachButton(LootPlayer& player, GameObject& button, bool visuals)
{
    VisitMulgore(player, button);
    if (!visuals || button.IsWithinLOSInMap(&player))
        return;

    // The panel surrounds the red button on some sides.
    for (float distance : {1.f, 2.f, 3.f})
        for (uint32 step = 1; step <= 8; ++step)
        {
            Move(player, button.GetNearPosition(distance, step * float(M_PI) / 4.f));
            if (button.IsWithinDistInMap(&player, button.GetInteractionDistance()) && button.IsWithinLOSInMap(&player))
                return;
        }
    Require(false, "The original button must have a reachable side in the extracted platform geometry");
}

void CheckValves()
{
    LoadLumberYardLoot(true);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& greely = *Spawn(map, 38124, 242693);
    auto& coach = *Spawn(map, 38738, 242692);
    auto& firstValve = FindLostIslesObject(map, Valves[0].Entry, Valves[0].Spawn);
    auto& panel = FindLostIslesObject(map, 202613, 101807);
    auto& button = FindLostIslesObject(map, BigRedButton, 101806);
    auto& fire = FindLostIslesObject(map, PlatformFire, 101817);
    LootPlayer player(KeepSession(map, "Lost Isles oil platform"), map, 361410, greely.GetPosition());
    PrepareGoblin(player);
    player.SetRewardedQuest(25184);
    bool const visuals = std::getenv("LEGION_LOST_ISLES_OIL_VISUALS") != nullptr;

    if (visuals)
    {
        ApproachButton(player, button, visuals);
        Require(button.InSamePhase(&player) && fire.InSamePhase(&player) && !player.canSeeOrDetect(&fire),
            "The original platform fire must be hidden before the spark sequence");
        WorldPackets::GameObject::GameObjectUse early{WorldPacket(CMSG_GAME_OBJ_USE)};
        early.Guid = button.GetGUID();
        player.GetSession()->HandleGameObjectUse(early);
        Advance(player, 1500);
        Require(!player.HasAura(FireDetection) && player.GetSummonList(ExplosionController)->empty(),
            "An early button click must leave the platform unlit");
    }

    VisitMulgore(player, firstValve);
    Require(!firstValve.ActivateToQuest(&player), "A player without the valve quest must have no quest interaction");
    OpenValve(player, firstValve);
    if (std::getenv("LEGION_LOST_ISLES_VALVES_BASELINE"))
    {
        Require(firstValve.getLootState() == GO_ACTIVATED, "The original valve must demonstrate the missing active quest gate");
        std::cout << "EXPECTED COUNTERFACTUAL The original valve opens without Release the Valves" << std::endl;
        return;
    }
    Require(firstValve.getLootState() == GO_READY && firstValve.GetGoState() == GO_STATE_READY,
        "The valve must remain closed before the quest is accepted");

    VisitMulgore(player, greely);
    Accept(player, greely, ShredderShutdown);
    VisitMulgore(player, coach);
    Accept(player, coach, FootbombUniform);
    Require(player.IsActiveQuest(ShredderShutdown) && player.IsActiveQuest(FootbombUniform),
        "The two original questgivers must offer the parallel Lumber Yard quests after the cart");

    // Keep loot eligibility and remove randomness from the eight-spawn regression.
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 40.f);
    LumberYardPet pet(player, map);
    for (uint32 i = 0; i < std::size(SharkSpawns); ++i)
    {
        LootMaterial(player, map, {SteamwheedleShark, SharkSpawns[i], SparePart, 1}, i + 1, i % 2 ? &pet : nullptr);
        Require(player.GetQuestObjectiveData(ShredderShutdown, SteamwheedleShark) == int32(i + 1),
            "Each original shark must credit the player, including the pet's final blow");
    }
    Require(player.GetQuestStatus(ShredderShutdown) == QUEST_STATUS_COMPLETE &&
        player.GetQuestStatus(FootbombUniform) == QUEST_STATUS_COMPLETE,
        "The real shark kills and looted parts must complete both prerequisite objectives");
    VisitMulgore(player, greely);
    Reward(player, greely, ShredderShutdown);
    Accept(player, greely, ReleaseTheValves);
    Require(player.GetQuestRewardStatus(ShredderShutdown) && !player.IsActiveQuest(ReleaseTheValves),
        "The first prerequisite turn-in alone must leave Release the Valves unavailable");
    VisitMulgore(player, coach);
    Reward(player, coach, FootbombUniform);
    Require(player.GetQuestRewardStatus(FootbombUniform) && !player.GetItemCount(SparePart),
        "The original Coach must accept the eight spare parts collected from the sharks");
    VisitMulgore(player, greely);
    Accept(player, greely, ReleaseTheValves);
    Require(player.IsActiveQuest(ReleaseTheValves), "Greely must offer Release the Valves after both turn-ins");
    std::cout << "PASS Eight genuine shark kills and spare parts with player and pet, both original turn-ins, valve acceptance" << std::endl;

    VisitMulgore(player, panel);
    Reward(player, panel, ReleaseTheValves);
    Accept(player, panel, GoodbyeSweetOil);
    Require(!player.GetQuestRewardStatus(ReleaseTheValves) && !player.IsActiveQuest(GoodbyeSweetOil),
        "The control panel must gate the reward and next offer on all four valves");

    for (uint32 i = 0; i < std::size(Valves); ++i)
    {
        auto& valve = FindLostIslesObject(map, Valves[i].Entry, Valves[i].Spawn);
        VisitMulgore(player, valve);
        Require(valve.ActivateToQuest(&player), "The matching active quest must enable valve interaction");
        OpenValve(player, valve);
        Require(valve.getLootState() == GO_ACTIVATED && valve.GetGoState() == GO_STATE_ACTIVE,
            "The original valve must activate through the native open spell");
        for (uint32 other = 0; other < std::size(Valves); ++other)
            Require(player.GetQuestObjectiveData(ReleaseTheValves, Valves[other].Entry) == (other <= i ? 1 : 0),
                "Each real valve must credit only its own objective once");
        if (i == 0)
        {
            WorldPackets::GameObject::GameObjectUse repeat{WorldPacket(CMSG_GAME_OBJ_USE)};
            repeat.Guid = valve.GetGUID();
            player.GetSession()->HandleGameObjectUse(repeat);
            Require(player.GetQuestObjectiveData(ReleaseTheValves, Valves[i].Entry) == 1,
                "Repeated use of the first valve must preserve its single credit");
        }
    }

    Require(player.GetQuestStatus(ReleaseTheValves) == QUEST_STATUS_COMPLETE, "The fourth valve must complete the original quest");
    VisitMulgore(player, panel);
    Reward(player, panel, ReleaseTheValves);
    Accept(player, panel, GoodbyeSweetOil);
    Require(player.GetQuestRewardStatus(ReleaseTheValves) && player.GetQuestStatus(GoodbyeSweetOil) == QUEST_STATUS_INCOMPLETE,
        "The original control panel must accept the valve turn-in and offer the distinct platform quest");
    std::cout << "PASS Four native valve locks, matching quest activation, one credit each, real panel turn-in and next offer" << std::endl;

    auto& visualButton = FindLostIslesObject(map, 205065, 101788);
    ApproachButton(player, button, visuals);
    Require(button.InSamePhase(&player) && !visualButton.InSamePhase(&player) && button.GetGOInfo()->spellCaster.spell == 73892,
        "The original actionable red button must be distinct from its early visual copy");
    WorldPackets::GameObject::GameObjectUse press{WorldPacket(CMSG_GAME_OBJ_USE)};
    press.Guid = button.GetGUID();
    if (visuals)
    {
        player.GetSession()->HandleGameObjectUse(press);
        Abandon(player, GoodbyeSweetOil);
        Advance(player, 1500);
        Require(!player.HasAura(FireDetection) && player.GetSummonList(ExplosionController)->empty(),
            "Abandoning before the native credit arrives must cancel the pending presentation");
        VisitMulgore(player, panel);
        Accept(player, panel, GoodbyeSweetOil);
        Require(player.GetQuestStatus(GoodbyeSweetOil) == QUEST_STATUS_INCOMPLETE,
            "A new visit to the panel must allow a fresh attempt");
        ApproachButton(player, button, visuals);
    }
    player.GetSession()->HandleGameObjectUse(press);
    Advance(player, 5000);
    std::list<Creature*> controllers;
    player.GetCreatureListWithEntryInGrid(controllers, ExplosionController, 45.f);
    std::cout << "POINT Original button result: phase=" << player.GetPhaseMask()
        << " status=" << player.GetQuestStatus(GoodbyeSweetOil) << " credit=" << player.GetQuestObjectiveData(GoodbyeSweetOil, PlatformCredit)
        << " controllers=" << controllers.size() << std::endl;
    Require(player.GetQuestStatus(GoodbyeSweetOil) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(GoodbyeSweetOil, PlatformCredit) == 1, "The original button must credit the platform objective");
    if (visuals)
    {
        Require(controllers.size() == 1 && player.HasAura(FireDetection) && player.canSeeOrDetect(&fire),
            "The credited player must see the real platform fire and a single controller");
        Require(player.GetAura(FireDetection)->GetMaxDuration() == 30000, "Platform fire detection must have a finite lifetime");
        auto* controller = controllers.front()->ToTempSummon();
        Require(controller && controller->GetSummonerGUID() == player.GetGUID() && controller->HasQuestObjectScope() &&
            controller->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 73888,
            "The original controller must belong to this player and accepted quest");
        LootPlayer visitor(KeepSession(map, "Lost Isles platform visitor"), map, 361411, button.GetPosition());
        PrepareGoblin(visitor);
        visitor.SetRewardedQuest(25184);
        VisitMulgore(visitor, button);
        Require(fire.InSamePhase(&visitor) && !visitor.HasAura(FireDetection) &&
            !visitor.canSeeOrDetect(&fire) && !visitor.canSeeOrDetect(controller),
            "An unrelated visitor in the same phase must see neither the controller nor the original fire");
    }
    else
    {
        Require(controllers.empty() && !player.HasAura(FireDetection),
            "The original route must demonstrate missing presentation with valid credit");
        std::cout << "EXPECTED COUNTERFACTUAL The original button credits the platform without its presentation" << std::endl;
    }
    player.GetSession()->HandleGameObjectUse(press);
    Advance(player, 5000);
    Require(player.GetQuestObjectiveData(GoodbyeSweetOil, PlatformCredit) == 1, "Repeating the button must preserve its single objective credit");
    if (visuals)
    {
        std::list<Creature*> repeated;
        player.GetCreatureListWithEntryInGrid(repeated, ExplosionController, 45.f);
        Require(repeated.size() == 1, "A repeated click must preserve a single controller");
        auto const guid = repeated.front()->GetGUID();
        for (uint32 i = 0; i < 105; ++i)
        {
            auto* controller = map.GetCreature(guid);
            if (!controller)
                break;
            controller->Update(100);
            map.RemoveAllObjectsInRemoveList();
        }
        Require(!map.GetCreature(guid), "The controller must expire within its native ten-second duration");
    }
    VisitMulgore(player, greely);
    Reward(player, greely, GoodbyeSweetOil);
    Require(player.GetQuestRewardStatus(GoodbyeSweetOil), "Greely must accept the completed platform quest");
    if (visuals)
    {
        Require(fire.IsNeverVisible(&player), "Rewarding the quest must stop exposing the platform fire");
        std::cout << "PASS Scoped platform fire, original one-time credit, private controller, native controller expiry and reward cleanup" << std::endl;
    }
    VisitMulgore(player, greely);
    if (!player.IsActiveQuest(SlavePits))
        Accept(player, greely, SlavePits);
    Require(player.IsActiveQuest(SlavePits), "Greely must lead a qualified player to The Slave Pits");
    auto& sassy = *Spawn(map, 38387, 242898);
    (map.*Access(SlavePitsScriptTick{}))();
    Advance(player, 1500);
    auto* uniform = player.GetVehicleBase() ? player.GetVehicleBase()->ToTempSummon() : nullptr;
    Require(uniform && uniform->GetEntry() == Footbomb && uniform->GetSummonerGUID() == player.GetGUID() &&
        uniform->GetVehicleKit()->GetPassenger(0) == &player, "The original acceptance must summon and board the Footbomb Uniform");
    ObjectGuid const uniformGuid = uniform->GetGUID();
    auto const& route = sScriptSystemMgr->GetPointMoveList(Footbomb);
    Require(route.size() == 12 && route.back().uiPointId == 12, "The original Footbomb route must retain its twelve waypoints");
    for (auto const& step : route)
        map.LoadGrid(step.fX, step.fY);
    for (uint32 elapsed = 0; elapsed < 180000 && player.GetVehicleBase(); elapsed += 100)
    {
        player.Unit::Update(100);
        auto* currentUniform = map.GetCreature(uniformGuid);
        Require(currentUniform != nullptr, "The player's original Footbomb Uniform must remain present through its route");
        currentUniform->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
    if (player.IsBeingTeleportedNear())
    {
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = player.GetGUID();
        player.GetSession()->HandleMoveTeleportAck(ack);
    }
    auto const& final = route.back();
    Require(!player.GetVehicleBase() && !player.IsBeingTeleported() && player.GetUnitBeingMoved() == &player &&
        player.GetExactDist(final.fX, final.fY, final.fZ) < 5.f && player.InSamePhase(&sassy),
        "The native escort must end at the final waypoint in Sassy's phase and return movement to the player");
    Move(player, sassy.GetNearPosition(1.0f, 0.f));
    Reward(player, sassy, SlavePits);
    Require(player.GetQuestRewardStatus(SlavePits), "The original Slave Pits Sassy must accept the handoff");
    std::cout << "PASS Native red button credit, Greely's reward and The Slave Pits handoff to Sassy" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckValves, false); }
