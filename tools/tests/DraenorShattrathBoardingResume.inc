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

void CheckShattrathBoardingResume(DungeonPlayer& rider, InstanceMap& map, uint32 quest)
{
    auto const previousReceipt = rider.GetQuestCancellationReceipt(quest);
    Require(previousReceipt && rider.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !rider.HasPendingTeleport(),
        "The relog fixture requires an accepted quest and confirmed boarding");
    Position const deck = rider.GetPosition();
    auto* session = rider.GetSession();
    session->*Access(ShattrathBoardingLogoutFlag{}) = true;
    sScriptMgr->OnPlayerBeforeLogout(&rider);
    map.RemovePlayerFromMap(&rider, false);

    // Model reconstruction of the transient quest scope in a new player object.
    rider.getQuestStatus(quest)->ScriptObjects.reset();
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
