struct ShattrathReturnLoginInstance
{
    using Type = uint32 Player::*;
    friend Type Access(ShattrathReturnLoginInstance);
};
template struct FixtureAccess<ShattrathReturnLoginInstance, &Player::m_scenarioLoginInstance>;

void CheckShattrathExpiredLogin(DungeonPlayer& viewer, InstanceMap& map, uint32 quest, uint32 victory)
{
    CheckShattrathBoardingResume(viewer, map, quest, QUEST_STATUS_COMPLETE);
    Require(viewer.GetScenarioLoginInstance() == map.GetInstanceId() &&
        !viewer.ExitCompletedShattrathLogin() && !viewer.HasPendingTeleport(),
        "The exact live instance must keep its own outro");

    auto* session = viewer.GetSession();
    auto const instance = map.GetInstanceId();
    map.RemovePlayerFromMap(&viewer, false);
    sScenarioMgr->RemoveScenario(instance);
    Require(!sScenarioMgr->GetScenario(instance), "The original scenario is still present");

    // Reconstruct the transient login state from the real, previously saved entrance.
    viewer.*Access(ShattrathReturnLoginInstance{}) = 0;
    session->*Access(ShattrathBoardingLoginFlag{}) = viewer.GetGUID();
    viewer.PrepareScenarioLogin(map.GetId(), instance);
    Require(!viewer.GetScenarioLoginInstance() && viewer.GetScenarioId() == 331,
        "The old checkpoint must not select a vanished live instance");

    bool const added = map.AddPlayerToMap(&viewer);
    Require(!(added && viewer.CheckInstanceLoginValid()) && !viewer.HasPendingTeleport(),
        "Vanilla login admission must reject the expired Shattrath run");
    Require(viewer.ExitCompletedShattrathLogin() && viewer.IsBeingTeleportedFar() &&
        viewer.GetTeleportDest().GetMapId() == ShattrathFlagship::Talador,
        "The rejected login did not use the outdoor Shattrath exit");
    WorldLocation const destination = viewer.GetTeleportDest();
    Require(viewer.ExitCompletedShattrathLogin() && viewer.GetTeleportDest().GetExactDist(&destination) < 0.1f &&
        viewer.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !viewer.GetQuestRewardStatus(quest) &&
        viewer.GetQuestObjectiveData(quest, victory) == 1,
        "Return retry changed the transfer or the earned quest state");

    (session->*Access(ShattrathBoardingLoginFlag{})).Clear();
    WorldPackets::Movement::WorldPortResponse returned{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    session->HandleWorldPortResponse(returned);
    Require(viewer.GetMapId() == ShattrathFlagship::Talador && !viewer.HasPendingTeleport() &&
        !viewer.GetScenarioId() && !viewer.ExitCompletedShattrathLogin(),
        "The native world port did not finish and clear the expired return");

    CheckFlagshipReward(viewer, quest);
    std::cout << "PASS expired Shattrath login returned the earned victory to the faction reward for quest " << quest << '\n';
}
