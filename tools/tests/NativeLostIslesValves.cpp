#define LOST_ISLES_LUMBER_YARD_SUPPORT_ONLY
#include "NativeLostIslesLumberYardLoot.cpp"
#undef LOST_ISLES_LUMBER_YARD_SUPPORT_ONLY

namespace
{
constexpr uint32 ShredderShutdown = 25200, ReleaseTheValves = 25204, GoodbyeSweetOil = 25207;
constexpr uint32 SteamwheedleShark = 39354;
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

void CheckValves()
{
    LoadLumberYardLoot(true);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& greely = *Spawn(map, 38124, 242693);
    auto& coach = *Spawn(map, 38738, 242692);
    auto& firstValve = FindLostIslesObject(map, Valves[0].Entry, Valves[0].Spawn);
    auto& panel = FindLostIslesObject(map, 202613, 101807);
    LootPlayer player(KeepSession(map, "Lost Isles oil platform"), map, 361410, greely.GetPosition());
    PrepareGoblin(player);
    player.SetRewardedQuest(25184);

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
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckValves, false); }
