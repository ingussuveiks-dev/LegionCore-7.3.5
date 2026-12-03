#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "MovementPackets.h"
#include "ScenePackets.h"

void AddSC_wod_dark_portal();

struct SceneInstancesTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(SceneInstancesTag); };
template struct FixtureAccess<SceneInstancesTag, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 MapId = 1265, Zone = 7025, Halls = 7042, Boss = 79702;
constexpr uint32 Reveal = 801, RevealAura = 163772;
constexpr uint64 BossSpawn = 258918, ReceiverSpawn = 259057;
Position const QuarryExit(4519.2f, -2294.0f, 33.8118f, 1.343904f);

uint32 Instance(Player const& player, uint32 scene)
{
    uint32 instance = 0;
    for (auto const& pair : player.*Access(SceneInstancesTag{}))
        if (pair.second == scene)
            instance = std::max(instance, pair.first);
    return instance;
}

void LoadKelidan()
{
    LoadBarrensQuests(
#include "NativeKelidanExit.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(258900,258918,259057,259655)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34436,34741)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34436,34741)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=79702");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (161119,161140,161183,163772)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(672,673,686,801)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(672,673,686,801)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    sScriptMgr->SwapScriptContext(true);
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(10000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto const spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == MapId, "The original Keli'dan quest actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "The original Keli'dan actor did not load");
    return actor;
}

void Trigger(Player& player, uint32 instance, char const* event)
{
    WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    packet.SceneInstanceID = instance;
    packet.Event = event;
    player.GetSession()->HandleSceneTriggerEvent(packet);
}

void CheckRoute(bool horde, bool baseline)
{
    uint32 const quest = horde ? 34741 : 34436;
    uint32 const departure = horde ? 686 : 673;
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* giver = FindActor(map, horde ? 79675 : 79537, horde ? 258900 : 259655);
    auto* boss = FindActor(map, Boss, BossSpawn);
    auto* receiver = FindActor(map, 78562, ReceiverSpawn);
    LootPlayer player(KeepSession(map, "Keli'dan quest route probe"), map, horde ? 622 : 621, giver->GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(90);
    player.UpdateZone(Zone, Halls);
    player.SetPhaseId({3356,3394}, false);
    player.SetPhaseMask(giver->GetPhaseMask(), false);
    Trigger(player, 999, "Teleport");
    Require(!Instance(player, departure) && !Instance(player, Reveal) && !player.IsBeingTeleportedNear(), "A visitor received quest scenes or passage without an accepted quest");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(horde ? 34740 : 34434);
    Accept(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original quest actor did not accept the faction variant");
    player.UpdateArea(Halls);
    Require(bool(Instance(player, departure)) == !baseline && !Instance(player, horde ? 673 : 686) && !Instance(player, Reveal),
        "The faction departure or pre-victory reveal state is incorrect");

    Move(player, boss->GetPosition());
    player.SetPhaseMask(boss->GetPhaseMask(), false);
    player.UpdateZone(Zone, Halls);
    player.SetPhaseId({3356,3394}, false);
    if (!baseline)
    {
        player.SetQuestStatus(quest, QUEST_STATUS_COMPLETE);
        player.UpdateArea(Halls);
        Trigger(player, Instance(player, Reveal), "Teleport");
        Require(!player.IsBeingTeleportedNear(), "A stale zero-credit completion permitted escape");
        player.SetQuestStatus(quest, QUEST_STATUS_INCOMPLETE);
        player.UpdateArea(Halls);
    }

    boss->LowerPlayerDamageReq(uint32(boss->GetMaxHealth()));
    boss->SetLootRecipient(&player);
    if (horde)
    {
        LootPet pet(player, map);
        pet.Kill(boss, false);
    }
    else
        player.Kill(boss, false);
    Tick(player, 1000);
    Require(boss->isDead(false) && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, Boss) == 1,
        "Native boss death failed to award the player's one quest credit");
    player.UpdateArea(Halls);
    auto const instance = Instance(player, Reveal);
    Require(bool(instance) == !baseline && !Instance(player, departure), "The proper victory scene did not replace the departure scene");
    if (baseline)
        return;

    Trigger(player, instance + 100, "Teleport");
    Require(!player.IsBeingTeleportedNear(), "A foreign scene instance started the cave exit");
    if (!horde)
        Trigger(player, instance, "Teleport");
    else
    {
        WorldPackets::Scene::SceneInstance cancel{WorldPacket(CMSG_SCENE_PLAYBACK_CANCELED)};
        cancel.SceneInstanceID = instance;
        player.GetSession()->HandleScenePlaybackCanceled(cancel);
    }
    Require(player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(&QuarryExit) < 0.1f, "The admitted scene receipt did not request its original exit");
    WorldPackets::Movement::MoveTeleportAck arrival{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    arrival.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(arrival);
    Require(!player.IsBeingTeleportedNear() && player.GetExactDist(&QuarryExit) < 0.1f, "The native exit acknowledgement did not land outside the cave");
    Trigger(player, instance, "Teleport");
    Require(!player.IsBeingTeleportedNear(), "A stale scene callback repeated the exit");
    player.SetPhaseId({3334,3268}, false);
    player.SetPhaseMask(receiver->GetPhaseMask(), false);
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original Blackrock Khadgar would not reward the quest");
}

void CheckKelidan()
{
    LoadKelidan();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeKelidanExit.Baseline", false);
    CheckRoute(false, baseline);
    CheckRoute(true, baseline);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: both quests receive kill credit while the original area masks suppress all restored scenes\n" :
        "PASS Keli'dan two factions, player and pet kills, departure, guarded scene or skip, native arrival and Khadgar reward\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckKelidan);
}