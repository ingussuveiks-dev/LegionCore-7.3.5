#define IMPOSTER_RETURN_NATIVE_SUPPORT_ONLY
#include "NativeImposterReturn.cpp"
#include "OpenSSLCrypto.h"
#include "QuestPackets.h"
#include "StormwindImposterHay.h"
#include "WaypointManager.h"
#include "WorldSocket.h"

void AddSC_guards();

struct PatrolPacketQueueTag { using Type = MPSCQueue<EncryptablePacket> WorldSocket::*; friend Type Access(PatrolPacketQueueTag); };
template struct FixtureAccess<PatrolPacketQueueTag, &WorldSocket::_bufferQueue>;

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

void LoadPatroller(bool testRoute, char const* detectionMigration)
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
        if (detectionMigration)
        {
            ImposterReturnFixture::ReplayMigration(detectionMigration);
            ImposterReturnFixture::ReplayMigration(detectionMigration);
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

struct PatrolAuraDelivery
{
    bool Full;
    bool Added;
    uint8 Slot;
    uint32 Spell;
    uint32 Visual;
};

struct PatrolPacketSink
{
    explicit PatrolPacketSink(boost::asio::io_context& context) : Peer(context)
    {
        using boost::asio::ip::tcp;
        tcp::acceptor acceptor(context, {boost::asio::ip::address_v4::loopback(), 0});
        Peer.connect(acceptor.local_endpoint());
        Socket = std::make_shared<WorldSocket>(acceptor.accept());
    }

    std::vector<PatrolAuraDelivery> Drain()
    {
        std::vector<PatrolAuraDelivery> result;
        auto& queue = Socket.get()->*Access(PatrolPacketQueueTag{});
        EncryptablePacket* queued = nullptr;
        while (queue.Dequeue(queued))
        {
            std::unique_ptr<EncryptablePacket> packet(queued);
            if (packet->GetOpcode() != SMSG_AURA_UPDATE)
                continue;
            bool const full = packet->ReadBit();
            uint32 const count = packet->ReadBits(9);
            packet->ResetBitPos();
            // The patrol has only its native visual aura. Read the first application if the update carries one.
            if (count != 1)
                continue;
            PatrolAuraDelivery delivery{full, false, 0, 0, 0};
            *packet >> delivery.Slot;
            delivery.Added = packet->ReadBit();
            packet->ResetBitPos();
            if (delivery.Added)
            {
                ObjectGuid cast;
                *packet >> cast >> delivery.Spell >> delivery.Visual;
            }
            result.push_back(delivery);
        }
        return result;
    }

    boost::asio::ip::tcp::socket Peer;
    std::shared_ptr<WorldSocket> Socket;
};

void CheckPatrolDetection(bool repaired)
{
    using namespace StormwindImposterHay;
    Position const arrival{-8732.82f, 401.076f, 98.0708f};
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(arrival.GetPositionX(), arrival.GetPositionY());
    auto* guard = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Patroller, OldTownPatroller));
    Require(guard && guard->AI() && guard->GetWaypointPath() == OldTownPatroller, "The original Old Town patroller must keep its path");
    if (!repaired)
    {
        Require(!guard->HasAura(PatrolDetection), "Baseline already has the detection aura");
        std::cout << "COUNTERFACTUAL the patroller has its route without the native 221508 aura\n";
        return;
    }

    SpellInfo const* detection = sSpellMgr->GetSpellInfo(PatrolDetection);
    Require(detection && detection->GetEffect(EFFECT_0)->ApplyAuraName == SPELL_AURA_DUMMY && guard->HasAura(PatrolDetection),
        "The original Stormwind patrol must load the native dummy aura from its addon");
    auto const* aura = guard->GetAura(PatrolDetection);
    uint32 const visual = aura->GetSpellVisual();
    uint8 const slot = guard->GetAuraApplication(PatrolDetection)->GetSlot();
    Require(visual == 107329, "221508 must advertise its matching Legion SpellXSpellVisual row");
    OpenSSLCrypto::threadsSetup(boost::filesystem::path("."));
    std::shared_ptr<void> provider(nullptr, [](void*) { OpenSSLCrypto::threadsCleanup(); });
    boost::asio::io_context context;
    PatrolPacketSink alliancePackets(context), hordePackets(context), visitorPackets(context);
    WorldSession allianceSession(0, "Wanted Alliance Rogue", alliancePackets.Socket, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession hordeSession(0, "Wanted Horde Rogue", hordePackets.Socket, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession visitorSession(0, "Alliance visitor", visitorPackets.Socket, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    allianceSession.AddInstanceConnection(alliancePackets.Socket);
    hordeSession.AddInstanceConnection(hordePackets.Socket);
    visitorSession.AddInstanceConnection(visitorPackets.Socket);
    RolePlayer alliance(allianceSession, map, 361463, arrival, RACE_HUMAN);
    RolePlayer horde(hordeSession, map, 361464, arrival, RACE_ORC);
    RolePlayer visitor(visitorSession, map, 361465, arrival, RACE_HUMAN);
    for (auto* player : {&alliance, &horde, &visitor})
    {
        player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player->GetReputationMgr().LoadFromDB({});
        player->UpdateZone(1519, 5149);
        player->UpdateVisibilityOf(guard);
        Require(player->HaveAtClient(guard), "Each viewer must know the real patrol before comparing its packets");
    }
    auto hasVisual = [&](PatrolPacketSink& sink, bool full)
    {
        auto packets = sink.Drain();
        return std::any_of(packets.begin(), packets.end(), [&](PatrolAuraDelivery const& delivery)
        {
            return delivery.Full == full && delivery.Added && delivery.Slot == slot && delivery.Spell == PatrolDetection && delivery.Visual == visual;
        });
    };
    auto removed = [&](PatrolPacketSink& sink)
    {
        auto packets = sink.Drain();
        return std::any_of(packets.begin(), packets.end(), [&](PatrolAuraDelivery const& delivery)
        {
            return !delivery.Full && !delivery.Added && delivery.Slot == slot;
        });
    };
    Require(!hasVisual(alliancePackets, true) && !hasVisual(hordePackets, true) && !hasVisual(visitorPackets, true),
        "An initial aura snapshot must exclude the detection visual before quest acceptance");
    alliance.Accept(true);
    horde.Accept(true);
    Require(hasVisual(alliancePackets, false) && hasVisual(hordePackets, false) && !hasVisual(visitorPackets, false),
        "Acceptance must send an already-visible patrol's aura to both participants only");
    for (auto* viewer : {&alliance, &horde, &visitor})
        viewer->SendAurasForTarget(guard);
    Require(hasVisual(alliancePackets, true) && hasVisual(hordePackets, true) && !hasVisual(visitorPackets, true),
        "A fresh visibility snapshot must show the matching visual to quest participants only");

    alliance.UpdateZone(12, 9);
    Require(removed(alliancePackets) && !removed(hordePackets), "A zone exit must remove the visual only for the departing viewer");
    alliance.UpdateZone(1519, 5149);
    Require(hasVisual(alliancePackets, false), "Returning to Stormwind must recover the aura for an active participant");

    float const attackDistance = guard->GetAttackDistance(&alliance);
    guard->RemoveAurasDueToSpell(PatrolDetection);
    Require(removed(alliancePackets) && removed(hordePackets), "Removing the actual aura must clear the participants' slots");
    visitorPackets.Drain();
    Require(guard->GetAttackDistance(&alliance) == attackDistance, "The dummy aura must preserve the native aggro distance");
    guard->LoadCreaturesAddon(true);
    auto* reapplied = guard->GetAuraApplication(PatrolDetection);
    Require(reapplied && reapplied->GetSlot() == slot, "The native addon reload must restore the detection aura");
    reapplied->ClientUpdate();
    bool const allianceVisual = hasVisual(alliancePackets, false);
    bool const hordeVisual = hasVisual(hordePackets, false);
    bool const visitorVisual = hasVisual(visitorPackets, false);
    std::cout << "221508 addon reload recipients Alliance=" << allianceVisual << " Horde=" << hordeVisual << " visitor=" << visitorVisual << '\n';
    Require(allianceVisual && hordeVisual && !visitorVisual,
        "Reloading the real addon must deliver the active aura to the same eligible viewers");

    guard->AI()->MoveInLineOfSight_Safe(&visitor);
    Require(!guard->getVictim(), "The patroller must still leave the ordinary Alliance visitor alone");
    guard->AI()->MoveInLineOfSight_Safe(&alliance);
    Require(guard->getVictim() == &alliance, "The existing wanted reaction must still start pursuit");
    Abandon(alliance);
    Require(removed(alliancePackets) && !removed(hordePackets), "Abandonment removes only the abandoned attempt's visual");
    alliance.Accept(true);
    Require(hasVisual(alliancePackets, false), "A fresh accepted attempt must restore the aura");
    alliance.KilledMonsterCredit(DefeatCredit);
    Require(removed(alliancePackets) && !removed(hordePackets), "Actual victory must end the visual only for that participant");
    std::cout << "PASS native Imposter patrol aura, viewer packets, addon reapplication, pursuit, zone change, abandonment and victory\n";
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

void CheckWantedAura(bool baseline)
{
    using namespace StormwindImposterHay;
    Position const arrival{-8732.82f, 401.076f, 98.0708f};
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(arrival.GetPositionX(), arrival.GetPositionY());
    WorldSession allianceSession(0, "Wanted aura Alliance", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession hordeSession(0, "Wanted aura Horde", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer alliance(allianceSession, map, 361463, arrival, RACE_HUMAN);
    RolePlayer horde(hordeSession, map, 361464, arrival, RACE_ORC);
    for (auto* player : {&alliance, &horde})
    {
        player->GetReputationMgr().LoadFromDB({});
        player->SetRewardedQuest(37448);
        player->UpdateZone(StormwindZone, 5149);
        Require(!player->HasAura(WantedAura), "A visitor received Wanted: Dead! before acceptance");
    }

    alliance.Accept(true);
    if (baseline)
    {
        Require(!alliance.HasAura(WantedAura), "The old mask already applied to the active quest");
        Abandon(alliance);
        alliance.SetRewardedQuest(Imposter);
        alliance.UpdateZone(StormwindZone, 5149);
        Require(alliance.HasAura(WantedAura), "The old mask did not reproduce the post-reward aura");
        std::cout << "COUNTERFACTUAL Wanted: Dead! missing during the quest and applied after reward\n";
        return;
    }

    Require(alliance.HasAura(WantedAura, alliance.GetGUID()) && !horde.HasAura(WantedAura),
        "Acceptance did not apply the native aura only to the Alliance participant");
    horde.Accept(true);
    Require(horde.HasAura(WantedAura, horde.GetGUID()), "Acceptance did not apply the native aura to the Horde participant");

    auto const* aura = alliance.GetAura(WantedAura);
    Require(aura && aura->GetEffect(EFFECT_0) && aura->GetEffect(EFFECT_0)->GetMiscValue() == 1278,
        "The aura did not retain the native screen effect");
    alliance.UpdateZone(12, 9);
    Require(!alliance.HasAura(WantedAura) && horde.HasAura(WantedAura), "Leaving Stormwind did not clear only the departing aura");
    alliance.UpdateZone(StormwindZone, 5149);
    Require(alliance.HasAura(WantedAura), "The active aura was not restored on entering Stormwind");

    Abandon(alliance);
    Require(!alliance.HasAura(WantedAura), "Abandonment retained the aura");
    alliance.Accept(true);
    Require(alliance.HasAura(WantedAura), "The fresh attempt did not restore the aura");
    alliance.KilledMonsterCredit(DefeatCredit);
    Require(alliance.GetQuestObjectiveData(Imposter, DefeatCredit) && alliance.GetQuestStatus(Imposter) == QUEST_STATUS_INCOMPLETE &&
        !alliance.HasAura(WantedAura) && horde.HasAura(WantedAura), "Defeat did not clear only the victor's aura before quest completion");
    alliance.UpdateZone(12, 9);
    alliance.UpdateZone(StormwindZone, 5149);
    Require(!alliance.HasAura(WantedAura), "Re-entry reapplied the aura after defeat");
    alliance.SetRewardedQuest(Imposter);
    alliance.UpdateZone(StormwindZone, 5149);
    Require(!alliance.HasAura(WantedAura), "Reward reapplied the obsolete wanted status");
    std::cout << "PASS native Wanted: Dead! acceptance, both factions, zone changes, abandonment, victory and reward\n";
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
        auto const* detectionMode = std::getenv("LEGION_IMPOSTER_PATROL_DETECTION_MODE");
        auto const* detectionMigration = std::getenv("LEGION_IMPOSTER_PATROL_DETECTION_MIGRATION");
        auto const* wantedMode = std::getenv("LEGION_IMPOSTER_WANTED_MODE");
        LoadPatroller(routeMode || detectionMode, detectionMigration);
        if (wantedMode)
        {
            WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
            ShadowTable("spell_area", "spell=221385");
            if (auto const* migration = std::getenv("LEGION_IMPOSTER_WANTED_MIGRATION"))
            {
                ImposterReturnFixture::ReplayMigration(migration);
                ImposterReturnFixture::ReplayMigration(migration);
            }
            WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
            sSpellMgr->LoadSpellAreas();
        }
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        if (wantedMode)
            CheckWantedAura(std::string_view(wantedMode) == "baseline");
        else if (detectionMode)
            CheckPatrolDetection(detectionMigration != nullptr);
        else if (routeMode)
            CheckPatrolRoute(std::string_view(routeMode) == "baseline");
        else
            CheckPatrol();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
