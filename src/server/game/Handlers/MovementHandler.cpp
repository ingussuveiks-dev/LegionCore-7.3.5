/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2005-2009 MaNGOS <http://getmangos.com/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#define MOVEMENT_PACKET_TIME_DELAY 0
#include "Anticheat.h"
#include "ObjectMgr.h"
#include "WaypointMovementGenerator.h"
#include "FlightPathMovementGenerator.h"
#include "Garrison.h"
#include "PlayerDefines.h"
#include "InstancePackets.h"
#include "Vehicle.h"
#include "HeartlandKite.h"
#include "BrokenShoreRavenSeat.h"
#include "CouncilArtifactGift.h"
#include "QuestData.h"
#include "ShattrathShipFlightMovement.h"
#include "TimeSync.h"
#include "SpellMgr.h"
#include "Timer.h"
#include "ToTheDeeps.h"

void WorldSession::HandleWorldPortResponse(WorldPackets::Movement::WorldPortResponse& /*packet*/)
{
    HandleWorldPortAck();
}

void WorldSession::HandleWorldPortAck()
{
    Player* player = GetPlayer();
    if (!player || PlayerLogout())
        return;

    if (!player->IsBeingTeleportedFar() || player->IsChangeMap())
        return;

    player->SetChangeMap(true);
    bool seamlessTeleport = player->IsBeingTeleportedSeamlessly();

    Map* teleport = GetPlayer()->GetTeleportMap();
    GetPlayer()->ResetTeleMap();

    player->SetSemaphoreTeleportFar(false);

    if (Unit* mover = player->GetUnitBeingMoved())
        mover->ClearUnitState(UNIT_STATE_JUMPING);

    Map* oldMap = player->GetMap();
    WorldLocation const loc = player->GetTeleportDest();
    bool const toTheDeepsArrival = (player->GetTeleportOptions() & ToTheDeeps::FarTeleport) &&
        oldMap->GetId() == ToTheDeeps::Maelstrom && loc.GetMapId() == ToTheDeeps::Vashjir;
    if (!MapManager::IsValidMapCoord(loc))
    {
        player->SetChangeMap(false);
        LogoutPlayer(false);
        return;
    }

    MapEntry const* mEntry = sMapStore.LookupEntry(loc.GetMapId());
    InstanceTemplate const* mInstance = sObjectMgr->GetInstanceTemplate(loc.GetMapId());

    if (!player->m_InstanceValid && (!mInstance && !mEntry->IsScenario()))
        player->m_InstanceValid = true;

    if (player->IsInWorld())
        oldMap->RemovePlayerFromMap(player, false);

    Map* newMap = teleport ? teleport : sMapMgr->CreateMap(loc.GetMapId(), player);
    if (!newMap || !newMap->CanEnter(player))
    {
        player->TeleportTo(player->m_homebindMapId, player->m_homebindX, player->m_homebindY, player->m_homebindZ, player->GetOrientation());
        player->SetChangeMap(false);
        return;
    }
    if (newMap && GetMap() != newMap)
    {
        //move us to destination phread for future perfom addto map by this function
        TC_LOG_ERROR("network", "WorldSession::HandleMoveWorldportAckOpcode Map %d could not be enter player %d with bed session code", loc.GetMapId(), player->GetGUIDLow());
        player->TeleportTo(loc, GetPlayer()->GetTeleportOptions());
        return;
    }
    player->Relocate(&loc);

    if (player->InBattleground())
    {
        if (!mEntry->IsBattlegroundOrArena())
        {
            if (player->GetBattleground())
                player->LeaveBattleground(false);

            player->SetBattlegroundId(0, MS::Battlegrounds::BattlegroundTypeId::None);
            player->SetBGTeam(0);
            if (player->GetTransport())
            {
                player->m_transport->RemovePassenger(player);
                player->m_transport = nullptr;
                player->m_movementInfo.transport.Reset();
            }
        }
    }

    player->ResetMap();
    player->SetMap(newMap);

    if (!seamlessTeleport)
        player->SendInitialPacketsBeforeAddToMap(false);

    if (!player->GetMap()->AddPlayerToMap(player, !seamlessTeleport))
    {
        player->ResetMap();
        player->SetMap(oldMap);
        player->SetChangeMap(false);
        player->TeleportTo(player->m_homebindMapId, player->m_homebindX, player->m_homebindY, player->m_homebindZ, player->GetOrientation());
        return;
    }

    if (player->InBattleground())
        if (mEntry->IsBattlegroundOrArena())
            if (Battleground* bg = player->GetBattleground())
                if (player->IsInvitedForBattlegroundInstance(player->GetBattlegroundId()))
                    bg->AddPlayer(player);

    if (seamlessTeleport)
    {
        //player->UpdateVisibilityForPlayer();
        if (Garrison* garrison = player->GetGarrison())
            garrison->SendRemoteInfo();
    }
    else
        player->UpdateVisibilityForPlayer();

    if (player->GetMotionMaster()->GetCurrentMovementGeneratorType() == FLIGHT_MOTION_TYPE)
    {
        if (!seamlessTeleport)
        {
            if (!player->InBattleground())
            {
                auto flight = dynamic_cast<FlightPathMovementGenerator*>(player->GetMotionMaster()->top());
                flight->Initialize(*player);
            }
            else
            {
                player->GetMotionMaster()->MovementExpired();
                player->CleanupAfterTaxiFlight();
            }
        }
    }

    if (Corpse* corpse = sObjectAccessor->GetCorpseForPlayerGUID(player->GetGUID()))
    {
        if (corpse->GetType() != CORPSE_BONES && corpse->GetMapId() == player->GetMapId() &&
            corpse->GetInstanceId() == player->GetInstanceId())
        {
            if (mEntry->IsDungeon())
            {
                player->ResurrectPlayer(0.5f, false);
                player->SpawnCorpseBones();
            }
        }
    }

    bool allowMount = !mEntry->IsDungeon() || mEntry->IsBattlegroundOrArena();
    if (mInstance)
    {
        Difficulty diff = player->GetDifficultyID(mEntry);
        if (MapDifficultyEntry const* mapDiff = sDB2Manager.GetMapDifficultyData(mEntry->ID, diff))
            if (mapDiff->GetRaidDuration())
                if (time_t timeReset = sWorld->getInstanceResetTime(mapDiff->GetRaidDuration()))
                    player->SendInstanceResetWarning(mEntry->ID, diff, uint32(timeReset - GameTime::GetGameTime()));

        allowMount = mInstance->AllowMount;
    }

    if (!allowMount || (player->GetMapId() == 530 && player->GetCurrentZoneID() == 0))
        player->RemoveAurasByType(SPELL_AURA_MOUNTED);

    if (player->pvpInfo.inHostileArea)
        player->CastSpell(player, 2479, true);
    else if (player->IsPvP() && !player->HasFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_IN_PVP))
        player->UpdatePvP(false, false);

    player->ResummonPetTemporaryUnSummonedIfAny();
    player->SummonLastSummonedBattlePet();

    player->ProcessDelayedOperations();
    player->ReCreateAreaTriggerObjects();
    player->SetLastWorldStateUpdateTime(time_t(0));
    player->SetChangeMap(false);
    SendInitialPacketsAfterMapLoading();

    // Both Shaman quests use creature credit 105805. This arrival is only for 43644.
    if (toTheDeepsArrival && ToTheDeeps::NeedsArrival(*player))
        if (SpellTargetPosition const* landing = sSpellMgr->GetSpellTargetPosition(ToTheDeeps::Travel);
            landing && player->GetMapId() == landing->target_mapId &&
            player->GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 1.0f)
            if (Quest const* quest = sQuestDataStore->GetQuestTemplate(ToTheDeeps::Quest))
                for (QuestObjective const& objective : quest->GetObjectives())
                    if (objective.ID == ToTheDeeps::ArrivalObjective && objective.ObjectID == ToTheDeeps::ArrivalCredit &&
                        objective.Type == QUEST_OBJECTIVE_MONSTER && objective.Amount == 1)
                    {
                        player->SetQuestObjectiveData(quest, &objective, 1);
                        player->SendQuestUpdateAddCredit(quest, ObjectGuid::Empty, objective, 1);
                        if (player->CanCompleteQuest(ToTheDeeps::Quest))
                            player->CompleteQuest(ToTheDeeps::Quest);
                        break;
                    }
}

void WorldSession::HandleMoveTeleportAck(WorldPackets::Movement::MoveTeleportAck& packet)
{
    Player* plMover = Unit::ToPlayer(_player->GetUnitBeingMoved());

    if (plMover && plMover->IsBeingTeleportedSeamlessly())
        return;

    if (!plMover || !plMover->IsBeingTeleportedNear())
        return;

    if (packet.MoverGUID != plMover->GetGUID())
        return;

    if (plMover->GetMapId() == 0 && plMover->IsMapObjectArrivalProtected())
        if (SpellTargetPosition const* portal = sSpellMgr->GetSpellTargetPosition(228327))
            if (portal->target_mapId == 0 && plMover->GetTeleportDest().GetExactDist(
                Position(portal->target_X, portal->target_Y, portal->target_Z)) < 0.1f)
                TC_LOG_INFO("maps", "Stormwind Dalaran portal: teleport acknowledged for player %u at tick %u",
                    plMover->GetGUIDLow(), getMSTime());

    bool councilGiftArrival = plMover->GetTeleportOptions() & CouncilArtifactGift::NearTeleport;
    bool dreadscarReturn = plMover->GetTeleportOptions() & TELE_TO_DREADSCAR_RETURN;
    plMover->SetSemaphoreTeleportNear(false);

    uint32 old_zone = plMover->GetCurrentZoneID();
    Position landing = plMover->GetTeleportDest();
    if ((plMover->GetTeleportOptions() & TELE_TO_NOT_LEAVE_TRANSPORT) && !plMover->GetVehicle())
        if (Transport* ship = plMover->GetTransport())
            if (ship->GetGUID() == plMover->m_movementInfo.transport.Guid)
            {
                float x, y, z, o;
                plMover->GetTransOffset().GetPosition(x, y, z, o);
                ship->CalculatePassengerPosition(x, y, z, &o);
                landing.Relocate(x, y, z, o);
            }
    plMover->UpdatePosition(landing, true);
    plMover->NotifyMapObjectArrivalLoaded(int32(plMover->GetMapId()));

    uint32 newzone, newarea;
    plMover->GetZoneAndAreaId(newzone, newarea);
    plMover->UpdateZone(newzone, newarea);

    if (old_zone != newzone)
    {
        if (plMover->pvpInfo.inHostileArea)
            plMover->CastSpell(plMover, 2479, true);

        else if (plMover->IsPvP() && !plMover->HasFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_IN_PVP))
            plMover->UpdatePvP(false, false);
    }

    GetPlayer()->ResummonPetTemporaryUnSummonedIfAny();
    GetPlayer()->SummonLastSummonedBattlePet();
    GetPlayer()->ProcessDelayedOperations();
    GetPlayer()->ReCreateAreaTriggerObjects();

    if (Unit* mover = _player->GetUnitBeingMoved())
    {
        mover->m_movementInfo.MoveTime = GameTime::GetGameTimeMS();
        mover->m_movementInfo.ClientMoveTime = packet.ClientMoveTime;
        mover->m_movementInfo.Pos = mover->GetPosition();

        //WorldPackets::Movement::MoveUpdateTeleport packet;
        //packet.movementInfo = &mover->m_movementInfo;
        //packet.movementInfo->RemoteTimeValid = true;
        //mover->SendMessageToSet(packet.Write(), mover);

        mover->ClearUnitState(UNIT_STATE_JUMPING);
    }
    SendInitialPacketsAfterMapLoading();

    if (councilGiftArrival)
        CouncilArtifactGift::OnArrival(*plMover);

    // The ritual can already be COMPLETE on the platform. Record the optional return for the active log entry.
    if (dreadscarReturn && plMover->GetMapId() == 1107 && plMover->IsAlive())
    {
        constexpr uint32 ritualQuest = 42517, returnCredit = 109874;
        auto const status = plMover->GetQuestStatus(ritualQuest);
        if ((status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
            !plMover->GetQuestObjectiveData(ritualQuest, returnCredit))
            if (auto const* quest = sQuestDataStore->GetQuestTemplate(ritualQuest))
                for (auto const& objective : quest->GetObjectives())
                    if (objective.ObjectID == returnCredit && objective.Type == QUEST_OBJECTIVE_MONSTER && objective.Amount == 1)
                    {
                        plMover->SetQuestObjectiveData(quest, &objective, 1);
                        plMover->SendQuestUpdateAddCredit(quest, ObjectGuid::Empty, objective, 1);
                        break;
                    }
    }
}

void WorldSession::HandleMovementOpcodes(WorldPackets::Movement::ClientPlayerMovement& packet)
{
    HandleMovementOpcode(packet.GetOpcode(), packet.movementInfo);
}

void WorldSession::HandleMovementOpcode(OpcodeClient opcode, MovementInfo& movementInfo)
{
    Unit* mover = _player->GetUnitBeingMoved();

    if (!mover || HeartlandKite::OwnsRoute(*_player, *mover))
        return;

    Player* plrMover = mover->ToPlayer();
    if (mover->GetVehicleKit())
        if (mover->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED))
            if (Unit* charmer = mover->GetCharmer())
                if (charmer->IsPlayer())
                    plrMover = charmer->ToPlayer();

    if (plrMover && (plrMover->IsBeingTeleported() || plrMover->IsMapObjectArrivalProtected() ||
        plrMover->IsMovieMovementHeld() || ShattrathShipFlight::HoldsMovement(*plrMover)))
        return;

    GetPlayer()->ValidateMovementInfo(&movementInfo);
    if (movementInfo.Guid != mover->GetGUID() || !movementInfo.Pos.IsPositionValid())
        return;

    if (plrMover && (plrMover->GetUInt32Value(UNIT_FIELD_EMOTE_STATE) != 0))
        plrMover->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_ONESHOT_NONE);

    if (plrMover && !plrMover->GetCheatData()->HandleAnticheatTests(movementInfo, this, opcode))
        return;

    if (mover->HasAuraType(SPELL_AURA_MOD_POSSESS) || (plrMover && plrMover->HasAuraType(SPELL_AURA_MOD_POSSESS)))
        if (movementInfo.HasMovementFlag(MOVEMENTFLAG_WALKING))
            movementInfo.RemoveMovementFlag(MOVEMENTFLAG_WALKING);

    RelocateMover(movementInfo);

    if (AssaultBrokenShore::IsArcaneRavenRider(*mover))
        return;

    // handle fall on server
    // fall damage generation (ignore in flight case that can be triggered also at lags in moment teleportation to another map).
    if (opcode == CMSG_MOVE_FALL_LAND && plrMover && !plrMover->isInFlight())
    {
        plrMover->HandleFall(movementInfo);
        plrMover->ClearUnitState(UNIT_STATE_LONG_JUMP);

        if (plrMover->GetKnockBackTime())
        {
            plrMover->SetKnockBackTime(0);
            plrMover->ClearUnitState(UNIT_STATE_JUMPING);
        }
    }

    if (plrMover)
    {
        if (plrMover->IsSitState() && (movementInfo.HasMovementFlag(MOVEMENTFLAG_MASK_MOVING | MOVEMENTFLAG_MASK_TURNING)))
            plrMover->SetStandState(UNIT_STAND_STATE_STAND);

        plrMover->UpdateFallInformationIfNeed(movementInfo, opcode);

        if (movementInfo.Pos.GetPositionZ() < plrMover->GetMap()->GetMinHeight(movementInfo.Pos))
        {
            if (!(plrMover->GetBattleground() && plrMover->GetBattleground()->HandlePlayerUnderMap(_player)))
            {
                if (plrMover->IsAlive())
                {
                    //! Client Crash.
                    //plrMover->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_IS_OUT_OF_BOUNDS);
                    plrMover->EnvironmentalDamage(DAMAGE_FALL_TO_VOID, GetPlayer()->GetMaxHealth());
                    if (!plrMover->IsAlive())
                        plrMover->KillPlayer();
                }
            }
        }

        if (opcode == CMSG_MOVE_JUMP)
        {
            DamageInfo dmgInfoProc = DamageInfo(mover, mover, 0, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, 0);
            mover->ProcDamageAndSpellFor(false, mover, PROC_FLAG_ON_JUMP, PROC_EX_NORMAL_HIT, BASE_ATTACK, nullptr, &dmgInfoProc);
        
            plrMover->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_JUMP, 0, 605); // Mind Control
        }

        const bool no_fly_auras = !(plrMover->HasAuraType(SPELL_AURA_FLY) || plrMover->HasAuraType(SPELL_AURA_MOD_INCREASE_VEHICLE_FLIGHT_SPEED)
            || plrMover->HasAuraType(SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED) || plrMover->HasAuraType(SPELL_AURA_MOD_INCREASE_FLIGHT_SPEED)
            || plrMover->HasAuraType(SPELL_AURA_MOD_MOUNTED_FLIGHT_SPEED_ALWAYS));
        const bool fly_flags = movementInfo.HasMovementFlag(MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING | MOVEMENTFLAG_DISABLE_GRAVITY);

        if (plrMover->GetSession()->GetSecurity() < SEC_MODERATOR)
        {
            if (no_fly_auras && fly_flags)
                plrMover->SetCanFly(false);

            if (!plrMover->HasAuraType(SPELL_AURA_DISABLE_GRAVITY) && movementInfo.HasMovementFlag(MOVEMENTFLAG_DISABLE_GRAVITY))
                plrMover->SetDisableGravity(false);
        }
    }

    // update change mover position to other clients
    WorldPackets::Movement::MoveUpdate moveUpdate;
    moveUpdate.movementInfo = &mover->m_movementInfo;
    moveUpdate.movementInfo->RemoteTimeValid = true;
    mover->SendMessageToSet(moveUpdate.Write(), _player);
}

void WorldSession::HandleForceSpeedChangeAck(WorldPackets::Movement::MovementSpeedAck& packet)
{
    Player* player = GetPlayer();
    player->ValidateMovementInfo(&packet.Ack.movementInfo);

    if (player->GetGUID() != packet.Ack.movementInfo.Guid)
        return;

    // Process anticheat checks, remember client-side speed ...
    if (_player->GetUnitBeingMoved() == _player && !_player->GetCheatData()->HandleSpeedChangeAck(packet.Ack.movementInfo, this, packet.GetOpcode(), packet.Speed))
        return;

    // relocate
    RelocateMover(packet.Ack.movementInfo);
    ///@ Kills a player after resurrection!
    //player->UpdateFallInformationIfNeed(packet.Ack.movementInfo, packet.GetOpcode());

    UnitMoveType moveType;
    OpcodeServer updateOpcode;
    switch (packet.GetOpcode())
    {
        case CMSG_MOVE_FORCE_WALK_SPEED_CHANGE_ACK:        moveType = MOVE_WALK;        updateOpcode = SMSG_MOVE_UPDATE_WALK_SPEED;      break;
        case CMSG_MOVE_FORCE_RUN_SPEED_CHANGE_ACK:         moveType = MOVE_RUN;         updateOpcode = SMSG_MOVE_UPDATE_RUN_SPEED;       break;
        case CMSG_MOVE_FORCE_RUN_BACK_SPEED_CHANGE_ACK:    moveType = MOVE_RUN_BACK;    updateOpcode = SMSG_MOVE_UPDATE_RUN_BACK_SPEED;  break;
        case CMSG_MOVE_FORCE_SWIM_SPEED_CHANGE_ACK:        moveType = MOVE_SWIM;        updateOpcode = SMSG_MOVE_UPDATE_SWIM_SPEED;      break;
        case CMSG_MOVE_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:   moveType = MOVE_SWIM_BACK;   updateOpcode = SMSG_MOVE_UPDATE_SWIM_BACK_SPEED; break;
        case CMSG_MOVE_FORCE_TURN_RATE_CHANGE_ACK:         moveType = MOVE_TURN_RATE;   updateOpcode = SMSG_MOVE_UPDATE_TURN_RATE;       break;
        case CMSG_MOVE_FORCE_FLIGHT_SPEED_CHANGE_ACK:      moveType = MOVE_FLIGHT;      updateOpcode = SMSG_MOVE_UPDATE_FLIGHT_SPEED;    break;
        case CMSG_MOVE_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK: moveType = MOVE_FLIGHT_BACK; updateOpcode = SMSG_MOVE_UPDATE_FLIGHT_BACK_SPEED;  break;
        case CMSG_MOVE_FORCE_PITCH_RATE_CHANGE_ACK:        moveType = MOVE_PITCH_RATE;  updateOpcode = SMSG_MOVE_UPDATE_PITCH_RATE;  break;
        default:
            return;
    }

    // Send notification to other players
    WorldPackets::Movement::MoveUpdateSpeed speedPacket(updateOpcode);
    speedPacket.movementInfo = &player->m_movementInfo;
    speedPacket.movementInfo->RemoteTimeValid = true;
    speedPacket.Speed = player->GetSpeed(moveType);
    player->SendMessageToSet(speedPacket.Write(), false);
}

void WorldSession::HandleMoveKnockBackAck(WorldPackets::Movement::MoveKnockBackAck& packet)
{
    Player* player = GetPlayer();
    Unit* mover = player->GetUnitBeingMoved();
    if (!mover)
        return;

    player->ValidateMovementInfo(&packet.Ack.movementInfo);

    if (player->GetUnitBeingMoved()->GetGUID() != packet.Ack.movementInfo.Guid)
        return;

    // relocate
    RelocateMover(packet.Ack.movementInfo);
    player->UpdateFallInformationIfNeed(packet.Ack.movementInfo, packet.GetOpcode());

    //WorldPackets::Movement::MoveUpdateKnockBack updateKnockBack;
    //updateKnockBack.movementInfo = &player->m_movementInfo;
    //updateKnockBack.movementInfo->RemoteTimeValid = true;
    //player->SendMessageToSet(updateKnockBack.Write(), false);

    mover->ClearUnitState(UNIT_STATE_JUMPING);
}

void WorldSession::HandleMovementAckMessage(WorldPackets::Movement::MovementAckMessage& packet)
{
    Player* player = GetPlayer();

    player->ValidateMovementInfo(&packet.Ack.movementInfo);

    if (player->GetUnitBeingMoved()->GetGUID() != packet.Ack.movementInfo.Guid)
        return;

    if (!_player->GetCheatData()->HandleAnticheatTests(packet.Ack.movementInfo, this, packet.GetOpcode()))
        return;

    // relocate
    RelocateMover(packet.Ack.movementInfo);
    ///@ Kills a player after resurrection!
    //player->UpdateFallInformationIfNeed(packet.Ack.movementInfo, packet.GetOpcode());

    // maybe i use this switch later :)
    /*OpcodeServer updateOpcode;
    switch (packet.GetOpcode())
    {
        case CMSG_MOVE_ENABLE_DOUBLE_JUMP_ACK:             updateOpcode = SMSG_MOVE_UPDATE_WALK_SPEED;      break;
        case CMSG_MOVE_ENABLE_SWIM_TO_FLY_TRANS_ACK:       updateOpcode = SMSG_MOVE_UPDATE_RUN_SPEED;       break;
        case CMSG_MOVE_FEATHER_FALL_ACK:                   updateOpcode = SMSG_MOVE_UPDATE_RUN_BACK_SPEED;  break;
        case CMSG_MOVE_FORCE_ROOT_ACK:                     updateOpcode = SMSG_MOVE_UPDATE_SWIM_SPEED;      break;
        case CMSG_MOVE_FORCE_UNROOT_ACK:                   updateOpcode = SMSG_MOVE_UPDATE_SWIM_BACK_SPEED; break;
        case CMSG_MOVE_GRAVITY_DISABLE_ACK:                updateOpcode = SMSG_MOVE_UPDATE_TURN_RATE;       break;
        case CMSG_MOVE_GRAVITY_ENABLE_ACK:                 updateOpcode = SMSG_MOVE_UPDATE_FLIGHT_SPEED;    break;
        case CMSG_MOVE_HOVER_ACK:                          updateOpcode = SMSG_MOVE_UPDATE_FLIGHT_BACK_SPEED;  break;
        case CMSG_MOVE_SET_CAN_FLY_ACK:                    updateOpcode = SMSG_MOVE_UPDATE_PITCH_RATE;  break;
        case CMSG_MOVE_SET_CAN_TURN_WHILE_FALLING_ACK:     updateOpcode = SMSG_MOVE_UPDATE_FLIGHT_SPEED;    break;
        case CMSG_MOVE_SET_IGNORE_MOVEMENT_FORCES_ACK:     updateOpcode = SMSG_MOVE_UPDATE_FLIGHT_BACK_SPEED;  break;
        case CMSG_MOVE_WATER_WALK_ACK:                     updateOpcode = SMSG_MOVE_UPDATE_PITCH_RATE;  break;
        default:
            return;
    }*/

    // we don't have special opcodes for send movement flags to other clients, simply use SMSG_MOVE_UPDATE with correct moveflags
    WorldPackets::Movement::MoveUpdate moveUpdate;
    moveUpdate.movementInfo = &player->m_movementInfo;
    moveUpdate.movementInfo->RemoteTimeValid = true;
    player->SendMessageToSet(moveUpdate.Write(), false);
}

void WorldSession::HandleSetCollisionHeightAck(WorldPackets::Movement::MoveSetCollisionHeightAck& packet)
{
    Player* player = GetPlayer();
    player->ValidateMovementInfo(&packet.Data.movementInfo);
    if (player->GetUnitBeingMoved()->GetGUID() != packet.Data.movementInfo.Guid)
        return;

    // relocate
    RelocateMover(packet.Data.movementInfo);
    player->UpdateFallInformationIfNeed(packet.Data.movementInfo, packet.GetOpcode());

    WorldPackets::Movement::MoveUpdateCollisionHeight moveUpdate;
    moveUpdate.movementInfo = &player->m_movementInfo;
    moveUpdate.movementInfo->RemoteTimeValid = true;
    moveUpdate.Height = packet.MsgData.Height;
    moveUpdate.Scale = player->GetFloatValue(OBJECT_FIELD_SCALE);
    player->SendMessageToSet(moveUpdate.Write(), false);
}

void WorldSession::HandleSetActiveMover(WorldPackets::Movement::SetActiveMover& packet)
{
    if (Player* player = GetPlayer())
    {
        if (player->IsInWorld() && player->GetUnitBeingMoved() && player->GetUnitBeingMoved()->IsInWorld())
        {
            if (player->GetUnitBeingMoved()->GetGUID() != packet.ActiveMover)
            {
                // Revoking a vehicle sends control-off and restoring the
                // player immediately sends a second mover. The client's zero
                // and former-vehicle acknowledgements may cross that restore.
                // Repair its selected mover only for an actual recent server
                // command; never adopt the GUID supplied by the client.
                if (player->WasClientMoverCommanded(packet.ActiveMover, getMSTime()))
                {
                    WorldPackets::Movement::MoveSetActiveMover update;
                    update.MoverGUID = player->GetUnitBeingMoved()->GetGUID();
                    SendPacket(update.Write());
                    TC_LOG_DEBUG("network", "HandleSetActiveMover: resynchronizing recent control handoff to %s",
                        update.MoverGUID.ToString().c_str());
                    return;
                }

                // A scripted passenger handoff can cross the client's last
                // self-mover notification. Reassert the server-selected mover
                // without accepting client control or restarting its spline.
                if (packet.ActiveMover == player->GetGUID() &&
                    player->GetVehicleBase() == player->GetUnitBeingMoved())
                    if (VehicleSeatEntry const* seat = player->GetVehicle()->GetSeatForPassenger(player))
                        if (!(seat->Flags & VEHICLE_SEAT_FLAG_CAN_CONTROL))
                        {
                            WorldPackets::Movement::MoveSetActiveMover update;
                            update.MoverGUID = player->GetUnitBeingMoved()->GetGUID();
                            SendPacket(update.Write());
                            TC_LOG_DEBUG("network", "HandleSetActiveMover: resending scripted passenger mover %s",
                                update.MoverGUID.ToString().c_str());
                            return;
                        }

                TC_LOG_ERROR("network", "HandleSetActiveMover: incorrect mover guid: mover is %s  and should be %s",
                    packet.ActiveMover.ToString().c_str(), player->GetUnitBeingMoved()->GetGUID().ToString().c_str());
            }
        }
    }
}

void WorldSession::HandleMoveTimeSkipped(WorldPackets::Movement::MoveTimeSkipped& packet)
{
    Player* player = GetPlayer();
    player->m_movementInfo.MoveTime += packet.TimeSkipped;
    player->m_movementInfo.ClientMoveTime += packet.TimeSkipped;

    WorldPackets::Movement::MoveSkipTime lagSync;
    lagSync.MoverGUID = player->GetGUID();
    lagSync.SkippedTime = packet.TimeSkipped;
    player->SendMessageToSet(lagSync.Write(), false);
}

void WorldSession::HandleMoveSplineDone(WorldPackets::Movement::MoveSplineDone& packet)
{
    Player* player = GetPlayer();
    if (ShattrathShipFlight::HoldsMovement(*player))
        return;
    MovementInfo movementInfo = packet.movementInfo;
    _player->ValidateMovementInfo(&movementInfo);

    // in taxi flight packet received in 2 case:
    // 1) end taxi path in far (multi-node) flight
    // 2) switch from one map to other in case multim-map taxi path
    // we need process only (1)
    uint32 curDest = player->m_taxi.GetTaxiDestination();
    if (curDest)
    {
        TaxiNodesEntry const* curDestNode = sTaxiNodesStore.LookupEntry(curDest);

        // far teleport case
        if (curDestNode && curDestNode->ContinentID != player->GetMapId())
        {
            if (player->GetMotionMaster()->GetCurrentMovementGeneratorType() == FLIGHT_MOTION_TYPE)
            {
                auto flight = dynamic_cast<FlightPathMovementGenerator*>(player->GetMotionMaster()->top());

                flight->SetCurrentNodeAfterTeleport();
                TaxiPathNodeEntry const* node = flight->GetPath()[flight->GetCurrentNode()];
                flight->SkipCurrentNode();

                player->TeleportTo(curDestNode->ContinentID, node->Loc.X, node->Loc.Y, node->Loc.Z, player->GetOrientation());
            }
        }

        return;
    }

    if (player->m_taxi.GetPath().size() != 1)
    {
        // relocate
        RelocateMover(movementInfo);
        player->UpdateFallInformationIfNeed(movementInfo, packet.GetOpcode());
        return;
    }

    player->CleanupAfterTaxiFlight();
    player->SetFallInformation(0, player->GetPositionZ());
    if (player->pvpInfo.inHostileArea)
        player->CastSpell(player, 2479, true);
}

void WorldSession::HandleMoveRemoveMovementForceAck(WorldPackets::Movement::MoveRemoveMovementForceAck& packet)
{
    Player* player = GetPlayer();
    player->ValidateMovementInfo(&packet.Ack.movementInfo);
    if (player->GetUnitBeingMoved()->GetGUID() != packet.Ack.movementInfo.Guid)
        return;

    // relocate
    RelocateMover(packet.Ack.movementInfo);
    player->UpdateFallInformationIfNeed(packet.Ack.movementInfo, packet.GetOpcode());
}

void WorldSession::HandleMoveApplyMovementForceAck(WorldPackets::Movement::MoveApplyMovementForceAck& packet)
{
    Player* player = GetPlayer();
    player->ValidateMovementInfo(&packet.Ack.movementInfo);
    if (player->GetUnitBeingMoved()->GetGUID() != packet.Ack.movementInfo.Guid)
        return;

    // relocate
    RelocateMover(packet.Ack.movementInfo);
    player->UpdateFallInformationIfNeed(packet.Ack.movementInfo, packet.GetOpcode());
}

void WorldSession::HandleTimeSyncResponse(WorldPackets::Movement::TimeSyncResponse& packet)
{
    Player* player = GetPlayer();

    if (!player)
    {
        TC_LOG_DEBUG("network", "Discarding time sync response %u while character login has no active player", packet.SequenceIndex);
        return;
    }

    if (!TimeSync::ConsumeResponse(player->m_timeSyncQueue, packet.SequenceIndex))
    {
        TC_LOG_DEBUG("network", "Ignoring stale or unsolicited time sync response %u from %s",
            packet.SequenceIndex, player->GetName());
        return;
    }

    player->m_timeSyncClient = packet.ClientTime;
}

void WorldSession::HandleDiscardedTimeSyncAcks(WorldPackets::Movement::DiscardedTimeSyncAcks& packet)
{
    Player* player = GetPlayer();
    if (!player)
        return;

    // MaxSequenceIndex is the last discarded acknowledgement, whereas
    // m_sequenceIndex is the next number to send (also used by movement).
    TimeSync::DiscardThrough(player->m_timeSyncQueue, packet.MaxSequenceIndex, player->m_sequenceIndex);
}

void WorldSession::HandleTimeSyncResponseDropped(WorldPackets::Movement::TimeSyncResponseDropped& /*packet*/)
{
    //GetPlayer()->m_sequenceIndex = std::min(packet.SequenceIndexFirst, packet.SequenceIndexLast);
}

void WorldSession::HandleTimeSyncResponseFailed(WorldPackets::Movement::TimeSyncResponseFailed& packet)
{
    Player* player = GetPlayer();

    TC_LOG_ERROR("network", "WorldSession::HandleTimeSyncResponseFailed:: what we should do with it?: Player: %s, packet.SequenceIndex: %u, PlayerSequenceIndex: %u ",
        player->GetName(), packet.SequenceIndex, player->m_sequenceIndex);
}

void WorldSession::HandleSuspendTokenResponse(WorldPackets::Movement::SuspendTokenResponse& /*suspendTokenResponse*/)
{
    if (!_player->IsBeingTeleportedFar())
        return;

    bool seamlessTeleport = _player->IsBeingTeleportedSeamlessly();

    WorldLocation const& loc = GetPlayer()->GetTeleportDest();
    if (sMapStore.AssertEntry(loc.GetMapId())->IsDungeon())
        SendPacket(WorldPackets::Instance::UpdateLastInstance(loc.GetMapId()).Write());

    WorldPackets::Movement::NewWorldReason reason = WorldPackets::Movement::NewWorldReason::NORMAL;
    if (seamlessTeleport)
        reason = WorldPackets::Movement::NewWorldReason::SEAMLESS;
    else if (sMapStore.AssertEntry(loc.GetMapId())->IsBattlegroundOrArena())
        reason = WorldPackets::Movement::NewWorldReason::UNK_1;

    WorldPackets::Movement::NewWorld packet;
    packet.MapID = loc.GetMapId();
    packet.Pos = loc;
    packet.Reason = reason;
    SendPacket(packet.Write());

    WorldPackets::Movement::ResumeToken resumeToken;
    resumeToken.SequenceIndex = 0;
    resumeToken.Reason = seamlessTeleport ? 2 : 1;
    SendPacket(resumeToken.Write());

    if (seamlessTeleport)
        HandleWorldPortAck();
}

void WorldSession::RelocateMover(MovementInfo &movementInfo)
{
    Unit* mover = _player->GetUnitBeingMoved();
    if (!mover)
        return;

    // The raven's seat and boarding spline own the rider's position. Client
    // movement and acknowledgements must not replace their local coordinates.
    if (AssaultBrokenShore::IsArcaneRavenRider(*mover) || HeartlandKite::OwnsRoute(*_player, *mover))
    {
        movementInfo = mover->m_movementInfo;
        return;
    }

    // ACKs still pass validation/anticheat bookkeeping in their handlers, but
    // stale pre-arrival movement must not replace the protected flags/position.
    if (Player* player = mover->ToPlayer())
        if (player->IsMapObjectArrivalProtected() || player->IsMovieMovementHeld() || ShattrathShipFlight::HoldsMovement(*player))
            return;

    Map* map = mover->GetMap();
    Player* plrMover = mover->ToPlayer();
    Vehicle const* vehMover = mover->GetVehicleKit();

    if (vehMover)
    {
        if (mover->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED))
            if (Unit* charmer = mover->GetCharmer())
                if (charmer->IsPlayer())
                    plrMover = charmer->ToPlayer();

        // exit from vehicle before real relocation on server
        if (plrMover)
        {
            if (Unit* base = vehMover->GetBase())
                if (Creature* vehCreature = base->ToCreature())
                    if (!vehCreature->isInAccessiblePlaceFor(vehCreature))
                        plrMover->ExitVehicle();
        }
    }

    // handle transport boarded / unboarded passenger on server - some transport checks must be moved in anticheat manager
    if (!movementInfo.transport.Guid.IsEmpty())
    {
        if (movementInfo.transport.Pos.GetPositionX() > 75.0f || movementInfo.transport.Pos.GetPositionY() > 75.0f || movementInfo.transport.Pos.GetPositionZ() > 75.0f)
            return;

        if (!Trinity::IsValidMapCoord(movementInfo.Pos.GetPositionX() + movementInfo.transport.Pos.GetPositionX(), movementInfo.Pos.GetPositionY() + movementInfo.transport.Pos.GetPositionY(),
            movementInfo.Pos.GetPositionZ() + movementInfo.transport.Pos.GetPositionZ(), movementInfo.Pos.GetOrientation() + movementInfo.transport.Pos.GetOrientation()))
            return;

        if (plrMover)
        {
            if (!plrMover->GetTransport())
            {
                if (Transport* transport = map->GetTransport(movementInfo.transport.Guid))
                    transport->AddPassenger(plrMover);
                else if (StaticTransport* transport = map->GetStaticTransport(movementInfo.transport.Guid))
                    transport->AddPassenger(plrMover);
            }
            else if (plrMover->GetTransport()->GetGUID() != movementInfo.transport.Guid)
            {
                plrMover->GetTransport()->RemovePassenger(plrMover);
                if (Transport* transport = map->GetTransport(movementInfo.transport.Guid))
                    transport->AddPassenger(plrMover);
                else if (StaticTransport* transport = map->GetStaticTransport(movementInfo.transport.Guid))
                    transport->AddPassenger(plrMover);
                else if (!mover->GetVehicle())
                    movementInfo.ResetTransport();
            }
        }

        if (!mover->GetTransport() && !mover->GetVehicle())
            movementInfo.transport.Reset();
    }
    else if (plrMover)
    {
        if (Transport* transport = plrMover->GetTransport())
        {
            plrMover->m_transport = nullptr;
            transport->RemovePassenger(plrMover);
        }
    }

    // handle water - client send swimming flag, we need update state on server and some checks it
    if (plrMover)
    {
        if (movementInfo.HasMovementFlag(MOVEMENTFLAG_SWIMMING) != plrMover->IsInWater())
            plrMover->SetInWater(!plrMover->IsInWater() || map->IsUnderWater(G3D::Vector3(movementInfo.Pos.m_positionX, movementInfo.Pos.m_positionY, movementInfo.Pos.m_positionZ)));
    }

    // SERVER REAL RELOCATION

    // some vehicle checks
    if (Vehicle* vehicle = mover->GetVehicle())
    {
        if (VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(mover))
        {
            if (seat->Flags & VEHICLE_SEAT_FLAG_ALLOW_TURNING)
            {
                if (movementInfo.Pos.GetOrientation() != mover->GetOrientation())
                {
                    mover->SetOrientation(movementInfo.Pos.GetOrientation());
                    mover->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TURNING);
                }
            }
        }

        movementInfo.Guid = mover->GetGUID();
        mover->m_movementInfo = movementInfo;
        return;
    }

    // update position
    mover->UpdatePosition(movementInfo.Pos);

    if (plrMover)                                            // nothing is charmed, or player charmed
    {
        if (movementInfo.HasMovementFlag(MOVEMENTFLAG_FALLING_FAR))
        {
            float hauteur = plrMover->GetMap()->GetHeight(plrMover->GetPositionX(), plrMover->GetPositionY(), plrMover->GetPositionZ(), true);
            bool undermap = false;
            // Undermap
            if ((plrMover->GetPositionZ() + 100.0f) < hauteur)
                undermap = true;
            if (plrMover->GetPositionZ() < 250.0f && plrMover->GetMapId() == 489)
                undermap = true;

            if (undermap)
                if (plrMover->UndermapRecall())
                    TC_LOG_ERROR("network", "[UNDERMAP] %s [GUID %u]. MapId:%u %f %f %f", plrMover->GetName(), plrMover->GetGUIDLow(), plrMover->GetMapId(), plrMover->GetPositionX(), plrMover->GetPositionY(), plrMover->GetPositionZ());
        }
        else if (plrMover->CanFreeMove())
            plrMover->SaveNoUndermapPosition(movementInfo.Pos.GetPositionX(), movementInfo.Pos.GetPositionY(), movementInfo.Pos.GetPositionZ() + 3.0f);
    }

    // update movement info
    movementInfo.Guid = mover->GetGUID();
    mover->m_movementInfo = movementInfo;
}
