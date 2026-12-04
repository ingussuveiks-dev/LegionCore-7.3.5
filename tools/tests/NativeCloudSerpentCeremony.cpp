#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ArboretumSerpent.h"
#include "MiscPackets.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "TemporarySummon.h"

void AddSC_the_jade_forest();

namespace
{
using namespace ArboretumSerpent;
constexpr uint32 Elder = 58564, Hatching = 30142;
constexpr uint64 ElderSpawn = 226427;
constexpr std::array<uint32, 3> Deliveries{30139, 30140, 30141};
constexpr std::array<uint32, 3> Reins{85430, 79802, 85429};
constexpr std::array<uint32, 3> Serpents{58599, 58598, 58597};

struct CeremonyCleanup
{
    LootPlayer& Rider;
    Map& World;
    uint32 Quest;

    ~CeremonyCleanup()
    {
        Rider.CancelQuestObjects(Quest);
        World.RemoveAllObjectsInRemoveList();
    }
};

void LoadCeremony()
{
    LoadBarrensQuests(
#include "NativeCloudSerpentCeremony.inc"
        , 8);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=226427");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30188,31810,31811)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(30188,31810,31811)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(30188,31810,31811)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_jade_forest();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 401000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    sObjectMgr->LoadCreatures();
}

void TalkToElder(LootPlayer& player, Creature const& elder)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = elder.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void AdvanceCeremony(Map& map, LootPlayer& player, ObjectGuid windblade, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        auto controller = map.GetCreature(windblade);
        if (!controller)
            break;
        if (auto lens = player.GetViewpoint())
        {
            auto camera = lens->ToCreature();
            Require(camera && camera->GetEntry() == CeremonyCamera, "The ceremony replaced its original camera actor");
            auto const before = camera->GetPosition();
            camera->Update(100);
            map.MoveAllCreaturesInMoveList();
            auto const after = camera->GetPosition();
            if (before.GetExactDist(&after) > 0.1f &&
                !map.isInLineOfSight(before.GetPositionX(), before.GetPositionY(), before.GetPositionZ(),
                    after.GetPositionX(), after.GetPositionY(), after.GetPositionZ(), camera->GetPhases(), VMAP::ModelIgnoreFlags::Nothing))
            {
                std::cout << "Ceremony camera obstruction at " << after.GetPositionX() << ' ' << after.GetPositionY() << ' ' << after.GetPositionZ() << '\n';
                Require(false, "The ceremony camera crossed native scenery");
            }
        }
        controller->Update(100);
        map.RemoveAllObjectsInRemoveList();
    }
}

void CheckCeremony()
{
    LoadCeremony();
    int32 color = sConfigMgr->GetIntDefault("NativeCloudSerpentCeremony.Color", 0);
    Require(color >= 0 && color < int32(CeremonyQuests.size()), "Unknown fixture serpent color");
    uint32 const quest = CeremonyQuests[color];
    bool const baseline = sConfigMgr->GetBoolDefault("NativeCloudSerpentCeremony.Baseline", false);
    auto spawn = sObjectMgr->GetCreatureData(ElderSpawn);
    Require(spawn && spawn->mapid == MapId && spawn->id == Elder, "The original Elder Anli shrine placement was missing");
    Map map(MapId, 639, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    auto elder = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Elder, ElderSpawn));
    Require(elder && elder->GetAreaId() == 5931, "Elder Anli was outside the Arboretum shrine");
    LootPlayer player(KeepSession(map, "Serpent rider initiation"), map, 8681, elder->GetPosition());
    LootPlayer visitor(KeepSession(map, "Serpent shrine visitor"), map, 8682, elder->GetPosition());
    CeremonyCleanup cleanup{player, map, quest};
    CeremonyCleanup visitorCleanup{visitor, map, quest};
    auto faction = sFactionStore.LookupEntry(1271);
    Require(faction != nullptr, "The original Order of the Cloud Serpent faction was missing");
    for (auto participant : {&player, &visitor})
    {
        PrepareVisitor(*participant, RACE_HUMAN);
        participant->SetLevel(90);
        auto& history = const_cast<RewardedQuestSet&>(participant->getRewardedQuests());
        history.insert(Deliveries[color]);
        history.insert(Hatching);
        participant->GetReputationMgr().SetReputation(faction, 41999);
    }
    Accept(player, *elder, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "Anli admitted a trainee below Exalted");
    player.GetReputationMgr().SetReputation(faction, 42000);
    Accept(player, *elder, CeremonyQuests[(color + 1) % CeremonyQuests.size()]);
    Require(player.GetQuestStatus(CeremonyQuests[(color + 1) % CeremonyQuests.size()]) == QUEST_STATUS_NONE,
        "Anli offered a ceremony for a different delivered egg");
    if (!baseline && color == 0)
    {
        auto& history = const_cast<RewardedQuestSet&>(player.getRewardedQuests());
        history.insert(Deliveries[1]);
        history.insert(Deliveries[2]);
        Accept(player, *elder, CeremonyQuests[1]);
        Accept(player, *elder, CeremonyQuests[2]);
        Require(player.GetQuestStatus(CeremonyQuests[1]) == QUEST_STATUS_NONE &&
            player.GetQuestStatus(CeremonyQuests[2]) == QUEST_STATUS_NONE,
            "A legacy character with multiple deliveries was offered a different color");
    }

    Accept(player, *elder, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original color ceremony was not accepted");
    if (baseline)
    {
        Require(!player.GetViewpoint() && !Owned(player, CeremonyWindblade), "The prior build unexpectedly started the native initiation");
        std::cout << "EXPECTED COUNTERFACTUAL: Riding the Skies has no private ceremony or camera\n";
        return;
    }

    auto view = player.GetViewpoint();
    auto windblade = Owned(player, CeremonyWindblade);
    Require(view && windblade && view->GetEntry() == CeremonyCamera && player.m_seer == view &&
        view->CanTargetQuestObject(&player) && !view->CanTargetQuestObject(&visitor) && !visitor.GetViewpoint() &&
        Owned(player, Serpents[color]), "The original camera or color actor did not publish privately for the accepted ceremony");
    ObjectGuid const first = windblade->GetGUID();
    AdvanceCeremony(map, player, first, 42000);
    Require(!player.GetQuestObjectiveData(quest, CeremonyWindblade), "The partial ceremony awarded the final milestone");

    WorldPackets::Misc::FarSight leave{WorldPacket(CMSG_FAR_SIGHT)};
    leave.Enable = false;
    player.GetSession()->HandleFarSight(leave);
    AdvanceCeremony(map, player, first, 1000);
    Require(!player.GetViewpoint() && !map.GetCreature(first) && player.m_seer == &player &&
        player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Leaving the view retained its camera or completed the ceremony");

    TalkToElder(player, *elder);
    windblade = Owned(player, CeremonyWindblade);
    Require(windblade && windblade->GetGUID() != first && player.GetViewpoint(), "Anli did not replay the accepted initiation after leaving camera view");
    auto abandoned = windblade->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    map.RemoveAllObjectsInRemoveList();
    Require(!player.GetViewpoint() && !map.GetCreature(abandoned) && player.m_seer == &player &&
        player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "Abandoning left the prior ceremony camera active");

    Accept(player, *elder, quest);
    windblade = Owned(player, CeremonyWindblade);
    Require(windblade && windblade->GetGUID() != abandoned && !player.GetQuestObjectiveData(quest, CeremonyWindblade),
        "Reacceptance kept the prior ceremony or its credit");
    auto final = windblade->GetGUID();
    AdvanceCeremony(map, player, final, 85000);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, CeremonyWindblade) == 1 &&
        !player.GetViewpoint() && player.m_seer == &player && !map.GetCreature(final) && !visitor.GetViewpoint(),
        "The full native role and camera sequence did not complete and restore the player view");
    Reward(player, *elder, quest);
    Require(player.GetQuestRewardStatus(quest) && player.GetItemCount(Reins[color]) == 1,
        "Anli did not award the original color from its native 26972 quest package");
    visitor.GetReputationMgr().SetReputation(faction, 42000);
    Accept(visitor, *elder, quest);
    auto otherGuide = Owned(visitor, CeremonyWindblade);
    Require(otherGuide && visitor.GetViewpoint() && !player.GetViewpoint(), "The second trainee lacked their independent camera");
    auto const leaving = otherGuide->GetGUID();
    visitor.RemoveFromWorld();
    map.RemoveAllObjectsInRemoveList();
    Require(!visitor.GetViewpoint() && visitor.m_seer == &visitor && !map.GetCreature(leaving),
        "Leaving the world with the ceremony active retained the viewpoint or actors");
    std::cout << "PASS private native ceremony and camera, voluntary exit and retry, three-part admission and original reins reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckCeremony, false);
}
