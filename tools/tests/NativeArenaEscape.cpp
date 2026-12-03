#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "EventObject.h"
#include "EventObjectData.h"
#include "MovementPackets.h"
#include "ScenePackets.h"
#include "ScriptsData.h"
#include "SmartScriptMgr.h"

void AddSC_wod_dark_portal();
void AddSC_SmartScripts();
struct ArenaSceneInstancesTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(ArenaSceneInstancesTag); };
template struct FixtureAccess<ArenaSceneInstancesTag, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 MapId = 1265, Zone = 7025, QuestId = 34429;
constexpr uint32 Enter = 82139, Escape = 82140, Hidden = 82142, Visible = 82066;
constexpr uint32 EnterScene = 795, EscapeScene = 796;
Position const Center(4402.40283f, -2826.07812f, 5.3684f, 0.0f);
Position const Cave(4511.50244f, -2643.04858f, 1.54061f, 0.0f);

uint32 Instance(Player const& player, uint32 scene)
{
    uint32 instance = 0;
    for (auto const& pair : player.*Access(ArenaSceneInstancesTag{}))
        if (pair.second == scene)
            instance = std::max(instance, pair.first);
    return instance;
}

void LoadArena()
{
    LoadBarrensQuests(
#include "NativeArenaEscape.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(258695,258745,258885)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=34429");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34429");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (165271,165549,166216)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(795,796)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(795,796)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=165265");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry IN(165271,165549,166216)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger=165549");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=167960");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject AS SELECT * FROM legion_world.eventobject WHERE guid=410233");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject_template AS SELECT * FROM legion_world.eventobject_template WHERE entry=600");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=600 AND source_type=13");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellTargetPositions();
    HashMapHolder<EventObject>::SetSize(500000);
    sEventObjectDataStore->LoadEventObjectTemplates();
    sEventObjectDataStore->LoadEventObjects();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300100);
    HashMapHolder<Pet>::SetSize(10000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto const spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "An original arena actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "An original arena actor did not load");
    return actor;
}

void Trigger(Player& player, uint32 instance, char const* event)
{
    WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    packet.SceneInstanceID = instance;
    packet.Event = event;
    player.GetSession()->HandleSceneTriggerEvent(packet);
}

void MoveArenaPlayer(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void CheckArena()
{
    LoadArena();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeArenaEscape.Baseline", false);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    Group group;
    auto* giver = FindActor(map, 78560, 258695);
    auto* brawler = FindActor(map, 82057, 258745);
    auto* receiver = FindActor(map, 78561, 258885);
    LootPlayer player(KeepSession(map, "Kargath arena native probe"), map, 682, giver->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    player.UpdateZone(Zone, Zone);
    player.SetPhaseId({3266}, false);
    Accept(player, *giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original Khadgar did not admit the arena quest");
    player.UpdateArea(Zone);
    auto const entrance = Instance(player, EnterScene);
    Require(bool(entrance) == !baseline && !Instance(player, EscapeScene), "The entrance/escape scene timing is wrong at acceptance");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: the original contradictory masks suppress the entry scene\n";
        return;
    }

    Trigger(player, entrance, "Credit");
    Require(!player.GetQuestObjectiveData(QuestId, Enter), "The entry scene issued a credit outside the arena");
    MoveArenaPlayer(player, Center);
    Trigger(player, entrance, "Phase");
    Require(player.HasAura(166216), "The authored Phase trigger did not apply native arena phasing");
    Trigger(player, entrance, "Credit");
    Require(player.GetQuestObjectiveData(QuestId, Enter) == 1, "The authored in-arena Credit event did not acknowledge admission");
    MoveArenaPlayer(player, Cave);
    player.CastSpell(&player, 165265, true);
    Tick(player, 200);
    Require(!player.GetQuestObjectiveData(QuestId, Escape), "Arriving in the cave without surviving the arena awarded escape credit");
    MoveArenaPlayer(player, Center);
    player.SetPhaseId({3314}, false);

    LootPlayer partner(KeepSession(map, "Kargath arena group probe"), map, 683, giver->GetPosition());
    PrepareVisitor(partner, RACE_HUMAN);
    partner.SetLevel(90);
    partner.UpdateZone(Zone, Zone);
    partner.SetPhaseId({3266}, false);
    Accept(partner, *giver, QuestId);
    partner.UpdateArea(Zone);
    auto const partnerEntrance = Instance(partner, EnterScene);
    Require(partnerEntrance, "The second active quest did not publish its own entrance");
    MoveArenaPlayer(partner, Center);
    Trigger(partner, partnerEntrance, "Phase");
    Trigger(partner, partnerEntrance, "Credit");
    partner.SetPhaseId({3314}, false);
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(2001, 0);
    for (auto* member : {&player, &partner})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }

    for (int32 kill = 1; kill <= 99; ++kill)
    {
        Require(brawler->IsAlive(), "The original combatant did not respawn in the native arena");
        brawler->LowerPlayerDamageReq(uint32(brawler->GetMaxHealth()));
        brawler->SetLootRecipient(&player);
        if (kill == 1)
        {
            LootPet pet(player, map);
            pet.Kill(brawler, false);
        }
        else
            player.Kill(brawler, false);
        Tick(player, 100);
        Require(brawler->isDead(false) && player.GetQuestObjectiveData(QuestId, Visible) == kill &&
            player.GetQuestObjectiveData(QuestId, Hidden) == kill, "The real arena death did not advance both counters once");
        Require(partner.GetQuestObjectiveData(QuestId, Visible) == kill && partner.GetQuestObjectiveData(QuestId, Hidden) == kill,
            "Eligible nearby group participants did not each receive exactly one credit");
        if (kill != 99)
        {
            brawler->Respawn(true);
            brawler->Respawn(false, 0);
        }
    }

    Tick(player, 200);
    auto const escape = Instance(player, EscapeScene);
    Require(escape && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The 99th native death did not start the authored escape");
    Trigger(player, escape, "Credit");
    Require(!player.GetQuestObjectiveData(QuestId, Escape), "The escape scene credited the player while still in the ring");
    Trigger(player, escape, "Update");
    Tick(player, 200);
    Require(player.IsBeingTeleportedNear(), "The authored arena staging teleport was not requested");
    WorldPackets::Movement::MoveTeleportAck arrival{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    arrival.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(arrival);
    Require(!player.IsBeingTeleportedNear() && player.GetExactDist(4406.44f, -2832.71f, 4.72191f) < 0.1f,
        "The native staging acknowledgement did not land at the authored position");
    Trigger(player, escape, "Hundred");
    Trigger(player, escape, "Hundred");
    Require(player.GetQuestObjectiveData(QuestId, Visible) == 100 && player.GetQuestObjectiveData(QuestId, Hidden) == 99,
        "The authored final count was missing or duplicated");
    MoveArenaPlayer(player, Cave);
    Trigger(player, escape, "Credit");
    Require(!partner.GetQuestObjectiveData(QuestId, Escape), "A party member still in the ring received escape credit");
    Tick(player, 1000);
    Require(player.GetQuestObjectiveData(QuestId, Escape) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The final path nodes did not accept the legitimate cave arrival");
    player.SetPhaseId({3790}, false);
    MoveArenaPlayer(player, receiver->GetPosition());
    Reward(player, *receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original Khadgar did not reward the arena quest");
    Require(partner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The second player did not keep an independent escape objective");
    // Reproduce an older saved run that had the real visible count but missed the hidden one.
    auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
    for (auto const& objective : quest->GetObjectives())
        if (objective.ObjectID == Hidden)
            partner.SetQuestObjectiveData(quest, &objective, 0);
    auto row = sEventObjectDataStore->GetEventObjectData(410233);
    Require(row && row->id == 600, "The original cave event object is missing");
    MoveArenaPlayer(partner, row->Pos);
    auto event = ObjectAccessor::GetObjectInWorld(ObjectGuid::Create<HighGuid::EventObject>(MapId, 600, 410233), static_cast<EventObject*>(nullptr));
    Require(event && event->IsInWorld(), "The original cave event object did not load");
    event->Update(100);
    Tick(partner, 500);
    Require(partner.GetQuestObjectiveData(QuestId, Hidden) == 99 && partner.GetQuestObjectiveData(QuestId, Escape) == 1 &&
        partner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The real cave event did not recover and credit the second eligible arrival");
    player.SetGroup(nullptr);
    partner.SetGroup(nullptr);
    std::cout << "PASS Kargath native entrance, player/pet and group kills, 99 hidden credits, authored Hundred, guarded cave exit and Khadgar\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckArena);
}
