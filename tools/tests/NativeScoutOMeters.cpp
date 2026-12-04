#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DominationPointSiege.h"
#include "ScenePackets.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

void AddSC_krasarang_wilds();
struct ScoutSceneInstances { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(ScoutSceneInstances); };
template struct FixtureAccess<ScoutSceneInstances, &Player::m_sceneInstanceID>;

namespace
{
using DominationPointSiege::Operation;
using DominationPointSiege::Operations;
constexpr uint32 QuestId = DominationPointSiege::Quest;

void LoadScouts()
{
    LoadBarrensQuests(
#include "NativeScoutOMeters.inc"
        , 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=203994 OR guid BETWEEN 910930 AND 910932");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=32143");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=32143");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(81,117,118,123)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(117,118,123)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellScene();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DominationPointSiege::Map,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DominationPointSiege::Map,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_krasarang_wilds();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "A verified Shieldwall actor was missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DominationPointSiege::Map, entry, spawn));
    Require(actor && actor->IsAlive(), "A verified Shieldwall actor did not publish");
    return *actor;
}

void VisitScout(LootPlayer& player, Creature& scout)
{
    Move(player, scout.GetPosition());
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    Require(player.GetZoneId() == DominationPointSiege::Zone, "The authored scout was outside Krasarang Wilds");
}

void Click(LootPlayer& player, Creature& scout)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = scout.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

uint32 Active(LootPlayer& player, Operation const& operation)
{
    uint32 instance = 0;
    for (auto const& [id, scene] : player.*Access(ScoutSceneInstances{}))
        if (scene == operation.Scene)
        {
            Require(!instance, "The same physical scout started overlapping scene instances");
            instance = id;
        }
    return instance;
}

void Trigger(LootPlayer& player, uint32 instance, char const* name)
{
    WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    packet.SceneInstanceID = instance;
    packet.Event = name;
    player.GetSession()->HandleSceneTriggerEvent(packet);
}

void Finish(LootPlayer& player, uint32 instance, bool cancel = false)
{
    WorldPackets::Scene::SceneInstance packet{WorldPacket(cancel ? CMSG_SCENE_PLAYBACK_CANCELED : CMSG_SCENE_PLAYBACK_COMPLETE)};
    packet.SceneInstanceID = instance;
    if (cancel)
        player.GetSession()->HandleScenePlaybackCanceled(packet);
    else
        player.GetSession()->HandleScenePlaybackComplete(packet);
}

void CheckScouts()
{
    LoadScouts();
    Map map(DominationPointSiege::Map, 334, 0, DIFFICULTY_NONE);
    Creature& giver = Actor(map, 67976, 203994);
    LootPlayer player(KeepSession(map, "Shieldwall's Kind of Magic native probe"), map, 773, giver.GetPosition());
    LootPlayer outsider(KeepSession(map, "Unenrolled Siege-o-Matic observer"), map, 774, giver.GetPosition());
    for (LootPlayer* visitor : {&player, &outsider})
    {
        PrepareVisitor(*visitor, RACE_HUMAN);
        visitor->SetLevel(90);
    }
    Accept(player, giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original Tinkmaster did not offer A Kind of Magic");
    Operation const legacyScene{0, 0, 81, 0, 0};
    Position scenePosition = player.GetPosition();
    player.SendSpellScene(legacyScene.Scene, nullptr, true, &scenePosition);
    uint32 legacy = Active(player, legacyScene);
    Require(legacy, "The retained ordinary spell scene did not publish");
    Finish(player, legacy, true);
    Require(player.HasSceneStatus(legacyScene.Scene, SCENE_COMPLETE), "The legacy spell scene cancel semantics were changed");

    Operation const& demolishers = Operations[0];
    Creature& first = Actor(map, demolishers.Scout, demolishers.Spawn);
    VisitScout(outsider, first);
    Click(outsider, first);
    Require(!Active(outsider, demolishers), "An unaccepted quest started a private scout scene");
    Click(player, first);
    Require(!Active(player, demolishers), "A distant click started the scout scene");
    VisitScout(player, first);
    Click(player, first);
    Click(player, first);
    uint32 instance = Active(player, demolishers);
    Require(instance && !player.GetQuestObjectiveData(QuestId, demolishers.Scout), "The real scout did not start a separate, uncredited local playback");
    Trigger(player, instance, "demolisher2 - destroy");
    Trigger(player, instance, "complete");
    player.Unit::Update(10000);
    Finish(player, instance);
    Require(!player.GetQuestObjectiveData(QuestId, demolishers.Scout), "A premature or out-of-order demolisher receipt awarded credit");

    Click(player, first);
    uint32 retry = Active(player, demolishers);
    Require(retry && retry != instance, "The failed playback did not leave the original scout available for retry");
    Trigger(player, retry, "demolisher1 - destroy");
    Trigger(player, retry, "demolisher2 - destroy");
    player.Unit::Update(10000);
    Finish(player, retry, true);
    Require(!player.GetQuestObjectiveData(QuestId, demolishers.Scout), "Canceling a fully received demolition scene awarded credit");

    Click(player, first);
    retry = Active(player, demolishers);
    Trigger(player, retry, "demolisher1 - destroy");
    Trigger(player, retry, "demolisher2 - destroy");
    player.Unit::Update(10000);
    Finish(player, retry);
    Finish(player, retry);
    Require(player.GetQuestObjectiveData(QuestId, demolishers.Scout) == 1 && !Active(player, demolishers),
        "The two real demolition cues and completion did not record one native credit");

    Operation const& wolves = Operations[1];
    Creature& second = Actor(map, wolves.Scout, wolves.Spawn);
    VisitScout(player, second);
    Click(player, second);
    instance = Active(player, wolves);
    for (char const* event : {"wolf1", "wolf1", "wolf2", "wolf3", "wolf4", "wolf5"})
        Trigger(player, instance, event);
    player.Unit::Update(10000);
    Finish(player, instance);
    Require(player.GetQuestObjectiveData(QuestId, wolves.Scout) == 1, "The five authored wolf receipts did not record their distinct credit");

    Operation const& bombs = Operations[2];
    Creature& third = Actor(map, bombs.Scout, bombs.Spawn);
    VisitScout(player, third);
    Click(player, third);
    instance = Active(player, bombs);
    Finish(player, instance);
    Require(!player.GetQuestObjectiveData(QuestId, bombs.Scout), "The bomb credit arrived before the client's actual stockpile playback");
    Click(player, third);
    instance = Active(player, bombs);
    player.Unit::Update(10000);
    Finish(player, instance, true);
    Require(!player.GetQuestObjectiveData(QuestId, bombs.Scout), "A canceled stockpile playback counted as a blast");
    Click(player, third);
    instance = Active(player, bombs);
    player.Unit::Update(10000);
    Finish(player, instance);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, bombs.Scout) == 1 &&
        !Active(player, bombs), "The correctly completed bomb playback did not complete the native quest");
    Reward(player, player, QuestId);
    Require(player.IsQuestRewarded(QuestId) && player.FindQuestSlot(QuestId) >= MAX_QUEST_LOG_SIZE,
        "The ordinary quest tracker could not reward the Shieldwall daily");
    std::cout << "PASS native Domination Point scout positions, three client scene protocols, safe cancellation and tracker reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckScouts, false);
}
