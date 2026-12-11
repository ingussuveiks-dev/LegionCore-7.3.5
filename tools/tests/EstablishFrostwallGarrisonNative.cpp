#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Garrison.h"
#include "GarrisonMgr.h"
#include "ScriptsData.h"

void AddSC_garrison_general();

namespace
{
constexpr uint32 Frostfire = 1116, Zone = 6720, Valley = 7004, QuestId = 34378, AllianceQuest = 34586;
constexpr uint32 Surveyor = 233664, SurveyorGuid = 129531, Gazlowe = 78466, FrostwallGazlowe = 344918;
constexpr uint32 ValleyGazlowe = 344774;
constexpr uint32 ConstructionScene = 833, FirstTime = 175536;

void LoadEstablishGarrison()
{
    auto const questCount = WorldDatabase.Query("SELECT COUNT(*), MAX(ID) FROM quest_template WHERE ID IN(34364,34375,34376,34378,34586,34765,36793) OR ID IN (SELECT QuestID FROM mission_quest_link)");
    Require(bool(questCount), "The garrison mission quest dependencies are missing");
    LoadBarrensQuests(
#include "NativeEstablishGarrison.inc"
        , questCount->Fetch()[0].GetUInt32(), questCount->Fetch()[1].GetUInt32());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (168116,175536)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=833");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=833");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=161033");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=129531");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344774,344918)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN (34378,34586)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN (34378,34586)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions "
        "WHERE zoneId=6720 AND entry IN(6,11,12,13)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6720 AND SourceEntry IN(6,11,12,13)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=34378)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, SurveyorGuid + 1);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, FrostwallGazlowe + 1);
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGarrisonMgr.Initialize();
}

void CheckEstablishGarrison()
{
    LoadEstablishGarrison();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeEstablishGarrison.Baseline", false);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Frostfire,{}},{1152,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Frostfire,{}},{1152,{}}});
    Map map(Frostfire, 300, 0, DIFFICULTY_NONE);
    auto const spawn = sObjectMgr->GetGOData(SurveyorGuid);
    Require(spawn && spawn->id == Surveyor, "The original Master Surveyor placement is missing");
    Position const site(spawn->posX, spawn->posY, spawn->posZ, spawn->orientation);
    map.LoadGrid(site.GetPositionX(), site.GetPositionY());
    auto* surveyor = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Frostfire, Surveyor, SurveyorGuid));
    Require(surveyor && surveyor->GetGOInfo()->spellCaster.spell == 161033, "The original Master Surveyor spell is not available");
    LootPlayer horde(KeepSession(map, "Horde Master Surveyor probe"), map, 602, site);
    PrepareVisitor(horde, RACE_ORC);
    horde.SetLevel(90);
    horde.SetPhaseId({3197,3887}, false);
    horde.UpdateZone(Zone, Valley);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = surveyor->GetGUID();
    auto click = [&use](LootPlayer& player)
    {
        player.GetSession()->HandleGameObjectUse(use);
        player.Unit::Update(1000);
    };
    if (!baseline)
    {
        click(horde);
        Require(horde.GetGarrisonPtr()->GetGarrisonMapID() == -1 && horde.GetQuestStatus(QuestId) == QUEST_STATUS_NONE,
            "An inactive quest could build a garrison");
    }
    horde.SetQuestStatus(QuestId, QUEST_STATUS_INCOMPLETE);
    horde.SetQuestSlot(0, QuestId);
    Require(horde.GetGarrisonPtr()->GetGarrisonMapID() == -1, "The staged character already has a garrison");
    if (!baseline)
    {
        horde.SetPhaseId({1}, false);
        click(horde);
        Require(horde.GetGarrisonPtr()->GetGarrisonMapID() == -1 && !horde.GetQuestObjectiveData(QuestId, 79757),
            "A survey stand in a different phase awarded progress");
        horde.SetPhaseId({3197,3887}, false);
        Move(horde, Position(site.GetPositionX() + 14.0f, site.GetPositionY(), site.GetPositionZ(), site.GetOrientation()));
        click(horde);
        Require(horde.GetGarrisonPtr()->GetGarrisonMapID() == -1 && !horde.GetQuestObjectiveData(QuestId, 79757),
            "A distant survey stand awarded progress");
        Move(horde, site);
        horde.UpdateZone(Zone, Valley);
    }
    click(horde);
    std::cout << "survey status=" << horde.GetQuestStatus(QuestId) << " credit=" << horde.GetQuestObjectiveData(QuestId,79757)
        << " garrison=" << horde.GetGarrisonPtr()->GetGarrisonMapID() << " marker=" << horde.HasAura(FirstTime)
        << " scene=" << horde.HasSceneStatus(ConstructionScene,SCENE_LAUNCH) << std::endl;
    Require(horde.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && horde.GetQuestObjectiveData(QuestId,79757) == 1,
        "The real surveyor use failed to record the original quest credit");
    Require(horde.GetGarrisonPtr()->GetGarrisonMapID() == 1152, "Master Surveyor did not construct a level one garrison");
    Require(horde.HasAura(FirstTime) == !baseline && horde.HasSceneStatus(ConstructionScene,SCENE_LAUNCH) == !baseline,
        "Unexpected marker or construction scene receipt");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: the original survey creates the garrison before the quest credit and never publishes the construction scene\n";
        return;
    }

    horde.CompleteActiveSpellScene(ConstructionScene);
    click(horde);
    Require(horde.GetGarrisonPtr()->GetGarrisonMapID() == 1152 && horde.GetQuestObjectiveData(QuestId,79757) == 1 &&
        horde.HasSceneStatus(ConstructionScene,SCENE_COMPLETE), "A duplicate survey replayed construction or changed the credit");

    LootPlayer hordeRetry(KeepSession(map, "Horde completed survey recovery probe"), map, 603, site);
    PrepareVisitor(hordeRetry, RACE_ORC);
    hordeRetry.SetLevel(90);
    hordeRetry.SetPhaseId({3197,3887}, false);
    hordeRetry.UpdateZone(Zone, Valley);
    hordeRetry.SetQuestStatus(QuestId, QUEST_STATUS_COMPLETE);
    hordeRetry.SetQuestSlot(0, QuestId);
    click(hordeRetry);
    Require(hordeRetry.GetGarrisonPtr()->GetGarrisonMapID() == -1, "An old zero-credit quest created a garrison");
    hordeRetry.SetQuestStatus(QuestId, QUEST_STATUS_INCOMPLETE);
    hordeRetry.KilledMonsterCredit(79757);
    Require(hordeRetry.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && hordeRetry.GetGarrisonPtr()->GetGarrisonMapID() == -1,
        "The existing credit fixture did not establish the completion checkpoint");
    click(hordeRetry);
    Require(hordeRetry.GetGarrisonPtr()->GetGarrisonMapID() == 1152 && hordeRetry.HasSceneStatus(ConstructionScene, SCENE_LAUNCH),
        "The actual surveyor did not recover an already credited quest before reward");

    LootPlayer alliance(KeepSession(map, "Native Alliance shared credit probe"), map, 604, site);
    PrepareVisitor(alliance, RACE_HUMAN);
    alliance.SetLevel(90);
    alliance.SetQuestStatus(AllianceQuest, QUEST_STATUS_INCOMPLETE);
    alliance.SetQuestSlot(0, AllianceQuest);
    alliance.CastSpell(&alliance, 161033, true);
    alliance.Unit::Update(1000);
    Require(alliance.GetQuestStatus(AllianceQuest) == QUEST_STATUS_COMPLETE && alliance.GetQuestObjectiveData(AllianceQuest,79757) == 1 &&
        alliance.GetGarrisonPtr()->GetGarrisonMapID() == -1 && !alliance.HasSceneStatus(ConstructionScene, SCENE_LAUNCH),
        "The shared Alliance spell changed its native credit or gained Horde construction");
    LootPlayer traveler(KeepSession(map, "Horde Frostwall transfer probe"), map, 605, site);
    PrepareVisitor(traveler, RACE_ORC);
    traveler.SetLevel(90);
    auto const starterData = sObjectMgr->GetCreatureData(ValleyGazlowe);
    Require(starterData && starterData->id == Gazlowe && starterData->mapid == Frostfire,
        "Frostwall's original field Gazlowe placement is missing");
    map.LoadGrid(starterData->posX, starterData->posY);
    auto* starter = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Frostfire, Gazlowe, ValleyGazlowe));
    Require(starter, "Frostwall's original field Gazlowe failed to load");
    traveler.SetRewardedQuest(34364);
    Move(traveler, *starter);
    traveler.UpdateZone(Zone, Valley);
    traveler.GetPhaseMgr().Recalculate();
    traveler.GetPhaseMgr().Update();
    Require(traveler.InSamePhase(starter), "Gazlowe is outside the Horde introduction phase");
    Accept(traveler, *starter, QuestId);
    Require(!traveler.IsActiveQuest(QuestId), "Gazlowe offered construction before The Den of Skog");
    traveler.SetRewardedQuest(34765);
    Accept(traveler, *starter, QuestId);
    Require(traveler.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Gazlowe did not offer construction after The Den of Skog");
    Move(traveler, site);
    traveler.UpdateZone(Zone, Valley);
    traveler.GetPhaseMgr().Recalculate();
    traveler.GetPhaseMgr().Update();
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    Require(sessions.emplace(0, WorldSessionPtr(traveler.GetSession(), [](WorldSession*) {})).second,
        "The Frostwall test session ID is already in use");
    struct UnbindTraveler
    {
        Player& player;
        SessionMap& sessions;
        ~UnbindTraveler()
        {
            player.UnbindInstance(1152, DIFFICULTY_NORMAL, true);
            sessions.erase(0);
        }
    } unbind{traveler, sessions};
    click(traveler);
    auto* destination = traveler.GetTeleportMap();
    Require(traveler.IsBeingTeleportedFar() && traveler.GetTeleportDest().GetMapId() == 1152 && destination && traveler.GetSession()->GetMap() == destination,
        "The real construction did not request its native Frostwall transfer");
    traveler.GetSession()->HandleWorldPortAck();
    Require(traveler.IsInWorld() && traveler.GetMap() == destination && traveler.GetMapId() == 1152 && !traveler.IsBeingTeleportedFar(),
        "Frostwall did not accept the actual worldport receipt");
    auto const receiver = sObjectMgr->GetCreatureData(FrostwallGazlowe);
    Require(receiver && receiver->id == Gazlowe && receiver->mapid == 1152, "Frostwall's original Gazlowe placement is missing");
    destination->LoadGrid(receiver->posX, receiver->posY);
    Move(traveler, Position(receiver->posX, receiver->posY, receiver->posZ, receiver->orientation));
    std::list<Creature*> gazlowe;
    traveler.GetCreatureListWithEntryInGrid(gazlowe, Gazlowe, 10.0f);
    auto const nativeReceiver = std::find_if(gazlowe.begin(), gazlowe.end(), [](Creature const* actor)
    {
        return actor->GetDBTableGUIDLow() == FrostwallGazlowe;
    });
    Require(nativeReceiver != gazlowe.end(), "Frostwall's native Gazlowe failed to load");
    Require(traveler.HasSceneStatus(ConstructionScene, SCENE_LAUNCH), "The admitted arrival lost the original construction scene");
    Reward(traveler, **nativeReceiver, QuestId);
    Require(traveler.GetQuestRewardStatus(QuestId) && traveler.HasItemCount(110560, 1, false), "Frostwall's native receiver did not award the Hearthstone");
    traveler.UpdateArea(7096);
    Require(!traveler.HasAura(FirstTime), "The First Time marker remained active after reward");
    std::cout << "PASS Gazlowe admission, Master Surveyor native objective, scene, retry, duplicate, phase, distance, shared Alliance credit and Frostwall turn-in\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckEstablishGarrison);
}
