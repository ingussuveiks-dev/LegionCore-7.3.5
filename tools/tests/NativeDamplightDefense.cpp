#define DAMPLIGHT_VISION_NATIVE_SUPPORT_ONLY
#include "NativeDamplightVision.cpp"
#include "MoveSpline.h"

namespace
{
constexpr uint32 DefenseQuest = 25164;
constexpr uint32 RundownQuest = 25221;
constexpr uint32 Attacker = 40162;
constexpr uint32 NpcAttacker = 39397;
constexpr uint32 FathomLord = 40161;
constexpr uint32 DefenseController = 40163;
constexpr uint32 DefenseAura = 74848;
constexpr uint32 FinaleAura = 74849;

void UpdateDefender(LootPlayer& player, uint32 diff)
{
    player.Unit::Update(diff);
    sScriptMgr->OnUpdate(&player, diff);
    if (player.NeedPhaseUpdate)
        player.GetPhaseMgr().Update();
}

void LeaveQuest(LootPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(quest), "Native abandonment did not cancel the accepted quest");
}

void CheckDefense()
{
    LoadDamplight(true);
    bool const fixed = std::getenv("LEGION_DAMPLIGHT_DEFENSE_MIGRATION") != nullptr;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& gadra = Actor(map, 39226, 160656);
    auto& spirit = Actor(map, 40398, 259907);
    auto& toshe = Actor(map, 39877, 161904);
    auto const race = std::getenv("LEGION_DAMPLIGHT_HORDE") ? RACE_ORC : RACE_HUMAN;
    LootPlayer player(KeepSession(map, "Vashj'ir Damplight defense"), map, 6601981, gadra.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(80);
    player.SetClientControl(&player, true);
    player.SetRewardedQuest(GreatDivide);

    Accept(player, gadra, DefenseQuest);
    if (fixed)
        Require(!player.IsActiveQuest(DefenseQuest), "Gadra accepted an unqualified defense attempt");
    if (player.IsActiveQuest(DefenseQuest))
    {
        std::cout << "EXPECTED COUNTERFACTUAL Gadra starts the defense before the vision reward\n";
        LeaveQuest(player, DefenseQuest);
    }
    Move(player, toshe.GetPosition());
    RefreshZone(player);
    Accept(player, toshe, RundownQuest);
    if (fixed)
        Require(!player.IsActiveQuest(RundownQuest), "Toshe accepted the pursuit before the defense reward");
    if (player.IsActiveQuest(RundownQuest))
    {
        std::cout << "EXPECTED COUNTERFACTUAL Toshe starts the pursuit before the defense\n";
        LeaveQuest(player, RundownQuest);
    }

    Move(player, gadra.GetPosition());
    RefreshZone(player);
    BeginVision(player, gadra);
    for (uint32 elapsed = 0; elapsed < 38000; elapsed += 100)
    {
        if (elapsed % 2000 == 0)
            spirit.AI()->MoveInLineOfSight_Safe(&player);
        spirit.Update(100);
        player.Unit::Update(100);
    }
    Require(player.GetQuestStatus(LoomingThreat) == QUEST_STATUS_COMPLETE, "The defense probe must enter through the genuine vision");
    RewardVision(player, spirit, gadra);
    std::cout << "POINT return phase=" << player.GetPhaseMask() << " aura=" << player.HasAura(DefenseAura) << '\n';
    Move(player, gadra.GetPosition());
    RefreshZone(player);
    Accept(player, gadra, DefenseQuest);
    Require(player.IsActiveQuest(DefenseQuest), "Gadra did not start the defense after the true vision reward");

    LootPlayer member(KeepSession(map, "Vashj'ir defense group member"), map, 6601982, gadra.GetPosition());
    LootPlayer cancelled(KeepSession(map, "Vashj'ir cancelled defense"), map, 6601983, gadra.GetPosition());
    LootPlayer bystander(KeepSession(map, "Vashj'ir defense bystander"), map, 6601984, gadra.GetPosition());
    std::array<LootPlayer*, 3> companions{{&member, &cancelled, &bystander}};
    auto removeGroup = [&player, &member](Group* group)
    {
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(nullptr, removeGroup);
    if (fixed)
    {
        for (auto* companion : companions)
        {
            PrepareVisitor(*companion, race);
            companion->SetLevel(80);
            RefreshZone(*companion);
            companion->SetRewardedQuest(LoomingThreat);
            companion->CastSpell(companion, 74858, true);
            if (companion != &bystander)
                Accept(*companion, gadra, DefenseQuest);
        }
        Require(member.IsActiveQuest(DefenseQuest) && cancelled.IsActiveQuest(DefenseQuest) && !bystander.IsActiveQuest(DefenseQuest),
            "The two eligible companions and unaccepted bystander must reach the native wave phase");
        group.reset(new Group());
        (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(DefenseQuest, 0);
        for (LootPlayer* grouped : {&player, &member})
        {
            Group::MemberSlot slot;
            slot.Guid = grouped->GetGUID();
            slot.Class = grouped->getClass();
            const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
            grouped->SetGroup(group.get(), 0);
        }
        sGroupMgr->AddGroup(group.get());
    }

    auto* controller = fixed ? &Actor(map, DefenseController, 299164) : nullptr;
    std::array<Creature*, 3> defenders{{&Actor(map, 39389, 160634), &Actor(map, 40831, 160633), &Actor(map, 41896, 160659)}};
    uint32 killed = 0;
    uint32 alliedKills = 0;
    std::set<ObjectGuid> seen;
    for (uint32 elapsed = 0; elapsed < 620000; elapsed += 100)
    {
        UpdateDefender(player, 100);
        if (controller)
        {
            for (auto* companion : companions)
                UpdateDefender(*companion, 100);
            if (elapsed % 2000 == 0)
            {
                controller->AI()->MoveInLineOfSight_Safe(&player);
                for (auto* companion : companions)
                    controller->AI()->MoveInLineOfSight_Safe(companion);
            }
            controller->Update(100);
            for (auto* defender : defenders)
                defender->Update(100);
            if (player.GetQuestObjectiveData(DefenseQuest, DefenseController))
                break;
        }
        auto attackers = *player.GetSummonList(Attacker);
        if (controller)
        {
            auto const* supplemental = controller->GetSummonList(NpcAttacker);
            attackers.insert(attackers.end(), supplemental->begin(), supplemental->end());
            for (auto* companion : companions)
            {
                auto const* personal = companion->GetSummonList(Attacker);
                attackers.insert(attackers.end(), personal->begin(), personal->end());
            }
        }
        for (ObjectGuid const& guid : attackers)
        {
            Creature* attacker = map.GetCreature(guid);
            if (!attacker)
                continue;
            attacker->Update(100);
            if (killed < 50 && attacker->IsAlive() && seen.insert(guid).second)
            {
                Unit* killer = &player;
                if (fixed && killed == 0)
                {
                    killer = defenders[0];
                    ++alliedKills;
                }
                double const damage = std::ceil(double(attacker->GetHealth(killer)) * attacker->GetHealthMultiplierForTarget(killer)) + 1;
                killer->DealDamage(attacker, uint32(damage));
                Require(!attacker->IsAlive(), "A real defense wave did not die from a player or allied final blow");
                ++killed;
            }
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
        if (!fixed && killed == 50)
            break;
    }
    std::cout << "POINT defense killed=" << killed << " phase=" << player.GetPhaseMask() << " aura=" << player.HasAura(DefenseAura)
        << " progression=" << player.GetQuestObjectiveData(DefenseQuest, DefenseController)
        << " boss=" << bool(Owned(player, FathomLord)) << '\n';
    if (!fixed)
    {
        Require(killed == 50 && !player.GetQuestObjectiveData(DefenseQuest, DefenseController) && !Owned(player, FathomLord),
            "The original defense did not reproduce fifty real deaths without progression or a boss");
        std::cout << "EXPECTED COUNTERFACTUAL fifty actual native Fathom-Stalker deaths did not open the defense finale\n";
        player.GetSession()->SetPlayer(nullptr);
        for (auto* companion : companions)
            companion->GetSession()->SetPlayer(nullptr);
        return;
    }

    auto* boss = controller->FindNearestCreature(FathomLord, 85.f, true);
    Require(killed > 0 && killed <= 50 && alliedKills == 1 && player.GetQuestObjectiveData(DefenseQuest, DefenseController) == 1 &&
        !player.GetQuestObjectiveData(DefenseQuest, FathomLord) && boss && player.HasAura(FinaleAura),
        "Exactly fifty real wave deaths did not open the native phase and publish the living Fathom-Lord");
    Require(member.GetQuestObjectiveData(DefenseQuest, DefenseController) == 1 && cancelled.HasAura(FinaleAura) &&
        !bystander.HasAura(FinaleAura), "The finale did not select the actual active defenders");
    LeaveQuest(cancelled, DefenseQuest);
    UpdateDefender(cancelled, 100);
    Require(!cancelled.HasAura(FinaleAura), "Abandoning left the player in the old finale phase");
    Accept(cancelled, gadra, DefenseQuest);
    UpdateDefender(cancelled, 100);
    Require(cancelled.IsActiveQuest(DefenseQuest) && cancelled.HasAura(DefenseAura) && !cancelled.HasAura(FinaleAura),
        "A fresh attempt could not return to the wave phase");
    Move(member, Position{-5825.9f, 4097.08f, -244.258f, 0.f});
    RefreshZone(member);
    UpdateDefender(member, 100);
    Require(!member.HasAura(FinaleAura), "Leaving the cave retained the finale phase");
    Move(member, gadra.GetPosition());
    RefreshZone(member);
    for (uint32 elapsed = 0; elapsed < 600 && !member.HasAura(FinaleAura); elapsed += 100)
    {
        UpdateDefender(member, 100);
        controller->AI()->MoveInLineOfSight_Safe(&member);
        controller->Update(100);
    }
    std::cout << "POINT returning defender area=" << member.GetAreaId() << " phase=" << member.GetPhaseMask()
        << " wave-phase=" << member.HasAura(DefenseAura) << " finale=" << member.HasAura(FinaleAura)
        << " objective=" << member.GetQuestObjectiveData(DefenseQuest, DefenseController) << '\n';
    Require(member.HasAura(FinaleAura), "Returning with the same wave receipt did not rejoin the living finale");

    Move(player, boss->GetPosition());
    RefreshZone(player);
    ClutchPet pet(player, map);
    auto const damage = uint32(std::ceil(double(boss->GetHealth(&pet)) * boss->GetHealthMultiplierForTarget(&pet))) + 1;
    pet.DealDamage(boss, damage);
    std::cout << "POINT Fathom-Lord area=" << boss->GetAreaId() << " phase=" << boss->GetPhaseMask()
        << " health=" << boss->GetHealth() << '/' << boss->GetMaxHealth() << '\n';
    Require(boss->IsAlive() && boss->HealthBelowPct(11) && !player.GetQuestObjectiveData(DefenseQuest, FathomLord),
        "A lethal pet hit did not start an uncredited living retreat");
    for (uint32 elapsed = 0; elapsed < 16000 && player.GetQuestStatus(DefenseQuest) != QUEST_STATUS_COMPLETE; elapsed += 100)
    {
        boss->Update(100);
        controller->Update(100);
        UpdateDefender(player, 100);
        for (auto* companion : companions)
            UpdateDefender(*companion, 100);
        map.MoveAllCreaturesInMoveList();
        if (elapsed % 2000 == 0)
            std::cout << "POINT retreat " << elapsed << ' ' << boss->GetPositionX() << ' ' << boss->GetPositionY()
                << ' ' << boss->GetPositionZ() << " area=" << boss->GetAreaId() << " spline-ended=" << boss->movespline->Finalized()
                << " motion=" << uint32(boss->GetMotionMaster()->GetCurrentMovementGeneratorType()) << " state=" << boss->GetUnitState() << '\n';
    }
    Require(player.GetQuestStatus(DefenseQuest) == QUEST_STATUS_COMPLETE && !player.HasAura(FinaleAura),
        "The Fathom-Lord did not actually reach his retreat and complete the native aftermath");
    Require(member.GetQuestStatus(DefenseQuest) == QUEST_STATUS_COMPLETE && !member.HasAura(FinaleAura) &&
        !cancelled.GetQuestObjectiveData(DefenseQuest, FathomLord) && !bystander.GetQuestObjectiveData(DefenseQuest, FathomLord),
        "The retreat did not select the valid returning member and reject the obsolete attempt and bystander");
    group.reset();
    Move(player, gadra.GetPosition());
    RefreshZone(player);
    Reward(player, gadra, DefenseQuest);
    Require(player.GetQuestRewardStatus(DefenseQuest), "Gadra did not reward the finished camp defense");
    Move(player, toshe.GetPosition());
    Accept(player, toshe, RundownQuest);
    Require(player.IsActiveQuest(RundownQuest) && player.HasItemCount(54466), "The defense reward did not unlock Toshe's real spear quest");
    player.GetSession()->SetPlayer(nullptr);
    for (auto* companion : companions)
        companion->GetSession()->SetPlayer(nullptr);
    std::cout << "PASS fifty real waves including an allied kill, a living pet-triggered retreat, genuine party reentry, cancelled attempt and bystander guards, Gadra reward and Toshe's authentic spear\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDefense, false); }
