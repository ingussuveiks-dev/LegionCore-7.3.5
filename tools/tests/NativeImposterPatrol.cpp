#define IMPOSTER_RETURN_NATIVE_SUPPORT_ONLY
#include "NativeImposterReturn.cpp"
#include "QuestPackets.h"
#include "WaypointManager.h"

void AddSC_guards();

namespace
{
constexpr uint32 StormwindFaction = 72;
constexpr uint32 Patroller = 1976;
constexpr uint64 OldTownPatroller = 265950;

LONG WINAPI PatrolCrashTrace(EXCEPTION_POINTERS* exception)
{
    auto const address = reinterpret_cast<std::uintptr_t>(exception->ExceptionRecord->ExceptionAddress);
    auto const module = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    std::cerr << "PATROL PROCESS RVA " << std::hex << (address - module) << std::dec << '\n';
    return CrashTrace(exception);
}

void LoadPatroller(bool testRoute)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", "entry IN(1976,35190)");
    ShadowTable("creature", "guid=265950");
    // The test snapshot predates this live registration in the shared guard loader.
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_orgrimmar_gatekeeper' WHERE entry=35190");
    if (testRoute)
    {
        ShadowTable("creature_addon", "guid=265950");
        ShadowTable("creature_template_addon", "entry=1976");
        ShadowTable("waypoint_data", "id=265950");
        // The global waypoint loader also expects its separate script path table to have data.
        ShadowTable("waypoint_data_script", "id<>265950 ORDER BY id,point LIMIT 1");
        auto const* migration = std::getenv("LEGION_IMPOSTER_PATROL_PATH_MIGRATION");
        if (migration)
        {
            ImposterReturnFixture::ReplayMigration(migration);
            ImposterReturnFixture::ReplayMigration(migration);
        }
    }
    else
        WorldDatabase.DirectExecute("UPDATE creature SET MovementType=0 WHERE guid=265950 AND id=1976 AND map=0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_guards();
    sScriptMgr->SwapScriptContext(true);
    DisableMgr::LoadDisables();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadCreatures();
    if (testRoute)
    {
        sObjectMgr->LoadCreatureAddons();
        sObjectMgr->LoadCreatureTemplateAddons();
        sWaypointMgr->Load();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sWorld->setRate(RATE_CREATURE_AGGRO, 1.0f);
}

void CheckPatrolRoute(bool baseline)
{
    Position const arrival{-8732.82f, 401.076f, 98.0708f};
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(arrival.GetPositionX(), arrival.GetPositionY());
    auto* guard = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Patroller, OldTownPatroller));
    Require(guard && guard->AI() && guard->GetZoneId() == 1519, "Expected the original Old Town patroller");
    auto const* path = sWaypointMgr->GetPath(OldTownPatroller);
    Require(path && path->size() == 8, "The existing eight scout waypoints were not loaded");
    map.LoadGrid(path->front().x, path->front().y);
    if (baseline)
    {
        Require(guard->GetWaypointPath() == 0, "The original waypoint attachment was not missing");
        for (int tick = 0; tick < 100; ++tick)
        {
            guard->Update(100);
            map.MoveAllCreaturesInMoveList();
        }
        Require(guard->GetExactDist2d(&arrival) < 0.1f, "The baseline guard unexpectedly followed the unused route");
        std::cout << "COUNTERFACTUAL all eight waypoints exist, but the unbound guard remains stationary\n";
        return;
    }

    Require(guard->GetWaypointPath() == OldTownPatroller && guard->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE,
        "The existing waypoint route was not selected by the native movement generator");
    bool reachedFarEnd = false;
    bool returnedToSpawn = false;
    bool repeatedRoute = false;
    for (int tick = 0; tick < 600 && !repeatedRoute; ++tick)
    {
        guard->Update(100);
        map.MoveAllCreaturesInMoveList();
        float distance = guard->GetExactDist2d(&arrival);
        if (distance > 8.0f)
        {
            reachedFarEnd = true;
            repeatedRoute = returnedToSpawn;
        }
        else if (reachedFarEnd && distance < 0.5f && guard->GetCurrentWaypointID() >= 5)
            returnedToSpawn = true;
    }
    Require(repeatedRoute && guard->getFaction() == 11 && !guard->getVictim(),
        "The bound patroller did not return and repeat its existing loop without a target");
    std::cout << "PASS native Old Town patroller follows its existing route, returns and repeats\n";
}

void Abandon(RolePlayer& player)
{
    WorldPackets::Quest::QuestLogRemoveQuest packet{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    packet.Entry = player.FindQuestSlot(Imposter);
    Require(packet.Entry < MAX_QUEST_LOG_SIZE, "The accepted quest is missing from the log");
    player.GetSession()->HandleQuestLogRemoveQuest(packet);
    Require(player.GetQuestStatus(Imposter) == QUEST_STATUS_NONE, "The ordinary abandon packet was rejected");
}

void CheckPatrol()
{
    Position const arrival{-8732.82f, 401.076f, 98.0708f};
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(arrival.GetPositionX(), arrival.GetPositionY());
    auto* guard = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Patroller, OldTownPatroller));
    Require(guard && guard->AI() && guard->getFaction() == 11 && guard->GetZoneId() == 1519,
        "Expected the original Old Town patroller with the Stormwind faction");

    WorldSession wantedSession(0, "Patroller wanted Rogue", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession visitorSession(0, "Patroller visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession hordeSession(0, "Patroller Horde control", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer wanted(wantedSession, map, 361463, arrival, RACE_HUMAN);
    RolePlayer visitor(visitorSession, map, 361464, arrival, RACE_HUMAN);
    RolePlayer horde(hordeSession, map, 361465, arrival, RACE_ORC);
    for (auto* player : {&wanted, &visitor, &horde})
    {
        player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player->GetReputationMgr().LoadFromDB({});
        player->UpdateZone(1519, 5149);
    }
    auto& reputation = wanted.GetReputationMgr();
    int32 const standing = reputation.GetReputation(StormwindFaction);

    Require(guard->IsFriendlyTo(&wanted) && wanted.IsFriendlyTo(guard) && guard->IsFriendlyTo(&visitor) &&
        guard->IsHostileTo(&horde), "The original neutral-visitor and ordinary faction reactions are missing");
    wanted.Accept(true);
    Require(wanted.GetQuestStatus(Imposter) == QUEST_STATUS_INCOMPLETE &&
        wanted.GetQuestObjectiveData(Imposter, 111189) == 1, "The Rogue did not enter the accepted Stormwind route");

    if (std::getenv("LEGION_IMPOSTER_PATROL_BASELINE"))
    {
        guard->AI()->MoveInLineOfSight_Safe(&wanted);
        Require(guard->IsFriendlyTo(&wanted) && !guard->getVictim(), "The old same-faction guard did not reproduce the missing hostility");
        std::cout << "COUNTERFACTUAL the native Old Town patroller ignored the wanted Alliance Rogue\n";
        return;
    }

    auto rank = [&](ReputationRank expected)
    {
        auto const* value = reputation.GetForcedRankIfAny(StormwindFaction);
        return value && *value == expected;
    };
    std::cout << "POINT wanted rank=" << rank(REP_HOSTILE) << " guard reaction=" << int(guard->GetReactionTo(&wanted))
        << " rogue reaction=" << int(wanted.GetReactionTo(guard)) << " guard attack=" << guard->IsValidAttackTarget(&wanted)
        << " rogue attack=" << wanted.IsValidAttackTarget(guard) << " same phase=" << guard->InSamePhase(&wanted)
        << " guard visibility=" << guard->canSeeOrDetect(&wanted) << " rogue visibility=" << wanted.canSeeOrDetect(guard)
        << " guard flags=" << guard->GetUInt32Value(UNIT_FIELD_FLAGS) << " rogue flags=" << wanted.GetUInt32Value(UNIT_FIELD_FLAGS)
        << " guard faction=" << guard->getFaction() << " rogue zone=" << wanted.GetCurrentZoneID() << '\n';
    Require(rank(REP_HOSTILE) && guard->IsHostileTo(&wanted) && wanted.IsHostileTo(guard) &&
        guard->IsValidAttackTarget(&wanted) && wanted.IsValidAttackTarget(guard), "The accepted quest did not activate Stormwind's native reaction");
    Require(guard->IsFriendlyTo(&visitor) && !guard->IsValidAttackTarget(&visitor) && guard->IsHostileTo(&horde) &&
        reputation.GetReputation(StormwindFaction) == standing && !reputation.GetForcedRankIfAny(469),
        "The wanted state changed another viewer, team affiliation or actual reputation");

    reputation.ApplyForceReaction(StormwindFaction, REP_FRIENDLY, true);
    Require(rank(REP_FRIENDLY) && guard->IsFriendlyTo(&wanted), "The quest masked an existing native forced reaction");
    reputation.ApplyForceReaction(StormwindFaction, REP_FRIENDLY, false);
    Require(rank(REP_HOSTILE), "Removing the native override did not recover the wanted reaction");

    wanted.UpdateZone(12, 9);
    Require(!reputation.GetForcedRankIfAny(StormwindFaction) && guard->IsFriendlyTo(&wanted),
        "Leaving Stormwind retained the quest's forced reaction");
    wanted.UpdateZone(1519, 5149);
    Require(rank(REP_HOSTILE), "Re-entering Stormwind did not recover the active wanted reaction");
    horde.Accept(true);
    Require(guard->IsHostileTo(&horde) && horde.IsHostileTo(guard), "The Horde route did not retain the hostility");
    Abandon(horde);

    guard->AI()->MoveInLineOfSight_Safe(&visitor);
    Require(!guard->getVictim(), "The native patroller acquired a non-participant");
    guard->AI()->MoveInLineOfSight_Safe(&wanted);
    Require(guard->getVictim() == &wanted && wanted.isInCombat(), "The native patroller did not pursue the quest participant");
    Abandon(wanted);
    guard->AI()->UpdateAI(100);
    Require(!reputation.GetForcedRankIfAny(StormwindFaction) && guard->IsFriendlyTo(&wanted) &&
        guard->getVictim() != &wanted, "Abandonment retained quest-only hostility or combat");

    wanted.Accept(true);
    Require(rank(REP_HOSTILE), "A fresh attempt did not restore the wanted reaction");
    wanted.KilledMonsterCredit(114369);
    Require(wanted.GetQuestObjectiveData(Imposter, 114369) == 1 && !reputation.GetForcedRankIfAny(StormwindFaction) &&
        guard->IsFriendlyTo(&wanted) && guard->IsHostileTo(&horde), "The verified victory did not end only the quest's hostility");
    std::cout << "PASS native patrol pursuit, bystander and Horde controls, forced reaction priority, abandonment, retry and victory\n";
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        SetUnhandledExceptionFilter(PatrolCrashTrace);
        auto const* routeMode = std::getenv("LEGION_IMPOSTER_PATROL_PATH_MODE");
        LoadPatroller(routeMode != nullptr);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        if (routeMode)
            CheckPatrolRoute(std::string_view(routeMode) == "baseline");
        else
            CheckPatrol();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
