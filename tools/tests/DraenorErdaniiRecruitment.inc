struct ErdaniiTextRepeatTag
{
    using Type = CreatureTextRepeatIds (CreatureTextMgr::*)(Creature*, uint8);
    friend Type Access(ErdaniiTextRepeatTag);
};
template struct FixtureAccess<ErdaniiTextRepeatTag, &CreatureTextMgr::GetRepeatGroup>;

void CheckErdaniiRecruitment(DungeonPlayer& player, Map& map)
{
    constexpr uint32 ChainsOfIron = 35702;
    constexpr uint32 Recruitment = 36833;
    constexpr uint32 FollowerId = 212;
    constexpr uint32 ErdaniiSpawn = 146980526;
    constexpr uint32 DepartureActor = 86521;

    Require(player.GetQuestRewardStatus(ChainsOfIron), "Maraad did not award Chains of Iron");
    auto& erdanii = FindEnemy(map, ErdaniiSpawn);
    UpdateQuestPhase(player, map, erdanii);
    Require(player.InSamePhase(&erdanii), "Erdanii did not appear in Highpass after Chains of Iron");
    AcceptAt(player, map, erdanii, Recruitment);
    Require(player.GetQuestStatus(Recruitment) == QUEST_STATUS_COMPLETE,
        "Erdanii did not offer recruitment after the real Chains of Iron reward");

    auto* garrison = player.GetGarrison();
    Require(garrison && !garrison->GetFollowerByID(FollowerId), "The test character already recruited Erdanii");
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestID = Recruitment;
    packet.QuestGiverGUID = erdanii.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    for (uint32 elapsed = 0; elapsed < 500; elapsed += 50)
        player.Unit::Update(50);

    auto const* follower = garrison->GetFollowerByID(FollowerId);
    Require(player.GetQuestRewardStatus(Recruitment) && follower, "The real recruitment reward did not add Erdanii");
    auto const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(player.GetMoney() == money && garrison->GetFollowerByID(FollowerId) == follower,
        "A duplicate turn-in changed the reward or follower record");
    UpdateQuestPhase(player, map, erdanii);
    Require(!player.InSamePhase(&erdanii), "Erdanii still offers recruitment after joining the garrison");

    auto const departures = *player.GetSummonList(DepartureActor);
    Require(departures.size() == 1, "The recruitment reward must summon one Erdanii departure actor");
    ObjectGuid const departureGuid = departures.front();
    Creature* departure = map.GetCreature(departureGuid);
    Require(departure && departure->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 172933,
        "The original reward spell must create the departure actor");
    Require(departure->IsInPersonnalVisibilityList(player.GetGUID()),
        "The original departure summon must remain personal");
    if (std::getenv("LEGION_ERDANII_EXPECT_STOCK"))
    {
        Require(departure->GetMotionMaster()->GetCurrentMovementGeneratorType() == IDLE_MOTION_TYPE,
            "The original departure was expected to remain stationary");
        departure->ToTempSummon()->UnSummon();
        map.RemoveAllObjectsInRemoveList();
        std::cout << "EXPECTED BASELINE: Erdanii stays stationary after the real reward\n";
        return;
    }

    uint8 farewell = 0;
    Require(sCreatureTextMgr->HasBroadCastText(DepartureActor, 88246, farewell) && farewell == 3,
        "Missing original Erdanii farewell broadcast");
    auto spoken = [&] { return (sCreatureTextMgr->*Access(ErdaniiTextRepeatTag{}))(departure, farewell); };
    auto tick = [&]
    {
        Require(map.GetCreature(departureGuid) == departure, "Erdanii disappeared before the departure tick");
        departure->Update(50);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    };
    Require(departure->GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE &&
        !departure->IsWalking() && spoken().empty(), "Erdanii did not start running before the farewell");
    float const startX = departure->GetPositionX();
    for (uint32 elapsed = 0; elapsed < 2500; elapsed += 50)
        tick();
    std::cout << "Erdanii departure X " << startX << " -> " << departure->GetPositionX()
              << ", spline X " << departure->movespline->FinalDestination().x << '\n';
    Require(spoken().size() == 1, "Erdanii did not send the native farewell after departure");
    Require(departure->GetPositionX() < startX - 6.0f, "Erdanii did not move south along the departure path");
    for (uint32 elapsed = 0; elapsed < 2500; elapsed += 50)
        tick();
    Require(departure->GetPositionX() < 6307.0f && spoken().size() == 1,
        "Erdanii did not reach the south approach or repeated the farewell");
    for (uint32 elapsed = 0; elapsed < 6000 && map.GetCreature(departureGuid); elapsed += 50)
        tick();
    Require(!map.GetCreature(departureGuid) && player.GetSummonList(DepartureActor)->empty(),
        "The permanent-duration departure summon was not cleaned up");
    std::cout << "PASS Chains of Iron, one Erdanii follower, southbound farewell and cleanup\n";
}
