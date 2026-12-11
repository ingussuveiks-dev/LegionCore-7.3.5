/*
    Paladin: SilverHand
*/

#include "ScriptMgr.h"
#include "ArtifactAcquisitionInventory.h"
#include "ConditionMgr.h"
#include "ScriptedCreature.h"
#include "CreatureTextMgr.h"
#include "EventObject.h"
#include "GameObjectAI.h"
#include "Item.h"
#include "LFGMgr.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "SpellMgr.h"
#include "SilverHandParty.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WaypointManager.h"
#include "WaypointMovementGenerator.h"
#include "silver_hand_first_fight.h"
#include "silver_hand_first_path.h"
#include "silver_hand_first_room.h"
#include "silver_hand_procession.h"
#include "silver_hand_return.h"


namespace SilverHandCompanion
{
    constexpr int32 StartEntranceSwim = 10993804;

    void Recover(Creature* actor, bool& pendingHeal, bool& waitHeal)
    {
        if (!pendingHeal)
            return;
        pendingHeal = false;
        if (!waitHeal || !actor->IsInWorld() || actor->IsPreDelete() || !actor->IsAlive() || actor->GetHealthPct() < 40)
            return;
        waitHeal = false;
        actor->ClearUnitState(UNIT_STATE_STUNNED);
        actor->RemoveAura(210985);
    }
}

namespace SilverHandEntrance
{
    bool CanArrive(Player* player, Creature* actor)
    {
        if (!player || !actor || !player->IsInWorld() || !player->CanContact() || !player->IsAlive() ||
            player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN ||
            !actor->IsInWorld() || !actor->IsAlive() || actor->GetEntry() != 106429 || actor->GetMapId() != 1539 ||
            !player->GetMap() || player->GetMap() != actor->GetMap() || player->GetInstanceId() != actor->GetInstanceId() ||
            !player->InSamePhase(actor) || !player->canSeeOrDetect(actor) || !player->IsWithinLOSInMap(actor) ||
            !player->IsWithinDistInMap(actor, 20.0f) || player->GetQuestRewardStatus(42120) ||
            player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE)
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        return scenario && scenario->GetScenarioId() == 1092 && scenario->GetCurrentStep() <= 1;
    }
}

class eventobject_silver_hand_camp : public EventObjectScript
{
public:
    eventobject_silver_hand_camp() : EventObjectScript("eventobject_silver_hand_camp") { }

    bool IsTriggerMeets(Player* player, EventObject* camp) override
    {
        return camp && camp->GetEntry() == 2612 && camp->GetMapId() == 0 &&
            player && player->IsInWorld() && player->CanContact() && player->IsAlive() &&
            player->GetMap() == camp->GetMap() && player->getClass() == CLASS_PALADIN &&
            !player->IsBeingTeleported() && !player->IsFlying() && !player->isInFlight() &&
            !player->GetVehicle() && !player->GetTransport() && !player->isInCombat() &&
            !player->GetGroup() && !player->GetScenarioId() &&
            player->GetQuestStatus(42120) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestRewardStatus(42120) && !player->GetQuestObjectiveData(42120, 106357);
    }

    bool OnTrigger(Player* player, EventObject* camp, bool enter) override
    {
        if (!enter || !IsTriggerMeets(player, camp))
            return false;

        constexpr uint16 TombMap = 1539;
        constexpr uint16 ScenarioId = 1092;
        // The native Holy outdoor safe location is within sight of Travard.
        WorldSafeLocsEntry const* landing = sWorldSafeLocsStore.LookupEntry(5488);
        lfg::LFGDungeonData const* route = sLFGMgr->GetLFGDungeon(1249u);
        if (!landing || landing->MapID != TombMap || !route || !route->dbc ||
            route->dbc->MapID != TombMap || route->dbc->ScenarioID != ScenarioId ||
            !sScenarioMgr->GetScenarioSteps(ScenarioId))
        {
            TC_LOG_ERROR("scripts", "Silver Hand entry: missing native Holy camp location or scenario route");
            return false;
        }

        Position const destination(landing->Loc.X, landing->Loc.Y, landing->Loc.Z, landing->Loc.O * float(M_PI) / 180.0f);
        if (!MapManager::IsValidMapCoord(TombMap, destination.GetPositionX(), destination.GetPositionY(),
            destination.GetPositionZ(), destination.GetOrientation()))
        {
            TC_LOG_ERROR("scripts", "Silver Hand entry: invalid native Holy camp coordinates");
            return false;
        }

        player->SetScenarioId(ScenarioId);
        if (player->TeleportTo(TombMap, &destination))
            return true;

        player->SetScenarioId(0);
        TC_LOG_WARN("scripts", "Silver Hand entry: camp transfer rejected for player %u", player->GetGUIDLow());
        return false;
    }
};

namespace SilverHandProcession
{
    bool CanArrive(Player* player, Creature* actor)
    {
        if (!player || !actor || !player->IsInWorld() || !player->CanContact() || !player->IsAlive() ||
            player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN ||
            !actor->IsInWorld() || !actor->IsAlive() || actor->GetEntry() != 106639 || actor->GetMapId() != 1539 ||
            !player->GetMap() || player->GetMap() != actor->GetMap() || player->GetInstanceId() != actor->GetInstanceId() ||
            !player->InSamePhase(actor) || !player->canSeeOrDetect(actor) || !player->IsWithinLOSInMap(actor) ||
            !player->IsWithinDistInMap(actor, 100.0f) || player->GetQuestRewardStatus(42120) ||
            player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE)
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        return scenario && scenario->GetScenarioId() == 1092 && scenario->GetCurrentStep() == 4;
    }
}

namespace SilverHandRitualEntry
{
    bool CanAdvance(Creature* actor)
    {
        if (!actor || !actor->IsInWorld() || actor->IsPreDelete() || !actor->IsAlive() ||
            actor->GetEntry() != 106676 || actor->GetMapId() != 1539 || !actor->GetMap())
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        return scenario && scenario->GetScenarioId() == 1092 && scenario->GetCurrentStep() == 8;
    }

    bool CanEnter(Player* player, Creature* actor)
    {
        if (!player || !actor || !player->IsInWorld() || !player->CanContact() || !player->IsAlive() ||
            player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN ||
            !actor->IsInWorld() || !actor->IsAlive() || actor->GetEntry() != 106676 || actor->GetMapId() != 1539 ||
            !player->GetMap() || player->GetMap() != actor->GetMap() || player->GetInstanceId() != actor->GetInstanceId() ||
            !player->InSamePhase(actor) || !player->canSeeOrDetect(actor) || !player->IsWithinLOSInMap(actor) ||
            !player->IsWithinDistInMap(actor, 20.0f) || player->GetQuestRewardStatus(42120) ||
            player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE)
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        if (!scenario || scenario->GetScenarioId() != 1092)
            return false;
        uint32 step = scenario->GetCurrentStep();
        return step >= 5 && step <= 8;
    }
}

namespace SilverHandRitualArrival
{
    bool CanCredit(Player* player, Creature* actor)
    {
        return player && SilverHandRitualEntry::CanAdvance(actor) && player->IsInWorld() && !player->IsPreDelete() &&
            player->CanContact() && !player->isGameMaster() && !player->IsBeingTeleported() && player->getClass() == CLASS_PALADIN &&
            player->GetMap() == actor->GetMap() && player->GetInstanceId() == actor->GetInstanceId() &&
            player->InSamePhase(actor) && player->IsWithinDistInMap(actor, 100.0f) &&
            !player->GetQuestRewardStatus(42120) && player->GetQuestStatus(42120) == QUEST_STATUS_INCOMPLETE;
    }

    Player* SelectPlayer(Creature* actor)
    {
        if (!SilverHandRitualEntry::CanAdvance(actor))
            return nullptr;
        for (auto const& reference : actor->GetMap()->GetPlayers())
            if (CanCredit(reference.getSource(), actor))
                return reference.getSource();
        return nullptr;
    }
}

namespace SilverHandRitualWaypoint
{
    Player* SelectPlayer(Creature* actor, uint32 step)
    {
        if (!actor || !actor->IsInWorld() || actor->IsPreDelete() || !actor->IsAlive() ||
            actor->GetEntry() != 106676 || actor->GetMapId() != 1539 || !actor->GetMap() || (step != 5 && step != 6))
            return nullptr;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        if (!scenario || scenario->GetScenarioId() != 1092 || scenario->GetCurrentStep() != step)
            return nullptr;
        for (auto const& reference : actor->GetMap()->GetPlayers())
        {
            Player* player = reference.getSource();
            if (player && player->IsInWorld() && !player->IsPreDelete() && player->CanContact() &&
                !player->isGameMaster() && !player->IsBeingTeleported() && player->getClass() == CLASS_PALADIN &&
                player->GetMap() == actor->GetMap() && player->GetInstanceId() == actor->GetInstanceId() &&
                player->InSamePhase(actor) && player->IsWithinDistInMap(actor, 100.0f) &&
                !player->GetQuestRewardStatus(42120) && player->GetQuestStatus(42120) == QUEST_STATUS_INCOMPLETE)
                return player;
        }
        return nullptr;
    }
}

// 106429
class npc_travar_first : public CreatureScript
{
public:
    npc_travar_first() : CreatureScript("npc_travar_first") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_travar_firstAI(creature);
    }

    struct npc_travar_firstAI : ScriptedAI
    {
        npc_travar_firstAI(Creature* creature) : ScriptedAI(creature)
        {
            _introDone = false;
            wait_heal = false;
            firstwp = false;
            secondwp = false;
            firstfight = false;
        }

        EventMap events;
        bool _introDone, wait_heal, firstwp, secondwp, firstfight;
        bool _pendingHealRecovery = false;
        FunctionProcessor _functions;
        ObjectGuid _arrivalPlayerGuid;
        FunctionProcessor _entryFunctions;
        uint64 _entryGeneration = 0;
        bool _entryPending = false;
        SilverHandFirstFight::State _firstFight;
        SilverHandFirstPath::State _firstPath;
        SilverHandFirstRoom::State _firstRoom;

        void sGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
        {
            if (menuId != 19580 || gossipListId != 0 || !firstwp || !SilverHandEntrance::CanArrive(player, me) ||
                !me->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) ||
                !player->IsWithinDistInMap(me, INTERACTION_DISTANCE))
                return;
            Scenario* scenario = sScenarioMgr->GetScenario(me->GetInstanceId());
            if (!scenario || scenario->GetCurrentStep() != 1)
                return;
            GossipMenu& menu = player->PlayerTalkClass->GetGossipMenu();
            GossipMenuItem const* option = menu.GetItem(gossipListId);
            if (menu.GetMenuId() != menuId || !option || option->OptionNpc != GossipOptionNpc::None ||
                option->Sender || option->Action || option->IsCoded)
                return;
            WaypointPath const* path = sWaypointMgr->GetPathScript(10993804);
            if (!path || path->empty())
            {
                TC_LOG_WARN("scripts", "Silver Hand entrance path 10993804 is unavailable; retaining Travard gossip for retry");
                return;
            }
            if (!_firstPath.Request(me))
                return;
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            player->PlayerTalkClass->ClearMenus();
            player->CLOSE_GOSSIP_MENU();
            if (InstanceScript* script = me->GetInstanceScript())
                script->SetData(SilverHandParty::StartEscortParty, 1);
            me->GetMotionMaster()->MovePath(10993804, false);

            for (uint32 entry : {106371u, 106370u})
                if (Creature* companion = me->FindNearestCreature(entry, 50.0f, true))
                    if (companion->IsAIEnabled)
                        companion->AI()->SetGUID(me->GetGUID(), SilverHandCompanion::StartEntranceSwim);
        }

        void CompleteEntranceArrival()
        {
            if (_arrivalPlayerGuid.IsEmpty())
                return;
            Player* player = ObjectAccessor::GetPlayer(*me, _arrivalPlayerGuid);
            _arrivalPlayerGuid.Clear();
            if (!SilverHandEntrance::CanArrive(player, me))
            {
                _introDone = false;
                return;
            }
            Talk(2);
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 50765);
            firstwp = true;
            if (Creature* efrin = me->FindNearestCreature(106371, 50.0f, true))
                efrin->GetMotionMaster()->MoveFollow(me, PET_FOLLOW_DIST, float(- PET_FOLLOW_ANGLE), MOTION_SLOT_IDLE);
            if (Creature* duval = me->FindNearestCreature(106370, 50.0f, true))
                duval->GetMotionMaster()->MoveFollow(me, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE), MOTION_SLOT_IDLE);
        }

        void Reset() override
        {
            events.Reset();
            _pendingHealRecovery = false;
            if (_entryPending)
            {
                ++_entryGeneration;
                _entryPending = false;
                _introDone = false;
            }
        }

        void EnterCombat(Unit* who) override
        {
            events.RescheduleEvent(EVENT_1, 5000); // 215689
            events.RescheduleEvent(EVENT_2, 8000); // 210371
        }

        void EnterEvadeMode() override
        {
            // Leaving combat is not evidence that the summoned opponent died.
            // Keep the existing companion wound policy; lifecycle owns the
            // observed-death transition rather than a generic evade callback.
        }

        void JustSummoned(Creature* summon) override
        {
            _firstFight.Register(me, summon);
        }

        void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
        {
            _firstFight.ObserveDeath(me, summon);
        }

        void SetGUID(ObjectGuid const& guid, int32 id) override
        {
            if (id == SilverHandFirstFight::DeathReceipt && me->GetMap())
                _firstFight.ObserveDeath(me, me->GetMap()->GetCreature(guid));
        }

        void SpawnFirstFight()
        {
            Creature* gnorc = me->SummonCreature(106624, 1919.57f, 2334.55f, 75.41f, 0.0f);
            if (!_firstFight.Spawned(me, gnorc))
                return;
            firstfight = false;
            uint64 generation = _firstFight.Generation();
            _entryFunctions.AddDelayedEvent(2000, [this, generation]() -> void
            {
                if (_firstFight.Active() && generation == _firstFight.Generation())
                    firstfight = true;
            });
            if (gnorc->IsAlive())
            {
                gnorc->CastSpell(gnorc, 208257);
                AttackStart(gnorc);
                if (gnorc->IsAIEnabled)
                    gnorc->AI()->AttackStart(me);
            }
        }

        void CompleteFirstFight(uint32 diff)
        {
            _firstFight.Update(diff);
            if (_firstFight.NeedsSpawn(me))
                SpawnFirstFight();
            if (Player* player = _firstFight.Complete(me, firstfight))
            {
                firstfight = false;
                Talk(18);
                me->GetMotionMaster()->MovePoint(2, 1962.02f, 2336.25f, 80.52f);
                player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 50850);
            }
        }

        void HealReceived(Unit*, uint64& addhealth) override
        {
            if (wait_heal && addhealth)
                _pendingHealRecovery = true;
        }

        void CompleteFirstPath()
        {
            if (!me->IsAIEnabled || me->AI() != this)
                return;
            if (_firstPath.Complete(me))
            {
                firstwp = false;
                secondwp = true;
                Talk(6);
                VisualOpenDoor();
                _functions.AddFunction([this]() -> void
                {
                    if (_firstPath.CanContinue(me))
                        Talk(7);
                }, _functions.CalculateTime(5000));

                _functions.AddFunction([this]() -> void
                {
                    if (_firstPath.CanContinue(me))
                    {
                        _firstPath.departureReady = true;
                        DepartFirstPath();
                    }
                }, _functions.CalculateTime(9000));
            }
            DepartFirstPath();
        }

        void DepartFirstPath()
        {
            if (_firstPath.Depart(me))
            {
                Talk(8);
                me->GetMotionMaster()->MovePath(10993805, false);
            }
        }

        void ResumeEscortPathAfterCombat()
        {
            if (!_firstPath.requested)
                return;
            Scenario* scenario = SilverHandFirstPath::Context(me);
            if (!scenario)
                return;
            uint32 expectedPath = 0;
            if (firstwp && !_firstPath.observed && scenario->GetCurrentStep() == 1)
                expectedPath = 10993804;
            else if (secondwp && _firstPath.departed && scenario->GetCurrentStep() == 2)
                expectedPath = 10993805;
            if (!expectedPath)
                return;
            Unit* victim = me->getVictim();
            if (victim && victim->IsAlive() && victim->IsInWorld())
                return;

            MotionMaster* motion = me->GetMotionMaster();
            if (motion->GetCurrentMovementGeneratorType() != CHASE_MOTION_TYPE ||
                motion->GetMotionSlotType(MOTION_SLOT_IDLE) != WAYPOINT_MOTION_TYPE)
                return;
            auto const* path = static_cast<WaypointMovementGenerator<Creature> const*>(motion->GetMotionSlot(MOTION_SLOT_IDLE));
            if (path->GetPathId() != expectedPath || path->IsPathComplete())
                return;

            // A chase can keep the idle path suspended while its old target's corpse remains in world.
            motion->MovementExpired();
        }

        void UpdateLifecycle(uint32 diff) override
        {
            SilverHandCompanion::Recover(me, _pendingHealRecovery, wait_heal);
            _firstPath.Update(diff);
            _firstRoom.Update(diff);
            CompleteFirstFight(diff);
            _entryFunctions.Update(diff);
        }

        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (damage >= me->GetHealth(attacker))
            {
                damage = 0;
                if (!wait_heal)
                {
                    _pendingHealRecovery = false;
                    wait_heal = true;
                    me->AddAura(210985, me);
                    Talk(9);
                    Talk(10);
                    me->AddUnitState(UNIT_STATE_STUNNED);
                }
            }
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
            if (type == WAYPOINT_MOTION_TYPE)
            {
                if (firstwp)
                {
                    if (id == 7)
                        Talk(4);
                    if (id == 10)
                    {
                        _firstPath.Observe(me);
                        CompleteFirstPath();
                    }
                }
                if (secondwp)
                {
                    if (id == 18)
                    {
                        if (!_firstFight.Begin(me))
                            return;
                        Talk(17);
                        SpawnFirstFight();
                    }
                }
            }
            if (type == POINT_MOTION_TYPE)
            {
                switch (id)
                {
                    case 1:
                        CompleteEntranceArrival();
                        break;
                    case 2:
                    {
                        if (!_firstRoom.Begin(me, _firstFight.completed))
                            break;
                        DoCast(185414);
                        std::list<Creature*> adds;
                        GetCreatureListWithEntryInGrid(adds, me, 106094, 30.0f);
                        uint8 count = 0;
                        if (!adds.empty())
                            for (std::list<Creature*>::iterator itr = adds.begin(); itr != adds.end(); ++itr)
                            {
                                if (count >= 3)
                                    break;

                                if ((*itr)->HasAura(211502))
                                {
                                    (*itr)->SetVisible(true);
                                    count++;
                                }
                            }

                        _functions.AddFunction([this]() -> void
                        {
                            me->RemoveAura(185414);
                            std::list<Creature*> adds;
                            GetCreatureListWithEntryInGrid(adds, me, 106094, 30.0f);
                            if (!adds.empty())
                                for (std::list<Creature*>::iterator itr = adds.begin(); itr != adds.end(); ++itr)
                                {
                                    if ((*itr)->HasAura(211502))
                                        (*itr)->SetVisible(false);
                                }
                            Talk(19);
                        }, _functions.CalculateTime(4000));

                        _functions.AddFunction([this]() -> void
                        {
                            if (!_firstRoom.Issue(me))
                                return;
                            Talk(20);
                            me->GetMotionMaster()->MovePoint(3, 1919.26f, 2335.29f, 75.49f);
                        }, _functions.CalculateTime(7000));
                    }
                    break;
                    case 3:
                    {
                        _firstRoom.Observe(me);
                        CompleteFirstRoom();
                    }
                    break;
                }
            }
        }

        void CompleteFirstRoom()
        {
            if (!me->IsAIEnabled || me->AI() != this || !_firstRoom.Complete(me))
                return;
            if (Creature* cr = me->FindNearestCreature(101461, 20.0f, true))
                cr->DespawnOrUnsummon();

            std::list<GameObject*> gob;
            GetGameObjectListWithEntryInGrid(gob, me, 251349, 12.0f);
            if (!gob.empty())
                for (std::list<GameObject*>::iterator itr = gob.begin(); itr != gob.end(); ++itr)
                    (*itr)->SetPhaseMask(2, true); // hide
        }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who ? who->ToPlayer() : nullptr;
            if (_introDone || !SilverHandEntrance::CanArrive(player, me))
                return;

            _introDone = true;
            _entryPending = true;
            ObjectGuid playerGuid = player->GetGUID();
            uint64 generation = _entryGeneration;
            Talk(0);
            _entryFunctions.AddDelayedEvent(5000, [this, playerGuid, generation]() -> void
            {
                if (!_entryPending || generation != _entryGeneration)
                    return;
                _entryPending = false;
                Player* player = ObjectAccessor::GetPlayer(*me, playerGuid);
                if (!SilverHandEntrance::CanArrive(player, me))
                {
                    _introDone = false;
                    return;
                }
                Talk(1);
                _arrivalPlayerGuid = playerGuid;
                me->GetMotionMaster()->MovePoint(1, 2137.70f, 2397.60f, 118.54f);
                player->KilledMonsterCredit(106416);
            });
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->HasUnitState(UNIT_STATE_STUNNED)) // need for this
                return;

            _functions.Update(diff);
            CompleteFirstPath();
            CompleteFirstRoom();

            bool const hasVictim = UpdateVictim();
            ResumeEscortPathAfterCombat();
            if (!hasVictim)
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(215689);
                        events.RescheduleEvent(EVENT_1, 5000); // 215689
                        break;
                    case EVENT_2:
                        DoCast(210371);
                        events.RescheduleEvent(EVENT_2, 8000); // 210371
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }

        void VisualOpenDoor()
        {
            std::list<Creature*> adds;
            GetCreatureListWithEntryInGrid(adds, me, 106094, 10.0f);
            for (Creature* visual : adds)
                if (visual->GetDBTableGUIDLow() == SilverHandFirstPath::EntranceWallVisualSpawn)
                {
                    visual->RemoveAura(200181);
                    visual->RemoveAura(204891);
                    break;
                }

            std::list<GameObject*> barriers;
            GetGameObjectListWithEntryInGrid(barriers, me, 251349, 30.0f);
            for (GameObject* barrier : barriers)
                if (barrier->GetDBTableGUIDLow() == SilverHandFirstPath::EntranceBlockerSpawn)
                {
                    barrier->SetGoState(GO_STATE_ACTIVE);
                    barrier->SetPhaseMask(2, true);
                    return;
                }
            TC_LOG_WARN("scripts", "Silver Hand first path: could not find entrance blocker spawn 134273 after 50766");
        }
    };
};

// 106639
class npc_travar_second : public CreatureScript
{
public:
    npc_travar_second() : CreatureScript("npc_travar_second") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_travar_secondAI(creature);
    }

    struct npc_travar_secondAI : ScriptedAI
    {
        npc_travar_secondAI(Creature* creature) : ScriptedAI(creature)
        {
            me->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 1); // gossip
            wait_heal = false;
        }

        EventMap events;
        bool wait_heal;
        bool _pendingHealRecovery = false;
        FunctionProcessor _functions;
        ObjectGuid _processionPlayerGuid;
        SilverHandProcessionRecovery::State _processionState;

        void sGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
        {
            if (menuId != 19599 || gossipListId != 0 || !SilverHandProcession::CanArrive(player, me) ||
                !me->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE))
                return;
            GossipMenu& menu = player->PlayerTalkClass->GetGossipMenu();
            GossipMenuItem const* option = menu.GetItem(gossipListId);
            if (menu.GetMenuId() != menuId || !option || option->OptionNpc != GossipOptionNpc::None ||
                option->Sender || option->Action || option->IsCoded)
                return;
            WaypointPath const* path = sWaypointMgr->GetPathScript(10993806);
            if (!path || path->empty())
            {
                TC_LOG_WARN("scripts", "Silver Hand procession path 10993806 is unavailable; retaining Travard gossip for retry");
                return;
            }
            if (!_processionPlayerGuid.IsEmpty() || _processionState.completed)
                return;
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            player->PlayerTalkClass->ClearMenus();
            player->CLOSE_GOSSIP_MENU();
            if (Creature* efrin = me->FindNearestCreature(106371, 30.0f, true))
                efrin->GetMotionMaster()->MoveFollow(me, PET_FOLLOW_DIST, float(- PET_FOLLOW_ANGLE), MOTION_SLOT_IDLE);
            if (Creature* duval = me->FindNearestCreature(106370, 30.0f, true))
                duval->GetMotionMaster()->MoveFollow(me, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE), MOTION_SLOT_IDLE);
            _processionPlayerGuid = player->GetGUID();
            me->GetMotionMaster()->MovePath(10993806, false);
            Talk(0);
        }

        void CompleteProcession()
        {
            if (_processionState.busy || _processionState.Finish(me, _processionPlayerGuid))
                return;
            if (!_processionState.Ready(me, _processionPlayerGuid) || !me->IsAIEnabled || me->AI() != this ||
                me->HasUnitState(UNIT_STATE_STUNNED))
                return;
            Player* player = ObjectAccessor::GetPlayer(*me, _processionPlayerGuid);
            if (!SilverHandProcession::CanArrive(player, me) || player->isGameMaster())
            {
                if (!_processionState.recipientWarning)
                {
                    _processionState.recipientWarning = true;
                    TC_LOG_WARN("scripts", "Silver Hand procession: observed waypoint14 has no eligible original participant; retaining GUID/arrival");
                }
                return;
            }
            _processionState.busy = true;
            // The native step5 phase can hide this actor. Keep the original
            // speech-before-event ordering, but never replay it on a retry.
            if (!_processionState.spoken)
            {
                _processionState.spoken = true;
                Talk(5);
            }
            if (_processionState.Finish(me, _processionPlayerGuid))
            {
                _processionState.busy = false;
                return;
            }
            Scenario* scenario = SilverHandProcessionRecovery::Context(me);
            if (!scenario || scenario->GetCurrentStep() != 4 || !me->IsAIEnabled || me->AI() != this ||
                me->HasUnitState(UNIT_STATE_STUNNED))
            {
                _processionState.busy = false;
                return;
            }
            player = ObjectAccessor::GetPlayer(*me, _processionPlayerGuid);
            if (!SilverHandProcession::CanArrive(player, me) || player->isGameMaster())
            {
                _processionState.busy = false;
                return;
            }
            ++_processionState.attempts;
            _processionState.retryDue = _processionState.time + 1000;
            player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 50897);
            _processionState.busy = false;
            if (!_processionState.Finish(me, _processionPlayerGuid) &&
                (_processionState.attempts == 1 || _processionState.attempts == 30))
                TC_LOG_WARN("scripts", "Silver Hand procession: 50897 has no verified stage5 receipt, attempt %u/30; retaining original GUID/arrival", _processionState.attempts);
        }

        void Reset() override
        {
            events.Reset();
            _pendingHealRecovery = false;
        }

        void EnterCombat(Unit* who) override
        {
            events.RescheduleEvent(EVENT_1, 5000); // 215689
            events.RescheduleEvent(EVENT_2, 8000); // 210371
        }

        void HealReceived(Unit*, uint64& addhealth) override
        {
            if (wait_heal && addhealth)
                _pendingHealRecovery = true;
        }

        void UpdateLifecycle(uint32 diff) override
        {
            SilverHandCompanion::Recover(me, _pendingHealRecovery, wait_heal);
            _processionState.Update(diff);
            CompleteProcession();
        }

        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (damage >= me->GetHealth(attacker))
            {
                damage = 0;
                if (!wait_heal)
                {
                    _pendingHealRecovery = false;
                    wait_heal = true;
                    me->AddAura(210985, me);
                    Talk(1);
                    Talk(2);
                    me->AddUnitState(UNIT_STATE_STUNNED);
                }
            }
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
            if (type == WAYPOINT_MOTION_TYPE)
            {
                if (id == 7)
                    Talk(3);
                if (id == 11)
                {
                    VisualOpenDoor();
                    Talk(4);
                }
                if (id == 14)
                {
                    _processionState.Observe(me, _processionPlayerGuid);
                    CompleteProcession();
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->HasUnitState(UNIT_STATE_STUNNED)) // need for this
                return;

            _functions.Update(diff);

            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(215689);
                        events.RescheduleEvent(EVENT_1, 5000); // 215689
                        break;
                    case EVENT_2:
                        DoCast(210371);
                        events.RescheduleEvent(EVENT_2, 8000); // 210371
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }

        void VisualOpenDoor()
        {
            std::list<Creature*> adds;
            GetCreatureListWithEntryInGrid(adds, me, 106094, 5.0f);
            if (!adds.empty())
                for (std::list<Creature*>::iterator itr = adds.begin(); itr != adds.end(); ++itr)
                {
                    (*itr)->RemoveAura(200181);
                    (*itr)->RemoveAura(204891);
                }

            std::list<GameObject*> gob;
            GetGameObjectListWithEntryInGrid(gob, me, 251349, 5.0f);
            if (!gob.empty())
                for (std::list<GameObject*>::iterator itr = gob.begin(); itr != gob.end(); ++itr)
                    (*itr)->SetPhaseMask(2, true); // hide   
        }
    };
};

// 106676
class npc_travar_third : public CreatureScript
{
public:
    npc_travar_third() : CreatureScript("npc_travar_third") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_travar_thirdAI(creature);
    }

    struct npc_travar_thirdAI : ScriptedAI
    {
        npc_travar_thirdAI(Creature* creature) : ScriptedAI(creature)
        {
            wait_heal = false;
            _introDone = false;
        }

        EventMap events;
        bool wait_heal, _introDone;
        bool _pendingHealRecovery = false;
        FunctionProcessor _functions;
        FunctionProcessor _entryFunctions;
        uint64 _entryGeneration = 0;
        bool _entryPending = false;
        bool _ritualStarted = false;
        bool _ritualMotionIssued = false;
        bool _ritualArrived = false;
        bool _ritualCompleted = false;
        bool _mawWaypointCredited = false;
        bool _prisonWaypointCredited = false;
        bool _mawWaypointArrived = false;
        bool _prisonWaypointArrived = false;

        void Reset() override
        {
            events.Reset();
            _pendingHealRecovery = false;
            if (_entryPending)
            {
                ++_entryGeneration;
                _entryPending = false;
                _introDone = false;
            }
        }

        void EnterCombat(Unit* who) override
        {
            events.RescheduleEvent(EVENT_1, 5000); // 215689
            events.RescheduleEvent(EVENT_2, 8000); // 210371
        }

        void DoAction(int32 const action) override
        {
            if (action != 1 || _ritualStarted || !SilverHandRitualEntry::CanAdvance(me))
                return;
            _ritualStarted = true;
            _functions.AddFunction([this]() -> void
            {
                if (!SilverHandRitualEntry::CanAdvance(me))
                {
                    _ritualStarted = false;
                    return;
                }
                Talk(8);
                _ritualMotionIssued = true;
                me->GetMotionMaster()->MovePoint(1, 1914.39f, 2335.43f, 75.56f);
            }, _functions.CalculateTime(1000));
        }
        void HealReceived(Unit*, uint64& addhealth) override
        {
            if (wait_heal && addhealth)
                _pendingHealRecovery = true;
        }

        void UpdateLifecycle(uint32 diff) override
        {
            SilverHandCompanion::Recover(me, _pendingHealRecovery, wait_heal);
            CompletePrisonWaypoints();
            CompleteRitualArrival();
            _entryFunctions.Update(diff);
        }

        void CompletePrisonWaypoints()
        {
            if (_mawWaypointArrived && !_mawWaypointCredited)
                if (Player* player = SilverHandRitualWaypoint::SelectPlayer(me, 5))
                {
                    _mawWaypointCredited = true;
                    player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 50877);
                }
            if (_prisonWaypointArrived && !_prisonWaypointCredited)
                if (Player* player = SilverHandRitualWaypoint::SelectPlayer(me, 6))
                {
                    _prisonWaypointCredited = true;
                    player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 50912);
                }
        }

        void CompleteRitualArrival()
        {
            if (!_ritualMotionIssued || !_ritualArrived || _ritualCompleted)
                return;
            Player* player = SilverHandRitualArrival::SelectPlayer(me);
            if (!player)
                return;
            _ritualCompleted = true;
            me->DespawnOrUnsummon(1000);
            player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 50915);
        }

        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (damage >= me->GetHealth(attacker))
            {
                damage = 0;
                if (!wait_heal)
                {
                    _pendingHealRecovery = false;
                    wait_heal = true;
                    me->AddAura(210985, me);
                    Talk(2);
                    Talk(3);
                    me->AddUnitState(UNIT_STATE_STUNNED);
                }
            }
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
            if (type == WAYPOINT_MOTION_TYPE)
            {
                if (id == 8)
                    Talk(4);
                if (id == 9)
                {
                    bool firstArrival = !_mawWaypointArrived;
                    _mawWaypointArrived = true;
                    if (firstArrival)
                        Talk(5);
                    CompletePrisonWaypoints();
                    if (firstArrival && !_mawWaypointCredited)
                        TC_LOG_WARN("scripts", "Silver Hand waypoint9 has no eligible stage5 participant; retaining observed arrival for credit retry");
                }
                if (id == 19)
                {
                    bool firstArrival = !_prisonWaypointArrived;
                    _prisonWaypointArrived = true;
                    if (firstArrival)
                        Talk(6);
                    CompletePrisonWaypoints();
                    if (firstArrival && !_prisonWaypointCredited)
                        TC_LOG_WARN("scripts", "Silver Hand waypoint19 has no eligible stage6 participant; retaining observed arrival for credit retry");
                }
            }
            else if (type == POINT_MOTION_TYPE)
            {
                if (id == 1 && _ritualMotionIssued && !_ritualArrived)
                {
                    _ritualArrived = true;
                    CompleteRitualArrival();
                    if (!_ritualCompleted)
                        TC_LOG_WARN("scripts", "Silver Hand ritual arrival has no eligible stage8 participant; retaining Travard for credit retry");
                }
            }
        }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who ? who->ToPlayer() : nullptr;
            if (_introDone || !SilverHandRitualEntry::CanEnter(player, me))
                return;
            _introDone = true;
            _entryPending = true;
            ObjectGuid guid = player->GetGUID();
            uint64 generation = _entryGeneration;
            _entryFunctions.AddDelayedEvent(1000, [guid, generation, this]() -> void
            {
                if (!_entryPending || generation != _entryGeneration)
                    return;
                _entryPending = false;
                Player* player = ObjectAccessor::GetPlayer(*me, guid);
                if (!SilverHandRitualEntry::CanEnter(player, me))
                {
                    _introDone = false;
                    return;
                }
                WaypointPath const* path = sWaypointMgr->GetPathScript(10993807);
                if (!path || path->empty())
                {
                    _introDone = false;
                    TC_LOG_WARN("scripts", "Silver Hand ritual entry path 10993807 is unavailable; retaining entry for retry");
                    return;
                }
                Talk(0);
                if (Creature* efrin = me->FindNearestCreature(106371, 30.0f, true))
                    efrin->GetMotionMaster()->MoveFollow(me, PET_FOLLOW_DIST, float(- PET_FOLLOW_ANGLE), MOTION_SLOT_IDLE);
                if (Creature* duval = me->FindNearestCreature(106370, 30.0f, true))
                    duval->GetMotionMaster()->MoveFollow(me, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE), MOTION_SLOT_IDLE);
                me->GetMotionMaster()->MovePath(10993807, false);
            });
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->HasUnitState(UNIT_STATE_STUNNED)) // need for this
                return;

            _functions.Update(diff);

            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(215689);
                        events.RescheduleEvent(EVENT_1, 5000); // 215689
                        break;
                    case EVENT_2:
                        DoCast(210371);
                        events.RescheduleEvent(EVENT_2, 8000); // 210371
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }

        void VisualOpenDoor()
        {
            std::list<Creature*> adds;
            GetCreatureListWithEntryInGrid(adds, me, 106094, 5.0f);
            if (!adds.empty())
                for (std::list<Creature*>::iterator itr = adds.begin(); itr != adds.end(); ++itr)
                {
                    (*itr)->RemoveAura(200181);
                    (*itr)->RemoveAura(204891);
                }

            std::list<GameObject*> gob;
            GetGameObjectListWithEntryInGrid(gob, me, 251349, 5.0f);
            if (!gob.empty())
                for (std::list<GameObject*>::iterator itr = gob.begin(); itr != gob.end(); ++itr)
                    (*itr)->SetPhaseMask(2, true); // hide   
        }
    };
};

namespace SilverHandAberration
{
    bool CanCredit(Player* player, Creature* actor)
    {
        if (!player || !actor || !player->IsInWorld() || player->IsPreDelete() || !player->CanContact() || player->isGameMaster() ||
            player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN ||
            !actor->IsInWorld() || actor->IsPreDelete() || actor->IsAlive() || actor->GetEntry() != 106669 || actor->GetMapId() != 1539 ||
            !player->GetMap() || player->GetMap() != actor->GetMap() || player->GetInstanceId() != actor->GetInstanceId() ||
            !player->InSamePhase(actor) || !player->IsWithinDistInMap(actor, 100.0f) ||
            player->GetQuestRewardStatus(42120) || player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE)
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        return scenario && scenario->GetScenarioId() == 1092 && scenario->GetCurrentStep() == 5;
    }
}

// 106669
class npc_horrific_aberration : public CreatureScript
{
public:
    npc_horrific_aberration() : CreatureScript("npc_horrific_aberration") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_horrific_aberrationAI(creature);
    }

    struct npc_horrific_aberrationAI : ScriptedAI
    {
        npc_horrific_aberrationAI(Creature* creature) : ScriptedAI(creature) {}

        EventMap events;
        bool outroDone = false;
        bool _deathCreditDone = false;
        uint32 _outroTimer = 0;
        bool _outroFinished = false;
        uint64 _outroGeneration = 0;

        void Reset() override
        {
            events.Reset();
            outroDone = false;
            _deathCreditDone = false;
            _outroTimer = 0;
            _outroFinished = false;
            ++_outroGeneration;
        }

        void EnterCombat(Unit* who) override
        {
            events.RescheduleEvent(EVENT_1, 30000); // 215797
            events.RescheduleEvent(EVENT_2, 2500); //  215690
        }

        void JustDied(Unit* who) override
        {
            if (_deathCreditDone || !who || !me->GetMap() || !who->IsInWorld() || who->GetMap() != me->GetMap())
                return;
            Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself();
            if (!SilverHandAberration::CanCredit(player, me))
            {
                player = nullptr;
                for (auto const& reference : me->GetMap()->GetPlayers())
                    if (SilverHandAberration::CanCredit(reference.getSource(), me))
                    {
                        player = reference.getSource();
                        break;
                    }
            }
            if (!player)
                return;
            _deathCreditDone = true;
            player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 50896);
        }

        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType /*dmgType*/) override
        {
            if (!damage || _outroFinished)
                return;
            Scenario* scenario = sScenarioMgr->GetScenario(me->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 1092 || scenario->GetCurrentStep() != 5)
                return;

            uint64 health = me->GetHealth(attacker);
            uint64 maximum = me->GetMaxHealth(attacker);
            uint64 remaining = damage >= health ? 0 : health - damage;
            // Match the final damage/death coordinate system. A scaled one-hit
            // kill must still perform the existing companion-loss transition.
            if (!outroDone && maximum && remaining < maximum / 2 + maximum % 2)
            {
                outroDone = true;
                _outroTimer = 1000;
            }
            if (outroDone && damage >= health)
                damage = health ? uint32(health - 1) : 0;
        }

        void UpdateLifecycle(uint32 diff) override
        {
            if (!_outroTimer || !me->IsAlive())
                return;
            Scenario* scenario = sScenarioMgr->GetScenario(me->GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != 1092 || scenario->GetCurrentStep() != 5)
            {
                _outroTimer = 0;
                outroDone = false;
                return;
            }
            if (diff < _outroTimer)
            {
                _outroTimer -= diff;
                return;
            }

            // Preserve the ordinary cast's admission. The old EventMap also
            // waited for stun/casting to end before attempting this visual.
            if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CASTING))
            {
                _outroTimer = 1;
                return;
            }

            _outroTimer = 0;
            // Service this even without a victim or while the content AI is
            // suspended by charm. Claim before synchronous casts.
            uint64 generation = _outroGeneration;
            DoCast(169871);
            if (generation != _outroGeneration)
                return;
            if (Creature* efrin = me->FindNearestCreature(106371, 30.0f, true))
            {
                me->Kill(efrin);
                efrin->DespawnOrUnsummon(3000);
            }
            if (generation != _outroGeneration)
                return;
            if (Creature* duval = me->FindNearestCreature(106370, 30.0f, true))
            {
                me->Kill(duval);
                duval->DespawnOrUnsummon(3000);
            }
            if (generation != _outroGeneration)
                return;
            if (Creature* travar = me->FindNearestCreature(106676, 30.0f, true))
                if (travar->IsAIEnabled)
                    travar->AI()->Talk(1);
            if (generation == _outroGeneration)
                _outroFinished = true;
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->HasUnitState(UNIT_STATE_STUNNED))
                return;

            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(215797);
                        events.RescheduleEvent(EVENT_1, 30000); // 215797
                        break;
                    case EVENT_2:
                        DoCast(215690);
                        events.RescheduleEvent(EVENT_2, 2500); //  215690
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }
    };
};

// 106371, 106370, 106774
class npc_efrin_and_duval : public CreatureScript
{
public:
    npc_efrin_and_duval() : CreatureScript("npc_efrin_and_duval") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_efrin_and_duvalAI(creature);
    }

    struct npc_efrin_and_duvalAI : ScriptedAI
    {
        npc_efrin_and_duvalAI(Creature* creature) : ScriptedAI(creature)
        {
            wait_heal = false;
        }

        EventMap events;
        bool wait_heal;
        bool _pendingHealRecovery = false;
        ObjectGuid _entranceLeader;

        void SetGUID(ObjectGuid const& guid, int32 id) override
        {
            if (id != SilverHandCompanion::StartEntranceSwim || !_entranceLeader.IsEmpty() ||
                (me->GetDBTableGUIDLow() != 361893 && me->GetDBTableGUIDLow() != 361894))
                return;
            Creature* travard = ObjectAccessor::GetCreature(*me, guid);
            Scenario* scenario = SilverHandFirstPath::Context(travard);
            if (!scenario || scenario->GetCurrentStep() != 1 || !me->InSamePhase(travard))
                return;

            _entranceLeader = guid;
            // Following a moving target can cut the bend and choose the surface above the tunnel.
            me->GetMotionMaster()->MovePath(10993804, false);
        }

        void FinishEntranceSwim()
        {
            if (_entranceLeader.IsEmpty())
                return;
            MotionMaster* motion = me->GetMotionMaster();
            if (motion->GetMotionSlotType(MOTION_SLOT_IDLE) != WAYPOINT_MOTION_TYPE)
                return;
            auto const* path = static_cast<WaypointMovementGenerator<Creature> const*>(motion->GetMotionSlot(MOTION_SLOT_IDLE));
            if (path->GetPathId() != 10993804 || !path->IsPathComplete())
                return;
            Creature* travard = ObjectAccessor::GetCreature(*me, _entranceLeader);
            Scenario* scenario = SilverHandFirstPath::Context(travard);
            if (!scenario || scenario->GetCurrentStep() < 1 || scenario->GetCurrentStep() > 3 || !me->InSamePhase(travard))
                return;

            _entranceLeader.Clear();
            float angle = me->GetEntry() == 106371 ? -PET_FOLLOW_ANGLE : PET_FOLLOW_ANGLE;
            motion->MoveFollow(travard, PET_FOLLOW_DIST, angle, MOTION_SLOT_IDLE);
        }

        void Reset() override
        {
            events.Reset();
            _pendingHealRecovery = false;
        }

        void EnterCombat(Unit* who) override
        {
            events.RescheduleEvent(EVENT_1, 4500); // 212290
            events.RescheduleEvent(EVENT_2, 9300); // 210369
            events.RescheduleEvent(EVENT_3, 7000); // 210371
        }

        void HealReceived(Unit*, uint64& addhealth) override
        {
            if (wait_heal && addhealth)
                _pendingHealRecovery = true;
        }

        void UpdateLifecycle(uint32) override
        {
            SilverHandCompanion::Recover(me, _pendingHealRecovery, wait_heal);
        }

        void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            if (damage >= me->GetHealth(attacker))
            {
                damage = 0;
                if (!wait_heal)
                {
                    _pendingHealRecovery = false;
                    wait_heal = true;
                    me->AddAura(210985, me);
                    Talk(0);
                    Talk(1);
                    me->AddUnitState(UNIT_STATE_STUNNED);
                }
            }
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->HasUnitState(UNIT_STATE_STUNNED))
                return;

            FinishEntranceSwim();
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(212290);
                        events.RescheduleEvent(EVENT_1, 4500); // 212290
                        break;
                    case EVENT_2:
                        DoCast(210369);
                        events.RescheduleEvent(EVENT_2, 9300); // 210369
                        break;
                    case EVENT_3:
                        DoCast(210371);
                        events.RescheduleEvent(EVENT_3, 7000); // 210371
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }
    };
};

namespace SilverHandRescue
{
    bool CanCredit(Player* player, Creature* actor)
    {
        if (!player || !actor || !player->IsInWorld() || player->IsPreDelete() || !player->CanContact() || player->isGameMaster() ||
            player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN ||
            !actor->IsInWorld() || actor->IsPreDelete() || !actor->IsAlive() || actor->GetMapId() != 1539 ||
            (actor->GetEntry() != 106933 && actor->GetEntry() != 106721 && actor->GetEntry() != 106722) ||
            !player->GetMap() || player->GetMap() != actor->GetMap() || player->GetInstanceId() != actor->GetInstanceId() ||
            !player->InSamePhase(actor) || !player->IsWithinDistInMap(actor, 100.0f) ||
            player->GetQuestRewardStatus(42120) || player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE)
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        return scenario && scenario->GetScenarioId() == 1092 && scenario->GetCurrentStep() == 7;
    }

    Player* SelectPlayer(Player* preferred, Creature* actor)
    {
        if (CanCredit(preferred, actor))
            return preferred;
        if (!actor || !actor->GetMap())
            return nullptr;
        for (auto const& reference : actor->GetMap()->GetPlayers())
            if (CanCredit(reference.getSource(), actor))
                return reference.getSource();
        return nullptr;
    }
}

// 106933, 106721, 106722
class npc_silverhand_events : public CreatureScript
{
public:
    npc_silverhand_events() : CreatureScript("npc_silverhand_events") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_silverhand_eventsAI(creature);
    }

    struct npc_silverhand_eventsAI : ScriptedAI
    {
        npc_silverhand_eventsAI(Creature* creature) : ScriptedAI(creature)
        {
            wait_heal = false;
        }

        bool wait_heal;
        uint64 _healGeneration = 0;
        FunctionProcessor _healFunctions;

        void Reset() override
        {
            ++_healGeneration;
        }

        void UpdateLifecycle(uint32 diff) override
        {
            _healFunctions.Update(diff);
        }

        void HealReceived(Unit* who, uint64& addhealth) override
        {
            if (wait_heal || !addhealth || !who || !who->IsInWorld() || who->GetMap() != me->GetMap())
                return;
            Player* player = SilverHandRescue::SelectPlayer(who->GetCharmerOrOwnerPlayerOrPlayerItself(), me);
            if (!player)
                return;
            ObjectGuid guid = player->GetGUID();
            uint64 generation = _healGeneration;
            _healFunctions.AddDelayedEvent(0, [guid, generation, this]() -> void
            {
                if (wait_heal || generation != _healGeneration || me->GetHealthPct() < 90)
                    return;
                Player* player = SilverHandRescue::SelectPlayer(ObjectAccessor::GetPlayer(*me, guid), me);
                if (!player)
                    return;
                wait_heal = true;
                me->ClearUnitState(UNIT_STATE_STUNNED);
                me->RemoveAura(211699);
                me->RemoveAura(211698);
                me->DespawnOrUnsummon(3000);
                me->GetMotionMaster()->MovePoint(0, 1875.49f, 2329.93f, 49.64f);
                player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, (me->GetEntry() == 106933 ? 50913 : 50914));
            });
        }
    };
};

namespace SilverHandFinalEntry
{
    bool CanStart(Player* player, Creature* actor)
    {
        if (!player || !actor || !player->IsInWorld() || player->IsPreDelete() || !player->CanContact() ||
            !player->IsAlive() || player->isGameMaster() || player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN ||
            !actor->IsInWorld() || actor->IsPreDelete() || !actor->IsAlive() || actor->GetEntry() != 106777 || actor->GetMapId() != 1539 ||
            !player->GetMap() || player->GetMap() != actor->GetMap() || player->GetInstanceId() != actor->GetInstanceId() ||
            !player->InSamePhase(actor) || !player->canSeeOrDetect(actor) || !player->IsWithinLOSInMap(actor) ||
            !player->IsWithinDistInMap(actor, 100.0f) || player->GetQuestRewardStatus(42120) ||
            player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE)
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        return scenario && scenario->GetScenarioId() == 1092 && scenario->GetCurrentStep() == 9;
    }

    Player* SelectPlayer(Creature* actor)
    {
        if (!actor || !actor->GetMap())
            return nullptr;
        for (auto const& reference : actor->GetMap()->GetPlayers())
            if (CanStart(reference.getSource(), actor))
                return reference.getSource();
        return nullptr;
    }

    bool CanStartWave(Creature* actor)
    {
        if (!actor || !actor->IsInWorld() || actor->IsPreDelete() || !actor->IsAlive() ||
            actor->GetEntry() != 106777 || actor->GetMapId() != 1539 || !actor->GetMap())
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(actor->GetInstanceId());
        return scenario && scenario->GetScenarioId() == 1092 && scenario->GetCurrentStep() == 9;
    }
}

// 106777
class npc_travar_last : public CreatureScript
{
public:
    npc_travar_last() : CreatureScript("npc_travar_last") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_travar_lastAI(creature);
    }

    struct npc_travar_lastAI : ScriptedAI
    {
        npc_travar_lastAI(Creature* creature) : ScriptedAI(creature)
        {
            _introDone = false;
            startCriteria = false;
            timer = 1000;
            count_died = 0;
        }

        bool _introDone, startCriteria;
        uint32 timer;
        uint8 count_died;
        FunctionProcessor _waveFunctions;
        GuidSet _waveSummons;

        void UpdateLifecycle(uint32 diff) override
        {
            _waveFunctions.Update(diff);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (_introDone)
                return;

            Player* player = who ? who->ToPlayer() : nullptr;
            if (SilverHandFinalEntry::CanStart(player, me))
            {
                _introDone = true;
                startCriteria = true;
                DoCast(215258);
                Talk(0);
                std::list<Creature*> adds;
                GetCreatureListWithEntryInGrid(adds, me, 106094, 30.0f);
                uint8 count = 0;
                if (!adds.empty())
                    for (std::list<Creature*>::iterator itr = adds.begin(); itr != adds.end(); ++itr)
                    {
                        if ((*itr)->HasAura(211502))
                        {
                            (*itr)->SetVisible(true);
                            count++;
                        }
                    }
                _waveFunctions.AddDelayedEvent(5000, [this]() -> void
                {
                    if (!SilverHandFinalEntry::CanStartWave(me))
                    {
                        _introDone = false;
                        startCriteria = false;
                        TC_LOG_DEBUG("scripts", "Silver Hand ritual: pending first wave context changed; rearming entry without spawning");
                        return;
                    }
                    SummonAdds(1);
                });
            }
        }

        void JustSummoned(Creature* summon) override
        {
            if (!_introDone || !summon || !summon->IsAlive() ||
                (summon->GetEntry() != 106580 && summon->GetEntry() != 106578))
                return;
            TempSummon* temporary = summon->ToTempSummon();
            if (!temporary || temporary->GetSummonerGUID() != me->GetGUID() || !me->GetMap() ||
                summon->GetMap() != me->GetMap() || summon->GetInstanceId() != me->GetInstanceId())
                return;
            _waveSummons.insert(summon->GetGUID());
        }

        void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
        {
            if (!summon || summon->IsAlive() || !me->IsInWorld() || me->IsPreDelete() || !me->IsAlive() ||
                count_died >= 6 || !_waveSummons.erase(summon->GetGUID()))
                return;
            count_died++;
            if ((count_died == 3 || count_died == 6) && !SilverHandFinalEntry::CanStartWave(me))
            {
                TC_LOG_DEBUG("scripts", "Silver Hand ritual: dropping stale follow-up wave at death count %u", uint32(count_died));
                return;
            }
            switch (count_died)
            {
                case 3:
                    SummonAdds(2);
                    break;
                case 6:
                    SummonAdds(3);
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->HasUnitState(UNIT_STATE_STUNNED))
                return;

            if (UpdateVictim())
                return;

            if (startCriteria)
                if (timer <= diff)
                {
                    if (Player* pl = SilverHandFinalEntry::SelectPlayer(me))
                        pl->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, 51838);
                    timer = 1000;
                }
                else
                    timer -= diff;
        }

        void RetryWave(uint8 wave, uint32 unavailableEntry)
        {
            TC_LOG_DEBUG("scripts", "Silver Hand ritual: actor %u unavailable for wave %u; retry in1000ms", unavailableEntry, uint32(wave));
            _waveFunctions.AddDelayedEvent(1000, [this, wave]() -> void
            {
                if (SilverHandFinalEntry::CanStartWave(me))
                    SummonAdds(wave);
                else
                    TC_LOG_DEBUG("scripts", "Silver Hand ritual: dropping retry for stale wave %u", uint32(wave));
            });
        }

        void SummonWaveAdd(float positionX, float positionY, float positionZ, float orientation, Creature* defenders)
        {
            if (defenders)
                if (Creature* add = me->SummonCreature(106578, positionX, positionY, positionZ, orientation))
                {
                    JustSummoned(add);
                    add->AI()->AttackStart(defenders);
                    return;
                }

            TC_LOG_DEBUG("scripts", "Silver Hand ritual: add106578 slot unavailable at %.2f %.2f %.2f; retry in1000ms", positionX, positionY, positionZ);
            _waveFunctions.AddDelayedEvent(1000, [this, positionX, positionY, positionZ, orientation]() -> void
            {
                if (SilverHandFinalEntry::CanStartWave(me))
                    SummonWaveAdd(positionX, positionY, positionZ, orientation, me->FindNearestCreature(106774, 70.0f, true));
                else
                    TC_LOG_DEBUG("scripts", "Silver Hand ritual: dropping stale add106578 slot retry");
            });
        }

        void SummonAdds(uint8 wave)
        {
            switch (wave)
            {
                case 1:
                case 2:
                {
                    if (Creature* defenders = me->FindNearestCreature(106774, 70.0f, true))
                    {
                        if (Creature* targ = me->SummonCreature(106580, 1911.84f, 2334.61f, 73.39f, 0.0f))
                        {
                            JustSummoned(targ);
                            targ->AI()->AttackStart(defenders);
                            for (uint8 i = 0; i < 2; ++i)
                            {
                                SummonWaveAdd(targ->GetPositionX() + irand(-3, 3), targ->GetPositionY() + irand(-2, 2), targ->GetPositionZ(), targ->GetOrientation(), defenders);
                            }
                        }
                        else
                            RetryWave(wave, 106580);
                    }
                    else
                        RetryWave(wave, 106774);
                }
                break;
                case 3:
                {
                    if (Creature* defenders = me->FindNearestCreature(106774, 70.0f, true))
                    {
                        if (Creature* mordot = me->SummonCreature(106719, 1901.32f, 2334.41f, 62.75f, 0.0f))
                        {
                            mordot->AI()->AttackStart(defenders);
                            mordot->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_ATTACKABLE_1);
                            mordot->AI()->Talk(0);
                        }
                        else
                            RetryWave(wave, 106719);
                    }
                    else
                        RetryWave(wave, 106774);
                }
                break;
            }
        }

    };
};

namespace SilverHandAcquisition
{
    bool CanTake(Player* player, GameObject* weapon)
    {
        if (!player || !weapon || !player->IsInWorld() || !player->CanContact() || !player->IsAlive() ||
            player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN ||
            !weapon->IsInWorld() || !weapon->isSpawned() || weapon->GetEntry() != 249824 || weapon->GetMapId() != 1539 ||
            !player->GetMap() || player->GetMap() != weapon->GetMap() || player->GetInstanceId() != weapon->GetInstanceId() ||
            !player->InSamePhase(weapon) || !player->canSeeOrDetect(weapon) || !player->IsWithinLOSInMap(weapon) ||
            !player->IsWithinDistInMap(weapon, weapon->GetInteractionDistance()) ||
            weapon->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE) || player->GetQuestRewardStatus(42120) ||
            (player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE && player->GetQuestStatus(42120) != QUEST_STATUS_COMPLETE))
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(weapon->GetInstanceId());
        if (!scenario || scenario->GetScenarioId() != 1092)
            return false;
        return scenario->GetCurrentStep() == 10 ||
            (scenario->GetCurrentStep() == 11 && player->GetItemByEntry(128823));
    }

    bool CanReturn(Player* player, uint32 instanceId)
    {
        if (!player || !player->IsInWorld() || !player->CanContact() || !player->IsAlive() ||
            player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN || !player->GetMap() || player->GetMapId() != 1539 ||
            player->GetInstanceId() != instanceId || player->GetQuestRewardStatus(42120) ||
            (player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE && player->GetQuestStatus(42120) != QUEST_STATUS_COMPLETE) ||
            !player->HasSceneStatus(1267, SCENE_COMPLETE))
            return false;
        Item* weapon = player->GetItemByEntry(128823);
        if (!weapon || !ArtifactAcquisitionInventory::Ready(player, 128823))
            return false;
        Scenario* scenario = sScenarioMgr->GetScenario(instanceId);
        return scenario && scenario->GetScenarioId() == 1092 && scenario->IsCompleted(false);
    }
}

// 249824
class go_art_silverhand : public GameObjectScript
{
    struct AI : GameObjectAI
    {
        explicit AI(GameObject* object) : GameObjectAI(object) { }
        bool GossipHello(Player* player, bool) override
        {
            return !SilverHandAcquisition::CanTake(player, go) || go->getLootState() == GO_JUST_DEACTIVATED;
        }
    };

public:
    go_art_silverhand() : GameObjectScript("go_art_silverhand") {}

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (!SilverHandAcquisition::CanTake(player, go) || go->getLootState() == GO_JUST_DEACTIVATED)
            return true;
        if (player->GetItemByEntry(128823))
        {
            go->SetLootState(GO_JUST_DEACTIVATED, player);
            return true;
        }
        return false;
    }
    GameObjectAI* GetAI(GameObject* go) const override { return new AI(go); }

    void OnLootStateChanged(GameObject* go, uint32 state, Unit* target) override
    {
        Player* player = target ? target->ToPlayer() : nullptr;
        if (!go || state != GO_JUST_DEACTIVATED || go->getLootState() != GO_JUST_DEACTIVATED ||
            !SilverHandAcquisition::CanTake(player, go))
            return;
        Item* weapon = player->GetItemByEntry(128823);
        if (!weapon || (player->HasSceneStatus(1267, SCENE_LAUNCH) && !player->HasSceneStatus(1267, SCENE_COMPLETE) &&
            player->HasAura(211838)))
            return;
        Scenario* scenario = sScenarioMgr->GetScenario(go->GetInstanceId());
        if (!scenario)
            return;
        if (scenario->IsCompleted(false) && player->HasSceneStatus(1267, SCENE_COMPLETE) &&
            ArtifactAcquisitionInventory::Ready(player, 128823))
            return;
        SpellCastResult result = player->CastSpell(player, 211838, true);
        if (result != SPELL_CAST_OK)
        {
            TC_LOG_WARN("scripts", "Silver Hand pickup: scene 211838 failed with result %u for player %u; retain existing item and reopen object", uint32(result), player->GetGUIDLow());
            go->SetLootState(GO_READY);
            return;
        }
        if (Creature* trigger = go->FindNearestCreature(106781, 10.0f))
            trigger->DespawnOrUnsummon(1000);
        uint32 instanceId = go->GetInstanceId();
        player->AddDelayedEvent(12000, [player, instanceId]() -> void
        {
            if (SilverHandAcquisition::CanReturn(player, instanceId))
            {
                SpellCastResult result = player->CastSpell(player, 211862);
                if (result != SPELL_CAST_OK)
                    TC_LOG_WARN("scripts", "Silver Hand pickup: return scene 211862 failed with result %u for player %u; no arrival credit granted", uint32(result), player->GetGUIDLow());
            }
        });
    }
};

namespace SilverHandCollapse
{
    bool Complete(Player* player, SpellScene const* scene, std::string const& trigger)
    {
        if (!scene || scene->MiscValue != 1268 || scene->SceneScriptPackageID != 1619)
            return false;
        if (trigger != "complete" || !player || !player->HasSceneStatus(1268, SCENE_COMPLETE) ||
            !player->HasSceneStatus(1267, SCENE_COMPLETE) || !player->HasAura(211862) ||
            !player->IsInWorld() || !player->CanContact() || !player->IsAlive() || player->IsBeingTeleported() ||
            player->getClass() != CLASS_PALADIN || !player->GetMap() || player->GetMapId() != 1539 ||
            player->GetQuestRewardStatus(42120) ||
            (player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE && player->GetQuestStatus(42120) != QUEST_STATUS_COMPLETE))
            return true;
        Scenario* scenario = sScenarioMgr->GetScenario(player->GetInstanceId());
        if (!scenario || scenario->GetScenarioId() != 1092 || !scenario->IsCompleted(false))
            return true;
        Item* weapon = player->GetItemByEntry(128823);
        if (!weapon || !ArtifactAcquisitionInventory::Ready(player, 128823))
            return true;
        SpellTargetPosition const* destination = sSpellMgr->GetSpellTargetPosition(211867);
        if (!destination || destination->target_mapId != 1539)
        {
            TC_LOG_WARN("scripts", "Silver Hand collapse: missing or foreign-map 211867 destination for player %u; exit not cast", player->GetGUIDLow());
            return true;
        }
        SpellCastResult result = player->CastSpell(player, 211867, true);
        if (result != SPELL_CAST_OK)
            TC_LOG_WARN("scripts", "Silver Hand collapse: native exit 211867 failed with result %u for player %u; no Dalaran arrival credit granted", uint32(result), player->GetGUIDLow());
        return true;
    }
}

class scene_silver_hand_collapse : public SceneTriggerScript
{
public:
    scene_silver_hand_collapse() : SceneTriggerScript("scene_silver_hand_collapse") { }
    bool OnTrigger(Player* player, SpellScene const* scene, std::string trigger) override
    {
        return SilverHandCollapse::Complete(player, scene, trigger);
    }
};

namespace SilverHandReturn
{
    constexpr uint32 QuestId = 42120;
    constexpr uint32 CampBird = 106421;
    constexpr uint32 RidingBird = 106833;
    constexpr uint32 SummonRide = 211980;
    constexpr uint32 ReturnToDalaran = 210360;
    constexpr uint32 AcrossLake = 1;
    constexpr uint32 BackToCamp = 2;

    // Positions converted from the Legion camp and lake coordinates shown on the zone map.
    Position const Camp{2108.33f, 2443.18f, 119.28f, 4.93f};
    Position const Lake{2129.41f, 2355.52f, 139.28f};

    bool CanReturn(Player* player)
    {
        if (!player || !player->IsInWorld() || player->IsPreDelete() || !player->CanContact() || !player->IsAlive() ||
            player->IsBeingTeleported() || player->getClass() != CLASS_PALADIN || player->GetMapId() != 1539 ||
            player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || player->GetQuestRewardStatus(QuestId) ||
            !player->GetQuestObjectiveData(QuestId, 106357) || !ArtifactAcquisitionInventory::Ready(player, 128823))
            return false;

        Scenario* scenario = sScenarioMgr->GetScenario(player->GetInstanceId());
        return scenario && scenario->GetScenarioId() == 1092 && scenario->IsCompleted(false);
    }

    void UpdateCampBird(Player* player, ObjectGuid& guid)
    {
        if (!guid.IsEmpty() || !CanReturn(player) || !player->IsInDist(&Camp, 65.0f))
            return;

        Position position = Camp;
        float height = player->GetMap()->GetHeight(player->GetPhases(), position.GetPositionX(), position.GetPositionY(),
            position.GetPositionZ() + 4.0f, true, 12.0f);
        if (height <= INVALID_HEIGHT || std::abs(height - Camp.GetPositionZ()) > 8.0f)
        {
            SpellTargetPosition const* exit = sSpellMgr->GetSpellTargetPosition(211867);
            if (!exit || exit->target_mapId != 1539)
                return;
            position.Relocate(exit->target_X, exit->target_Y, exit->target_Z, Camp.GetOrientation());
        }
        else
            position.m_positionZ = height;

        if (TempSummon* bird = player->SummonCreature(CampBird, position, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, player->GetGUID()))
        {
            player->BindQuestObject(QuestId, bird);
            guid = bird->GetGUID();
        }
    }
}

class condition_silver_hand_board_hippogryph : public ConditionScript
{
public:
    condition_silver_hand_board_hippogryph() : ConditionScript("condition_silver_hand_board_hippogryph") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        using namespace SilverHandReturn;
        Player* player = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr;
        Creature* bird = source.mConditionTargets[1] ? source.mConditionTargets[1]->ToCreature() : nullptr;
        TempSummon* summon = bird ? bird->ToTempSummon() : nullptr;
        if (!CanReturn(player) || player->GetVehicle() || !summon || summon->GetEntry() != CampBird ||
            summon->GetSummonerGUID() != player->GetGUID() || !summon->IsAlive() || summon->IsDespawn() ||
            !player->InSamePhase(summon) || !player->IsWithinDistInMap(summon, INTERACTION_DISTANCE) ||
            !player->IsWithinLOSInMap(summon) || !player->canSeeOrDetect(summon))
            return false;

        for (ObjectGuid const& guid : *player->GetSummonList(RidingBird))
            if (Creature* ride = player->GetMap()->GetCreature(guid); ride && !ride->IsDespawn())
                return false;
        return true;
    }
};

struct npc_silver_hand_hippogryph : public ScriptedAI
{
    explicit npc_silver_hand_hippogryph(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        using namespace SilverHandReturn;
        Player* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!CanReturn(player) || player->GetVehicle() || !me->GetVehicleKit() ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonRide || !player->IsInDist(&Camp, 65.0f))
        {
            me->DespawnOrUnsummon(1);
            return;
        }

        _rider = player->GetGUID();
        _origin = me->GetPosition();
        player->BindQuestObject(QuestId, me);
        if (SpellCastResult result = player->CastSpell(me, 52391, true); result != SPELL_CAST_OK)
        {
            TC_LOG_WARN("scripts", "Silver Hand hippogryph: boarding spell 52391 failed with result %u", uint32(result));
            me->DespawnOrUnsummon(1);
        }
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        using namespace SilverHandReturn;
        if (seat != 0 || !passenger || passenger->GetGUID() != _rider)
            return;
        if (!apply)
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        if (_departed || !CanReturn(passenger->ToPlayer()))
            return;

        _departed = true;
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->GetMotionMaster()->MoveSmoothFlyPath(AcrossLake, Lake, 17.0f);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        using namespace SilverHandReturn;
        if (type != EFFECT_MOTION_TYPE)
            return;
        if (point == BackToCamp && me->IsInDist(&_origin, 2.0f))
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        if (point != AcrossLake || !_departed || _arrivalAttempted || !me->IsInDist(&Lake, 2.0f))
            return;

        Unit* passenger = me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(0) : nullptr;
        if (!passenger || passenger->GetGUID() != _rider || passenger->GetVehicleBase() != me || !CanReturn(passenger->ToPlayer()))
            return;

        _arrivalAttempted = true;
        if (SpellCastResult result = passenger->CastSpell(passenger, ReturnToDalaran, true); result != SPELL_CAST_OK)
        {
            TC_LOG_WARN("scripts", "Silver Hand hippogryph: Dalaran spell 210360 failed with result %u", uint32(result));
            me->GetMotionMaster()->MoveSmoothFlyPath(BackToCamp, _origin, 17.0f);
        }
        else
            me->DespawnOrUnsummon(500);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!_departed)
        {
            if (_boardingTimeout <= diff)
                me->DespawnOrUnsummon(1);
            else
                _boardingTimeout -= diff;
        }
    }

private:
    Position _origin;
    ObjectGuid _rider;
    uint32 _boardingTimeout = 5000;
    bool _departed = false;
    bool _arrivalAttempted = false;
};

namespace SilverHandPresentation
{
    bool Complete(Player* player, SpellScene const* scene, std::string const& trigger)
    {
        if (!scene || scene->MiscValue != 1267 || scene->SceneScriptPackageID != 1618)
            return false;
        if (trigger != "complete" || !player || !player->HasSceneStatus(1267, SCENE_COMPLETE) ||
            !player->IsInWorld() || !player->CanContact() || !player->IsAlive() || player->IsBeingTeleported() ||
            player->getClass() != CLASS_PALADIN || player->GetMapId() != 1539 || player->GetQuestRewardStatus(42120) ||
            (player->GetQuestStatus(42120) != QUEST_STATUS_INCOMPLETE && player->GetQuestStatus(42120) != QUEST_STATUS_COMPLETE))
            return true;
        Scenario* scenario = sScenarioMgr->GetScenario(player->GetInstanceId());
        if (!scenario || scenario->GetScenarioId() != 1092 || scenario->GetCurrentStep() < 10 || scenario->GetCurrentStep() > 11)
            return true;
        Item* weapon = player->GetItemByEntry(128823);
        if (!weapon)
            return true;
        if (!ArtifactAcquisitionInventory::Ready(player, 128823))
        {
            uint16 destination;
            InventoryResult result = player->CanEquipItem(NULL_SLOT, destination, weapon, true);
            if (result != EQUIP_ERR_OK)
            {
                player->SendEquipError(result, weapon);
                return true;
            }
            if (destination != weapon->GetPos())
                player->SwapItem(weapon->GetPos(), destination);
            if (!ArtifactAcquisitionInventory::Ready(player, 128823))
            {
                TC_LOG_WARN("scripts", "Silver Hand pickup: native swap did not equip existing 128823 for player %u; presentation credit retained", player->GetGUIDLow());
                return true;
            }
        }
        SpellCastResult result = player->CastSpell(player, 211842, true);
        if (result != SPELL_CAST_OK)
            TC_LOG_WARN("scripts", "Silver Hand pickup: native 211842 failed with result %u for player %u; existing equipped item retained", uint32(result), player->GetGUIDLow());
        return true;
    }
}

class scene_silver_hand_pickup : public SceneTriggerScript
{
public:
    scene_silver_hand_pickup() : SceneTriggerScript("scene_silver_hand_pickup") { }
    bool OnTrigger(Player* player, SpellScene const* scene, std::string trigger) override
    {
        return SilverHandPresentation::Complete(player, scene, trigger);
    }
};

void AddSC_SilverHand()
{
    new eventobject_silver_hand_camp();
    new npc_travar_first();
    new npc_travar_second();
    new npc_travar_third();
    new npc_horrific_aberration();
    new npc_efrin_and_duval();
    new npc_silverhand_events();
    new npc_travar_last();
    new go_art_silverhand();
    new scene_silver_hand_pickup();
    new scene_silver_hand_collapse();
    new condition_silver_hand_board_hippogryph();
    RegisterCreatureAI(npc_silver_hand_hippogryph);
};
