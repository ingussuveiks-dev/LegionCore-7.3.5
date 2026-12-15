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
    std::cout << "OPEN Erdanii departure actors: " << departures.size() << '\n';
    for (ObjectGuid const& guid : departures)
        if (auto* creature = map.GetCreature(guid))
            if (auto* summon = creature->ToTempSummon())
                summon->UnSummon();
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS Chains of Iron and Erdanii awarded the same Alliance character one follower\n";
}
