#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ScenePackets.h"
#include "ScriptsData.h"

void AddSC_wod_frostfire_ridge();
struct DurotanSceneInstancesTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(DurotanSceneInstancesTag); };
template struct FixtureAccess<DurotanSceneInstancesTag, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 MapId = 1116, Zone = 6720, QuestId = 34402, Ride = 158228, Scene = 594, Credit = 78407;
constexpr uint64 DurotanSpawn = 344679, ThrallSpawn = 344766;
Position const Midpoint(5509.0806f, 4751.0747f, 137.2248f, 0.0f);
Position const LastPathNode(5610.6201f, 4521.2402f, 119.76f, 0.0f);

uint32 RideSceneInstance(Player const& player)
{
    uint32 instance = 0;
    for (auto const& pair : player.*Access(DurotanSceneInstancesTag{}))
        if (pair.second == Scene)
            instance = std::max(instance, pair.first);
    return instance;
}

void LoadDurotanRide()
{
    LoadBarrensQuests(
#include "NativeDurotanRide.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344679,344766)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=34402");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34402");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=158228");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=594");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=594");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=158228");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_frostfire_ridge();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 345000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto const spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "The original ride actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "The original ride actor did not load");
    return actor;
}

void Departure(Player& player, uint32 instance)
{
    WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    packet.SceneInstanceID = instance;
    packet.Event = "DurotanDeparts";
    player.GetSession()->HandleSceneTriggerEvent(packet);
}

void CheckRide()
{
    LoadDurotanRide();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeDurotanRide.Baseline", false);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* durotan = FindActor(map, 78272, DurotanSpawn);
    auto* thrall = FindActor(map, 70859, ThrallSpawn);
    LootPlayer player(KeepSession(map, "Durotan Frostfire route probe"), map, 672, durotan->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(90);
    player.UpdateZone(Zone, 7765);
    player.SetPhaseId({3195}, false);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(33815);
    Accept(player, *durotan, QuestId);
    player.UpdateArea(Zone);
    Tick(player, 1000);
    auto const scene = RideSceneInstance(player);
    if (sConfigMgr->GetBoolDefault("NativeDurotanRide.MaskOnly", false))
    {
        Require(scene && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Credit) == 1,
            "The masks-only counterfactual did not reproduce premature native credit");
        std::cout << "EXPECTED COUNTERFACTUAL: unguarded 158228 awarded ride credit at Durotan before any movement\n";
        return;
    }
    Require(bool(scene) == !baseline && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Credit),
        "Accepting the ride either skipped the presentation or awarded the objective before travel");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: the original data suppress the native Durotan ride scene\n";
        return;
    }

    Move(player, Midpoint);
    Departure(player, scene);
    Tick(player, 1000);
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "A legitimate scene event at mid-route awarded the objective early");
    WorldPackets::Scene::SceneInstance presentation{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    presentation.SceneInstanceID = scene;
    player.GetSession()->HandleScenePlaybackComplete(presentation);
    sScriptMgr->OnUpdate(&player, 100);
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "Completing the scene mid-route awarded the objective early");
    Move(player, LastPathNode);
    sScriptMgr->OnUpdate(&player, 100);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Credit) == 1,
        "The same attempt did not award arrival at the original 26972 endpoint");
    player.SetPhaseId({3196}, false);
    Move(player, thrall->GetPosition());
    Reward(player, *thrall, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original Thrall did not reward the ride");

    LootPlayer retry(KeepSession(map, "Durotan abandoned ride probe"), map, 673, durotan->GetPosition());
    PrepareVisitor(retry, RACE_ORC);
    retry.SetLevel(90);
    retry.UpdateZone(Zone, 7765);
    retry.SetPhaseId({3195}, false);
    const_cast<RewardedQuestSet&>(retry.getRewardedQuests()).insert(33815);
    Accept(retry, *durotan, QuestId);
    retry.UpdateArea(Zone);
    Tick(retry, 1000);
    auto const abandonedScene = RideSceneInstance(retry);
    Require(abandonedScene, "The second native ride did not start");
    presentation.SceneInstanceID = abandonedScene;
    retry.GetSession()->HandleScenePlaybackComplete(presentation);
    WorldPackets::Quest::QuestLogRemoveQuest discard{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    discard.Entry = retry.FindQuestSlot(QuestId);
    retry.GetSession()->HandleQuestLogRemoveQuest(discard);
    Move(retry, LastPathNode);
    retry.SetQuestStatus(QuestId, QUEST_STATUS_INCOMPLETE);
    retry.SetQuestSlot(0, QuestId);
    retry.UpdateArea(Zone);
    Tick(retry, 1000);
    sScriptMgr->OnUpdate(&retry, 100);
    Require(!RideSceneInstance(retry) && !retry.GetQuestObjectiveData(QuestId, Credit),
        "A stale scene or an arrival without a valid start awarded the next attempt");
    Move(retry, durotan->GetPosition());
    retry.UpdateZone(Zone, 7765);
    Tick(retry, 1000);
    auto const renewedScene = RideSceneInstance(retry);
    Require(renewedScene > abandonedScene, "Returning to Durotan did not start a new ride in the current attempt");
    Move(retry, LastPathNode);
    Departure(retry, abandonedScene);
    Require(!retry.GetQuestObjectiveData(QuestId, Credit), "An old instance awarded credit in the new ride");
    Departure(retry, renewedScene);
    Tick(retry, 1000);
    Require(retry.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && retry.GetQuestObjectiveData(QuestId, Credit) == 1,
        "The authored Durotan departure at the actual endpoint did not award precisely one credit");
    sScriptMgr->OnPlayerLogout(&retry);
    std::cout << "PASS Durotan native ride, guarded departure, delayed arrival, abandon and Thrall reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckRide);
}