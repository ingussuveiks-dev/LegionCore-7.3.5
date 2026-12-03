#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "ScenePackets.h"
#include "ScriptSystem.h"
#include "TanaanKhadgarEscort.h"

void AddSC_wod_dark_portal();
struct BridgeSceneInstancesTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(BridgeSceneInstancesTag); };
template struct FixtureAccess<BridgeSceneInstancesTag, &Player::m_sceneInstanceID>;

namespace
{
using namespace TanaanKhadgarEscort;
constexpr uint32 Zone = 7025, Scene = 727, SceneAura = 163023, Controller = 161899;
constexpr uint32 StaticKhadgar = 78560;
constexpr uint64 Offer = 258628, Receiver = 258695;
Position const End(4229.69f, -2812.86f, 17.2561f, 0.0f);

void LoadBridge()
{
    LoadBarrensQuests(
#include "NativeTanaanKhadgarBridge.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(258628,258695)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_waypoint AS SELECT * FROM legion_world.script_waypoint WHERE entry=80244");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=34425");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34425");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=80244");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (163023,161899)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=727");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=727");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger=165867");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=163023");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    sScriptMgr->SwapScriptContext(true);
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sScriptSystemMgr->LoadScriptWaypoints();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint64 guid)
{
    auto const spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == StaticKhadgar, "The original Khadgar quest actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, StaticKhadgar, guid));
    Require(actor && actor->IsAlive(), "The original Khadgar actor did not load");
    return actor;
}

void Pump(LootPlayer& player, uint32 duration)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto* actor = Owned(player, Khadgar))
            actor->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void CheckRoute()
{
    LoadBridge();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeKhadgarBridge.Baseline", false);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* giver = FindActor(map, Offer);
    auto* receiver = FindActor(map, Receiver);
    LootPlayer player(KeepSession(map, "Khadgar bridge probe"), map, 650, giver->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    player.SetPhaseId({3266,3267}, false);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(34423);
    Accept(player, *giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original Khadgar did not accept the quest");
    Position const origin = giver->GetPosition();
    for (Position const* p : {&origin, &FirstWaypoint, &End})
    {
        Move(player, *p);
        std::cout << "area " << player.GetAreaId() << " at " << p->GetPositionX() << ',' << p->GetPositionY() << std::endl;
    }
    Move(player, origin);
    player.UpdateZone(Zone, TarThogBridge);
    Pump(player, 3000);
    Require(player.HasSceneStatus(Scene, SCENE_LAUNCH) == !baseline, "The area published the bridge scene in the wrong quest state");
    if (baseline)
    {
        player.UpdateArea(TrainingGrounds);
        Pump(player, 3000);
        Require(!player.HasAura(Controller) && !Owned(player, Khadgar), "The original masks unexpectedly published the escort");
        std::cout << "EXPECTED COUNTERFACTUAL: the original bridge and training masks suppress the native approach\n";
        return;
    }

    auto* actor = Owned(player, Khadgar);
    Require(actor && actor->ToTempSummon() && IsEscort(*actor->ToTempSummon(), player), "The original scene did not publish the scoped Khadgar summon");
    auto const escortGuid = actor->GetGUID();
    uint32 instance = 0;
    for (auto const& pair : player.*Access(BridgeSceneInstancesTag{}))
        if (pair.second == Scene)
            instance = std::max(instance, pair.first);
    Require(instance, "The bridge scene instance was not issued");
    WorldPackets::Scene::SceneInstance presentation{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    presentation.SceneInstanceID = instance;
    player.GetSession()->HandleScenePlaybackComplete(presentation);
    Require(player.HasSceneStatus(Scene, SCENE_COMPLETE) && player.HasAura(165867), "The authored bridge event did not apply its destruction marker");
    player.CastSpell(&player, Summon, true);
    Pump(player, 1000);
    Require(Owned(player, Khadgar) && Owned(player, Khadgar)->GetGUID() == escortGuid, "A duplicate summon replaced the escort");
    Move(player, FirstWaypoint);
    Pump(player, 9000);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Khadgar credited without the player at the last waypoint");
    Move(player, End);
    Pump(player, 10000);
    Require(player.GetQuestObjectiveData(QuestId, Khadgar) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "Khadgar did not award native escort credit at the original final waypoint");
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original receiver did not reward the escort");
    LootPlayer second(KeepSession(map, "Khadgar training-ground retry probe"), map, 651, FirstWaypoint);
    PrepareVisitor(second, RACE_ORC);
    second.SetLevel(90);
    Require(!Owned(second, Khadgar), "A visitor without the quest gained the training grounds escort");
    second.SetQuestStatus(QuestId, QUEST_STATUS_INCOMPLETE);
    second.SetQuestSlot(0, QuestId);
    second.UpdateZone(Zone, TrainingGrounds);
    second.SetPhaseId({3266,3267}, false);
    Pump(second, 1000);
    auto* recovery = Owned(second, Khadgar);
    Require(second.HasAura(Controller) && recovery && recovery->ToTempSummon() && IsEscort(*recovery->ToTempSummon(), second),
        "The training grounds did not start its native retry summon");
    ObjectGuid const firstAttempt = recovery->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest discard{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    discard.Entry = second.FindQuestSlot(QuestId);
    second.GetSession()->HandleQuestLogRemoveQuest(discard);
    Pump(second, 1000);
    Require(second.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !Owned(second, Khadgar), "The abandoned quest retained the personal escort");
    const_cast<RewardedQuestSet&>(second.getRewardedQuests()).insert(34423);
    Move(second, origin);
    second.UpdateZone(Zone, TarThogBridge);
    second.SetPhaseId({3266,3267}, false);
    Accept(second, *giver, QuestId);
    Move(second, FirstWaypoint);
    second.UpdateZone(Zone, TrainingGrounds);
    Pump(second, 1000);
    auto* renewed = Owned(second, Khadgar);
    Require(renewed && renewed->GetGUID() != firstAttempt && !second.GetQuestObjectiveData(QuestId, Khadgar),
        "Abandon and re-accept reused the stale attempt or awarded credit before arrival");
    std::cout << "PASS Khadgar authored bridge event, private escort, guarded endpoint, receiver, training-ground summon and re-acceptance\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckRoute);
}