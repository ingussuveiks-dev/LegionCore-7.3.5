#define main RetainedKhadgarTaskMain
#include "NativeKhadgarTask.cpp"
#undef main
#include "AreaTrigger.h"
#include "AreaTriggerData.h"
#include "KhadgarTask.h"

namespace
{
using KhadgarTask::BreakingBadnessCredit;
using KhadgarTask::BreakingBadnessQuest;
using KhadgarTask::BreakingBadnessScene;
constexpr uint32 Demon = 90674, Timing = 180348, Battle = 180346, StartAura = 180335, Cleanup = 180336;
constexpr uint32 Summon = 180347, Victory = 180349, Copy = 181608, Fog = 181396, FogSlow = 181397, Option = 7;
Position const TowerPoint{3168.f, 754.f, 81.32f};
Position const Courtyard{3224.55f, 786.205f, 80.8672f};

Creature* PersonalDemon(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Demon))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() && creature->IsAlive())
            return creature;
    return nullptr;
}

void CheckClean(LootPlayer& player)
{
    Require(!player.HasAura(StartAura) && !player.HasAura(Timing) && !player.HasAura(Battle) && !player.HasAura(Victory) &&
        !player.HasAura(FogSlow) && !PersonalDemon(player), "The Garona scene or its private encounter remained after cleanup");
}

void CheckBreakingBadness()
{
    auto const* intro = std::getenv("LEGION_KHADGAR_TASK_UPDATE");
    auto const* hunt = std::getenv("LEGION_HUNTER_HUNTED_UPDATE");
    auto const* kirinTor = std::getenv("LEGION_TOUCH_KIRIN_TOR_UPDATE");
    auto const* fixed = std::getenv("LEGION_BREAKING_BADNESS_UPDATE");
    Require(intro && hunt && kirinTor, "The prior tower migrations are required");
    Load(intro, hunt, kirinTor, nullptr, nullptr, fixed);
    if (fixed)
    {
        sAreaTriggerDataStore->LoadAreaTriggerScripts();
        sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360480);
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 100000);
    VMAP::VMapFactory::createOrGetVMapManager()->setEnableLineOfSightCalc(true);
    Map tower(MapId, 335, 0, DIFFICULTY_NONE);
    tower.LoadGrid(TowerPoint.GetPositionX(), TowerPoint.GetPositionY());
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(BreakingBadnessQuest);
    Require(khadgar && quest && khadgar->hasQuest(BreakingBadnessQuest) && khadgar->hasInvolvedQuest(BreakingBadnessQuest),
        "Original Breaking Badness offer and receiver are missing");
    auto links = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(37836,37964) ORDER BY ID");
    Require(links && links->GetRowCount() == 2, "The original Breaking Badness quest relationships are missing");
    do
    {
        auto* fields = links->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->prevQuests.push_back(fields[1].GetInt32());
    } while (links->NextRow());

    LootPlayer alliance(KeepSession(tower, "Alliance player against Garona's demon"), tower, 360390, TowerPoint);
    LootPlayer horde(KeepSession(tower, "Horde pet against Garona's demon"), tower, 360391, TowerPoint);
    LootPlayer observer(KeepSession(tower, "Separate Garona scene without participation"), tower, 360392, TowerPoint);
    LootPlayer canceled(KeepSession(tower, "Canceled Garona's demon attempt"), tower, 360393, TowerPoint);
    for (auto* player : {&alliance, &horde, &observer, &canceled})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetMaxHealth(1000000);
        player->SetHealth(player->GetMaxHealth());
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        Open(*player, *khadgar);
        if (fixed)
            Require(!player->PlayerTalkClass->GetGossipMenu().GetItem(Option), "The Garona prompt leaked to an unquested player");
        Accept(*player, *khadgar, BreakingBadnessQuest);
        Require(!player->IsActiveQuest(BreakingBadnessQuest), "Breaking Badness opened without the rewarded Orb");
        player->SetRewardedQuest(KhadgarTask::OrbQuest);
        Accept(*player, *khadgar, BreakingBadnessQuest);
        Require(player->IsActiveQuest(BreakingBadnessQuest), "The original Breaking Badness did not admit its rewarded parent without the optional Shadow War");
    }

    if (!fixed)
    {
        Open(alliance, *khadgar);
        Choose(alliance, *khadgar, Option);
        CheckClean(alliance);
        auto const* demon = sObjectMgr->GetCreatureTemplate(Demon);
        Require(demon && demon->minlevel == 1 && demon->faction == 35, "The original unconfigured demon did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the native offer cannot start the original sequence and the demon is level one and friendly\n";
        return;
    }

    observer.CompleteQuest(BreakingBadnessQuest);
    Require(!observer.CanRewardQuest(quest, false) && observer.GetQuestStatus(BreakingBadnessQuest) == QUEST_STATUS_INCOMPLETE,
        "A stale quest log could claim Garona's reward without an actual spell credit");
    alliance.CastSpell(&alliance, Cleanup, true);
    CheckClean(alliance);
    auto const early = Start(alliance, *khadgar, BreakingBadnessScene, StartAura, Option);
    Finish(alliance, early);
    CheckClean(alliance);

    auto const human = Start(alliance, *khadgar, BreakingBadnessScene, StartAura, Option);
    auto const orc = Start(horde, *khadgar, BreakingBadnessScene, StartAura, Option);
    auto const withoutFight = Start(observer, *khadgar, BreakingBadnessScene, StartAura, Option);
    auto const cancelScene = Start(canceled, *khadgar, BreakingBadnessScene, StartAura, Option);
    for (auto* player : {&alliance, &horde, &observer, &canceled})
    {
        Tick(*player, 250);
        Require(player->HasAura(Timing) && !PersonalDemon(*player), "Native 49-second timing aura did not start or spawned its demon early");
    }
    Finish(canceled, cancelScene, true);
    CheckClean(canceled);
    auto const interruptedFight = Start(canceled, *khadgar, BreakingBadnessScene, StartAura, Option);
    Tick(canceled, 250);
    observer.RemoveAurasDueToSpell(Timing);
    MoveVisitor(tower, alliance, Courtyard);
    MoveVisitor(tower, horde, Courtyard);
    MoveVisitor(tower, observer, Courtyard);
    MoveVisitor(tower, canceled, Courtyard);
    std::cout << "POINT Waiting for the native timing aura before the demon's arrival" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(50));
    Tick(alliance, 49100);
    Tick(horde, 49100);
    Tick(canceled, 49100);
    horde.AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    khadgar->AI()->UpdateAI(1100);
    Require(!PersonalDemon(horde), "The private encounter started while the Horde owner was flying");
    horde.RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
    khadgar->AI()->UpdateAI(1100);
    auto* humanDemon = PersonalDemon(alliance);
    auto* orcDemon = PersonalDemon(horde);
    std::cout << "POINT Native demon hit points " << (humanDemon ? humanDemon->GetMaxHealth() : 0) << '\n';
    if (!humanDemon || !orcDemon)
        std::cerr << "Garona summons Alliance=" << bool(humanDemon) << " Horde=" << bool(orcDemon) << '\n';
    Require(humanDemon && orcDemon && humanDemon != orcDemon && !PersonalDemon(observer) &&
        !alliance.canSeeOrDetect(orcDemon) && !horde.canSeeOrDetect(humanDemon) &&
        humanDemon->HasQuestObjectScope() && humanDemon->getLevel() == 100 &&
        humanDemon->GetMaxHealth() >= 650000 && humanDemon->GetMaxHealth() <= 720000,
        "The native spell did not publish independent hostile level-100 demons after genuine expiry");

    auto* interruptedDemon = PersonalDemon(canceled);
    Require(interruptedDemon && interruptedDemon->getVictim() == &canceled,
        "The restarted scene did not begin its real private combat");
    interruptedDemon->AI()->UpdateAI(7500);
    Require(interruptedDemon->GetAreaObject(Fog), "The interrupted fight did not publish its own fog");
    auto const interruptedDemonGuid = interruptedDemon->GetGUID();
    Finish(canceled, interruptedFight, true);
    CheckClean(canceled);
    auto* remainingDemon = tower.GetCreature(interruptedDemonGuid);
    Require((!remainingDemon || !remainingDemon->GetAreaObject(Fog)) && !canceled.GetQuestObjectiveData(BreakingBadnessQuest, BreakingBadnessCredit),
        "Canceling live combat left the private fog or granted credit");

    auto const before = humanDemon->GetHealth();
    observer.DealDamage(humanDemon, before);
    Require(humanDemon->GetHealth() == before && !observer.HasAura(Victory), "A foreign player altered another scene's demon");
    humanDemon->AI()->UpdateAI(2500);
    Require(humanDemon->HasAura(Copy, alliance.GetGUID()), "The demon did not copy the original owner's appearance");
    humanDemon->AI()->UpdateAI(5000);
    auto* fog = humanDemon->GetAreaObject(Fog);
    Require(fog && fog->HasQuestObjectScope() && fog->IsInArea(&alliance) && !observer.canSeeOrDetect(fog),
        "The original Mind Fog did not publish privately at its target");
    fog->Update(150);
    Require(alliance.HasAura(FogSlow, humanDemon->GetGUID()) && !observer.HasAura(FogSlow), "Mind Fog did not slow only its eligible owner");
    Position outside = fog->GetPosition();
    outside.RelocateOffset(Position{7.f, 0.f, 0.f});
    MoveVisitor(tower, alliance, outside);
    fog->Update(150);
    Require(!alliance.HasAura(FogSlow, humanDemon->GetGUID()), "Leaving the cloud retained the caster's slow");

    alliance.DealDamage(humanDemon, humanDemon->CountPctFromMaxHealth(40));
    Require(humanDemon->IsAlive() && !humanDemon->HasAura(Copy), "The original guise did not revert below two-thirds health");
    alliance.DealDamage(humanDemon, humanDemon->GetHealth());
    {
        LootPet pet(horde, tower);
        pet.*Access(CoinPetOwner{}) = true;
        pet.DealDamage(orcDemon, orcDemon->GetHealth());
    }
    Require(!humanDemon->IsAlive() && !orcDemon->IsAlive() && alliance.HasAura(Victory) && horde.HasAura(Victory) && !observer.HasAura(Victory) &&
        ConditionMgr::IsPlayerMeetingCondition(&alliance, 32419) && ConditionMgr::IsPlayerMeetingCondition(&horde, 32419),
        "The real player and pet kills did not publish the exact native victory condition");
    Require(!alliance.GetQuestObjectiveData(BreakingBadnessQuest, BreakingBadnessCredit) &&
        !horde.GetQuestObjectiveData(BreakingBadnessQuest, BreakingBadnessCredit), "The demon's death skipped the authored outro");
    std::cout << "POINT Owned player and pet kills acknowledged, waiting for the authored outro" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(36));

    MoveVisitor(tower, canceled, TowerPoint);
    Tick(canceled, 6000);
    auto const retry = Start(canceled, *khadgar, BreakingBadnessScene, StartAura, Option);
    Finish(canceled, interruptedFight);
    Require(retry != interruptedFight && canceled.HasAura(StartAura) && (canceled.*Access(SceneInstancesTag{})).count(retry),
        "The interrupted combat's playback packet changed the replacement scene");
    sScriptMgr->OnPlayerBeforeLogout(&canceled);
    sScriptMgr->OnPlayerLogin(&canceled);
    CheckClean(canceled);
    auto const afterLogin = Start(canceled, *khadgar, BreakingBadnessScene, StartAura, Option);
    Finish(canceled, afterLogin, true);
    CheckClean(canceled);

    Finish(observer, withoutFight);
    CheckClean(observer);
    Require(!observer.GetQuestObjectiveData(BreakingBadnessQuest, BreakingBadnessCredit), "Playback without a real owned victory freed Garona");
    for (auto const& [player, id] : {std::pair{&alliance, human}, std::pair{&horde, orc}})
    {
        Finish(*player, id);
        Finish(*player, id);
        Tick(*player, 250);
        CheckClean(*player);
        Require(player->GetQuestObjectiveData(BreakingBadnessQuest, BreakingBadnessCredit) == 1 &&
            player->GetQuestStatus(BreakingBadnessQuest) == QUEST_STATUS_COMPLETE, "The original cleanup spell did not give one Garona credit");
        MoveVisitor(tower, *player, TowerPoint);
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = khadgar->GetGUID();
        reward.QuestID = BreakingBadnessQuest;
        player->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player->GetQuestRewardStatus(BreakingBadnessQuest), "Khadgar did not accept the genuine victory");
        Accept(*player, *khadgar, 37964);
        Require(player->IsActiveQuest(37964), "Khadgar did not offer To Gul'dan! after Garona was freed");
    }
    std::cout << "PASS Breaking Badness lethal player and pet hits, private Mind Fog, live combat retry, logout retry and Khadgar handoff\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBreakingBadness, false); }
