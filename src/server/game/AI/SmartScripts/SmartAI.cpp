/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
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

#include "SmartAI.h"
#include "Cell.h"
#include "CellImpl.h"
#include "ConditionMgr.h"
#include "CreatureGroups.h"
#include "DatabaseEnv.h"
#include "Dozercism.h"
#include "GridDefines.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "GameObject.h"
#include "Group.h"
#include "InstanceScript.h"
#include "MountainstriderRoundup.h"
#include "ObjectAccessor.h"
#include "ObjectDefines.h"
#include "ObjectMgr.h"
#include "PointMovementGenerator.h"
#include "RunawayShredder.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <algorithm>

namespace
{
constexpr uint32 VoiceOfThunderSigurd = 100363;
constexpr uint32 VoiceOfThunderChen = 100307;
constexpr uint32 WanderingKeg = 197332;
constexpr uint32 VoiceOfThunderQuest = 39771;
constexpr uint32 PortalOverloadQuest = 27659;

bool IsPortalOverloadController(GameObject const& controller)
{
    if (controller.GetMapId() != 0)
        return false;

    uint64 const spawn = controller.GetDBTableGUIDLow();
    return (controller.GetEntry() == 206017 && spawn == 63635) ||
        (controller.GetEntry() == 206018 && spawn == 63634) ||
        (controller.GetEntry() == 206019 && spawn == 63636);
}

bool IsVoiceOfThunderDuel(Creature const& fighter)
{
    uint32 const entry = fighter.GetEntry();
    if (fighter.GetMapId() != 1526 || fighter.getFaction() != 14 ||
        (entry != VoiceOfThunderSigurd && entry != VoiceOfThunderChen && entry != 100308))
        return false;

    Scenario const* scenario = sScenarioMgr->GetScenario(fighter.GetInstanceId());
    if (!scenario || scenario->GetScenarioId() != 976)
        return false;

    if (entry == VoiceOfThunderSigurd)
        return scenario->GetCurrentStep() == 1 && fighter.GetDBTableGUIDLow() == 371085 && !fighter.ToTempSummon();

    TempSummon const* summon = fighter.ToTempSummon();
    return scenario->GetCurrentStep() == 2 && summon && summon->GetSummonerGUID().GetEntry() == entry;
}

Player* GetVoiceOfThunderDuelPlayer(Unit* attacker, Creature const& fighter)
{
    Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!player || !player->IsInWorld() || !player->IsAlive() || player->IsSpectator() ||
        !player->IsInMap(&fighter) || !player->InSamePhase(&fighter) ||
        player->GetQuestStatus(VoiceOfThunderQuest) != QUEST_STATUS_INCOMPLETE)
        return nullptr;

    return player;
}

bool IsVoiceOfThunderTransport(Creature const& creature)
{
    return creature.GetEntry() == 103863 && creature.GetDBTableGUIDLow() == 371052 && creature.GetMapId() == 1469;
}

bool NeedsVoiceOfThunderTransport(Player const& player)
{
    return player.GetQuestStatus(VoiceOfThunderQuest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(VoiceOfThunderQuest, 100546);
}

void TryReturnMountainstrider(Creature& liza, Unit& visitor)
{
    using namespace MountainstriderRoundup;
    Unit* mount = visitor.IsPlayer() ? visitor.GetVehicleBase() : &visitor;
    Creature* strider = mount ? mount->ToCreature() : nullptr;
    if (!IsQuestStrider(strider) || strider->IsDespawn() || !strider->IsAlive() ||
        strider->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) ||
        !liza.IsWithinDistInMap(strider, 3.0f) || !liza.IsWithinLOSInMap(strider))
        return;

    Vehicle* seats = strider->GetVehicleKit();
    Unit* passenger = seats ? seats->GetPassenger(RiderSeat) : nullptr;
    Player* rider = passenger ? passenger->ToPlayer() : nullptr;
    if (!rider || (visitor.IsPlayer() && &visitor != rider) || !rider->IsAlive() ||
        rider->GetVehicleBase() != strider || rider->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
        !strider->HasAura(RideMoose, rider->GetGUID(), ObjectGuid::Empty, 1u << EFFECT_0))
        return;

    strider->RemoveAurasDueToSpell(RideMoose, rider->GetGUID());
    if (rider->GetVehicleBase() == strider)
        return;
    rider->RemoveAurasDueToSpell(RideMoose, rider->GetGUID());
    // Close boarding before credit is dispatched to the riders' group.
    strider->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    strider->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);

    auto credit = [strider](Player* participant)
    {
        if (participant && participant->IsInWorld() && participant->CanContact() &&
            participant->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            participant->IsInMap(strider) && participant->InSamePhase(strider) &&
            participant->IsAtGroupRewardDistance(strider) && (participant->IsAlive() || !participant->GetCorpse()))
            participant->KilledMonsterCredit(Strider, strider->GetGUID(), RideMoose);
    };
    if (Group* group = rider->GetGroup())
        for (GroupReference* member = group->GetFirstMember(); member; member = member->next())
            credit(member->getSource());
    else
        credit(rider);

    strider->DespawnOrUnsummon(100);
}

Player* FindAlunethGuidePlayer(Creature& guide, ObjectGuid const& previousPlayer)
{
    if (guide.GetEntry() != 106747 || guide.GetMapId() != 1583 || !guide.HasPhaseId(6068))
        return nullptr;

    TempSummon const* summon = guide.ToTempSummon();
    Scenario const* scenario = sScenarioMgr->GetScenario(guide.GetInstanceId());
    if (!summon || summon->GetSummonerGUID().GetEntry() != 106699 ||
        !scenario || scenario->GetScenarioId() != 1101 || scenario->GetCurrentStep() != 1)
        return nullptr;

    GameObject const* gate = guide.FindNearestGameObject(248515, 30.0f);
    if (!gate || gate->GetDBTableGUIDLow() != 136641 || gate->GetGoState() != GO_STATE_ACTIVE)
        return nullptr;

    Player* nearest = nullptr;
    float nearestDistance = 100.0f;
    for (auto const& ref : guide.GetMap()->GetPlayers())
    {
        Player* player = ref.getSource();
        if (!player || !player->IsAlive() || !player->IsInWorld() || player->IsBeingTeleported() ||
            player->getClass() != CLASS_MAGE || player->GetQuestStatus(42011) != QUEST_STATUS_INCOMPLETE ||
            !guide.InSamePhase(player) || (!previousPlayer.IsEmpty() && previousPlayer != player->GetGUID()))
            continue;

        float const distance = guide.GetDistance(player);
        if (distance <= nearestDistance)
        {
            nearest = player;
            nearestDistance = distance;
        }
    }
    return nearest;
}
}

namespace RunawayShredder
{
    constexpr uint32 BackupSource = 35196;
    constexpr uint32 RearGate = 4745;
    constexpr uint32 Arborcide = 14155;

    static bool HasWork(Player const& player)
    {
        for (uint32 quest : {Quest, 14134u, 14135u, 14146u, Arborcide})
        {
            QuestStatus status = player.GetQuestStatus(quest);
            if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
                return true;
        }
        return false;
    }

    static bool CanUseSource(Player const& player, Creature const& source)
    {
        if (source.GetEntry() == Source)
            return HasWork(player);

        QuestStatus const status = player.GetQuestStatus(Arborcide);
        return source.GetEntry() == BackupSource && source.GetAreaId() == RearGate &&
            (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
    }

    bool IsReprogrammed(Unit const& unit)
    {
        return unit.GetEntry() == Vehicle && unit.GetMapId() == Map &&
            unit.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Reprogram;
    }

    bool CanReprogram(Player* player, Creature* source)
    {
        if (!player || !source || !player->IsAlive() || !source->IsAlive() || source->IsDespawn() ||
            !source->GetDBTableGUIDLow() || source->GetMapId() != Map || source->GetZoneId() != Zone ||
            source->getFaction() != 35 || (source->GetEntry() == Source && static_cast<uint32>(source->GetHealthPct()) > 10) ||
            !source->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) ||
            player->GetVehicle() || player->isInFlight() || !CanUseSource(*player, *source) ||
            !player->InSamePhase(source) || !player->IsWithinDistInMap(source, INTERACTION_DISTANCE) ||
            !player->IsWithinLOSInMap(source))
            return false;

        // The source holds the native summon GUID while boarding is pending.
        if (Creature* pending = source->GetMap()->GetCreature(source->GetTargetGUID());
            pending && IsReprogrammed(*pending) && pending->IsAlive() && !pending->IsDespawn() &&
            pending->GetTargetGUID() == source->GetGUID())
            return false;

        for (ObjectGuid const& guid : *player->GetSummonList(Vehicle))
            if (Creature* existing = player->GetMap()->GetCreature(guid); existing && IsReprogrammed(*existing) &&
                existing->GetTargetGUID() && existing->IsAlive() && !existing->IsDespawn())
                return false;
        return true;
    }

    bool CanBoard(Unit* passenger, TempSummon* vehicle, int8 seat)
    {
        auto player = passenger ? passenger->ToPlayer() : nullptr;
        if (!player || !vehicle || !vehicle->IsAlive() || !player->IsAlive() || player->isInFlight() ||
            vehicle->GetSummonerGUID() != player->GetGUID() || (seat >= 0 && seat != Driver) ||
            !player->IsWithinDistInMap(vehicle, INTERACTION_DISTANCE))
            return false;

        // An empty target means this player already took control. Allow reboarding.
        if (!vehicle->GetTargetGUID())
            return true;

        auto* source = vehicle->GetMap()->GetCreature(vehicle->GetTargetGUID());
        return source && source->IsAlive() && !source->IsDespawn() && source->GetTargetGUID() == vehicle->GetGUID() &&
            player->IsWithinDistInMap(source, INTERACTION_DISTANCE) && player->IsWithinLOSInMap(source) && CanUseSource(*player, *source);
    }

    void Board(Player& player, Creature& source, TempSummon& vehicle)
    {
        source.SetTargetGUID(vehicle.GetGUID());
        // Keep the original source available if publication was followed by a failed seat change.
        vehicle.AddDelayedEvent(5000, [&vehicle]()
        {
            if (vehicle.GetTargetGUID())
                vehicle.UnSummon();
        });
        player.CastSpell(&vehicle, VEHICLE_SPELL_RIDE_HARDCODED, true);
    }

    void AcknowledgeBoarding(Unit* passenger, TempSummon* vehicle, int8 seat)
    {
        auto* player = passenger ? passenger->ToPlayer() : nullptr;
        if (!player || !vehicle || seat != Driver || !vehicle->GetTargetGUID() ||
            vehicle->GetSummonerGUID() != player->GetGUID() || player->GetVehicleBase() != vehicle ||
            !vehicle->GetVehicleKit() || vehicle->GetVehicleKit()->GetPassenger(Driver) != player)
            return;

        Creature* source = vehicle->GetMap()->GetCreature(vehicle->GetTargetGUID());
        if (!source || source->IsDespawn() || source->GetTargetGUID() != vehicle->GetGUID() || !CanUseSource(*player, *source))
            return;

        vehicle->SetTargetGUID(ObjectGuid::Empty);
        source->SetTargetGUID(ObjectGuid::Empty);
        source->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        source->DespawnOrUnsummon(1000);
        if (source->GetEntry() == Source && player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(Quest, Source))
            player->KilledMonsterCredit(Source);

        // An abandoned, parked vehicle must not block a new capture for the lumber quest.
        GuidList const previousVehicles = *player->GetSummonList(Vehicle);
        for (ObjectGuid const& guid : previousVehicles)
            if (Creature* previous = player->GetMap()->GetCreature(guid); previous && previous != vehicle &&
                IsReprogrammed(*previous) && previous->isSummon() && !previous->GetTargetGUID())
                previous->ToTempSummon()->UnSummon();
    }
}

bool Dozercism::IsEncounterActor(Creature const* actor)
{
    return actor && actor->GetMapId() == 1 && actor->HasQuestObjectScope() &&
        actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Flare &&
        (actor->GetEntry() == Priest || actor->GetEntry() == Dozer);
}

bool Dozercism::IsAnchor(Creature const* actor)
{
    return actor && actor->GetEntry() == Dozer && actor->GetMapId() == 1 && actor->GetDBTableGUIDLow() == DozerSpawn;
}

Creature* Dozercism::FindAnchor(WorldObject const& source, float range)
{
    std::list<Creature*> nearby;
    source.GetCreatureListWithEntryInGrid(nearby, Dozer, range);
    for (Creature* actor : nearby)
        if (IsAnchor(actor) && actor->IsAlive() && !actor->IsDespawn() &&
            source.IsWithinDistInMap(actor, range) && source.IsWithinLOSInMap(actor))
            return actor;
    return nullptr;
}

Creature* Dozercism::FindActor(Player& owner, uint32 entry)
{
    for (ObjectGuid const& guid : *owner.GetSummonList(entry))
        if (Creature* actor = owner.GetMap()->GetCreature(guid); IsEncounterActor(actor) &&
            actor->IsInWorld() && !actor->IsDespawn() && !actor->IsQuestObjectExpired())
            return actor;
    return nullptr;
}

bool Dozercism::CanStart(Player* owner)
{
    return owner && owner->IsInWorld() && owner->IsAlive() && owner->GetMapId() == 1 && owner->GetZoneId() == 16 &&
        owner->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !owner->GetQuestObjectiveData(Quest, Dozer) &&
        owner->HasItemCount(Flaregun, 1, false) && !FindActor(*owner, Priest) && !FindActor(*owner, Dozer) &&
        FindAnchor(*owner, 20.0f);
}

Player* Dozercism::GetOwner(Creature const& actor)
{
    auto scope = actor.GetQuestObjectScope().lock();
    return scope && !scope->Cancelled ? ObjectAccessor::GetPlayer(actor, scope->Owner) : nullptr;
}

bool Dozercism::CanContinue(Creature const& actor)
{
    Player* owner = GetOwner(actor);
    if (!owner || !owner->IsAlive() || owner->IsBeingTeleported() || !owner->IsWithinDistInMap(&actor, 65.0f))
        return false;
    QuestStatus status = owner->GetQuestStatus(Quest);
    return (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
        (actor.GetEntry() == Priest || !actor.IsAlive() || FindActor(*owner, Priest));
}

bool Dozercism::CanParticipate(Creature const& actor, Player const* player)
{
    Player const* owner = GetOwner(actor);
    if (!owner || !player || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || player->GetQuestObjectiveData(Quest, Dozer))
        return false;
    return player == owner || (owner->GetGroup() && player->GetGroup() == owner->GetGroup() && player->IsAtGroupRewardDistance(&actor));
}

struct DarkHuntCastSequence
{
    ObjectGuid targets[2];
    uint32 child = 0;
    uint32 lifetime = 8000;
    uint32 delay = 0;
    uint8 index = 0;
    uint8 attempts = 0;
    bool waiting = false;
    bool hitPlayer = false;
    bool teleported = false;
    bool deferUpdate = false;
};

void SmartAI::ResetDarkHunt()
{
    ++m_darkHuntSerial;
    m_darkHunt.reset();
}

bool SmartAI::QueueDarkHunt(ObjectList const& targets)
{
    if (me->GetEntry() != 99365 || me->GetMapId() != 1466)
        return false;
    if (!me->IsAlive() || !me->IsInWorld() || me->IsInEvadeMode() || me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED))
        return true;
    if (m_darkHunt)
        return true; // An actual earlier request still owns its two targets.
    auto info = sSpellMgr->GetSpellInfo(201517);
    auto effect = info ? info->GetEffect(EFFECT_1, me->GetMap()->GetDifficultyID()) : nullptr;
    if (!effect || effect->Effect != SPELL_EFFECT_TELEPORT_L || effect->TriggerSpell != 201564)
        return false;
    std::unique_ptr<DarkHuntCastSequence> request(new DarkHuntCastSequence);
    request->child = effect->TriggerSpell;
    unsigned count = 0;
    for (WorldObject* object : targets)
        if (Player* player = object->ToPlayer())
            if (player->IsAlive() && player->IsInWorld() && !player->IsPreDelete() && player->GetMap() == me->GetMap() && me->IsValidAttackTarget(player) &&
                me->IsInRange(player, info->GetMinRange(false), info->GetMaxRange(false)))
            {
                if (count && request->targets[0] == player->GetGUID())
                    continue;
                request->targets[count++] = player->GetGUID();
                if (count == 2)
                    break;
            }
    if (count)
    {
        ++m_darkHuntSerial;
        m_darkHunt = std::move(request);
    }
    return true;
}

void SmartAI::UpdateDarkHunt(uint32 diff)
{
    if (!m_darkHunt)
        return;
    auto& request = *m_darkHunt;
    if (!me->IsAlive() || !me->IsInWorld() || !me->isInCombat() || me->IsInEvadeMode() || me->GetEntry() != 99365 ||
        me->GetMapId() != 1466 || me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED) || request.lifetime <= diff)
    {
        ResetDarkHunt();
        return;
    }
    request.lifetime -= diff;
    if (request.waiting)
        return;
    if (request.deferUpdate)
    {
        request.deferUpdate = false;
        return; // Do not charge this frame's pre-ack diff to the new child delay.
    }
    if (request.delay > diff)
    {
        request.delay -= diff;
        return;
    }
    Unit* target = ObjectAccessor::GetUnit(*me, request.targets[request.index]);
    uint32 serial = m_darkHuntSerial;
    request.waiting = true;
    request.hitPlayer = request.teleported = false;
    SpellCastResult result = target && target->IsPlayer() && target->IsAlive() && target->IsInWorld() && !target->IsPreDelete() && target->GetMap() == me->GetMap() && me->IsValidAttackTarget(target) ?
        me->CastSpell(target, request.index ? request.child : 201517) : SPELL_FAILED_BAD_TARGETS;
    // Native hit hooks can finish/reset this request synchronously.
    if (serial != m_darkHuntSerial || !m_darkHunt)
        return;
    if (result != SPELL_CAST_OK)
    {
        request.waiting = false;
        request.delay = 500;
        if (++request.attempts >= 3)
        {
            if (!request.index && !request.targets[1].IsEmpty())
            {
                request.targets[0] = request.targets[1];
                request.targets[1].Clear();
                request.attempts = 0;
            }
            else
                ResetDarkHunt();
        }
    }
}

void SmartAI::AcknowledgeDarkHunt(Unit* target, SpellInfo const* spell)
{
    if (!m_darkHunt || !m_darkHunt->waiting)
        return;
    auto& request = *m_darkHunt;
    if (spell->Id != (request.index ? request.child : 201517))
        return;
    if (target->GetGUID() == request.targets[request.index])
        request.hitPlayer = true;
    if (target == me)
        request.teleported = true;
    if (request.hitPlayer && request.teleported)
    {
        if (!request.index && !request.targets[1].IsEmpty())
        {
            request.index = 1;
            request.waiting = false;
            request.delay = 100;
            request.deferUpdate = true;
            request.attempts = 0;
        }
        else
            ResetDarkHunt();
    }
}

SmartAI::~SmartAI()
{
}

SmartAI::SmartAI(Creature* c) : CreatureAI(c), mFollowArrivedTimer(0)
{
    // copy script to local (protection for table reload)

    mWayPoints = nullptr;
    mEscortState = SMART_ESCORT_NONE;
    mCurrentWPID = 0;//first wp id is 1 !!
    mWPReached = false;
    mWPPauseTimer = 0;
    mLastWP = nullptr;

    mCanRepeatPath = false;

    // spawn in run mode
    me->SetWalk(false);
    mRun = false;

    mEvadeDisabled = false;

    mLastOOCPos = me->GetPosition();

    mCanAutoAttack = true;
    mCanCombatMove = true;

    mForcedPaused = false;
    mLastWPIDReached = 0;

    mEscortQuestID = 0;

    mDespawnTime = 0;
    mDespawnState = 0;

    mEscortInvokerCheckTimer = 1000;
    mFollowGuid = ObjectGuid::Empty;
    mFollowDist = 0;
    mFollowAngle = 0;
    mFollowCredit = 0;
    mFollowArrivedEntry = 0;
    mFollowCreditType = 0;
    mInvincibilityHpLevel = 0;
    _bossId = c->GetBossId();
    instance = c->GetInstanceScript();
    _boundary = instance ? instance->GetBossBoundary(_bossId) : nullptr;
}

void SmartAI::UpdateDespawn(const uint32 diff)
{
    if (mDespawnState <= 1 || mDespawnState > 3)
        return;

    if (mDespawnTime < diff)
    {
        if (mDespawnState == 2)
        {
            me->SetVisible(false);
            mDespawnTime = 5000;
            mDespawnState++;
        }
        else
            me->DespawnOrUnsummon();
    }
    else mDespawnTime -= diff;
}

void SmartAI::Reset()
{
    ResetDarkHunt();
    if (!HasEscortState(SMART_ESCORT_ESCORTING))//dont mess up escort movement after combat
        SetRun(mRun);
    if (instance && _bossId)
    {
        instance->SetBossState(_bossId, NOT_STARTED);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_END, me);
    }
    GetScript()->OnReset();
}

WayPoint* SmartAI::GetNextWayPoint()
{
    if (!mWayPoints || mWayPoints->empty())
        return nullptr;

    mCurrentWPID++;
    WPPath::const_iterator itr = mWayPoints->find(mCurrentWPID);
    if (itr != mWayPoints->end())
    {
        mLastWP = (*itr).second;
        if (mLastWP->id != mCurrentWPID)
        {
            TC_LOG_ERROR("misc", "SmartAI::GetNextWayPoint: Got not expected waypoint id %u, expected %u", mLastWP->id, mCurrentWPID);
        }
        return (*itr).second;
    }
    return nullptr;
}

bool SmartAI::HasEscortState(uint32 uiEscortState)
{
    return (mEscortState & uiEscortState);
}

void SmartAI::AddEscortState(uint32 uiEscortState)
{
    mEscortState |= uiEscortState;
}

void SmartAI::RemoveEscortState(uint32 uiEscortState)
{
    mEscortState &= ~uiEscortState;
}

void SmartAI::SetAutoAttack(bool on)
{
    mCanAutoAttack = on;
}

bool SmartAI::StartPath(bool run, uint32 path, bool repeat, Unit* /*invoker*/)
{
    if (me->isInCombat())// no wp movement in combat
    {
        TC_LOG_DEBUG("misc", "SmartAI::StartPath: Creature entry %u wanted to start waypoint movement while in combat, ignoring.", me->GetEntry());
        return false;
    }
    if (HasEscortState(SMART_ESCORT_ESCORTING))
        StopPath();
    if (path)
        if (!LoadPath(path))
            return false;
    if (!mWayPoints || mWayPoints->empty())
        return false;

    WayPoint* wp = GetNextWayPoint();
    if (!wp)
    {
        mCurrentWPID = 0;
        return false;
    }

    AddEscortState(SMART_ESCORT_ESCORTING);
    mCanRepeatPath = repeat;

    SetRun(run);

    mLastOOCPos = me->GetPosition();
    me->GetMotionMaster()->MovePoint(wp->id, wp->x, wp->y, wp->z);
    GetScript()->ProcessEventsFor(SMART_EVENT_WAYPOINT_START, nullptr, wp->id, GetScript()->GetPathId());
    return true;
}

bool SmartAI::LoadPath(uint32 entry)
{
    if (HasEscortState(SMART_ESCORT_ESCORTING))
        return false;
    mWayPoints = sSmartWaypointMgr->GetPath(entry);
    if (!mWayPoints)
    {
        GetScript()->SetPathId(0);
        return false;
    }
    //should be activ for correct move betwin grid while relocating plr for example
    me->setActive(true);
    GetScript()->SetPathId(entry);
    return true;
}

void SmartAI::PausePath(uint32 delay, bool forced)
{
    if (!HasEscortState(SMART_ESCORT_ESCORTING))
    {
        me->PauseMovement(delay, MOTION_SLOT_IDLE, forced);
        return;
    }

    if (HasEscortState(SMART_ESCORT_PAUSED))
    {
        TC_LOG_DEBUG("misc", "SmartAI::StartPath: Creature entry %u wanted to pause waypoint movement while already paused, ignoring.", me->GetEntry());
        return;
    }
    mForcedPaused = forced;
    mLastOOCPos = me->GetPosition();
    AddEscortState(SMART_ESCORT_PAUSED);
    mWPPauseTimer = delay;
    if (forced)
    {
        SetRun(mRun);
        me->PauseMovement();
        me->SetHomePosition(me->GetPosition());
    }
    GetScript()->ProcessEventsFor(SMART_EVENT_WAYPOINT_PAUSED, nullptr, mLastWP->id, GetScript()->GetPathId());
}

void SmartAI::StopPath(uint32 DespawnTime, uint32 quest, bool fail)
{
    if (!HasEscortState(SMART_ESCORT_ESCORTING))
        return;

    if (quest)
        mEscortQuestID = quest;
    SetDespawnTime(DespawnTime);
    //mDespawnTime = DespawnTime;

    mLastOOCPos = me->GetPosition();
    me->StopMoving();//force stop
    me->GetMotionMaster()->MovementExpired(false);
    me->GetMotionMaster()->MoveIdle();
    GetScript()->ProcessEventsFor(SMART_EVENT_WAYPOINT_STOPPED, nullptr, mLastWP->id, GetScript()->GetPathId());
    EndPath(fail);
}

void SmartAI::EndPath(bool fail)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_WAYPOINT_ENDED, nullptr, mLastWP->id, GetScript()->GetPathId());

    RemoveEscortState(SMART_ESCORT_ESCORTING | SMART_ESCORT_PAUSED | SMART_ESCORT_RETURNING);
    mWayPoints = nullptr;
    mCurrentWPID = 0;
    mWPPauseTimer = 0;
    mLastWP = nullptr;
    mLastWPIDReached = 0;
    mWPReached = false;

    if (mCanRepeatPath)
        StartPath(mRun, GetScript()->GetPathId(), mCanRepeatPath);
    else
        GetScript()->SetPathId(0);

    ObjectList* targets = GetScript()->GetTargetList(SMART_ESCORT_TARGETS);
    if (targets && mEscortQuestID)
    {
        if (targets->size() == 1 && GetScript()->IsPlayer((*targets->begin())))
        {
            Player* player = (*targets->begin())->ToPlayer();
            if (!fail && player->IsAtGroupRewardDistance(me) && !player->GetCorpse())
                player->GroupEventHappens(mEscortQuestID, me);

            if (fail && player->GetQuestStatus(mEscortQuestID) == QUEST_STATUS_INCOMPLETE)
                player->FailQuest(mEscortQuestID);

            if (Group* group = player->GetGroup())
            {
                for (GroupReference* groupRef = group->GetFirstMember(); groupRef != nullptr; groupRef = groupRef->next())
                {
                    Player* groupGuy = groupRef->getSource();

                    if (!fail && groupGuy->IsAtGroupRewardDistance(me) && !groupGuy->GetCorpse())
                        groupGuy->AreaExploredOrEventHappens(mEscortQuestID);
                    if (fail && groupGuy->GetQuestStatus(mEscortQuestID) == QUEST_STATUS_INCOMPLETE)
                        groupGuy->FailQuest(mEscortQuestID);
                }
            }
        }
        else
        {
            for (ObjectList::iterator iter = targets->begin(); iter != targets->end(); ++iter)
            {
                if (GetScript()->IsPlayer((*iter)))
                {
                    Player* player = (*iter)->ToPlayer();
                    if (!fail && player->IsAtGroupRewardDistance(me) && !player->GetCorpse())
                        player->AreaExploredOrEventHappens(mEscortQuestID);
                    if (fail && player->GetQuestStatus(mEscortQuestID) == QUEST_STATUS_INCOMPLETE)
                        player->FailQuest(mEscortQuestID);
                }
            }
        }
    }
    if (mDespawnState == 1)
        StartDespawn();
}

void SmartAI::ResumePath()
{
    //mWPReached = false;
    SetRun(mRun);
    me->ResumeMovement();

    if (mLastWP)
        me->GetMotionMaster()->MovePoint(mLastWP->id, mLastWP->x, mLastWP->y, mLastWP->z);
}

void SmartAI::ReturnToLastOOCPos()
{
    SetRun(mRun);
    me->GetMotionMaster()->MovePoint(SMART_ESCORT_LAST_OOC_POINT, mLastOOCPos);
}

void SmartAI::UpdatePath(const uint32 diff)
{
    if (!HasEscortState(SMART_ESCORT_ESCORTING))
        return;
    if (mEscortInvokerCheckTimer < diff)
    {
        if (!IsEscortInvokerInRange())
        {
            StopPath(mDespawnTime, mEscortQuestID, true);
        }
        mEscortInvokerCheckTimer = 1000;
    }
    else mEscortInvokerCheckTimer -= diff;
    // handle pause
    if (HasEscortState(SMART_ESCORT_PAUSED))
    {
        if (mWPPauseTimer < diff)
        {
            if (!me->isInCombat() && !HasEscortState(SMART_ESCORT_RETURNING) && (mWPReached || mLastWPIDReached == SMART_ESCORT_LAST_OOC_POINT || mForcedPaused))
            {
                GetScript()->ProcessEventsFor(SMART_EVENT_WAYPOINT_RESUMED, nullptr, mLastWP->id, GetScript()->GetPathId());
                RemoveEscortState(SMART_ESCORT_PAUSED);
                if (mForcedPaused)// if paused between 2 wps resend movement
                {
                    ResumePath();
                    mWPReached = false;
                    mForcedPaused = false;
                }
                if (mLastWPIDReached == SMART_ESCORT_LAST_OOC_POINT)
                    mWPReached = true;
            }
            mWPPauseTimer = 0;
        }
        else {
            mWPPauseTimer -= diff;
        }
    }
    if (HasEscortState(SMART_ESCORT_RETURNING))
    {
        if (mWPReached)//reached OOC WP
        {
            RemoveEscortState(SMART_ESCORT_RETURNING);
            if (!HasEscortState(SMART_ESCORT_PAUSED))
                ResumePath();
            mWPReached = false;
        }
    }
    if (me->isInCombat() || HasEscortState(SMART_ESCORT_PAUSED | SMART_ESCORT_RETURNING))
        return;
    // handle next wp
    if (mWPReached)//reached WP
    {
        mWPReached = false;
        if (mCurrentWPID == GetWPCount())
        {
            EndPath();
        }
        else if (WayPoint* wp = GetNextWayPoint())
        {
            SetRun(mRun);
            me->GetMotionMaster()->MovePoint(wp->id, wp->x, wp->y, wp->z);
        }
    }
}

void SmartAI::UpdateCorpseAI(uint32 diff)
{
    GetScript()->OnCorpseUpdate(diff);
}

void SmartAI::UpdateAI(uint32 diff)
{
    if (Dozercism::IsEncounterActor(me) && !Dozercism::CanContinue(*me))
    {
        me->DespawnOrUnsummon();
        return;
    }
    GetScript()->OnUpdate(diff);
    UpdateDarkHunt(diff);
    UpdatePath(diff);
    UpdateDespawn(diff);

    // If the player was already visible at the last waypoint, a new LOS
    // callback need not arrive. Recover only at the real opened Mage gate.
    if (me->GetEntry() == 106747 && !HasEscortState(SMART_ESCORT_ESCORTING) &&
        !me->isInCombat() && !me->IsInEvadeMode() && me->GetMotionMaster()->GetCurrentMovementGeneratorType() == IDLE_MOTION_TYPE)
        if (Player* player = FindAlunethGuidePlayer(*me, mFollowGuid))
        {
            SetFollow(player, 0.0f, 0.0f, 0, 0, 0);
            TC_LOG_INFO("scripts.ai", "Aluneth Azuregos: attached native follow after the opened Mage gate in instance %u",
                me->GetInstanceId());
        }

    //TODO move to void
    if (!mFollowGuid.IsEmpty())
    {
        if (mFollowArrivedTimer < diff)
        {
            if (me->FindNearestCreature(mFollowArrivedEntry, INTERACTION_DISTANCE, true))
            {
                if (Player* player = me->GetPlayer(*me, mFollowGuid))
                {
                    if (!mFollowCreditType)
                        player->RewardPlayerAndGroupAtEvent(mFollowCredit, me);
                    else
                        player->GroupEventHappens(mFollowCredit, me);
                }
                mFollowGuid = ObjectGuid::Empty;
                mFollowDist = 0;
                mFollowAngle = 0;
                mFollowCredit = 0;
                mFollowArrivedTimer = 1000;
                mFollowArrivedEntry = 0;
                mFollowCreditType = 0;
                SetDespawnTime(5000);
                me->StopMoving();
                me->GetMotionMaster()->MoveIdle();
                StartDespawn();
                GetScript()->ProcessEventsFor(SMART_EVENT_FOLLOW_COMPLETED);
                return;
            }
            mFollowArrivedTimer = 1000;
        }
        else mFollowArrivedTimer -= diff;
    }

    if (!UpdateVictim())
        return;

    if (me->GetEntry() == VoiceOfThunderChen && me->HasAura(WanderingKeg) && IsVoiceOfThunderDuel(*me))
    {
        MotionMaster* motion = me->GetMotionMaster();
        MovementGeneratorType const movement = motion->GetCurrentMovementGeneratorType();
        if (me->GetHealth() > 1 && (movement == IDLE_MOTION_TYPE || movement == CHASE_MOTION_TYPE) &&
            !me->HasUnitState(UNIT_STATE_NOT_MOVE) && !me->IsMovementPreventedByCasting())
        {
            if (Player* target = GetVoiceOfThunderDuelPlayer(me->getVictim(), *me))
                if (me->IsWithinDistInMap(target, 35.0f) && me->GetExactDist2d(target) > 0.75f &&
                    me->IsWithinLOSInMap(target))
                    motion->MovePoint(WanderingKeg, target->GetPosition(), true);
        }
        return;
    }

    if (mCanAutoAttack)
        DoMeleeAttackIfReady();
}

bool SmartAI::IsEscortInvokerInRange()
{
    ObjectList* targets = GetScript()->GetTargetList(SMART_ESCORT_TARGETS);
    if (targets)
    {
        if (targets->size() == 1 && GetScript()->IsPlayer((*targets->begin())))
        {
            Player* player = (*targets->begin())->ToPlayer();
            if (me->GetDistance(player) <= SMART_ESCORT_MAX_PLAYER_DIST)
                return true;

            if (Group* group = player->GetGroup())
            {
                for (GroupReference* groupRef = group->GetFirstMember(); groupRef != nullptr; groupRef = groupRef->next())
                {
                    Player* groupGuy = groupRef->getSource();

                    if (me->GetDistance(groupGuy) <= SMART_ESCORT_MAX_PLAYER_DIST)
                        return true;
                }
            }
        }
        else
        {
            for (ObjectList::iterator iter = targets->begin(); iter != targets->end(); ++iter)
            {
                if (GetScript()->IsPlayer((*iter)))
                {
                    if (me->GetDistance((*iter)->ToPlayer()) <= SMART_ESCORT_MAX_PLAYER_DIST)
                        return true;
                }
            }
        }
    }
    return true;//escort targets were not set, ignore range check
}

void SmartAI::MovepointReached(uint32 id)
{
    if (id != SMART_ESCORT_LAST_OOC_POINT && mLastWPIDReached != id)
        GetScript()->ProcessEventsFor(SMART_EVENT_WAYPOINT_REACHED, nullptr, id);

    mLastWPIDReached = id;
    mWPReached = true;
}

void SmartAI::MovementInform(uint32 MovementType, uint32 Data)
{
    if ((MovementType == POINT_MOTION_TYPE && Data == SMART_ESCORT_LAST_OOC_POINT) || (MovementType == FOLLOW_MOTION_TYPE))
        me->ClearUnitState(UNIT_STATE_EVADE);

    GetScript()->ProcessEventsFor(SMART_EVENT_MOVEMENTINFORM, nullptr, MovementType, Data);
    if (MovementType != POINT_MOTION_TYPE || !HasEscortState(SMART_ESCORT_ESCORTING))
        return;
    MovepointReached(Data);
}

void SmartAI::RemoveAuras()
{
    // Only loop throught the applied auras, because here is where all auras on the current unit are stored
    Unit::AuraApplicationMap appliedAuras = me->GetAppliedAuras();
    for (Unit::AuraApplicationMap::iterator iter = appliedAuras.begin(); iter != appliedAuras.end(); ++iter)
    {
        Aura const* aura = iter->second->GetBase();
        if (!aura->GetSpellInfo()->IsPassive() && !aura->GetSpellInfo()->HasAura(SPELL_AURA_CONTROL_VEHICLE) && aura->GetCaster() != me)
            me->RemoveAurasDueToSpell(aura->GetId());
    }
}

void SmartAI::EnterEvadeMode()
{
    if (Dozercism::IsEncounterActor(me) && me->GetEntry() == Dozercism::Dozer)
    {
        if (Player* owner = Dozercism::GetOwner(*me))
            if (Creature* priest = Dozercism::FindActor(*owner, Dozercism::Priest))
                priest->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
        return;
    }
    ResetDarkHunt();
    if (mEvadeDisabled)
    {
        GetScript()->ProcessEventsFor(SMART_EVENT_EVADE);
        return;
    }

    if (!_EnterEvadeMode())
        return;
    me->AddUnitState(UNIT_STATE_EVADE);

    GetScript()->ProcessEventsFor(SMART_EVENT_EVADE);//must be after aura clear so we can cast spells from db

    SetRun(mRun);
    if (HasEscortState(SMART_ESCORT_ESCORTING))
    {
        AddEscortState(SMART_ESCORT_RETURNING);
        ReturnToLastOOCPos();
    }
    else if (Unit* target = !mFollowGuid.IsEmpty() ? ObjectAccessor::GetUnit(*me, mFollowGuid) : nullptr)
    {
        me->GetMotionMaster()->MoveFollow(target, mFollowDist, mFollowAngle);

        // evade is not cleared in MoveFollow, so we can't keep it
        me->ClearUnitState(UNIT_STATE_EVADE);
        GetScript()->OnReset();
    }
    else if (Unit* owner = me->GetCharmerOrOwner())
    {
        me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, PET_FOLLOW_ANGLE);
        me->ClearUnitState(UNIT_STATE_EVADE);
    }
    else
        me->GetMotionMaster()->MoveTargetedHome();

    if (!me->HasUnitState(UNIT_STATE_EVADE))
        GetScript()->OnReset();
}

void SmartAI::MoveInLineOfSight(Unit* who)
{
    if (!who)
        return;

    if (me->GetEntry() == MountainstriderRoundup::StableMaster && me->GetMapId() == MountainstriderRoundup::MapId &&
        me->GetDBTableGUIDLow() == MountainstriderRoundup::StableMasterSpawn && !me->isInCombat())
        TryReturnMountainstrider(*me, *who);

    GetScript()->OnMoveInLineOfSight(who);

    if (me->HasReactState(REACT_PASSIVE) || AssistPlayerInCombat(who))
        return;

    if (!CanAIAttack(who))
        return;

    if (!me->canStartAttack(who, false))
        return;

    if (me->IsHostileTo(who))
    {
        float fAttackRadius = me->GetAttackDistance(who);
        if (me->IsWithinDistInMap(who, fAttackRadius) && me->IsWithinLOSInMap(who))
        {
            if (!me->getVictim())
            {
                who->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);
                AttackStart(who);
            }
            else if (!who->IsPlayer())
            {
                who->SetInCombatWith(me);
                me->AddThreat(who, 0.0f);
            }
        }
    }
}

uint32 SmartAI::GetWPCount()
{
    return mWayPoints ? mWayPoints->size() : 0;
}

bool SmartAI::AssistPlayerInCombat(Unit* who)
{
    if (!who || !who->getVictim())
        return false;

    //experimental (unknown) flag not present
    if (!(me->GetCreatureTemplate()->TypeFlags[0] & CREATURE_TYPEFLAGS_CAN_ASSIST))
        return false;

    //not a player
    if (!who->getVictim()->GetCharmerOrOwnerPlayerOrPlayerItself())
        return false;

    //never attack friendly
    if (me->IsFriendlyTo(who))
        return false;

    //too far away and no free sight?
    if (me->IsWithinDistInMap(who, SMART_MAX_AID_DIST) && me->IsWithinLOSInMap(who))
    {
        //already fighting someone?
        if (!me->getVictim())
        {
            AttackStart(who);
            return true;
        }
        who->SetInCombatWith(me);
        me->AddThreat(who, 0.0f);
        return true;
    }

    return false;
}

void SmartAI::JustRespawned()
{
    mDespawnTime = 0;
    mDespawnState = 0;
    mEscortState = SMART_ESCORT_NONE;
    if (!me->IsVisible())
        me->SetVisible(true);
    if (me->getFaction() != me->GetCreatureTemplate()->faction)
        me->RestoreFaction();
    GetScript()->ProcessEventsFor(SMART_EVENT_RESPAWN);
    Reset();
    mFollowGuid = ObjectGuid::Empty;//do not reset follower on Reset(), we need it after combat evade
    mFollowDist = 0;
    mFollowAngle = 0;
    mFollowCredit = 0;
    mFollowArrivedTimer = 1000;
    mFollowArrivedEntry = 0;
    mFollowCreditType = 0;
}

int SmartAI::Permissible(const Creature* creature)
{
    if (creature->GetAIName() == "SmartAI")
        return PERMIT_BASE_SPECIAL;
    return PERMIT_BASE_NO;
}

void SmartAI::JustReachedHome()
{
    GetScript()->ProcessEventsFor(SMART_EVENT_REACHED_HOME);

    CreatureGroup* formation = me->GetFormation();
    if (!formation || formation->getLeader() == me || !formation->isFormed())
    {
        if (me->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_IDLE) != WAYPOINT_MOTION_TYPE && me->GetWaypointPath())
            me->GetMotionMaster()->MovePath(me->GetWaypointPath(), true);
//        else if (me->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_IDLE) != CYCLIC_SPLINE_MOTION_TYPE && me->GetCyclicSplinePathId())
//            me->GetMotionMaster()->MoveCyclicPath(me->GetCyclicSplinePathId());
        else
            me->ResumeMovement();
    }
    else if (formation->isFormed())
        me->GetMotionMaster()->MoveIdle(); // wait the order of leader
}

void SmartAI::OnQuestReward(Player* player, Quest const* quest)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_QUEST_REWARDED, player, quest->GetQuestId());
}

void SmartAI::OnStartQuest(Player* player, Quest const* quest)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_QUEST_ACCEPTED, player, quest->GetQuestId());
}

void SmartAI::EnterCombat(Unit* enemy)
{
    me->InterruptNonMeleeSpells(false); // must be before ProcessEvents
    GetScript()->ProcessEventsFor(SMART_EVENT_AGGRO, enemy);
    mLastOOCPos = me->GetPosition();
    if (instance && _bossId)
    {
        // bosses do not respawn, check only on enter combat
        if (!instance->CheckRequiredBosses(_bossId, me->GetEntry()))
        {
            EnterEvadeMode();
            return;
        }
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_START, me);
        instance->SetBossState(_bossId, IN_PROGRESS);
    }
}

void SmartAI::JustDied(Unit* killer)
{
    ResetDarkHunt();
    GetScript()->ProcessEventsFor(SMART_EVENT_DEATH, killer);
    if (HasEscortState(SMART_ESCORT_ESCORTING))
        EndPath(true);
    if (instance && _bossId)
    {
        instance->SetBossState(_bossId, DONE);
        instance->SaveToDB();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_INSTANCE_END, me);
    }
}

void SmartAI::KilledUnit(Unit* victim)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_KILL, victim);
}

void SmartAI::JustSummoned(Creature* creature)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_SUMMONED_UNIT, creature);
}

void SmartAI::AttackStart(Unit* who)
{
    // dont allow charmed npcs to act on their own
    if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED))
    {
        if (who)
            me->Attack(who, true);
        return;
    }

    if (who && me->Attack(who, true))
    {
        if (mCanCombatMove)
        {
            SetRun(mRun);

            MovementGeneratorType type = me->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_ACTIVE);
            if (type == WAYPOINT_MOTION_TYPE || type == POINT_MOTION_TYPE)
                me->StopMoving();

            me->GetMotionMaster()->MoveChase(who);
        }

        mLastOOCPos = me->GetPosition();
    }
}

void SmartAI::SpellHit(Unit* unit, const SpellInfo* spellInfo)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_SPELLHIT, unit, 0, 0, false, spellInfo);
}

void SmartAI::SpellHitTarget(Unit* target, const SpellInfo* spellInfo)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_SPELLHIT_TARGET, target, 0, 0, false, spellInfo);
    AcknowledgeDarkHunt(target, spellInfo);
}

void SmartAI::DamageTaken(Unit* doneBy, uint32& damage, DamageEffectType dmgType)
{
    if (Dozercism::IsEncounterActor(me) && me->GetEntry() == Dozercism::Dozer &&
        !Dozercism::CanParticipate(*me, doneBy ? doneBy->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr))
    {
        damage = 0;
        return;
    }
    bool const voiceOfThunderDuel = IsVoiceOfThunderDuel(*me);
    if (voiceOfThunderDuel)
    {
        Player const* player = GetVoiceOfThunderDuelPlayer(doneBy, *me);
        if (!player)
        {
            damage = 0;
            return;
        }

        if (damage && me->GetEntry() == VoiceOfThunderSigurd)
            GetScript()->mLastInvoker = player->GetGUID();
    }

    GetScript()->ProcessEventsFor(SMART_EVENT_DAMAGED, doneBy, damage);
    if (!voiceOfThunderDuel && mInvincibilityHpLevel > 0 && damage >= me->GetHealth(doneBy) - mInvincibilityHpLevel)
    {
        damage = 0;
        me->SetHealth(mInvincibilityHpLevel);
    }
}

void SmartAI::DamageTakenAfterScaling(Unit* doneBy, uint32& damage, DamageEffectType)
{
    if (!IsVoiceOfThunderDuel(*me))
        return;

    // DealDamage compares the final damage with health scaled for the attacker.
    // Preserve one actual hit point even if that threshold is lower.
    uint64 const health = std::min(me->GetHealth(), me->GetHealth(doneBy));
    if (uint64(damage) + 1 < health)
        return;

    damage = 0;
    Player const* player = GetVoiceOfThunderDuelPlayer(doneBy, *me);
    if (!player)
        return;

    // The native low-health SmartAI events run in combat, also for the first hit.
    if (!me->isInCombat())
    {
        me->SetInCombatWith(doneBy);
        doneBy->SetInCombatWith(me);
        me->AddThreat(doneBy, 0.0f);
    }

    if (me->GetEntry() == VoiceOfThunderSigurd)
        GetScript()->mLastInvoker = player->GetGUID();
    me->SetHealth(1);
    if (me->GetEntry() == VoiceOfThunderChen && me->HasAura(WanderingKeg))
    {
        me->InterruptNonMeleeSpells(false, WanderingKeg);
        me->RemoveAurasDueToSpell(WanderingKeg);
    }
}

void SmartAI::HealReceived(Unit* doneBy, uint64& addhealth)
{
    // The authored event range has uint32 endpoints. A larger heal cannot
    // match it; narrowing would incorrectly select a small-heal event.
    if (addhealth <= UINT32_MAX)
        GetScript()->ProcessEventsFor(SMART_EVENT_RECEIVE_HEAL, doneBy, uint32(addhealth));
}

void SmartAI::ReceiveEmote(Player* player, uint32 textEmote)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_RECEIVE_EMOTE, player, textEmote);
}

void SmartAI::IsSummonedBy(Unit* summoner)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_JUST_SUMMONED, summoner);
}

void SmartAI::DamageDealt(Unit* doneTo, uint32& damage, DamageEffectType /*damagetype*/)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_DAMAGED_TARGET, doneTo, damage);
}

void SmartAI::SummonedCreatureDespawn(Creature* unit)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_SUMMON_DESPAWNED, unit);
}

void SmartAI::UpdateAIWhileCharmed(const uint32 /*diff*/)
{
}

void SmartAI::CorpseRemoved(uint32& respawnDelay)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_CORPSE_REMOVED, nullptr, respawnDelay);
}

void SmartAI::PassengerBoarded(Unit* who, int8 seatId, bool apply)
{
    if (apply && RunawayShredder::IsReprogrammed(*me))
        RunawayShredder::AcknowledgeBoarding(who, me->ToTempSummon(), seatId);
    GetScript()->ProcessEventsFor(apply ? SMART_EVENT_PASSENGER_BOARDED : SMART_EVENT_PASSENGER_REMOVED, who, static_cast<uint32>(seatId), 0, apply);
}

void SmartAI::InitializeAI()
{
    GetScript()->OnInitialize(me);
    if (!me->isDead())
        Reset();
    GetScript()->ProcessEventsFor(SMART_EVENT_RESPAWN);
}

void SmartAI::OnCharmed(bool apply)
{
    ResetDarkHunt();
    GetScript()->ProcessEventsFor(SMART_EVENT_CHARMED, nullptr, 0, 0, apply);
}

void SmartAI::DoAction(const int32 param)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_ACTION_DONE, nullptr, param);
}

uint32 SmartAI::GetData(uint32 /*id*/) const
{
    return 0;
}

void SmartAI::SetData(uint32 id, uint32 value)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_DATA_SET, nullptr, id, value);
}

void SmartAI::SetGUID(ObjectGuid const& /*guid*/, int32 /*id*/)
{
}

ObjectGuid SmartAI::GetGUID(int32 /*id*/)
{
    return ObjectGuid::Empty;
}

void SmartAI::SetRun(bool run)
{
    if (run)
        me->SetWalk(false);
    else
        me->SetWalk(true);

    mRun = run;
}

void SmartAI::SetFly(bool fly)
{
    me->SetCanFly(fly);
    me->SetDisableGravity(fly);
}

void SmartAI::SetSwim(bool swim)
{
    if (swim)
        me->AddUnitMovementFlag(MOVEMENTFLAG_SWIMMING);
    else
        me->RemoveUnitMovementFlag(MOVEMENTFLAG_SWIMMING);
}

void SmartAI::SetEvadeDisabled(bool disable)
{
    mEvadeDisabled = disable;
}

void SmartAI::SetInvincibilityHpLevel(uint32 level)
{
    mInvincibilityHpLevel = level;
}

void SmartAI::sGossipHello(Player* player)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_GOSSIP_HELLO, player);
}

void SmartAI::sGossipSelect(Player* player, uint32 sender, uint32 action)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_GOSSIP_SELECT, player, sender, action);
}

void SmartAI::sGossipSelectCode(Player* /*player*/, uint32 /*sender*/, uint32 /*action*/, const char* /*code*/)
{
}

void SmartAI::sQuestAccept(Player* player, Quest const* quest)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_ACCEPTED_QUEST, player, quest->GetQuestId());
}

void SmartAI::sQuestReward(Player* player, Quest const* quest, uint32 opt)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_REWARD_QUEST, player, quest->GetQuestId(), opt);
}

bool SmartAI::sOnDummyEffect(Unit* caster, uint32 spellId, SpellEffIndex effIndex)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_DUMMY_EFFECT, caster, spellId, static_cast<uint32>(effIndex));
    return true;
}

void SmartAI::sOnActivateTaxiPathTo(Player* player, uint32 patchid)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_ON_TAXIPATHTO, player, patchid);
}

void SmartAI::SetCombatMove(bool on)
{
    if (mCanCombatMove == on)
        return;

    mCanCombatMove = on;
    if (!HasEscortState(SMART_ESCORT_ESCORTING))
    {
        if (on && me->getVictim())
        {
            if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == IDLE_MOTION_TYPE)
            {
                SetRun(mRun);
                me->GetMotionMaster()->MoveChase(me->getVictim());
                me->CastStop();
            }
        }
        else
        {
            me->StopMoving();
            if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == CHASE_MOTION_TYPE)
                me->GetMotionMaster()->Clear(false);
            me->GetMotionMaster()->MoveIdle();
        }
    }
}

bool SmartAI::CanCombatMove()
{
    return mCanCombatMove;
}

void SmartAI::SetFollow(Unit* target, float dist, float angle, uint32 credit, uint32 end, uint32 creditType)
{
    if (!target)
        return;
    SetRun(mRun);
    mFollowGuid = target->GetGUID();
    mFollowDist = dist >= 0.0f ? dist : PET_FOLLOW_DIST;
    mFollowAngle = angle >= 0.0f ? angle : me->GetFollowAngle();
    mFollowArrivedTimer = 1000;
    mFollowCredit = credit;
    mFollowArrivedEntry = end;
    me->GetMotionMaster()->MoveFollow(target, mFollowDist, mFollowAngle);
    mFollowCreditType = creditType;

    if (me->GetEntry() == 106747 && me->GetMapId() == 1583 && me->HasPhaseId(6068) && target->IsPlayer())
        TC_LOG_INFO("scripts.ai", "Aluneth Azuregos: native follow requested in instance %u (movement slot %u)",
            me->GetInstanceId(), uint32(me->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_ACTIVE)));
}

void SmartAI::SetScript9(SmartScriptHolder& e, uint32 entry, Unit* invoker)
{
    if (invoker)
        GetScript()->mLastInvoker = invoker->GetGUID();
    GetScript()->SetScript9(e, entry);
}

SmartScript* SmartAI::GetScript()
{
    return &mScript;
}

void SmartAI::SetDespawnTime(uint32 t)
{
    mDespawnTime = t;
    mDespawnState = t ? 1 : 0;
}

void SmartAI::StartDespawn()
{
    mDespawnState = 2;
}

void SmartAI::OnSpellClick(Unit* clicker)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_ON_SPELLCLICK, clicker);
}

bool SmartAI::CanBeVisibleFor(WorldObject const* seer) const
{
    if (me->GetMapId() != 1469 || (me->GetEntry() != 103863 && me->GetEntry() != 96541))
        return true;

    Player const* player = seer ? seer->ToPlayer() : nullptr;
    if (!player || player->GetMap() != me->GetMap())
        return true;

    if (IsVoiceOfThunderTransport(*me))
        return player->GetVehicleBase() == me || NeedsVoiceOfThunderTransport(*player);

    if (me->GetEntry() == 96541)
    {
        Unit const* base = me->GetVehicleBase();
        Creature const* mount = base ? base->ToCreature() : nullptr;
        if (mount && IsVoiceOfThunderTransport(*mount))
            return player->GetVehicleBase() == mount || NeedsVoiceOfThunderTransport(*player);

        if (me->GetDBTableGUIDLow() == 371053)
            return !NeedsVoiceOfThunderTransport(*player);
    }
    return true;
}

void SmartAI::OnApplyOrRemoveAura(uint32 spellId, AuraRemoveMode mode, bool apply)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_ON_APPLY_OR_REMOVE_AURA, nullptr, spellId, mode, apply);
    if (apply || spellId != WanderingKeg || me->GetEntry() != VoiceOfThunderChen || me->GetMapId() != 1526)
        return;

    MotionMaster* motion = me->GetMotionMaster();
    MovementGeneratorType const movement = motion->GetCurrentMovementGeneratorType();
    bool const rolling = movement == POINT_MOTION_TYPE &&
        static_cast<PointMovementGenerator<Creature>*>(motion->top())->GetMovementId() == WanderingKeg;
    if (!rolling && movement != IDLE_MOTION_TYPE)
        return;

    if (rolling)
    {
        me->StopMoving();
        motion->MovementExpired(false);
    }
    if (me->GetHealth() > 1 && me->isInCombat() && mCanCombatMove && me->getVictim())
        motion->MoveChase(me->getVictim());
}

int SmartGameObjectAI::Permissible(const GameObject* g)
{
    if (g->GetAIName() == "SmartGameObjectAI")
        return PERMIT_BASE_SPECIAL;
    return PERMIT_BASE_NO;
}

SmartGameObjectAI::SmartGameObjectAI(GameObject* g) : GameObjectAI(g), go(g)
{
}

SmartGameObjectAI::~SmartGameObjectAI()
{
}

void SmartGameObjectAI::UpdateAI(uint32 diff)
{
    GetScript()->OnUpdate(diff);
}

void SmartGameObjectAI::InitializeAI()
{
    GetScript()->OnInitialize(go);
    GetScript()->ProcessEventsFor(SMART_EVENT_RESPAWN);
    //Reset();
}

void SmartGameObjectAI::Reset()
{
    GetScript()->OnReset();
}

SmartScript* SmartGameObjectAI::GetScript()
{
    return &mScript;
}

// Called when a player opens a gossip dialog with the gameobject.
bool SmartGameObjectAI::GossipHello(Player* player, bool isUse)
{
    // Both use opcodes can reach SmartAI before the generic goober quest check.
    if (IsPortalOverloadController(*go) &&
        (!player || !player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->isInCombat() ||
         player->GetQuestStatus(PortalOverloadQuest) != QUEST_STATUS_INCOMPLETE || !go->isSpawned() ||
         go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
         !player->canSeeOrDetect(go) || !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !player->IsWithinLOSInMap(go)))
        return true;

    // The Final Shadow chair starts its conversation on Use, together with the seating spell.
    // ReportUse for the same click must not run the chair's gossip event a second time.
    if (!isUse && go->GetEntry() == 246670 && go->GetDBTableGUIDLow() == 110658 && go->GetMapId() == 1220)
        return false;

    TC_LOG_DEBUG("scripts.ai", "SmartGameObjectAI::GossipHello");
    GetScript()->ProcessEventsFor(SMART_EVENT_GOSSIP_HELLO, player, 0, 0, false, nullptr, go);
    return false;
}

bool SmartGameObjectAI::GossipUse(Player* player)
{
    if (!go->isSpawned() || go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE))
        return false;

    return GossipHello(player, true);
}

// Called when a player selects a gossip item in the gameobject's gossip menu.
bool SmartGameObjectAI::GossipSelect(Player* player, uint32 sender, uint32 action)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_GOSSIP_SELECT, player, sender, action, false, nullptr, go);
    return false;
}

// Called when a player selects a gossip with a code in the gameobject's gossip menu.
bool SmartGameObjectAI::GossipSelectCode(Player* /*player*/, uint32 /*sender*/, uint32 /*action*/, const char* /*code*/)
{
    return false;
}

// Called when a player accepts a quest from the gameobject.
bool SmartGameObjectAI::QuestAccept(Player* player, Quest const* quest)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_ACCEPTED_QUEST, player, quest->GetQuestId(), 0, false, nullptr, go);
    return false;
}

// Called when a player selects a quest reward.
bool SmartGameObjectAI::QuestReward(Player* player, Quest const* quest, uint32 opt)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_REWARD_QUEST, player, quest->GetQuestId(), opt, false, nullptr, go);
    return false;
}

// Called when the dialog status between a player and the gameobject is requested.
uint32 SmartGameObjectAI::GetDialogStatus(Player* /*player*/) { return 100; }

// Called when the gameobject is destroyed (destructible buildings only).
void SmartGameObjectAI::Destroyed(Player* player, uint32 eventId)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_DEATH, player, eventId, 0, false, nullptr, go);
}

void SmartGameObjectAI::SetData(uint32 id, uint32 value)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_DATA_SET, nullptr, id, value);
}

void SmartGameObjectAI::SetScript9(SmartScriptHolder& e, uint32 entry, Unit* invoker)
{
    if (invoker)
        GetScript()->mLastInvoker = invoker->GetGUID();
    GetScript()->SetScript9(e, entry);
}

void SmartGameObjectAI::OnStateChanged(uint32 state, Unit* unit)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_GO_STATE_CHANGED, unit, state);
}

void SmartGameObjectAI::EventInform(uint32 eventId)
{
    GetScript()->ProcessEventsFor(SMART_EVENT_GO_EVENT_INFORM, nullptr, eventId);
}

class SmartTrigger : public AreaTriggerScript
{
public:

    SmartTrigger() : AreaTriggerScript("SmartTrigger") {}

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger, bool apply) override
    {
        if (!player->IsAlive())
            return false;

        TC_LOG_DEBUG("scripts.ai", "AreaTrigger %u is using SmartTrigger script", trigger->ID);
        SmartScript script;
        script.OnInitialize(nullptr, trigger);
        script.ProcessEventsFor(SMART_EVENT_AREATRIGGER_ONTRIGGER, player, trigger->ID);
        return true;
    }
};

class SmartEventObject : public EventObjectScript
{
public:
    SmartEventObject() : EventObjectScript("SmartEventObject") {}

    bool IsTriggerMeets(Player* player, EventObject* event) override
    {
        uint32 const entry = event->GetEntry();
        bool const felsoulEntrance = event->GetMapId() == 1498 && entry == 110;
        bool const imposterCourtyard = event->GetMapId() == 0 && (entry == 503 || entry == 504);
        if (imposterCourtyard && (player->getClass() != CLASS_ROGUE || !player->HasPhaseId(7434)))
            return false;

        if (!felsoulEntrance && !imposterCourtyard && event->GetMapId() != 1220)
            return true;

        // Each of these entries has a single gated on-enter root. Recheck it
        // until the player qualifies so an earlier poll cannot consume entry.
        static constexpr uint32 gatedEntries[] = {
            197, 200, 203, 204, 205, 208, 209, 210, 211, 212, 213, 214,
            215, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
            229, 230, 231, 232, 233, 307, 308, 309, 323, 331, 332, 367, 501, 533, 2610
        };
        if (!felsoulEntrance && !imposterCourtyard && !std::binary_search(std::begin(gatedEntries), std::end(gatedEntries), entry))
            return true;

        return !sConditionMgr->GetConditionsForSmartEvent(entry, 0, SMART_SCRIPT_TYPE_EVENTOBJECT).empty() &&
            sConditionMgr->IsObjectMeetingSmartEventConditions(entry, 0, SMART_SCRIPT_TYPE_EVENTOBJECT, player, event);
    }

    bool OnTrigger(Player* player, EventObject* event, bool apply) override
    {
        if (!player->IsAlive())
            return false;

        TC_LOG_DEBUG("scripts.ai", "EventObject %u is using SmartEventObject script", event->GetEntry());
        SmartScript script;
        script.OnInitialize(event, nullptr);
        if (apply)
            script.ProcessEventsFor(SMART_EVENT_EVENTOBJECT_ONTRIGGER, player, event->GetEntry());
        else
            script.ProcessEventsFor(SMART_EVENT_EVENTOBJECT_OFFTRIGGER, player, event->GetEntry());
        return true;
    }
};

void AddSC_SmartScripts()
{
    new SmartTrigger();
    new SmartEventObject();
}
