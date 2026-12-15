void CheckOpen86Jorune(Route const& route)
{
    bool const alliance = route.Race == RACE_HUMAN;
    uint32 const quest = route.Quest, audience = 78703, victory = 78501;
    uint32 const menuId = alliance ? 16357 : 16356;
    Map map(Draenor,300,0,DIFFICULTY_NONE);
    DungeonPlayer player(map,route.Race,2620000 + quest * 4 + route.Race);
    Prepare(player);
    player.SetLevel(route.Level);
    player.SetFlag(UNIT_FIELD_FLAGS,UNIT_FLAG_PVP_ATTACKABLE);
    auto& mage = FindEnemy(map,route.Giver);
    auto& originalWard = FindEnemy(map,330541);
    FindEnemy(map,327611);
    UpdateQuestPhase(player,map,mage);
    bool const baseline = std::getenv("LEGION_OPEN86_JORUNE_BASELINE");
    if (!baseline)
    {
        AcceptAt(player,map,mage,quest);
        Require(!player.IsActiveQuest(quest), "The finale was offered before An'dure was rewarded");
    }
    player.SetRewardedQuest(alliance ? 34415 : 34414);
    AcceptAt(player,map,mage,quest);
    Require(player.IsActiveQuest(quest), "The correct mage failed to offer the finale");

    if (baseline)
    {
        if (alliance)
        {
            SelectQuestDialogue(player,mage,menuId);
            Require(player.GetQuestObjectiveData(quest,audience) == 1 && !player.HasPendingTeleport(),
                "The old Elandra dialogue no longer demonstrates the missing transfer");
        }
        else
        {
            WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
            hello.Unit = mage.GetGUID();
            player.GetSession()->HandleGossipHelloOpcode(hello);
            Require(!player.PlayerTalkClass->GetGossipMenu().GetItem(0),"The old Manduil menu unexpectedly has the confrontation option");
        }
        std::cout << "EXPECTED COUNTERFACTUAL original mage lacks a working garden transfer, quest " << quest << '\n';
        return;
    }

    auto acknowledge = [&]()
    {
        Require(player.IsBeingTeleportedNear(), "The actual mage selection did not initiate a same-map transfer");
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = player.GetGUID();
        player.GetSession()->HandleMoveTeleportAck(ack);
        for (auto elapsed = 0u; elapsed < 1250; elapsed += 50)
            player.Unit::Update(50);
    };

    SelectQuestDialogue(player,mage,menuId);
    if (std::getenv("LEGION_OPEN86_JORUNE_IMMEDIATE_BASELINE"))
    {
        Require(player.HasPendingTeleport() && !player.GetQuestObjectiveData(quest,audience),
            "The original immediate departure did not reproduce the missing ward scene");
        std::cout << "EXPECTED COUNTERFACTUAL quest " << quest << " departs without the mine ward scene\n";
        acknowledge();
        return;
    }

    auto findActor = [&](uint32 entry) -> Creature*
    {
        std::list<Creature*> actors;
        mage.GetCreatureListWithEntryInGrid(actors, entry, 55.0f);
        for (Creature* actor : actors)
            if (actor->ToTempSummon() && actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
                actor->HasQuestObjectScope() && actor->IsInPersonnalVisibilityList(player.GetGUID()))
                return actor;
        return nullptr;
    };
    uint32 const sceneMage = alliance ? 78706 : 78705;
    Creature* speaker = findActor(sceneMage);
    Creature* ward = findActor(78704);
    Creature* crystal = findActor(78707);
    Require(speaker && ward && crystal && originalWard.ShouldHideFor(player.GetGUID()) && mage.ShouldHideFor(player.GetGUID()),
        "The private actors did not replace the mage and ward for their owner");
    ObjectGuid const other = ObjectGuid::Create<HighGuid::Player>(player.GetGUIDLow() + 1);
    Require(!originalWard.ShouldHideFor(other) && !mage.ShouldHideFor(other) &&
        !speaker->IsInPersonnalVisibilityList(other) && !ward->IsInPersonnalVisibilityList(other) && !crystal->IsInPersonnalVisibilityList(other),
        "The mine ward presentation leaked to another player");
    Require(!player.HasPendingTeleport() && player.GetQuestObjectiveData(quest,audience) == 1 &&
        ward->HasAura(78775) && !player.GetQuestObjectiveData(quest,victory),
        "The mine audience or ward did not initialize before travel");
    mage.AI()->sGossipSelect(&player,menuId,0);
    Require(findActor(sceneMage) == speaker && findActor(78704) == ward && findActor(78707) == crystal,
        "A duplicate selection replaced a running personal scene");

    Approach(player,map,originalWard);
    mage.AI()->UpdateLifecycle(10);
    Require(!player.HasPendingTeleport() && !originalWard.ShouldHideFor(player.GetGUID()) &&
        !mage.ShouldHideFor(player.GetGUID()) && player.GetQuestObjectiveData(quest,audience) == 1,
        "Leaving the scene did not restore shared actors and preserve the legitimate audience");
    map.RemoveAllObjectsInRemoveList();

    Approach(player,map,mage);
    SelectQuestDialogue(player,mage,menuId);
    speaker = findActor(sceneMage);
    ward = findActor(78704);
    crystal = findActor(78707);
    Require(speaker && ward && crystal && !player.HasPendingTeleport(), "The already-credited mine dialogue could not be retried");
    mage.AI()->UpdateLifecycle(4000);
    mage.AI()->UpdateLifecycle(3500);
    Require(speaker->GetChannelSpellId() == 156062 && speaker->GetChannelObjects().size() == 1 &&
        *speaker->GetChannelObjects().begin() == crystal->GetGUID(), "The ward scene did not channel toward its own crystal");
    mage.AI()->UpdateLifecycle(2500);
    mage.AI()->UpdateLifecycle(4000);
    Require(!player.HasPendingTeleport() && !speaker->GetChannelSpellId() && !ward->HasAura(78775),
        "The ward and the beam did not end before travel");
    mage.AI()->UpdateLifecycle(1300);
    Require(!mage.ShouldHideFor(player.GetGUID()) && !originalWard.ShouldHideFor(player.GetGUID()),
        "The staged view remained hidden after departure");
    acknowledge();
    Require(player.GetExactDist(2531.7f,2719.86f,234.954f) < 5.0f &&
        player.GetQuestObjectiveData(quest,audience) == 1 && !player.GetQuestObjectiveData(quest,victory),
        "The original garden transfer did not give exactly one audience credit");
    auto& returnMage = FindEnemy(map,alliance ? 146980558 : 146980559);
    auto& boss = FindEnemy(map,12848963);
    UpdateQuestPhase(player,map,returnMage);
    Require(player.InSamePhase(&returnMage), "The original return mage was invisible at the garden");
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = returnMage.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    Require(!player.PlayerTalkClass->GetGossipMenu().GetItem(0), "The return mage offered the exit before victory");
    if (alliance)
        KillWithGuardian(player,map,boss);
    else
        Kill(player,map,boss,true);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest,victory) == 1,
        "Defeating the real Kaelynara did not complete the finale");
    player.CombatStop();
    Approach(player,map,returnMage);
    SelectQuestDialogue(player,returnMage,16367);
    acknowledge();
    Require(player.GetExactDist(2421.56f,2758.93f,115.091f) < 5.0f,
        "The original return magic did not reach Jorune Mine");
    auto& doruu = FindEnemy(map,327611);
    Open50Reward(player,map,doruu,quest);
    std::cout << "PASS quest " << quest << " original mage selection, native arrival, Kaelynara's death, return and Doruu reward\n";
}
