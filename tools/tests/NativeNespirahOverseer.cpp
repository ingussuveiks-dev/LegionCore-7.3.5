#define NESPIRAH_UPPER_NATIVE_SUPPORT_ONLY
#include "NativeNespirahUpper.cpp"
#include "GroupMgr.h"

namespace
{
constexpr uint32 Overseer = 41731;
constexpr uint32 Mistress = 41795;
constexpr uint32 Sphere = 77841;

void StrikeToKill(Unit& killer, Creature& enemy)
{
    double const needed = double(enemy.GetHealth(&killer)) * enemy.GetHealthMultiplierForTarget(&killer);
    Require(needed > 0 && needed < std::numeric_limits<uint32>::max() - 1, "A ritual actor had invalid native scaled health");
    killer.DealDamage(&enemy, uint32(std::ceil(needed)) + 1);
}

void TickArena(LootPlayer& player, Creature& boss, Creature& first, Creature& second, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        boss.Update(100);
        first.Update(100);
        second.Update(100);
        boss.GetMap()->MoveAllCreaturesInMoveList();
    }
}

void CheckOverseer()
{
    char const* admission = std::getenv("LEGION_NESPIRAH_UPPER_MIGRATION");
    char const* encounter = std::getenv("LEGION_NESPIRAH_OVERSEER_MIGRATION");
    bool const fixed = encounter && *encounter;
    LoadUpper(admission, fixed ? encounter : nullptr);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    uint32 const questId = horde ? 25995 : 25921;
    uint32 const next = horde ? 25996 : 25922;
    auto& officer = horde ? Actor(map, 41810, 162005) : Actor(map, 41540, 164198);
    auto& duarn = Actor(map, 41531, 160680);
    auto& boss = Actor(map, Overseer, 161763);
    auto& first = Actor(map, Mistress, 164197);
    auto& second = Actor(map, Mistress, 164202);

    LootPlayer player(KeepSession(map, "Nespirah Overseer combat"), map, 6601996, officer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    player.SetClientControl(&player, true);
    for (uint32 prerequisite = horde ? 25992 : 25918; prerequisite <= (horde ? 25994 : 25920); ++prerequisite)
        player.SetRewardedQuest(prerequisite);
    Accept(player, officer, questId);
    Require(player.IsActiveQuest(questId), "The native officer did not admit the battle after its survivor jobs");
    MoveAbove(player, boss);

    if (!fixed)
    {
        Require(boss.GetExactDist(&first) > 80.f && boss.GetExactDist(&second) > 80.f && !boss.HasAura(Sphere),
            "The baseline needs the displaced Overseer and both unconnected Mistresses");
        StrikeToKill(player, boss);
        player.Unit::Update(500);
        Require(!boss.IsAlive() && player.GetQuestObjectiveData(questId, Overseer) == 1,
            "The original encounter no longer reproduced the premature lone kill");
        std::cout << "EXPECTED COUNTERFACTUAL the displaced original Overseer died and granted progress without either Mistress\n";
        player.GetSession()->SetPlayer(nullptr);
        return;
    }

    auto const& pos = boss.GetPosition();
    auto const area = map.GetAreaId(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
    std::cout << "POINT restored boss area=" << area << " first distance=" << boss.GetExactDist(&first)
        << " second distance=" << boss.GetExactDist(&second) << '\n';
    Require(area == 4962 && boss.GetExactDist(&first) < 60.f && boss.GetExactDist(&second) < 60.f,
        "The restored Overseer position did not reach both authentic ritual actors");
    for (Creature const* actor : {&boss, &first, &second})
        Require(sObjectMgr->GetCreatureData(actor->GetDBTableGUIDLow())->spawntimesecs == 120,
            "The ritual roster did not retain the matching two-minute respawns");

    boss.AI()->MoveInLineOfSight_Safe(&player);
    TickArena(player, boss, first, second, 2200);
    Require(boss.GetAura(Sphere) && boss.GetAura(Sphere)->GetStackAmount() == 2, "The native Impenetrable Sphere did not open with two effective stacks");
    {
        CollectionPet pet(player, map);
        StrikeToKill(pet, boss);
    }
    Require(boss.IsAlive() && boss.GetHealth() && !player.GetQuestObjectiveData(questId, Overseer),
        "A pet bypassed both ritual anchors with one hit or left the living boss at zero health");
    boss.CastSpell(&boss, 77897, true);
    Require(boss.GetAura(Sphere) && boss.GetAura(Sphere)->GetStackAmount() == 2,
        "An unearned sphere removal spell consumed a ritual stack");

    MoveAbove(player, duarn);
    TickArena(player, boss, first, second, 17000);
    Require(!boss.HasAura(Sphere) && first.IsAlive() && second.IsAlive() && !player.GetQuestObjectiveData(questId, Overseer),
        "Leaving the arena did not clear the shield and preserve both living ritual actors");
    MoveAbove(player, boss);
    boss.AI()->MoveInLineOfSight_Safe(&player);
    TickArena(player, boss, first, second, 2200);
    Require(boss.GetAura(Sphere) && boss.GetAura(Sphere)->GetStackAmount() == 2,
        "Returning to the arena did not restart with both living ritual anchors");

    MoveAbove(player, first);
    {
        CollectionPet pet(player, map);
        StrikeToKill(pet, first);
    }
    TickArena(player, boss, first, second, 1000);
    Require(!first.IsAlive() && second.IsAlive() && boss.GetAura(Sphere) && boss.GetAura(Sphere)->GetStackAmount() == 1,
        "The actual pet kill did not remove exactly one shield stack");
    if (horde)
    {
        // Move the existing Mistress beyond the force spell's area as on a kite.
        auto const& location = second.GetPosition();
        map.CreatureRelocation(&second, location.GetPositionX() - 34.f, location.GetPositionY(),
            location.GetPositionZ(), location.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        Require(boss.GetExactDist(&second) > 60.f, "The kited Mistress did not leave the force spell area");
    }
    MoveAbove(player, second);
    StrikeToKill(player, second);
    TickArena(player, boss, first, second, 1000);
    Require(!second.IsAlive() && !boss.HasAura(Sphere) && !player.GetQuestObjectiveData(questId, Overseer),
        "The second actual death did not expose the living Overseer without granting victory");

    LootPlayer member(KeepSession(map, "Nespirah Overseer group member"), map, 6601997, officer.GetPosition());
    LootPlayer bystander(KeepSession(map, "Nespirah Overseer bystander"), map, 6601998, boss.GetPosition());
    for (LootPlayer* companion : {&member, &bystander})
    {
        PrepareVisitor(*companion, horde ? RACE_ORC : RACE_HUMAN);
        companion->SetLevel(82);
    }
    for (uint32 prerequisite = horde ? 25992 : 25918; prerequisite <= (horde ? 25994 : 25920); ++prerequisite)
        member.SetRewardedQuest(prerequisite);
    Accept(member, officer, questId);
    Require(member.IsActiveQuest(questId) && !bystander.IsActiveQuest(questId), "The group and bystander fixture is not eligible as intended");
    MoveAbove(member, boss);
    MoveAbove(bystander, boss);

    auto removeGroup = [&player, &member](Group* group)
    {
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(questId, 0);
    for (LootPlayer* grouped : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = grouped->GetGUID();
        slot.Class = grouped->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        grouped->SetGroup(group.get(), 0);
    }
    sGroupMgr->AddGroup(group.get());

    MoveAbove(player, boss);
    {
        CollectionPet pet(player, map);
        StrikeToKill(pet, boss);
    }
    player.Unit::Update(500);
    member.Unit::Update(500);
    bystander.Unit::Update(500);
    Require(!boss.IsAlive() && player.GetQuestObjectiveData(questId, Overseer) == 1 &&
        member.GetQuestObjectiveData(questId, Overseer) == 1 && !bystander.GetQuestObjectiveData(questId, Overseer),
        "The real pet kill did not credit exactly the eligible owner and group member");
    MoveAbove(player, duarn);
    Reward(player, duarn, questId);
    Require(player.GetQuestRewardStatus(questId), "Duarn did not reward the genuine Overseer victory");
    Accept(player, duarn, next);
    Require(player.IsActiveQuest(next), "The genuine Overseer reward did not unlock Waking the Beast");

    for (Creature* actor : {&first, &second, &boss})
    {
        actor->Respawn(true, 0);
        actor->Respawn(false, 0);
        Require(actor->IsAlive(), "The original ritual actor did not respawn");
    }
    boss.AI()->MoveInLineOfSight_Safe(&member);
    TickArena(member, boss, first, second, 2200);
    Require(boss.GetAura(Sphere) && boss.GetAura(Sphere)->GetStackAmount() == 2,
        "The next ordinary Overseer spawn inherited a previous ritual's deaths");
    player.GetSession()->SetPlayer(nullptr);
    member.GetSession()->SetPlayer(nullptr);
    bystander.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original ritual location, native two-stack shield, leaving and restarting, actual player/pet kills, group credit, Duarn reward and Waking the Beast admission\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOverseer, false); }
