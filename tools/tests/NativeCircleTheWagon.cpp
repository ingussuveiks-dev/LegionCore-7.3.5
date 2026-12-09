#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "SmartScriptMgr.h"
#include "SmartAI.h"
#include "MotionMaster.h"
#include "CircleTheWagon.h"

void AddSC_circle_the_wagon();

namespace
{
void LoadWagon()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34778,34779,34780,34781,34782)");
    LoadBarrensQuests(query.c_str(), 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(310526,352621,352617)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34778,34779,34780)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34778,34779,34780)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry BETWEEN 49 AND 52");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry BETWEEN 49 AND 52) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(88274,81912,80078,231014,231015)) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(164838,164840))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(88274,81912,80078,81850,81851,81852,81853,81855,81633,81877,81906,81908,231014,231015)) "
        "OR (source_type=9 AND (entryorguid BETWEEN 8185000 AND 8185004 OR entryorguid BETWEEN 8185500 AND 8185502 OR entryorguid=8827400))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(81850,81851,81852,81853,81855,81633,80078,81912)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints "
        "WHERE entry IN(81850,81851,81852,81853,81855,81633,8185000,8185001,8185002,8185100,8185101,8185200,8185201,8185300,8185301,8185500,8163300,8163301)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position "
        "WHERE ID IN(164801,164798,164797,164800,164799,164802,164891,164892)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellTargetPositions();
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
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
#ifndef CIRCLE_WAGON_ORIGINAL
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_circle_the_wagon();
    sScriptMgr->SwapScriptContext(true);
#endif
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CheckCircleTheWagon()
{
    LoadWagon();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(field, "Circle the Wagon traveler"), field, 347790, SpawnPoint(352621));
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    auto& zip = FindActor(player, 81912, 352621);
    player.SetRewardedQuest(34778);
    Accept(player, zip, 34779);
    Require(player.GetQuestStatus(34779) == QUEST_STATUS_INCOMPLETE, "Zipfizzle did not offer Circle the Wagon");
    Position const origin = SpawnPoint(310526);
    Move(player, origin);
    player.UpdateZone(6719, 7492);
    auto& controller = FindActor(player, 88274, 310526);
    auto* ai = dynamic_cast<SmartAI*>(controller.AI());
    auto const predicates = sConditionMgr->GetConditionsForSmartEvent(88274, 0, 0);
    ConditionSourceInfo invoker(&player, &controller);
    std::cout << "Wagon controller: SmartAI=" << bool(ai) << ", hostile=" << controller.IsHostileTo(&player)
              << ", distance=" << controller.IsWithinDistInMap(&player,20.0f) << ", line of sight=" << controller.IsWithinLOSInMap(&player)
              << ", active quest=" << sConditionMgr->IsObjectMeetToConditions(invoker,predicates)
              << ", actor combat=" << controller.isInCombat() << ", player found=" << (ObjectAccessor::FindUnit(player.GetGUID()) != nullptr) << '\n';
    controller.AI()->MoveInLineOfSight_Safe(&player);
    for (unsigned i = 0; i < 30; ++i)
    {
        controller.Update(100);
        Advance(player, 100);
    }
    std::cout << "Wagon objectives: locate=" << player.GetQuestObjectiveData(34779,81956)
              << ", defend=" << player.GetQuestObjectiveData(34779,81957)
              << ", escort=" << player.GetQuestObjectiveData(34779,81958) << '\n';
    for (uint32 entry : {81850u, 81855u, 81851u, 81852u, 81853u, 81633u})
    {
        auto* summon = player.FindNearestCreature(entry, 100.0f, true);
        std::cout << "Wagon actor " << entry << " owner summons=" << player.GetSummonList(entry)->size()
                  << ", visible=" << bool(summon) << ", personal=" << (summon && summon->IsInPersonnalVisibilityList(player.GetGUID()))
                  << ", quest scoped=" << (summon && summon->HasQuestObjectScope()) << '\n';
    }
    Require(player.GetQuestObjectiveData(34779,81956) == 1, "The original crashed wagon did not award its location");
#ifndef CIRCLE_WAGON_ORIGINAL
    auto* maraad = CircleTheWagon::FindActor(player, CircleTheWagon::Maraad);
    Require(maraad && maraad->HasQuestObjectScope(), "Maraad does not own the original accepted-caravan scope");
    auto first = maraad->GetGUID();
    controller.AI()->MoveInLineOfSight_Safe(&player);
    Require(player.GetSummonList(81850)->size() == 1 && CircleTheWagon::FindActor(player, CircleTheWagon::Maraad)->GetGUID() == first,
        "A repeated arrival started another caravan");

    LootPlayer second(KeepSession(field, "Second wagon traveler"), field, 347791, SpawnPoint(352621));
    PrepareVisitor(second,RACE_HUMAN);
    second.SetLevel(91);
    second.SetRewardedQuest(34778);
    Accept(second, zip, 34779);
    Move(second, origin);
    second.UpdateZone(6719, 7492);
    controller.AI()->MoveInLineOfSight_Safe(&second);
    auto* otherMaraad = CircleTheWagon::FindActor(second, CircleTheWagon::Maraad);
    Require(otherMaraad && otherMaraad != maraad && second.GetQuestObjectiveData(34779,81956) == 1 &&
        !second.canSeeOrDetect(maraad) && !maraad->CanTargetQuestObject(otherMaraad),
        "The controller mixed two simultaneous personal caravans");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = second.FindQuestSlot(34779);
    second.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(otherMaraad->IsQuestObjectExpired() && !maraad->IsQuestObjectExpired(), "Abandonment affected the other player's caravan");
    Move(second, SpawnPoint(352621));
    Accept(second, zip, 34779);
    Move(second, origin);
    controller.AI()->MoveInLineOfSight_Safe(&second);
    otherMaraad = CircleTheWagon::FindActor(second, CircleTheWagon::Maraad);
    Require(otherMaraad, "The second player could not start a fresh accepted caravan");
    auto* foreignRaider = otherMaraad->SummonCreature(81906, Position{1311.33f,-1304.23f,-9.8685f}, TEMPSUMMON_MANUAL_DESPAWN);
    Require(foreignRaider && foreignRaider->IsAlive() && !maraad->CanTargetQuestObject(foreignRaider),
        "The second player's road raider did not inherit their distinct scope");

    player.CancelQuestObjects(34779);
    field.RemoveAllObjectsInRemoveList();
    controller.AI()->MoveInLineOfSight_Safe(&player);
    maraad = CircleTheWagon::FindActor(player, CircleTheWagon::Maraad);
    Require(maraad && maraad->GetGUID() != first && player.GetQuestObjectiveData(34779,81956) == 1,
        "The persisted Locate objective did not recover the original caravan");
    for (CircleTheWagon::CaravanActor const& spec : CircleTheWagon::Caravan)
        Require(CircleTheWagon::FindActor(player,spec), "A published caravan actor lost its proper spell or owner");
    std::cout << "PASS both personal starts, abandoned actor cleanup, persisted Locate recovery and exactly-once credit\n";

    LootPet pet(player,field);
    pet.m_ControlledByPlayer = true;
    uint32 roadKills = 0, petKills = 0;
    uint32 lastDefense = 0, lastEscort = 0;
    for (uint32 elapsed = 0; elapsed < 130000 && player.GetQuestStatus(34779) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        if (auto* guide = CircleTheWagon::FindActor(player, CircleTheWagon::Maraad);
            guide && player.GetExactDist(*guide) > 10.0f)
            Move(player, guide->GetPosition());
        std::list<Creature*> owned;
        auto current = player.GetQuestCancellationReceipt(34779);
        for (auto entry : {81850u,81851u,81852u,81853u,81855u,81633u,81877u,81906u,81908u,231014u,231015u})
            player.GetCreatureListWithEntryInGrid(owned, entry, 160.0f);
        for (Creature* actor : owned)
            if (auto scope = actor->GetQuestObjectScope().lock(); scope && scope->CancellationReceipt() == current)
            {
                if (actor->GetEntry() == 231014 || actor->GetEntry() == 231015)
                    actor->AI()->MoveInLineOfSight_Safe(&player);
                if (actor->IsAlive() && (actor->GetEntry() == 81906 || actor->GetEntry() == 81908))
                {
                    if (!actor->IsWithinDistInMap(&player,18.0f))
                        Move(player, actor->GetPosition());
                    if (roadKills++ % 2)
                    {
                        pet.Relocate(player.GetPosition());
                        pet.SetPhaseId(player.GetPhases(),false);
                        pet.Kill(actor,false,nullptr);
                        ++petKills;
                    }
                    else
                        player.Kill(actor,false,nullptr);
                }
                actor->Update(100);
            }
        Advance(player,100);
        field.MoveAllCreaturesInMoveList();
        field.RemoveAllObjectsInRemoveList();
        auto defend = player.GetQuestObjectiveData(34779,81957);
        auto escort = player.GetQuestObjectiveData(34779,81958);
        if (defend != lastDefense || escort != lastEscort)
        {
            std::cout << "Wagon stage " << elapsed << "ms: defend=" << defend << ", escort=" << escort
                      << ", road kills=" << roadKills << ", route actors=" << owned.size() << ", player x=" << player.GetPositionX()
                      << ", player y=" << player.GetPositionY() << '\n';
            lastDefense = defend;
            lastEscort = escort;
        }
    }
    Require(player.GetQuestStatus(34779) == QUEST_STATUS_COMPLETE, "The original defense and route did not finish in the native probe");
    Require(roadKills >= 2 && petKills > 0 && foreignRaider->IsAlive(), "The native route did not exercise both killers and isolate the other player's raider");
    Move(player, SpawnPoint(352617));
    player.SetPhaseId({5082}, false);
    auto& akama = FindActor(player,80078,352617);
    Reward(player,akama,34779);
    Require(player.GetQuestRewardStatus(34779), "Exarch Akama did not turn in Circle the Wagon");
    second.CancelQuestObjects(34779);
    second.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS native camp defense, route credit waypoint and original Akama turn-in\n";
#else
    auto* maraad = player.FindNearestCreature(81850,100.0f,true);
    Require(maraad && !maraad->HasQuestObjectScope(), "The old version did not reproduce an unbound Maraad");
    for (uint32 entry : {81850u, 81855u, 81851u, 81852u, 81853u, 81633u})
        if (auto* summon = player.FindNearestCreature(entry,100.0f,true))
            summon->DespawnOrUnsummon();
    field.RemoveAllObjectsInRemoveList();
    controller.AI()->MoveInLineOfSight_Safe(&player);
    for (unsigned i = 0; i < 30; ++i)
    {
        controller.Update(100);
        Advance(player, 100);
    }
    Require(player.GetQuestStatus(34779) == QUEST_STATUS_INCOMPLETE && !player.FindNearestCreature(81850,100.0f,true),
        "The old version did not reproduce the missing caravan after losing the personal actors");
    std::cout << "EXPECTED COUNTERFACTUAL the persisted Locate objective blocks recovery of the original caravan\n";
#endif
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCircleTheWagon, false); }
