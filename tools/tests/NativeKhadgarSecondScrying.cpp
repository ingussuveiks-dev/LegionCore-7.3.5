#define main RetainedKhadgarTaskMain
#include "NativeKhadgarTask.cpp"
#undef main
#include "KhadgarTask.h"

namespace
{
using namespace KhadgarTask;
constexpr uint32 Empire = 35997, Legacy = 35998, RitualOption = 4, RitualAura = 169745;
Position const TowerPoint{3168.0f, 754.0f, 81.32f, 0.f};
Position const Courtyard{3176.0f, 777.0f, 78.39f, 0.f};

void Walk(LootPlayer& player, Position const& location)
{
    player.UpdatePosition(location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
}

Creature* PersonalAftermath(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SecondScryingCleanup)
            return actor;
    return nullptr;
}

void CheckSecondScrying()
{
    auto const* update = std::getenv("LEGION_KHADGAR_TASK_UPDATE");
    Require(update, "Missing the original released Khadgar scene bindings");
    Load(update);
    VMAP::VMapFactory::createOrGetVMapManager()->setEnableLineOfSightCalc(true);
    Map tower(MapId, 328, 0, DIFFICULTY_NONE);
    tower.LoadGrid(TowerPoint.GetPositionX(), TowerPoint.GetPositionY());
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    Require(khadgar, "The original Khadgar did not publish at Zangarra");

    LootPlayer alliance(KeepSession(tower, "Alliance second scrying"), tower, 360051, TowerPoint);
    LootPlayer horde(KeepSession(tower, "Horde second scrying"), tower, 360052, TowerPoint);
    LootPlayer observer(KeepSession(tower, "Second scrying group witness"), tower, 360053, TowerPoint);
    for (auto* player : {&alliance, &horde, &observer})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->SetRewardedQuest(player == &horde ? Legacy : Empire);
        Accept(*player, *khadgar, SecondScryingQuest);
        Require(!player->IsActiveQuest(SecondScryingQuest), "One Highmaul turn-in opened the second scrying quest");
        player->SetRewardedQuest(player == &horde ? Empire : Legacy);
        Accept(*player, *khadgar, SecondScryingQuest);
        Require(player->GetQuestStatus(SecondScryingQuest) == QUEST_STATUS_INCOMPLETE, "Missing the original second scrying offer");
    }
    Open(alliance, *khadgar);
    Require(alliance.PlayerTalkClass->GetGossipMenu().GetItem(RitualOption), "The original readiness choice is missing");

#ifdef KHADGAR_SECOND_SCRYING_BASELINE
    Choose(alliance, *khadgar, RitualOption);
    Walk(alliance, Courtyard);
    sScriptMgr->OnUpdate(&alliance, 250);
    Require(!alliance.HasAura(RitualAura) && !PersonalAftermath(alliance, Cordana) &&
        !alliance.GetQuestObjectiveData(SecondScryingQuest, SecondScryingCredit), "The original world unexpectedly advanced the second ritual");
    std::cout << "EXPECTED COUNTERFACTUAL the second ritual had no spell caller or turn-in actor\n";
    return;
#endif

    Require(alliance.PlayerTalkClass->GetGossipMenu().GetItem(31) && !alliance.PlayerTalkClass->GetGossipMenu().GetItem(5) &&
        !alliance.PlayerTalkClass->GetGossipMenu().GetItem(2), "The authentic readiness and replacement gossip options changed");
    auto const* scene = sSpellMgr->GetSpellScene(SecondScryingScene);
    Require(scene && scene->SceneScriptPackageID == 1002, "Unexpected second scrying scene package");
    Require(!PersonalAftermath(alliance, Cordana), "Cordana's turn-in appeared before playback");
    alliance.CastSpell(&alliance, SecondScryingCleanup, true);
    Require(!alliance.HasAura(RitualAura) && !alliance.GetQuestObjectiveData(SecondScryingQuest, SecondScryingCredit),
        "A direct cleanup cast awarded the second ritual");

    auto const abandoned = Start(alliance, *khadgar, SecondScryingScene, RitualAura, RitualOption);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = alliance.FindQuestSlot(SecondScryingQuest);
    alliance.GetSession()->HandleQuestLogRemoveQuest(abandon);
    khadgar->AI()->UpdateAI(1000);
    Accept(alliance, *khadgar, SecondScryingQuest);
    Finish(alliance, abandoned);
    Require(!alliance.HasAura(RitualAura) && !alliance.GetQuestObjectiveData(SecondScryingQuest, SecondScryingCredit),
        "The earlier attempt could finish after a genuine abandon and reaccept");

    uint32 instance = Start(alliance, *khadgar, SecondScryingScene, RitualAura, RitualOption);
    Finish(alliance, instance, true);
    Require(!alliance.HasAura(RitualAura) && !alliance.GetQuestObjectiveData(SecondScryingQuest, SecondScryingCredit), "A canceled scene awarded credit");
    instance = Start(alliance, *khadgar, SecondScryingScene, RitualAura, RitualOption);
    Finish(alliance, instance);
    Require(!alliance.HasAura(RitualAura) && !alliance.GetQuestObjectiveData(SecondScryingQuest, SecondScryingCredit), "An early scene end awarded credit");
    instance = Start(observer, *khadgar, SecondScryingScene, RitualAura, RitualOption);
    Walk(observer, Position{3225.0f, 803.0f, 81.0f, 0.f});
    khadgar->AI()->UpdateAI(1000);
    Finish(observer, instance);
    Require(!observer.HasAura(RitualAura) && !observer.GetQuestObjectiveData(SecondScryingQuest, SecondScryingCredit),
        "Leaving the real second scrying area kept the attempt eligible");

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(36005, 0);
    sGroupMgr->AddGroup(&party);
    struct Detach
    {
        Group& Party;
        LootPlayer& A;
        LootPlayer& B;
        ~Detach() { A.SetGroup(nullptr, 0); B.SetGroup(nullptr, 0); sGroupMgr->RemoveGroup(&Party); }
    } detach{party, alliance, observer};
    for (auto* player : {&alliance, &observer})
    {
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);

    uint32 const human = Start(alliance, *khadgar, SecondScryingScene, RitualAura, RitualOption);
    uint32 const orc = Start(horde, *khadgar, SecondScryingScene, RitualAura, RitualOption);
    for (auto* player : {&alliance, &horde, &observer})
        Walk(*player, Courtyard);
    std::cout << "POINT both native second scrying scenes are active in the courtyard" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(87));

    for (auto const& [player, id] : {std::pair{&alliance, human}, std::pair{&horde, orc}})
    {
        Finish(*player, id);
        Finish(*player, id);
        Tick(*player, 250);
        Require(player->GetQuestStatus(SecondScryingQuest) == QUEST_STATUS_COMPLETE && !player->HasAura(RitualAura) &&
            player->GetQuestObjectiveData(SecondScryingQuest, SecondScryingCredit) == 1, "The genuine playback did not complete the ritual exactly once");
        sScriptMgr->OnUpdate(player, 50);
        auto* cordana = PersonalAftermath(*player, Cordana);
        auto* wounded = PersonalAftermath(*player, Khadgar);
        Require(cordana && wounded && player->canSeeOrDetect(cordana) && !observer.canSeeOrDetect(cordana) &&
            !observer.canSeeOrDetect(wounded), "Cordana and wounded Khadgar did not publish privately at the stairs");
        Require(!observer.GetNPCIfCanInteractWith(cordana->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER), "The party could interact with a different player's Cordana");
        if (player == &horde)
        {
            auto const old = cordana->GetGUID();
            sScriptMgr->OnPlayerBeforeLogout(player);
            Require(!PersonalAftermath(*player, Cordana), "The original Cordana remained after the native logout callback");
            sScriptMgr->OnPlayerLogin(player);
            sScriptMgr->OnUpdate(player, 50);
            cordana = PersonalAftermath(*player, Cordana);
            Require(cordana && cordana->GetGUID() != old, "The completed quest did not recover its actual receiver after login");
        }
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = cordana->GetGUID();
        reward.QuestID = SecondScryingQuest;
        player->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player->GetQuestRewardStatus(SecondScryingQuest), "The original Cordana did not accept the second scrying turn-in");
        Accept(*player, *cordana, KhadgarTask::HunterHunted);
        Require(player->IsActiveQuest(KhadgarTask::HunterHunted), "Cordana did not offer Hunter: Hunted after the actual turn-in");
    }
    Require(!observer.GetQuestObjectiveData(SecondScryingQuest, SecondScryingCredit) && !PersonalAftermath(observer, Cordana),
        "Nearby party members shared the cinematic objective or private aftermath");
    std::cout << "PASS second scrying both factions, native courtyard playback, Cordana turn-in and Hunter: Hunted offer\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSecondScrying, false); }
