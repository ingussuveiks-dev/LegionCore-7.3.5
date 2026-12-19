#define main RetainedKhadgarTaskMain
#include "NativeKhadgarTask.cpp"
#undef main
#include "KhadgarTask.h"

namespace
{
using KhadgarTask::PrisonerCredit;
using KhadgarTask::PrisonerQuest;
using KhadgarTask::PrisonerScene;
constexpr uint32 PrisonerAura = 170609, Cleanup = 170610, Option = 6;
constexpr uint32 KhadgarPhase = 167764, CordanaPhase = 167860, BlackhandQuest = 36014;
Position const TowerPoint{3168.f, 754.f, 81.32f};
Position const Courtyard{3224.55f, 786.205f, 80.8672f};
Position const AboveCourtyard{3224.55f, 786.205f, 101.8672f};

void CheckIncompleteInterrogation(LootPlayer& player)
{
    Require(player.GetQuestStatus(PrisonerQuest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(PrisonerQuest, PrisonerCredit) &&
        !player.HasAura(PrisonerAura) && !player.HasAura(KhadgarPhase) && !player.HasAura(CordanaPhase),
        "An interrupted interrogation left quest credit or a private scene phase");
}

void CheckPrisoner()
{
    auto const* intro = std::getenv("LEGION_KHADGAR_TASK_UPDATE");
    auto const* hunter = std::getenv("LEGION_HUNTER_HUNTED_UPDATE");
    auto const* kirinTor = std::getenv("LEGION_TOUCH_KIRIN_TOR_UPDATE");
    auto const* staged = std::getenv("LEGION_PRISONER_UPDATE");
    Require(intro && hunter && kirinTor, "The earlier released tower quests are required");
    Load(intro, hunter, kirinTor, nullptr, staged);
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360450);
    VMAP::VMapFactory::createOrGetVMapManager()->setEnableLineOfSightCalc(true);
    Map tower(MapId, 332, 0, DIFFICULTY_NONE);
    tower.LoadGrid(TowerPoint.GetPositionX(), TowerPoint.GetPositionY());
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(PrisonerQuest));
    Require(khadgar && quest && khadgar->hasQuest(PrisonerQuest) && khadgar->hasInvolvedQuest(PrisonerQuest),
        "The tower Khadgar must offer and turn in the original quest");
    auto preceding = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=36017");
    Require(preceding && preceding->Fetch()[0].GetInt32() == BlackhandQuest, "The original Blackhand prerequisite is missing");
    quest->prevQuests.push_back(BlackhandQuest);

    LootPlayer alliance(KeepSession(tower, "Alliance interrogation witness"), tower, 360370, TowerPoint);
    LootPlayer horde(KeepSession(tower, "Horde interrogation witness"), tower, 360371, TowerPoint);
    LootPlayer indoor(KeepSession(tower, "Interrogation owner staying in the tower"), tower, 360372, TowerPoint);
    LootPlayer upstairs(KeepSession(tower, "Interrogation owner outside the viewing height"), tower, 360373, TowerPoint);
    for (auto* player : {&alliance, &horde, &indoor, &upstairs})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        Open(*player, *khadgar);
        if (staged)
            Require(!player->PlayerTalkClass->GetGossipMenu().GetItem(Option), "The interrogation prompt leaked before quest acceptance");
        player->SetRewardedQuest(BlackhandQuest);
        Accept(*player, *khadgar, PrisonerQuest);
        Require(player->IsActiveQuest(PrisonerQuest) == !staged, "Unexpected admission with only Blackhand's reward");
        if (staged)
        {
            player->SetRewardedQuest(KhadgarTask::UnbrokenCircleQuest);
            Accept(*player, *khadgar, PrisonerQuest);
            CheckIncompleteInterrogation(*player);
        }
    }

    if (!staged)
    {
        Open(alliance, *khadgar);
        Choose(alliance, *khadgar, Option);
        CheckIncompleteInterrogation(alliance);
        std::cout << "EXPECTED COUNTERFACTUAL the native offer admits Blackhand alone and cannot start Garona's interrogation\n";
        return;
    }

    indoor.CompleteQuest(PrisonerQuest);
    Require(!indoor.CanRewardQuest(quest, false), "A legacy completed log with no interrogation could be rewarded");
    CheckIncompleteInterrogation(indoor);
    alliance.CastSpell(&alliance, Cleanup, true);
    CheckIncompleteInterrogation(alliance);

    uint32 const canceled = Start(alliance, *khadgar, PrisonerScene, PrisonerAura, Option);
    Tick(alliance, 250);
    auto const* scene = sSpellMgr->GetSpellScene(PrisonerScene);
    Require(scene && scene->SceneScriptPackageID == 1013 && alliance.HasSceneStatus(PrisonerScene, SCENE_LAUNCH),
        "The original owner scene package did not launch");
    for (uint32 phaseSpell : {KhadgarPhase, CordanaPhase, 174962u, 81040u})
        std::cout << "POINT Native spell " << phaseSpell << " exists=" << bool(sSpellMgr->GetSpellInfo(phaseSpell)) << '\n';
    Finish(alliance, canceled, true);
    CheckIncompleteInterrogation(alliance);

    uint32 const disconnected = Start(horde, *khadgar, PrisonerScene, PrisonerAura, Option);
    sScriptMgr->OnPlayerBeforeLogout(&horde);
    sScriptMgr->OnPlayerLogin(&horde);
    Finish(horde, disconnected);
    Tick(horde, 250);
    CheckIncompleteInterrogation(horde);

    uint32 const early = Start(alliance, *khadgar, PrisonerScene, PrisonerAura, Option);
    MoveVisitor(tower, alliance, Courtyard);
    Finish(alliance, early);
    MoveVisitor(tower, alliance, TowerPoint);
    CheckIncompleteInterrogation(alliance);

    uint32 const human = Start(alliance, *khadgar, PrisonerScene, PrisonerAura, Option);
    uint32 const orc = Start(horde, *khadgar, PrisonerScene, PrisonerAura, Option);
    uint32 const stayedIn = Start(indoor, *khadgar, PrisonerScene, PrisonerAura, Option);
    uint32 const passedAbove = Start(upstairs, *khadgar, PrisonerScene, PrisonerAura, Option);
    MoveVisitor(tower, alliance, Courtyard);
    MoveVisitor(tower, horde, Courtyard);
    MoveVisitor(tower, upstairs, AboveCourtyard);
    khadgar->AI()->UpdateAI(1100);
    MoveVisitor(tower, horde, TowerPoint);
    std::cout << "POINT Waiting for the authored Garona interrogation" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(77));

    WorldPackets::Scene::SceneTriggerEvent forged{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    forged.SceneInstanceID = human;
    forged.Event = "complete";
    alliance.GetSession()->HandleSceneTriggerEvent(forged);
    Require(alliance.HasAura(PrisonerAura) && !alliance.GetQuestObjectiveData(PrisonerQuest, PrisonerCredit),
        "A scene event replaced the native playback receipt");
    Finish(indoor, stayedIn);
    Finish(upstairs, passedAbove);
    CheckIncompleteInterrogation(indoor);
    CheckIncompleteInterrogation(upstairs);
    for (auto const& [player, id] : {std::pair{&alliance, human}, std::pair{&horde, orc}})
    {
        Finish(*player, id);
        Finish(*player, id);
        Tick(*player, 250);
        Require(player->GetQuestStatus(PrisonerQuest) == QUEST_STATUS_COMPLETE &&
            player->GetQuestObjectiveData(PrisonerQuest, PrisonerCredit) == 1 && !player->HasAura(PrisonerAura) &&
            !player->HasAura(KhadgarPhase) && !player->HasAura(CordanaPhase),
            "The witnessed interrogation did not give one original spell credit and remove the private phases");
        MoveVisitor(tower, *player, TowerPoint);
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = khadgar->GetGUID();
        reward.QuestID = PrisonerQuest;
        player->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player->GetQuestRewardStatus(PrisonerQuest), "The real Khadgar did not accept the interrogation turn-in");
    }
    std::cout << "PASS Prisoner of the Mind native interrogation, scoped witnessing, retry and turn-in for both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPrisoner, false); }
