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

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "Vehicle.h"
#include "CombatAI.h"
#include "CreatureTextMgr.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "KrolmirStory.h"
#include "BronzebeardFlight.h"
#include "GameObject.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "TemporarySummon.h"
#include "WaypointManager.h"
#include "WorldSession.h"

/*######
## npc_frostborn_scout
######*/

#define GOSSIP_ITEM1    "Are you okay? I've come to take you back to Frosthold if you can stand."
#define GOSSIP_ITEM2    "I'm sorry that I didn't get here sooner. What happened?"
#define GOSSIP_ITEM3    "I'll go get some help. Hang in there."

enum eFrostbornScout
{
    QUEST_MISSING_SCOUTS  =  12864
};

class npc_frostborn_scout : public CreatureScript
{
public:
    npc_frostborn_scout() : CreatureScript("npc_frostborn_scout") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {

        if (player->GetQuestStatus(QUEST_MISSING_SCOUTS) == QUEST_STATUS_INCOMPLETE)
        {
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_ITEM1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+1);
            player->PlayerTalkClass->SendGossipMenu(13611, creature->GetGUID());
        }

        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        switch (action)
        {
        case GOSSIP_ACTION_INFO_DEF+1:
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_ITEM2, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+2);
            player->PlayerTalkClass->SendGossipMenu(13612, creature->GetGUID());
            break;
        case GOSSIP_ACTION_INFO_DEF+2:
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_ITEM3, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+3);
            player->PlayerTalkClass->SendGossipMenu(13613, creature->GetGUID());
            break;
        case GOSSIP_ACTION_INFO_DEF+3:
            player->PlayerTalkClass->SendGossipMenu(13614, creature->GetGUID());
            player->AreaExploredOrEventHappens(QUEST_MISSING_SCOUTS);
            break;
        }

        return true;
    }
};


/////////////////////
///npc_injured_goblin
/////////////////////

enum eInjuredGoblin
{
    QUEST_BITTER_DEPARTURE     = 12832,
    SAY_QUEST_ACCEPT           =  -1800042,
    SAY_END_WP_REACHED         =  -1800043
};

#define GOSSIP_ITEM_1       "I am ready, lets get you out of here"

class npc_injured_goblin : public CreatureScript
{
public:
    npc_injured_goblin() : CreatureScript("npc_injured_goblin") { }

    struct npc_injured_goblinAI : public npc_escortAI
    {
        npc_injured_goblinAI(Creature* creature) : npc_escortAI(creature) { }

        void WaypointReached(uint32 waypointId) override
        {
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            switch (waypointId)
            {
                case 26:
                    DoScriptText(SAY_END_WP_REACHED, me, player);
                    break;
                case 27:
                    player->GroupEventHappens(QUEST_BITTER_DEPARTURE, me);
                    break;
            }
        }

        void EnterCombat(Unit* /*who*/) override {}

        void Reset() override {}

        void JustDied(Unit* /*killer*/) override
        {
            Player* player = GetPlayerForEscort();
            if (HasEscortState(STATE_ESCORT_ESCORTING) && player)
                player->FailQuest(QUEST_BITTER_DEPARTURE);
        }

       void UpdateAI(uint32 uiDiff) override
       {
            npc_escortAI::UpdateAI(uiDiff);
            if (!UpdateVictim())
                return;
            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_injured_goblinAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (player->GetQuestStatus(QUEST_BITTER_DEPARTURE) == QUEST_STATUS_INCOMPLETE)
        {
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_ITEM_1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+1);
            player->PlayerTalkClass->SendGossipMenu(9999999, creature->GetGUID());
        }
        else
            player->SEND_GOSSIP_MENU(999999, creature->GetGUID());
        return true;
    }

    bool OnQuestAccept(Player* /*player*/, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_BITTER_DEPARTURE)
            DoScriptText(SAY_QUEST_ACCEPT, creature);

        return false;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        npc_escortAI* pEscortAI = CAST_AI(npc_injured_goblin::npc_injured_goblinAI, creature->AI());

        if (action == GOSSIP_ACTION_INFO_DEF+1)
        {
            pEscortAI->Start(true, true, player->GetGUID());
            creature->setFaction(113);
        }
        return true;
    }
};

/*######
## npc_roxi_ramrocket
######*/

#define SPELL_MECHANO_HOG           60866
#define SPELL_MEKGINEERS_CHOPPER    60867

class npc_roxi_ramrocket : public CreatureScript
{
public:
    npc_roxi_ramrocket() : CreatureScript("npc_roxi_ramrocket") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        //Quest Menu
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        //Trainer Menu
        if ( creature->isTrainer() )
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::Trainer, GOSSIP_TEXT_TRAIN, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_TRAIN);

        //Vendor Menu
        if ( creature->isVendor() )
            if (player->HasSpell(SPELL_MECHANO_HOG) || player->HasSpell(SPELL_MEKGINEERS_CHOPPER))
                player->ADD_GOSSIP_ITEM(GossipOptionNpc::Vendor, GOSSIP_TEXT_BROWSE_GOODS, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_TRADE);

        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        switch (action)
        {
        case GOSSIP_ACTION_TRAIN:
            player->GetSession()->SendTrainerList(creature->GetGUID());
            break;
        case GOSSIP_ACTION_TRADE:
            player->GetSession()->SendListInventory(creature->GetGUID());
            break;
        }
        return true;
    }
};

/*######
## npc_brunnhildar_prisoner
######*/

enum brunhildar {
    NPC_QUEST_GIVER            = 29592,

    SPELL_ICE_PRISON           = 54894,
    SPELL_KILL_CREDIT_PRISONER = 55144,
    SPELL_KILL_CREDIT_DRAKE    = 55143,
    SPELL_SUMMON_LIBERATED     = 55073,
    SPELL_ICE_LANCE            = 55046
};

class npc_brunnhildar_prisoner : public CreatureScript
{
public:
    npc_brunnhildar_prisoner() : CreatureScript("npc_brunnhildar_prisoner") { }

    struct npc_brunnhildar_prisonerAI : public ScriptedAI
    {
        npc_brunnhildar_prisonerAI(Creature* creature) : ScriptedAI(creature) {}

        ObjectGuid drakeGUID;
        uint16 enter_timer;
        bool hasEmptySeats;

        void Reset() override
        {
            me->CastSpell(me, SPELL_ICE_PRISON, true);
            enter_timer = 0;
            drakeGUID.Clear();
            hasEmptySeats = false;
        }

        void UpdateAI(uint32 diff) override
        {
            //TODO: not good script
            if (!drakeGUID)
                return;

            Creature* drake = Unit::GetCreature(*me, drakeGUID);
            if (!drake)
            {
                drakeGUID.Clear();
                return;
            }

            // drake unsummoned, passengers dropped
            if (!me->IsOnVehicle(drake) && !hasEmptySeats)
                me->DespawnOrUnsummon(3000);

            if (enter_timer <= 0)
                return;

            if (enter_timer < diff)
            {
                enter_timer = 0;
                if (hasEmptySeats)
                    me->JumpTo(drake, 25.0f);
                else
                    Reset();
            }
            else
                enter_timer -= diff;
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (!who || !drakeGUID)
                return;

            Creature* drake = Unit::GetCreature(*me, drakeGUID);
            if (!drake)
            {
                drakeGUID.Clear();
                return;
            }

            if (!me->IsOnVehicle(drake) && !me->HasAura(SPELL_ICE_PRISON))
            {
                if (who->IsVehicle() && me->IsWithinDist(who, 25.0f, true) && who->ToCreature() && who->ToCreature()->GetEntry() == 29709)
                {
                    SeatMap::const_iterator _Seat = who->GetVehicleKit()->GetNextEmptySeat(0, true); 
                    uint8 seat = _Seat->first;
                    if (seat <= 0)
                        return;

                    me->EnterVehicle(who, seat);
                    hasEmptySeats = false;
                }
            }

            if (who->ToCreature() && me->IsOnVehicle(drake))
            {
                if (who->ToCreature()->GetEntry() == NPC_QUEST_GIVER && me->IsWithinDist(who, 15.0f, false))
                {
                    Unit* rider = drake->GetVehicleKit()->GetPassenger(0);
                    if (!rider)
                        return;

                    rider->CastSpell(rider, SPELL_KILL_CREDIT_PRISONER, true);

                    me->ExitVehicle();
                    me->CastSpell(me, SPELL_SUMMON_LIBERATED, true);
                    me->DespawnOrUnsummon(500);

                    // drake is empty now, deliver credit for drake and despawn him
                    if (drake->GetVehicleKit()->HasEmptySeat(1) &&
                        drake->GetVehicleKit()->HasEmptySeat(2) &&
                        drake->GetVehicleKit()->HasEmptySeat(3))
                    {
                        // not working rider->CastSpell(rider, SPELL_KILL_CREDIT_DRAKE, true);
                        if (rider->ToPlayer())
                            rider->ToPlayer()->KilledMonsterCredit(29709, ObjectGuid::Empty);

                        drake->DespawnOrUnsummon(0);
                    }
                }
            }
        }

        void SpellHit(Unit* hitter, const SpellInfo* spell) override
        {
            if (!hitter || !spell)
                return;

            if (spell->Id != SPELL_ICE_LANCE)
                return;

            me->RemoveAura(SPELL_ICE_PRISON);
            enter_timer = 500;

            if (hitter->IsVehicle())
                drakeGUID = hitter->GetGUID();
            else
                return;

            SeatMap::const_iterator _Seat = hitter->GetVehicleKit()->GetNextEmptySeat(0, true);
            if (_Seat != hitter->GetVehicleKit()->Seats.end())
                hasEmptySeats = true;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_brunnhildar_prisonerAI(creature);
    }
};

/*######
## npc_freed_protodrake
######*/

enum FreedProtoDrake
{
    AREA_VALLEY_OF_ANCIENT_WINTERS      = 4437,
    TEXT_EMOTE                          = 0
};

const Position FreedDrakeWaypoints[5] =
{
    { 7332.343f, -2359.76f,  814.363f, 0.f},
    { 7154.399f, -2206.755f, 821.177f, 0.f},
    { 7118.382f, -2067.392f, 822.963f, 0.f},
    { 7047.499f, -1853.361f, 849.67f, 0.f},
    { 7059.121f, -1730.347f, 825.019f, 0.f},
};


class npc_freed_protodrake : public CreatureScript
{
public:
    npc_freed_protodrake() : CreatureScript("npc_freed_protodrake") { }

    struct npc_freed_protodrakeAI : public VehicleAI
    {
        npc_freed_protodrakeAI(Creature* creature) : VehicleAI(creature) {}

        bool autoMove;
        bool wpstart;
        uint16 CheckTimer;

        void Reset() override
        {
            autoMove = false;
            wpstart = false;
            CheckTimer = 5000;
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type != POINT_MOTION_TYPE)
                return;

            switch (id)
            {
            case 0:
            case 1:
            case 2:
            case 3:
                me->AddDelayedEvent(100, [this, id, aiLifetimeGuard = std::weak_ptr<uint8>(_delayedAILifetimeGuard)] {
                    if (aiLifetimeGuard.expired()) return;
                    me->GetMotionMaster()->MovePoint(id + 1, FreedDrakeWaypoints[id + 1]);
                });
                break;
            case 4:
            {
                auto unit = me->GetVehicleKit()->GetPassenger(0);
                if (unit && unit->GetTypeId() == TYPEID_PLAYER)
                {
                    for (uint8 i = 1; i < 4; ++i)
                        if (Unit* prisoner = me->GetVehicleKit()->GetPassenger(i))
                        {
                            if (prisoner->GetTypeId() != TYPEID_UNIT)
                                return;
                            prisoner->CastSpell(unit, SPELL_KILL_CREDIT_PRISONER, true);
                            prisoner->CastSpell(prisoner, SPELL_SUMMON_LIBERATED, true);
                            prisoner->ExitVehicle();
                        }
                    me->CastSpell(me, SPELL_KILL_CREDIT_DRAKE, true);
                    unit->ExitVehicle();
                }
                break;
            }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (!autoMove)
            {
                if (CheckTimer < diff)
                {
                    CheckTimer = 3000;
                    if (me->GetAreaId() == AREA_VALLEY_OF_ANCIENT_WINTERS)
                    {
                        Talk(TEXT_EMOTE, me->GetVehicleKit()->GetPassenger(0)->GetGUID());
                        autoMove = true;
                        if (!wpstart && autoMove)
                        {
                            wpstart = true;
                            me->GetMotionMaster()->MovePoint(0, FreedDrakeWaypoints[0]);
                        }
                    }
                }
                else
                    CheckTimer -= diff;
            }
        }
    private:
        // Unit-owned queues may outlive this AI object.
        std::shared_ptr<uint8> _delayedAILifetimeGuard = std::make_shared<uint8>(0);
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_freed_protodrakeAI(creature);
    }
};

class npc_icefang : public CreatureScript
{
public:
    npc_icefang() : CreatureScript("npc_icefang") { }

    struct npc_icefangAI : public npc_escortAI
    {
        npc_icefangAI(Creature* creature) : npc_escortAI(creature) {}

        void AttackStart(Unit* /*who*/) override {}
        void EnterCombat(Unit* /*who*/) override {}
        void EnterEvadeMode() override {}

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (who->GetTypeId() == TYPEID_PLAYER)
            {
                if (apply)
                    Start(false, true, who->GetGUID());
            }
        }

        void WaypointReached(uint32 /*waypointId*/) override
        {
        }

        void JustDied(Unit* /*killer*/) override
        {
        }

        void OnCharmed(bool /*apply*/) override
        {
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);

            if (!UpdateVictim())
                return;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_icefangAI (creature);
    }
};

class npc_hyldsmeet_protodrake : public CreatureScript
{
    enum NPCs
    {
        NPC_HYLDSMEET_DRAKERIDER = 29694
    };

    public:
        npc_hyldsmeet_protodrake() : CreatureScript("npc_hyldsmeet_protodrake") { }

        class npc_hyldsmeet_protodrakeAI : public CreatureAI
        {
            public:
                npc_hyldsmeet_protodrakeAI(Creature* creature) : CreatureAI(creature), _accessoryRespawnTimer(0), _vehicleKit(creature->GetVehicleKit()) {}

                void PassengerBoarded(Unit* who, int8 /*seat*/, bool apply) override
                {
                    if (apply)
                        return;

                    if (who->GetEntry() == NPC_HYLDSMEET_DRAKERIDER)
                        _accessoryRespawnTimer = 5 * MINUTE * IN_MILLISECONDS;
                }

                void UpdateAI(uint32 diff) override
                {
                    if (!_accessoryRespawnTimer)
                        return;
                    //! We need to manually reinstall accessories because the vehicle itself is friendly to players,
                    //! so EnterEvadeMode is never triggered. The accessory on the other hand is hostile and killable.
                    if (_accessoryRespawnTimer <= diff)
                    {
                        if (_vehicleKit && !_vehicleKit->GetPassenger(1))
                            _vehicleKit->InstallAllAccessories(true);
                        _accessoryRespawnTimer = 0;
                    }
                    else
                        _accessoryRespawnTimer -= diff;
                }

            private:
                uint32 _accessoryRespawnTimer;
                Vehicle* _vehicleKit;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_hyldsmeet_protodrakeAI (creature);
        }
};

namespace
{
constexpr uint32 DrakkensrydQuest = 12886, TrialDrake = 29679, SummonTrialDrake = 54952;
constexpr uint32 StormPeaksMap = 571, BrunnhildarVillage = 4422, LoklirasBargain = 55012, FlightAura = 55971;

class spell_drakkensryd_start : public SpellScript
{
    PrepareSpellScript(spell_drakkensryd_start);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || !player->IsAlive() || player->GetMapId() != StormPeaksMap ||
            player->GetAreaId() != BrunnhildarVillage || !player->HasAura(LoklirasBargain) ||
            player->GetQuestStatus(DrakkensrydQuest) != QUEST_STATUS_INCOMPLETE || player->GetVehicle())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        for (ObjectGuid const& guid : *player->GetSummonList(TrialDrake))
            if (Creature const* existing = ObjectAccessor::GetCreature(*player, guid); existing && !existing->IsDespawn())
                return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_drakkensryd_start::CheckCast);
    }
};

struct npc_hyldsmeet_trial_drake : ScriptedAI
{
    explicit npc_hyldsmeet_trial_drake(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || me->GetMapId() != StormPeaksMap || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonTrialDrake ||
            player->GetQuestStatus(DrakkensrydQuest) != QUEST_STATUS_INCOMPLETE)
            return;
        _owner = player->GetGUID();
        _attempt = player->GetQuestCancellationReceipt(DrakkensrydQuest);
        me->SetReactState(REACT_PASSIVE);
        _events.ScheduleEvent(BoardingTimeout, 5000);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (seat != 0 || !passenger || passenger->GetGUID() != _owner || _closed || !_attempt)
            return;
        if (!apply)
        {
            // Finish after native dismount has released the passenger, including a harpoon transfer.
            _events.ScheduleEvent(Dismounted, 1);
            return;
        }
        if (_attempt->load() || _flightStarted)
            return;
        _events.CancelEvent(BoardingTimeout);
        // Let the normal seat attachment finish before launching a transport spline.
        _events.ScheduleEvent(Launch, 500);
    }

    void UpdateLifecycle(uint32) override
    {
        if (_attempt && _attempt->load())
            Finish();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_attempt || _closed)
            return;
        _events.Update(diff);
        if (uint32 event = _events.ExecuteEvent())
        {
            if (event == BoardingTimeout || event == Dismounted)
                Finish();
            else if (event == Launch)
            {
                Vehicle* vehicle = me->GetVehicleKit();
                Unit* pilot = vehicle ? vehicle->GetPassenger(0) : nullptr;
                if (!pilot || pilot->GetGUID() != _owner)
                {
                    Finish();
                    return;
                }
                if (!LaunchRoute())
                {
                    TC_LOG_ERROR("scripts.ai", "The Drakkensryd: the native trial drake has no usable flight path");
                    Finish();
                }
            }
            else if (event == Arrived)
            {
                if (!me->movespline->Finalized() || me->GetExactDist(&_arrival) > 5.0f)
                    TC_LOG_WARN("scripts.ai", "The Drakkensryd: the trial drake did not reach its landing point");
                Finish();
            }
        }
    }

private:
    enum Event : uint32 { Launch = 1, Arrived, BoardingTimeout, Dismounted };

    bool LaunchRoute()
    {
        WaypointPath const* path = sWaypointMgr->GetPath(TrialDrake);
        if (!path || path->empty())
            return false;
        Movement::PointsArray points;
        points.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        for (auto const& point : *path)
            points.emplace_back(point.x, point.y, point.z);
        auto const& end = path->back();
        _arrival.Relocate(end.x, end.y, end.z);
        me->setActive(true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->CastSpell(me, FlightAura, true);
        Movement::MoveSplineInit spline(*me);
        spline.SetFly();
        spline.SetSmooth();
        spline.SetVelocity(me->GetSpeed(MOVE_RUN));
        spline.MovebyPath(points);
        int32 const duration = spline.Launch();
        if (duration <= 0)
            return false;
        _flightStarted = true;
        _events.ScheduleEvent(Arrived, duration + 500);
        return true;
    }

    void Finish()
    {
        if (_closed)
            return;
        _closed = true;
        _events.Reset();
        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* passenger = vehicle->GetPassenger(0); passenger && passenger->GetGUID() == _owner)
                passenger->ExitVehicle();
        me->DespawnOrUnsummon();
    }

    EventMap _events;
    ObjectGuid _owner;
    Position _arrival;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    bool _flightStarted = false, _closed = false;
};
}

namespace
{
namespace Krolmir = KrolmirStory;
Position const KrolmirThorimLanding{7886.027f, -3239.359f, 849.4358f, 3.769581f};

int32 StartKrolmirPath(Creature& actor, uint32 pathId, Position& endpoint, bool fly = false, size_t first = 0, size_t count = 0)
{
    auto const* path = sWaypointMgr->GetPath(pathId);
    if (!path || first >= path->size() || (count && path->size() - first < count))
        return 0;
    Movement::PointsArray points;
    points.emplace_back(actor.GetPositionX(), actor.GetPositionY(), actor.GetPositionZ());
    for (size_t step = first; step < path->size() && (!count || step - first < count); ++step)
    {
        auto const& point = (*path)[step];
        points.emplace_back(point.x, point.y, point.z);
        endpoint.Relocate(point.x, point.y, point.z);
    }

    Movement::MoveSplineInit spline(actor);
    if (fly)
        spline.SetFly();
    else
        spline.SetWalk(false);
    spline.SetSmooth();
    spline.MovebyPath(points);
    return spline.Launch();
}

bool IsKrolmirRide(Unit const* actor, Player const& owner)
{
    auto const* summon = actor ? actor->ToTempSummon() : nullptr;
    return summon && summon->IsInWorld() && !summon->IsDespawn() &&
        summon->GetEntry() == Krolmir::Ride && summon->GetSummonerGUID() == owner.GetGUID() &&
        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Krolmir::SummonRide &&
        summon->HasQuestObjectScope() && !summon->IsQuestObjectExpired() && summon->GetMap() == owner.GetMap();
}

class spell_krolmir_start : public AuraScript
{
    PrepareAuraScript(spell_krolmir_start);

    void Start(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* owner = GetTarget()->ToPlayer();
        auto const* king = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!owner || !king || king->GetEntry() != Krolmir::King || king->GetDBTableGUIDLow() != Krolmir::KingSpawn ||
            owner->GetMapId() != Krolmir::Map || !owner->IsAlive() || owner->GetVehicle() || owner->isInFlight() ||
            !owner->IsWithinDistInMap(king, INTERACTION_DISTANCE) ||
            owner->GetQuestStatus(Krolmir::Quest) != QUEST_STATUS_INCOMPLETE ||
            owner->GetReputationRank(Krolmir::HodirFaction) < REP_FRIENDLY)
            return;

        for (ObjectGuid const& guid : *owner->GetSummonList(Krolmir::Ride))
            if (IsKrolmirRide(ObjectAccessor::GetCreature(*owner, guid), *owner))
                return;
        owner->CastSpell(owner, Krolmir::SummonRide, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_krolmir_start::Start, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

class spell_krolmir_arrival : public AuraScript
{
    PrepareAuraScript(spell_krolmir_arrival);

    void Arrive(AuraEffect const*, AuraEffectHandleModes)
    {
        if (auto* owner = GetTarget()->ToPlayer(); owner && owner->GetVehicleBase() == GetCaster() &&
            IsKrolmirRide(GetCaster(), *owner) && owner->GetQuestStatus(Krolmir::Quest) == QUEST_STATUS_INCOMPLETE)
            owner->CastSpell(owner, Krolmir::SummonVeranus, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_krolmir_arrival::Arrive, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_krolmir_thorim : ScriptedAI
{
    explicit npc_krolmir_thorim(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto const* carrier = summoner ? summoner->ToTempSummon() : nullptr;
        if (!carrier || carrier->GetEntry() != Krolmir::Veranus ||
            carrier->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Krolmir::SummonVeranus)
            return;
        auto* owner = carrier->GetSummoner() ? carrier->GetSummoner()->ToPlayer() : nullptr;
        if (!owner)
            return;
        _owner = owner->GetGUID();
        _attempt = owner->GetQuestCancellationReceipt(Krolmir::Quest);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->setActive(true);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == 1 && me->GetExactDist(&KrolmirThorimLanding) < 3.0f)
        {
            _landed = true;
            me->CastSpell(me, Krolmir::Hold, true);
        }
    }

    uint32 GetData(uint32 id) const override { return id == 1 && _landed; }

    void SetData(uint32 id, uint32 value) override
    {
        auto* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (id == 1 && value && _landed && owner && owner->GetQuestObjectiveData(Krolmir::Quest, Krolmir::Credit) == 1)
            _delivered = true;
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        return !viewer || !_owner || viewer->GetGUID() == _owner;
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!_owner)
            return;
        if (diff >= _remaining || (!_delivered && (!_attempt || _attempt->load())))
        {
            me->DespawnOrUnsummon();
            return;
        }
        _remaining -= diff;
    }

private:
    ObjectGuid _owner;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    uint32 _remaining = 460000;
    bool _landed = false, _delivered = false;
};

struct npc_krolmir_veranus : ScriptedAI
{
    explicit npc_krolmir_veranus(Creature* creature) : ScriptedAI(creature) { }

    void JustSummoned(Creature* rider) override
    {
        if (rider->GetEntry() == Krolmir::Thorim && rider->ToTempSummon() &&
            rider->ToTempSummon()->GetSummonerGUID() == me->GetGUID())
            _thorim = rider->GetGUID();
    }

    void PassengerBoarded(Unit* rider, int8 seat, bool apply) override
    {
        if (!apply || seat != 0 || !rider || rider->GetGUID() != _thorim || _travel)
            return;
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->setActive(true);
        me->CastSpell(me, Krolmir::Fly, true);
        if (int32 duration = StartKrolmirPath(*me, Krolmir::VeranusPath, _endpoint, true, 0, 2); duration > 0)
            _travel = uint32(duration) + 200;
        else
            TC_LOG_ERROR("scripts.ai", "Krolmir: Veranus has no usable landing path");
    }

    ObjectGuid GetGUID(int32) override { return _thorim; }

    void UpdateAI(uint32 diff) override
    {
        if (!_travel)
            return;
        if (diff < _travel)
        {
            _travel -= diff;
            return;
        }
        _travel = 0;
        auto* seat = me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(0) : nullptr;
        if (seat && seat->GetGUID() == _thorim && me->movespline->Finalized() && me->GetExactDist(&_endpoint) < 5.0f)
        {
            seat->ExitVehicle();
            seat->GetMotionMaster()->MovePoint(1, KrolmirThorimLanding, false);
            if (int32 duration = StartKrolmirPath(*me, Krolmir::VeranusPath, _endpoint, true, 2); duration > 0)
            {
                me->DespawnOrUnsummon(uint32(duration) + 200);
                return;
            }
        }
        else
            TC_LOG_WARN("scripts.ai", "Krolmir: Veranus did not deliver the expected Thorim");
        me->DespawnOrUnsummon(20000);
    }

private:
    ObjectGuid _thorim;
    Position _endpoint;
    uint32 _travel = 0;
};

struct npc_krolmir_jokkum : ScriptedAI
{
    explicit npc_krolmir_jokkum(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto const* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !IsKrolmirRide(me, *owner))
            return;
        _owner = owner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->setActive(true);
        _events.ScheduleEvent(BoardingTimeout, 7000);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!_owner)
            return;
        auto* owner = ObjectAccessor::GetPlayer(*me, _owner);
        bool const aboard = owner && owner->IsAlive() && owner->GetVehicleBase() == me;
        if (!_started && aboard)
        {
            _started = true;
            _events.CancelEvent(BoardingTimeout);
            _events.ScheduleEvent(Go, 500);
        }
        else if (_started && !aboard && !_delivered)
        {
            Finish(owner);
            return;
        }
        _events.Update(diff);
        uint32 const event = _events.ExecuteEvent();
        if (!event)
            return;
        if (event == BoardingTimeout || !aboard || me->IsQuestObjectExpired())
        {
            Finish(owner);
            return;
        }
        switch (event)
        {
            case Go:
                sCreatureTextMgr->SendChat(me, 0, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
                if (int32 duration = StartKrolmirPath(*me, Krolmir::JokkumPath, _endpoint); duration > 0)
                    _events.ScheduleEvent(Arrival, uint32(duration) + 200);
                else
                {
                    TC_LOG_ERROR("scripts.ai", "Krolmir: Jokkum has no usable route to Thunderfall");
                    Finish(owner);
                }
                break;
            case Arrival:
                if (!me->movespline->Finalized() || me->GetExactDist(&_endpoint) >= 5.0f)
                {
                    TC_LOG_WARN("scripts.ai", "Krolmir: Jokkum did not reach Thunderfall");
                    Finish(owner);
                    break;
                }
                sCreatureTextMgr->SendChat(me, 1, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
                me->CastSpell(owner, Krolmir::ArrivalAura, true);
                _events.ScheduleEvent(FindThorim, 1000);
                break;
            case FindThorim:
                FindArrival(*owner);
                break;
            case Dialogue:
                DeliverBeat(*owner);
                break;
            case Return:
                owner->ExitVehicle();
                owner->RemoveAurasDueToSpell(Krolmir::StartAura);
                if (int32 duration = StartKrolmirPath(*me, Krolmir::JokkumReturn, _endpoint); duration > 0)
                    me->DespawnOrUnsummon(uint32(duration) + 200);
                else
                    Finish(owner);
                break;
        }
    }

private:
    enum Event : uint32 { BoardingTimeout = 1, Go, Arrival, FindThorim, Dialogue, Return };
    struct Beat { bool Jokkum; uint8 Text; uint16 Delay; };
    static constexpr Beat Story[] = {{false, 0, 5000}, {true, 2, 7000}, {false, 1, 7000}, {false, 2, 9000},
        {true, 3, 8000}, {true, 4, 9000}, {true, 5, 6000}, {true, 6, 5000}, {false, 3, 9000}, {true, 7, 5000}, {true, 8, 0}};

    void FindArrival(Player& owner)
    {
        if (!_thorim)
        {
            bool carrierPublished = false;
            for (ObjectGuid const& guid : *owner.GetSummonList(Krolmir::Veranus))
                if (Creature* veranus = ObjectAccessor::GetCreature(owner, guid); veranus && veranus->AI() &&
                    !veranus->IsDespawn() && veranus->HasQuestObjectScope() &&
                    veranus->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Krolmir::SummonVeranus &&
                    veranus->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock())
                {
                    carrierPublished = true;
                    _thorim = veranus->AI()->GetGUID(0);
                    if (_thorim)
                        break;
                }
            if (!carrierPublished && (_arrivalChecks == 5 || _arrivalChecks == 10))
            {
                owner.RemoveAurasDueToSpell(Krolmir::ArrivalAura, me->GetGUID());
                me->CastSpell(&owner, Krolmir::ArrivalAura, true);
            }
        }
        auto* thorim = ObjectAccessor::GetCreature(*me, _thorim);
        if (thorim && thorim->AI() && thorim->AI()->GetData(1) && me->IsWithinDistInMap(thorim, 70.0f))
        {
            DeliverBeat(owner);
            return;
        }
        if (++_arrivalChecks < 45)
            _events.ScheduleEvent(FindThorim, 1000);
        else
        {
            TC_LOG_WARN("scripts.ai", "Krolmir: the original Thunderfall Thorim did not arrive");
            Finish(&owner);
        }
    }

    void DeliverBeat(Player& owner)
    {
        auto* thorim = ObjectAccessor::GetCreature(*me, _thorim);
        if (!thorim || !thorim->AI() || !thorim->AI()->GetData(1) ||
            owner.GetQuestStatus(Krolmir::Quest) != QUEST_STATUS_INCOMPLETE || me->IsQuestObjectExpired())
        {
            Finish(&owner);
            return;
        }
        auto const& beat = Story[_beat++];
        sCreatureTextMgr->SendChat(beat.Jokkum ? me : thorim, beat.Text, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        if (_beat == 5)
            thorim->RemoveAurasDueToSpell(Krolmir::Hold);
        if (_beat == 7)
        {
            AddHammer(owner, Krolmir::HammerBase, 850.4676f);
            AddHammer(owner, Krolmir::Hammer, 853.3797f);
        }
        if (_beat < std::size(Story))
            _events.ScheduleEvent(Dialogue, beat.Delay);
        else
        {
            me->CastSpell(&owner, Krolmir::Award, true);
            _delivered = owner.GetQuestObjectiveData(Krolmir::Quest, Krolmir::Credit) == 1;
            if (_delivered)
                thorim->AI()->SetData(1, 1);
            _events.ScheduleEvent(Return, 4000);
        }
    }

    void AddHammer(Player& owner, uint32 entry, float z)
    {
        float constexpr facing = 2.321934f;
        std::unique_ptr<GameObject> object = std::make_unique<GameObject>();
        if (!object->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), entry, me->GetMap(),
            owner.GetPhaseMask(), {7867.1895f, -3255.753f, z, facing},
            G3D::Quat(0, 0, std::sin(facing * 0.5f), std::cos(facing * 0.5f)), 100, GO_STATE_READY))
            return;
        object->SetPhaseId(owner.GetPhases(), false);
        object->AddPlayerInPersonnalVisibilityList(owner.GetGUID());
        owner.BindQuestObject(Krolmir::Quest, object.get());
        object->EnableQuestScopedCollision();
        object->SetSpawnedByDefault(false);
        object->SetRespawnTime(240);
        if (me->GetMap()->AddToMap(object.get()))
            object.release();
    }

    void Finish(Player* owner)
    {
        _events.Reset();
        _owner.Clear();
        if (owner)
        {
            if (owner->GetVehicleBase() == me)
                owner->ExitVehicle();
            owner->RemoveAurasDueToSpell(Krolmir::StartAura);
            owner->RemoveAurasDueToSpell(Krolmir::ArrivalAura, me->GetGUID());
        }
        if (!_delivered)
            if (auto* thorim = ObjectAccessor::GetCreature(*me, _thorim))
                thorim->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    EventMap _events;
    Position _endpoint;
    ObjectGuid _owner, _thorim;
    size_t _beat = 0;
    uint8 _arrivalChecks = 0;
    bool _started = false, _delivered = false;
};
}

namespace
{
namespace Bronzebeard = BronzebeardFlight;

struct npc_bronzebeard_departure : SmartAI
{
    explicit npc_bronzebeard_departure(Creature* creature) : SmartAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        SmartAI::sQuestAccept(player, quest);
        if (quest->GetQuestId() == Bronzebeard::Quest)
            OfferFlight(*player);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        SmartAI::sGossipSelect(player, menu, option);
        if (menu == Bronzebeard::RetryMenu && option == 0)
        {
            player->CLOSE_GOSSIP_MENU();
            OfferFlight(*player);
        }
    }

private:
    void OfferFlight(Player& owner) const
    {
        if (me->GetMapId() != Bronzebeard::Map || me->GetDBTableGUIDLow() != Bronzebeard::DepartureSpawn ||
            !owner.IsAlive() || owner.GetVehicle() || owner.isInFlight() || owner.isInCombat() ||
            owner.GetQuestStatus(Bronzebeard::Quest) != QUEST_STATUS_INCOMPLETE || !owner.GetQuestRewardStatus(Bronzebeard::Previous) ||
            !owner.CanInteractWithQuestGiver(me) || !owner.IsWithinLOSInMap(me))
            return;

        for (uint32 entry : {Bronzebeard::Aircraft, Bronzebeard::Reunion})
            for (ObjectGuid const& guid : *owner.GetSummonList(entry))
                if (auto* existing = ObjectAccessor::GetCreature(owner, guid); existing && existing->HasQuestObjectScope() &&
                    !existing->IsDespawn() && !existing->IsQuestObjectExpired())
                    return;

        owner.CastSpell(&owner, Bronzebeard::SummonAircraft, true);
    }
};

struct npc_bronzebeard_aircraft : SmartAI
{
    explicit npc_bronzebeard_aircraft(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        SmartAI::IsSummonedBy(summoner);
        if (!summoner || !summoner->IsPlayer() || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Bronzebeard::SummonAircraft ||
            !me->HasQuestObjectScope())
            return;
        _owner = summoner->GetGUID();
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        SetFly(true);
        SetEvadeDisabled(true);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (!passenger || passenger->GetGUID() != _owner || seat != 1)
            return;
        if (apply && !_started)
        {
            _started = true;
            _remaining = 240000;
            SmartAI::PassengerBoarded(passenger, seat, apply);
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        bool const last = type == POINT_MOTION_TYPE && point == Bronzebeard::LastWaypoint &&
            HasEscortState(SMART_ESCORT_ESCORTING) && GetScript()->GetPathId() == Bronzebeard::Aircraft;
        SmartAI::MovementInform(type, point);
        if (!last || _arrivalPending)
            return;
        auto* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || owner->GetVehicleBase() != me || !owner->IsAlive() || me->IsQuestObjectExpired())
            return;

        _landing = me->GetPosition();
        float const floor = me->GetHeight(_landing.GetPositionX(), _landing.GetPositionY(), _landing.GetPositionZ() + 1.0f, true, 30.0f);
        if (floor <= INVALID_HEIGHT || std::abs(_landing.GetPositionZ() - floor) > 30.0f)
        {
            TC_LOG_ERROR("scripts.ai", "Brothers Bronzebeard: Flight reached waypoint 42 without a walkable landing");
            Finish(owner);
            return;
        }
        _landing.m_positionZ = floor + 0.1f;
        _arrivalPending = true;
        _remaining = 10000;
        owner->ExitVehicle();
    }

    void CalcExitVehiclePos(Position& position) override
    {
        if (_arrivalPending)
            position.Relocate(_landing);
    }

    uint32 GetData(uint32 id) const override
    {
        return id == Bronzebeard::ArrivalReady ? _landed : SmartAI::GetData(id);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_owner)
            return;
        auto* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || !owner->IsAlive() || me->IsQuestObjectExpired() ||
            owner->GetQuestStatus(Bronzebeard::Quest) != QUEST_STATUS_INCOMPLETE || diff >= _remaining ||
            (_started && !_arrivalPending && owner->GetVehicleBase() != me))
        {
            Finish(owner);
            return;
        }
        _remaining -= diff;
        if (!_arrivalPending)
        {
            if (_started && (me->GetPhaseMask() != owner->GetPhaseMask() || me->GetPhases() != owner->GetPhases()))
            {
                me->SetPhaseMask(owner->GetPhaseMask(), false);
                me->SetPhaseId(owner->GetPhases(), true);
                if (Unit* pilot = me->GetVehicleKit()->GetPassenger(0))
                {
                    pilot->SetPhaseMask(owner->GetPhaseMask(), false);
                    pilot->SetPhaseId(owner->GetPhases(), true);
                }
            }
            SmartAI::UpdateAI(diff);
            return;
        }
        if (owner->GetVehicle() || !owner->movespline->Finalized() || owner->GetExactDist(&_landing) > 5.0f)
            return;
        _landed = true;
        owner->CastSpell(owner, Bronzebeard::SummonReunion, true);
        for (ObjectGuid const& guid : *owner->GetSummonList(Bronzebeard::Reunion))
            if (auto* reunion = ObjectAccessor::GetCreature(*owner, guid); reunion &&
                reunion->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock())
            {
                Finish(owner);
                return;
            }
        TC_LOG_ERROR("scripts.ai", "Brothers Bronzebeard: Actual Frosthold arrival did not summon Brann's reunion");
        Finish(owner);
    }

private:
    void Finish(Player* owner)
    {
        _owner.Clear();
        if (owner && owner->GetVehicleBase() == me)
            owner->ExitVehicle();
        if (Unit* rider = me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(0) : nullptr)
            if (Creature* pilot = rider->ToCreature(); pilot && pilot->GetEntry() == Bronzebeard::Pilot)
            {
                pilot->ExitVehicle();
                pilot->DespawnOrUnsummon();
            }
        me->DespawnOrUnsummon();
    }

    ObjectGuid _owner;
    Position _landing;
    uint32 _remaining = 45000;
    bool _started = false, _arrivalPending = false, _landed = false;
};

class spell_bronzebeard_reunion_credit : public SpellScript
{
    PrepareSpellScript(spell_bronzebeard_reunion_credit);

    void Complete(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* brann = GetCaster()->ToTempSummon();
        auto* owner = GetHitUnit() ? GetHitUnit()->ToPlayer() : nullptr;
        auto const* quest = sQuestDataStore->GetQuestTemplate(Bronzebeard::Quest);
        if (brann && owner && quest && quest->GetObjectives().empty() && quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) &&
            owner->FindQuestSlot(Bronzebeard::Quest) < MAX_QUEST_LOG_SIZE && brann->GetEntry() == Bronzebeard::Reunion &&
            brann->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Bronzebeard::SummonReunion &&
            brann->GetSummonerGUID() == owner->GetGUID() && brann->HasQuestObjectScope() && !brann->IsQuestObjectExpired() &&
            owner->IsAlive() && owner->GetQuestStatus(Bronzebeard::Quest) == QUEST_STATUS_INCOMPLETE && brann->IsWithinDistInMap(owner, 60.0f) &&
            HasParticipant(*brann, Bronzebeard::Yorg, Bronzebeard::SummonYorg) &&
            HasParticipant(*brann, Bronzebeard::Magni, Bronzebeard::SummonMagni))
        {
            owner->CompleteQuest(Bronzebeard::Quest);
            if (owner->GetQuestStatus(Bronzebeard::Quest) == QUEST_STATUS_COMPLETE)
                owner->SendQuestComplete(quest);
        }
    }

    static bool HasParticipant(TempSummon& brann, uint32 entry, uint32 spell)
    {
        for (ObjectGuid const& guid : *brann.GetSummonList(entry))
            if (auto* creature = ObjectAccessor::GetCreature(brann, guid); creature && creature->IsAlive() &&
                creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spell && creature->GetQuestObjectScope().lock() == brann.GetQuestObjectScope().lock())
                return true;
        return false;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_bronzebeard_reunion_credit::Complete, EFFECT_0, SPELL_EFFECT_QUEST_COMPLETE);
    }
};
}

enum CloseRift
{
    SPELL_DESPAWN_RIFT          = 61665
};

class spell_close_rift : public SpellScriptLoader
{
    public:
        spell_close_rift() : SpellScriptLoader("spell_close_rift") { }

        class spell_close_rift_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_close_rift_AuraScript);

            bool Load() override
            {
                _counter = 0;
                return true;
            }

            bool Validate(SpellInfo const* /*spell*/) override
            {
                return sSpellMgr->GetSpellInfo(SPELL_DESPAWN_RIFT);
            }

            void HandlePeriodic(AuraEffect const* /*aurEff*/)
            {
                if (++_counter == 5)
                    GetTarget()->CastSpell((Unit*)NULL, SPELL_DESPAWN_RIFT, true);
            }

            void Register() override
            {
                OnEffectPeriodic += AuraEffectPeriodicFn(spell_close_rift_AuraScript::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
            }

        private:
            uint8 _counter;

        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_close_rift_AuraScript();
        }
};

void AddSC_storm_peaks()
{
    new npc_frostborn_scout();
    //new npc_injured_goblin();
    new npc_roxi_ramrocket();
    new npc_brunnhildar_prisoner();
    new npc_freed_protodrake();
    new npc_icefang();
    new npc_hyldsmeet_protodrake();
    RegisterCreatureAI(npc_hyldsmeet_trial_drake);
    RegisterCreatureAI(npc_krolmir_jokkum);
    RegisterCreatureAI(npc_krolmir_veranus);
    RegisterCreatureAI(npc_krolmir_thorim);
    RegisterCreatureAI(npc_bronzebeard_departure);
    RegisterCreatureAI(npc_bronzebeard_aircraft);
    RegisterSpellScript(spell_bronzebeard_reunion_credit);
    RegisterAuraScript(spell_krolmir_start);
    RegisterAuraScript(spell_krolmir_arrival);
    RegisterSpellScript(spell_drakkensryd_start);
    new spell_close_rift();
}
