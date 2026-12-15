InstanceMap& CheckShattrathRestart(DungeonPlayer& rider, DungeonPlayer* member, Group* party,
    InstanceMap& interrupted, Map& outdoor)
{
    using namespace ShattrathIronStarSteering;
    uint32 const quest = rider.GetTeam() == HORDE ? ShattrathEntry::HordeQuest : ShattrathEntry::AllianceQuest;
    uint32 const victory = rider.GetTeam() == HORDE ? 35001 : 34999;
    uint32 const oldId = interrupted.GetInstanceId();
    auto* scenario = sScenarioMgr->GetScenario(oldId);
    auto* script = interrupted.GetInstanceScript();
    Require(scenario && script && scenario->GetCurrentStep() == 0, "A fresh Shattrath attempt is required to exercise restart");

    script->Update(50);
    auto* thaelin = rider.FindNearestCreature(77192, 40.f);
    auto* source = rider.FindNearestCreature(SourceEntry, 40.f);
    Require(thaelin && source, "The original start actors are missing before the interrupted ride");
    auto stand = [&](WorldObject const& actor)
    {
        interrupted.PlayerRelocation(&rider, actor.GetPositionX(), actor.GetPositionY(), actor.GetPositionZ(), actor.GetOrientation());
    };
    stand(*thaelin);
    ChooseStory(rider, *thaelin, 17094);
    stand(*source);
    Click(rider, *source);
    script->Update(50);
    auto* star = source->FindNearestCreature(ControlledEntry, 7.f);
    Require(star && rider.GetUnitBeingMoved() == star && scenario->GetCurrentStep() == HarborStep,
        "The original attempt did not board the controllable Iron Star");
    WorldPackets::Movement::SetActiveMover acknowledge{WorldPacket(CMSG_SET_ACTIVE_MOVER)};
    acknowledge.ActiveMover = star->GetGUID();
    rider.GetSession()->HandleSetActiveMover(acknowledge);
    DriveToHarbor(rider, interrupted, *star, *script);
    WorldPackets::Movement::MoveTeleportAck landed{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    landed.MoverGUID = rider.GetGUID();
    rider.GetSession()->HandleMoveTeleportAck(landed);
    script->Update(50);
    Require(HarborReached(*scenario) && rider.GetUnitBeingMoved() == &rider && !rider.HasPendingTeleport(),
        "The interrupted scenario never recorded its real harbor arrival");

    auto reset = [](DungeonPlayer& player)
    {
        WorldPackets::Instance::ResetInstances packet{WorldPacket(CMSG_RESET_INSTANCES)};
        player.GetSession()->HandleResetInstances(packet);
    };
    Difficulty const difficulty = interrupted.GetDifficultyID();
    if (party)
    {
        reset(*member);
        Require(party->GetBoundInstance(difficulty, MapId) && sScenarioMgr->GetScenario(oldId) == scenario,
            "The non-leader reset discarded the active group scenario");
        reset(rider);
        Require(party->GetBoundInstance(difficulty, MapId) && HarborReached(*scenario),
            "The leader reset an occupied Shattrath instance");
    }
    else
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = rider.FindQuestSlot(quest);
        rider.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(rider.GetQuestStatus(quest) == QUEST_STATUS_NONE, "The quest log did not abandon the interrupted solo attempt");
    }

    Position outside = ShattrathEntry::ArchOfShatar;
    outside.m_positionX -= ShattrathEntry::ArchRadius + 2.f;
    Require(rider.TeleportTo(ShattrathEntry::Draenor, outside.GetPositionX(), outside.GetPositionY(),
        outside.GetPositionZ(), outside.GetOrientation()), "Shattrath departure did not request outdoor Talador");
    WorldPackets::Movement::WorldPortResponse entered{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    rider.GetSession()->HandleWorldPortResponse(entered);
    Require(rider.GetMap() == &outdoor && !rider.HasPendingTeleport() && !interrupted.HavePlayers(),
        "The original scenario still has an occupant after the departure");
    if (party)
    {
        reset(rider);
        Require(!party->GetBoundInstance(difficulty, MapId), "The leader reset did not release the empty Shattrath group save");
    }
    else
        Require(!rider.GetBoundInstance(MapId, difficulty), "The quest scenario retained a solo dungeon bind");

    auto* baseMap = dynamic_cast<MapInstanced*>(sMapMgr->FindBaseMap(MapId));
    Require(baseMap, "Shattrath is missing its native instance owner");
    baseMap->Update(1u + std::max<uint32>(sWorld->getIntConfig(CONFIG_INSTANCE_UNLOAD_DELAY), 60000u));
    Require(!baseMap->FindInstanceMap(oldId) && !sScenarioMgr->GetScenario(oldId),
        "The empty Shattrath map or its scenario manager entry survived expiry");

    if (!party)
    {
        auto const* placement = sObjectMgr->GetCreatureData(378791);
        Require(placement, "The original Khadgar questgiver has no placement for the retry");
        outdoor.LoadGrid(placement->posX, placement->posY);
        outdoor.PlayerRelocation(&rider, placement->posX, placement->posY, placement->posZ, placement->orientation);
        auto* khadgar = rider.FindNearestCreature(75805, INTERACTION_DISTANCE);
        Require(khadgar && khadgar->GetDBTableGUIDLow() == 378791, "Khadgar was missing after the abandoned scenario");
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = khadgar->GetGUID();
        accept.QuestID = quest;
        rider.GetSession()->HandleQuestGiverAcceptQuest(accept);
    }
    Require(rider.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !rider.GetQuestObjectiveData(quest, victory) &&
        !rider.GetQuestRewardStatus(quest), "Restarting the unfinished scenario already granted victory or lost quest admission");

    Position arch = ShattrathEntry::ArchOfShatar;
    arch.m_positionZ = outdoor.GetHeight(arch.GetPositionX(), arch.GetPositionY(), arch.GetPositionZ() + 4.f, true, 10.f) + 0.1f;
    outdoor.PlayerRelocation(&rider, arch.GetPositionX(), arch.GetPositionY(), arch.GetPositionZ(), arch.GetOrientation());
    sScriptMgr->OnUpdate(&rider, 50);
    Require(rider.IsBeingTeleportedFar() && rider.GetTeleportMap() && rider.GetTeleportMap()->GetInstanceId() != oldId,
        "Returning through the real arch selected the interrupted instance");
    rider.GetSession()->HandleWorldPortResponse(entered);
    auto* newMap = rider.GetMap()->ToInstanceMap();
    auto* fresh = newMap ? sScenarioMgr->GetScenario(newMap->GetInstanceId()) : nullptr;
    Require(newMap && fresh && fresh->GetCurrentStep() == 0 && !HarborReached(*fresh) &&
        !rider.GetScenarioId() && !rider.HasPendingTeleport(), "The fresh instance inherited interrupted scenario progress");
    std::cout << "PASS quest " << quest << (party ? " group reset" : " solo abandonment and unload")
        << " retired instance " << oldId << " and restarted at Preparations in " << newMap->GetInstanceId() << '\n';
    return *newMap;
}
