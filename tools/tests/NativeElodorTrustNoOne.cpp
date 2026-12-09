#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "SmartScriptMgr.h"
#include "PhaseMgr.h"

void AddSC_elodor_fel_tracking();

namespace
{
constexpr uint32 Zone = 6719;
constexpr uint32 TrustNoOne = 35552, Warning = 34791, Speaker = 34789;
constexpr uint32 VestigesOfFel = 166814, TrailScene = 815, Discovery = 82925;

void LoadHideout()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34787,34789,34791,34792,35552)");
    LoadBarrensQuests(query.c_str(), 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(353241,310666,11296752,353268,353270,353271,353272)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=118895");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35552,34789)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34791,34789)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=34791");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=35552");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry BETWEEN 56 AND 58");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry BETWEEN 56 AND 58) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(231017,80073)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(35552,34789,34791))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(80073,231017,82881)) "
        "OR (source_type=9 AND entryorguid IN(8007300))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(80073,80076,80078,80079,82881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN(80073)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position "
        "WHERE ID IN(161671,161725,161726,161728,161706,161720,161721,165611,165619,165612)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=815");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=815");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1100000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

GameObject& FindHideoutTome(LootPlayer& player, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "An original hideout tome placement is missing");
    Move(player, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* object = player.GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1116, entry, spawn));
    Require(object && object->isSpawned(), "An original workshop object did not load");
    object->Update(3000);
    Require(object->getLootState() == GO_READY, "The original workshop object did not enter its ready state");
    return *object;
}

void CheckHideout()
{
    LoadHideout();
    SpellScene const* scene = sSpellMgr->GetSpellScene(TrailScene);
    Require(scene && scene->SceneScriptPackageID == 965, "The original tracking scene did not load");
#ifndef ELODOR_TRACKING_ORIGINAL_BUILD
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_elodor_fel_tracking();
    sScriptMgr->SwapScriptContext(true);
#endif

    Map field(1116, 0, 0, DIFFICULTY_NONE);
    auto const origin = SpawnPoint(353241);
    LootPlayer player(KeepSession(field, "Elodor hideout investigator"), field, 355520, origin);
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    player.SetRewardedQuest(34787);
    player.UpdateZone(Zone, 7118);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.HasPhaseId(5096), "The original investigation phase did not appear");
    auto& maladaar = FindActor(player, 80073, 353241);
    Accept(player, maladaar, TrustNoOne);
    Advance(player, 2500);
    Require(player.GetQuestStatus(TrustNoOne) == QUEST_STATUS_INCOMPLETE &&
        player.HasAura(VestigesOfFel) && player.HasSceneStatus(TrailScene, SCENE_LAUNCH),
        "Maladaar did not publish the original tracking scene");

    auto const entrance = SpawnPoint(11296752);
    Position distant{entrance.GetPositionX() - 34.0f, entrance.GetPositionY() - 18.0f, entrance.GetPositionZ()};
    Move(player, entrance);
    player.UpdateZone(Zone, 7120);
    auto& marker = FindActor(player, 231017, 11296752);
    Move(player, distant);
    marker.AI()->UpdateAI(100);
    marker.AI()->MoveInLineOfSight_Safe(&player);
    Advance(player, 300);
    Require(!player.GetQuestObjectiveData(TrustNoOne, Discovery), "The hideout credited beyond its 30-yard range");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(TrustNoOne);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(player, 300);
#ifdef ELODOR_TRACKING_ORIGINAL_BUILD
    Require(player.HasAura(VestigesOfFel), "The old failure stopped reproducing after abandonment");
    std::cout << "EXPECTED COUNTERFACTUAL the tracking scene survives abandonment\n";
#else
    Require(!player.HasAura(VestigesOfFel), "Abandonment retained the tracking aura");
    player.CompleteActiveSpellScene(TrailScene);
    Require(!player.HasSceneStatus(TrailScene, SCENE_COMPLETE), "Abandonment left a live scene instance");
#endif
    Move(player, entrance);
    marker.AI()->MoveInLineOfSight_Safe(&player);
    Require(player.GetQuestStatus(TrustNoOne) == QUEST_STATUS_NONE, "Visiting the hideout restored an abandoned quest");

    Move(player, origin);
    player.UpdateZone(Zone, 7118);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.canSeeOrDetect(&maladaar), "Maladaar disappeared after abandonment");
    Accept(player, maladaar, TrustNoOne);
    Advance(player, 2500);
    Require(player.GetQuestStatus(TrustNoOne) == QUEST_STATUS_INCOMPLETE && player.HasAura(VestigesOfFel) &&
        player.HasSceneStatus(TrailScene, SCENE_LAUNCH), "Maladaar did not restart the original trail");

    Move(player, entrance);
    player.UpdateZone(Zone, 7120);
    marker.AI()->UpdateAI(100);
    marker.AI()->MoveInLineOfSight_Safe(&player);
    Advance(player, 300);
    Require(player.GetQuestObjectiveData(TrustNoOne, Discovery) == 1 &&
        player.GetQuestStatus(TrustNoOne) == QUEST_STATUS_COMPLETE && player.HasAura(VestigesOfFel),
        "The original arrival did not complete discovery while keeping the trail to the tome");
    marker.AI()->MoveInLineOfSight_Safe(&player);
    Require(player.GetQuestObjectiveData(TrustNoOne, Discovery) == 1, "The hideout credited twice");

    auto& tome = FindHideoutTome(player, 233229, 118895);
    Reward(player, tome, TrustNoOne);
    Require(player.GetQuestRewardStatus(TrustNoOne), "The original tome did not reward the investigation");
#ifdef ELODOR_TRACKING_ORIGINAL_BUILD
    Require(player.HasAura(VestigesOfFel), "The old failure stopped reproducing after reward");
    player.CompleteActiveSpellScene(TrailScene);
    Require(player.HasSceneStatus(TrailScene, SCENE_COMPLETE), "The old reward no longer retained a live scene");
    std::cout << "EXPECTED COUNTERFACTUAL the rewarded quest still acknowledges its stale tracking scene\n";
#else
    Require(!player.HasAura(VestigesOfFel), "Reward left the tracking aura on the player");
    player.CompleteActiveSpellScene(TrailScene);
    Require(!player.HasSceneStatus(TrailScene, SCENE_COMPLETE), "Reward left a live tracking scene instance");
#endif
    Accept(player, tome, Warning);
    Advance(player, 300);
    Require(player.GetQuestStatus(Warning) == QUEST_STATUS_COMPLETE, "The tome did not offer the delivery quest");
    Move(player, SpawnPoint(353270));
    player.UpdateZone(Zone, 7120);
    Advance(player, 300);
    auto& receivingMaladaar = FindActor(player, 80073, 353270);
    Require(player.HasPhaseId(5098) && player.canSeeOrDetect(&receivingMaladaar), "The original exarch meeting did not phase in");
    Reward(player, receivingMaladaar, Warning);
    Require(player.GetQuestRewardStatus(Warning), "The original exarch meeting did not accept the warning");
    Accept(player, receivingMaladaar, Speaker);
    Advance(player, 300);
    Require(player.GetQuestStatus(Speaker) == QUEST_STATUS_INCOMPLETE, "Maladaar did not offer Speaker for the Dead");
    std::cout << "PASS Trust No One, tracking cleanup, tome, Warning the Exarchs turn-in and Speaker for the Dead offer\n";
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHideout, false); }
