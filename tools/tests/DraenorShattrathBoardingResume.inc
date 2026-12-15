struct ShattrathBoardingLoginFlag
{
    using Type = ObjectGuid WorldSession::*;
    friend Type Access(ShattrathBoardingLoginFlag);
};
template struct FixtureAccess<ShattrathBoardingLoginFlag, &WorldSession::m_playerLoading>;

struct ShattrathBoardingLogoutFlag
{
    using Type = bool WorldSession::*;
    friend Type Access(ShattrathBoardingLogoutFlag);
};
template struct FixtureAccess<ShattrathBoardingLogoutFlag, &WorldSession::m_playerLogout>;

struct ShattrathMovieTeleportDelay
{
    using Type = bool Player::*;
    friend Type Access(ShattrathMovieTeleportDelay);
};
template struct FixtureAccess<ShattrathMovieTeleportDelay, &Player::m_bCanDelayTeleport>;

void CheckShattrathBoardingResume(DungeonPlayer& rider, InstanceMap& map, uint32 quest,
    QuestStatus expectedStatus = QUEST_STATUS_INCOMPLETE)
{
    auto const previousReceipt = rider.GetQuestCancellationReceipt(quest);
    Require(previousReceipt && rider.GetQuestStatus(quest) == expectedStatus,
        "The relog fixture requires an accepted quest and confirmed boarding");
    Position const deck = rider.GetPosition();
    auto* session = rider.GetSession();
    session->*Access(ShattrathBoardingLogoutFlag{}) = true;
    sScriptMgr->OnPlayerBeforeLogout(&rider);
    Require(!rider.HasPendingTeleport(), "The relog would save a pending teleport instead of the live instance ID");
    map.RemovePlayerFromMap(&rider, false);

    // Model reconstruction of the transient quest scope in a new player object.
    rider.getQuestStatus(quest)->ScriptObjects.reset();
    rider.setWatchinMovie(false);
    rider.*Access(ShattrathMovieTeleportDelay{}) = false;
    auto const reconstructedReceipt = rider.GetQuestCancellationReceipt(quest);
    Require(reconstructedReceipt && reconstructedReceipt != previousReceipt, "The local scope was not reconstructed");
    session->*Access(ShattrathBoardingLogoutFlag{}) = false;
    session->*Access(ShattrathBoardingLoginFlag{}) = rider.GetGUID();
    rider.PrepareScenarioLogin(map.GetId(), map.GetInstanceId());
    bool const selectedPreviousMap = rider.GetScenarioLoginInstance() == map.GetInstanceId();
    bool const added = map.AddPlayerToMap(&rider);
    bool const valid = added && rider.CheckInstanceLoginValid();
    (session->*Access(ShattrathBoardingLoginFlag{})).Clear();

    Require(selectedPreviousMap && valid && rider.GetExactDist(&deck) < 0.1f,
        "Native relog did not admit the rider to the saved live deck");
    Require(rider.GetQuestCancellationReceipt(quest) == previousReceipt,
        "A confirmed boarding lost its accepted quest attempt after reconnecting");
    std::cout << "PASS live login reattached the confirmed boarding receipt at " << deck.ToString() << '\n';
}

void CheckShattrathOutroResume(DungeonPlayer& viewer, InstanceMap& map, InstanceScript& script, uint32 quest)
{
    CheckShattrathBoardingResume(viewer, map, quest, QUEST_STATUS_COMPLETE);
    Require(!viewer.isWatchingMovie() && !viewer.HasPendingTeleport(), "The previous connection's film or teleport stayed active");
    script.Update(50);
    Require(viewer.isWatchingMovie() && !viewer.HasPendingTeleport(), "An interrupted movie was not replayed for the returning viewer");

    auto* session = viewer.GetSession();
    WorldPackets::Misc::CompleteMovie finished{WorldPacket(CMSG_COMPLETE_MOVIE)};
    session->HandleCompleteMovie(finished);
    script.Update(50);
    Require(viewer.IsBeingTeleportedNear(), "The runtime did not send the movie viewer back to the quay");
    CheckShattrathBoardingResume(viewer, map, quest, QUEST_STATUS_COMPLETE);
    script.Update(50);
    Require(viewer.IsBeingTeleportedNear() && !viewer.isWatchingMovie(),
        "Quay relocation was not retried after reconnecting with a completed movie");

    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = viewer.GetGUID();
    session->HandleMoveTeleportAck(ack);
    script.Update(50);
    CheckShattrathBoardingResume(viewer, map, quest, QUEST_STATUS_COMPLETE);
    script.Update(50);
    Require(!viewer.HasPendingTeleport() && !viewer.isWatchingMovie(),
        "Confirmed quay arrival replayed a completed movie or another teleport");
}

void CheckShattrathPortalExitOnLogout(DungeonPlayer& viewer)
{
    Require(viewer.IsBeingTeleportedFar(), "The exit must already have been chosen at the portal");
    WorldLocation const destination = viewer.GetTeleportDest();
    auto* session = viewer.GetSession();
    session->*Access(ShattrathBoardingLogoutFlag{}) = true;
    sScriptMgr->OnPlayerBeforeLogout(&viewer);
    session->*Access(ShattrathBoardingLogoutFlag{}) = false;
    Require(viewer.IsBeingTeleportedFar() && viewer.GetTeleportDest().GetMapId() == destination.GetMapId() &&
        viewer.GetTeleportDest().GetExactDist(&destination) < 0.1f,
        "Logging out after clicking the portal discarded the real Talador destination");
    std::cout << "PASS logout retained the portal's chosen Talador destination pending native transfer\n";
}
