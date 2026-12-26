/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2006-2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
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
#include "ElementalPowerExtraction.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ProtectorateDemolition.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "SmartAI.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

/*######
## npc_manaforge_control_console
######*/

enum eManaforgeConsoleData
{
    EMOTE_START                 = 0,
    EMOTE_60                    = 1,
    EMOTE_30                    = 2,
    EMOTE_10                    = 3,
    EMOTE_COMPLETE              = 4,
    EMOTE_ABORT                 = 5,

    ENTRY_BNAAR_C_CONSOLE       = 20209,
    ENTRY_CORUU_C_CONSOLE       = 20417,
    ENTRY_DURO_C_CONSOLE        = 20418,
    ENTRY_ARA_C_CONSOLE         = 20440,

    ENTRY_SUNFURY_TECH          = 20218,
    ENTRY_SUNFURY_PROT          = 20436,

    ENTRY_ARA_TECH              = 20438,
    ENTRY_ARA_ENGI              = 20439,
    ENTRY_ARA_GORKLONN          = 20460,

    ENTRY_REPAIR_TARGET         = 20226,
    GO_MANAFORGE_SMOKE          = 184954,
    SPELL_DISABLE_VISUAL        = 35031,
    SPELL_INTERRUPT_SHUTDOWN    = 35016,
    SPELL_INTERRUPT_ARA         = 35176
};

class ManaforgeTechnicianAI : public ScriptedAI
{
public:
    ManaforgeTechnicianAI(Creature* creature, ObjectGuid repairTarget, uint32 spell, Position const& destination)
        : ScriptedAI(creature), _repairTarget(repairTarget), _spell(spell), _destination(destination) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_DEFENSIVE);
        me->GetMotionMaster()->MovePoint(1, _destination);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (!_stopped && type == POINT_MOTION_TYPE && id == 1)
            _repairDelay = _spell == SPELL_INTERRUPT_ARA ? 1 : 1000;
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType) override
    {
        if (damage)
            StopRepair();
    }

    void EnterCombat(Unit*) override { StopRepair(); }

    void UpdateAI(uint32 diff) override
    {
        if (!_stopped && _repairDelay)
        {
            if (_repairDelay > diff)
                _repairDelay -= diff;
            else if (me->GetExactDist(_destination) >= 3.0f && _arrivalGrace > diff)
                _arrivalGrace -= diff;
            else
            {
                _repairDelay = 0;
                if (me->GetExactDist(_destination) >= 3.0f)
                    return;
                if (Creature* target = me->GetMap()->GetCreature(_repairTarget))
                    if (SpellCastResult const result = me->CastSpell(target, _spell, false); result != SPELL_CAST_OK)
                        TC_LOG_DEBUG("scripts.ai", "Manaforge technician %u could not start repair %u at spawn %u (cast result %u)",
                            me->GetEntry(), _spell, target->GetDBTableGUIDLow(), uint32(result));
            }
        }
        ScriptedAI::UpdateAI(diff);
    }

    bool IsRepairing(Creature const& target, uint32 spell) const
    {
        return !_stopped && !me->isInCombat() && _repairTarget == target.GetGUID() && _spell == spell;
    }

private:
    void StopRepair()
    {
        if (_stopped)
            return;

        _stopped = true;
        me->SetReactState(REACT_AGGRESSIVE);
        me->InterruptNonMeleeSpells(false);
        if (Creature* target = me->GetMap()->GetCreature(_repairTarget))
            target->RemoveAurasDueToSpell(_spell, me->GetGUID());
    }

    ObjectGuid _repairTarget;
    uint32 _spell;
    Position _destination;
    uint32 _repairDelay = 0;
    uint32 _arrivalGrace = 2000;
    bool _stopped = false;
};

class npc_manaforge_control_console : public CreatureScript
{
public:
    npc_manaforge_control_console() : CreatureScript("npc_manaforge_control_console") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_manaforge_control_consoleAI (creature);
    }

    struct npc_manaforge_control_consoleAI : public ScriptedAI
    {
        npc_manaforge_control_consoleAI(Creature* creature) : ScriptedAI(creature), _waveActors(me) {}

        uint32 Event_Timer;
        uint32 Wave_Timer;
        uint32 Phase;
        bool Wave;
        ObjectGuid someplayer;
        ObjectGuid goConsole;
        Creature* add;

        bool Begin(Player& player, GameObject& console, uint32 quest)
        {
            Creature* target = FindRepairTarget();
            if (!target)
            {
                TC_LOG_ERROR("scripts.ai", "Manaforge controller %u could not find its placed repair target", me->GetEntry());
                return false;
            }

            someplayer = player.GetGUID();
            goConsole = console.GetGUID();
            _quest = quest;
            _attempt = player.GetQuestCancellationReceipt(quest);
            _repairTarget = target->GetGUID();
            me->SetReactState(REACT_PASSIVE);
            return true;
        }

        void Reset() override
        {
            if (_attempt && !_finished)
            {
                Finish(true);
                return;
            }
            Event_Timer = 3000;
            Wave_Timer = 0;
            Phase = 1;
            Wave = false;
            someplayer.Clear();
            goConsole.Clear();
            add = NULL;
        }

        void EnterCombat(Unit* /*who*/) override {}

        void JustSummoned(Creature* summon) override { _waveActors.Summon(summon); }
        void SummonedCreatureDespawn(Creature* summon) override { _waveActors.Despawn(summon); }

        void UpdateLifecycle(uint32) override
        {
            if (!_attempt || _finished)
                return;
            if (_repairFinished)
                FailShutdown();
            else if (!CurrentOwner() || !GameObject::GetGameObject(*me, goConsole))
                Finish(true);
        }

        void RepairFinished(Creature const& target)
        {
            if (!_finished && me->IsAlive() && target.GetGUID() == _repairTarget && CurrentOwner())
                _repairFinished = true;
        }

        void JustDied(Unit*) override { FailShutdown(); }

        void FailShutdown()
        {
            if (_finished || !_attempt)
                return;
            Talk(EMOTE_ABORT);
            if (Player* player = CurrentOwner())
                player->FailQuest(_quest);
            Finish(true);
        }

        Creature* FindRepairTarget() const
        {
            uint32 spawn;
            switch (me->GetEntry())
            {
                case ENTRY_BNAAR_C_CONSOLE: spawn = 25552; break;
                case ENTRY_CORUU_C_CONSOLE: spawn = 25553; break;
                case ENTRY_DURO_C_CONSOLE: spawn = 25554; break;
                case ENTRY_ARA_C_CONSOLE: spawn = 25555; break;
                default: return nullptr;
            }
            std::list<Creature*> targets;
            me->GetCreatureListWithEntryInGrid(targets, ENTRY_REPAIR_TARGET, 50.0f);
            for (Creature* target : targets)
                if (target->GetDBTableGUIDLow() == spawn && target->IsAlive())
                    return target;
            return nullptr;
        }

        void PublishShutdown()
        {
            std::list<Creature*> targets;
            me->GetCreatureListWithEntryInGrid(targets, ENTRY_REPAIR_TARGET, 50.0f);
            for (Creature* target : targets)
                if (target->GetGUID() == _repairTarget || (me->GetEntry() == ENTRY_ARA_C_CONSOLE && target->GetDBTableGUIDLow() == 25556))
                {
                    target->CastSpell(target, SPELL_DISABLE_VISUAL, true);
                    Position const position = target->GetPosition();
                    target->SummonGameObject(GO_MANAFORGE_SMOKE, position, position.GetOrientation(), 0, 0, 0, 1, 60);
                }
        }

        void SpawnTechnician(Position const& start, Position const& repair)
        {
            bool const ara = me->GetEntry() == ENTRY_ARA_C_CONSOLE;
            Creature* technician = me->SummonCreature(ara ? ENTRY_ARA_TECH : ENTRY_SUNFURY_TECH, start,
                TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 120000);
            if (!technician)
                return;

            auto ai = std::make_unique<ManaforgeTechnicianAI>(technician, _repairTarget,
                ara ? SPELL_INTERRUPT_ARA : SPELL_INTERRUPT_SHUTDOWN, repair);
            if (technician->AIM_Initialize(ai.get()))
                ai.release();
        }

        Player* CurrentOwner() const
        {
            if (!_attempt || _attempt->load())
                return nullptr;
            Player* player = Unit::GetPlayer(*me, someplayer);
            return player && player->IsAlive() && player->IsWithinDistInMap(me, 100.0f) &&
                player->GetQuestStatus(_quest) == QUEST_STATUS_INCOMPLETE &&
                player->GetQuestCancellationReceipt(_quest) == _attempt ? player : nullptr;
        }

        void Finish(bool aborted)
        {
            _finished = true;
            Wave = false;
            if (GameObject* go = GameObject::GetGameObject(*me, goConsole))
                go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
            if (aborted)
            {
                _waveActors.DespawnAll();
                if (me->IsAlive())
                    me->DespawnOrUnsummon();
            }
        }

        void SpawnWave()
        {
            switch (me->GetEntry())
            {
                case ENTRY_BNAAR_C_CONSOLE:
                    if (urand(0, 1))
                    {
                        SpawnTechnician({2933.68f, 4162.55f, 164.00f, 1.60f}, {2918.929f, 4180.714f, 161.867f});
                    }
                    else
                    {
                        SpawnTechnician({2927.36f, 4212.97f, 164.00f, 4.94f}, {2911.798f, 4196.944f, 161.883f});
                    }
                    Wave_Timer = 30000;
                    break;
                case ENTRY_CORUU_C_CONSOLE:
                    SpawnTechnician({2445.21f, 2765.26f, 134.49f, 3.93f}, {2424.119f, 2765.203f, 132.368f});
                    SpawnTechnician({2429.86f, 2731.85f, 134.53f, 1.31f}, {2417.708f, 2748.968f, 132.416f});
                    Wave_Timer = 20000;
                    break;
                case ENTRY_DURO_C_CONSOLE:
                    SpawnTechnician({2986.80f, 2205.36f, 165.37f, 3.74f}, {2986.231f, 2184.670f, 163.204f});
                    SpawnTechnician({2952.91f, 2191.20f, 165.32f, 0.22f}, {2969.342f, 2175.692f, 163.198f});
                    Wave_Timer = 15000;
                    break;
                case ENTRY_ARA_C_CONSOLE:
                {
                    // The western waypoint is slightly beyond the native 20-yard channel range.
                    Position const westRepair{4005.20f, 4030.86f, 192.62f};
                    if (urand(0, 1))
                    {
                        SpawnTechnician({4035.11f, 4038.97f, 194.27f, 2.57f}, {4024.727f, 4027.473f, 192.560f});
                        SpawnTechnician({4033.66f, 4036.79f, 194.28f, 2.57f}, {4024.727f, 4027.473f, 192.560f});
                        SpawnTechnician({4037.13f, 4037.30f, 194.23f, 2.57f}, {4024.727f, 4027.473f, 192.560f});
                    }
                    else
                    {
                        SpawnTechnician({3999.59f, 4049.30f, 194.22f, 0.05f}, westRepair);
                        SpawnTechnician({3999.72f, 4046.75f, 194.22f, 0.05f}, westRepair);
                        SpawnTechnician({3996.81f, 4048.26f, 194.22f, 0.05f}, westRepair);
                    }
                    Wave_Timer = 15000;
                    break;
                }
            }
        }
        void SpawnFinalWave()
        {
            switch (me->GetEntry())
            {
                case ENTRY_BNAAR_C_CONSOLE:
                    SpawnTechnician({2946.52f, 4201.42f, 163.47f, 3.54f}, {2911.798f, 4196.944f, 161.883f});
                    break;
                case ENTRY_CORUU_C_CONSOLE:
                    SpawnTechnician({2453.88f, 2737.85f, 133.27f, 2.59f}, {2417.708f, 2748.968f, 132.416f});
                    SpawnTechnician({2441.62f, 2735.32f, 134.49f, 1.97f}, {2417.708f, 2748.968f, 132.416f});
                    SpawnTechnician({2450.73f, 2754.50f, 134.49f, 3.29f}, {2417.708f, 2748.968f, 132.416f});
                    break;
                case ENTRY_DURO_C_CONSOLE:
                    SpawnTechnician({2956.18f, 2202.85f, 165.32f, 5.45f}, {2969.342f, 2175.692f, 163.198f});
                    SpawnTechnician({2975.30f, 2211.50f, 165.32f, 4.55f}, {2986.231f, 2184.670f, 163.204f});
                    add = me->SummonCreature(ENTRY_SUNFURY_PROT, 2965.02f, 2217.45f, 164.16f, 4.96f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 120000);
                    if (add) add->GetMotionMaster()->MovePoint(0, 2972.27f, 2193.22f, 164.48f);
                    break;
                case ENTRY_ARA_C_CONSOLE:
                    add = me->SummonCreature(ENTRY_ARA_ENGI, 3994.51f, 4020.46f, 192.18f, 0.91f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 120000);
                    if (add) add->GetMotionMaster()->MovePoint(0, 4008.35f, 4035.04f, 192.70f);
                    add = me->SummonCreature(ENTRY_ARA_GORKLONN, 4021.56f, 4059.35f, 193.59f, 4.44f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 120000);
                    if (add) add->GetMotionMaster()->MovePoint(0, 4016.62f, 4039.89f, 193.46f);
                    break;
            }
        }

        void UpdateAI(uint32 diff)
        {
            if (!_attempt || _finished)
                return;
            if (Event_Timer <= diff)
            {
                switch (Phase)
                {
                    case 1:
                        if (someplayer)
                        {
                            if (auto p = Unit::GetPlayer(*me, someplayer))
                                Talk(EMOTE_START, p->GetGUID());
                        }
                        Event_Timer = 60000;
                        Wave = true;
                        ++Phase;
                        break;
                    case 2:
                        Talk(EMOTE_60);
                        Event_Timer = 30000;
                        ++Phase;
                        break;
                    case 3:
                        Talk(EMOTE_30);
                        Event_Timer = 20000;
                        SpawnFinalWave();
                        ++Phase;
                        break;
                    case 4:
                        Talk(EMOTE_10);
                        Event_Timer = 10000;
                        Wave = false;
                        ++Phase;
                        break;
                    case 5:
                        Talk(EMOTE_COMPLETE);
                        if (Player* player = CurrentOwner())
                        {
                            player->KilledMonsterCredit(me->GetEntry(), me->GetGUID());
                            PublishShutdown();
                        }
                        Finish(false);
                        break;
                }
            }
            else
                Event_Timer -= diff;

            if (Wave)
            {
                if (Wave_Timer <= diff)
                {
                    SpawnWave();
                }
                else
                    Wave_Timer -= diff;
            }
        }

    private:
        SummonList _waveActors;
        std::shared_ptr<QuestCancellationReceipt const> _attempt;
        ObjectGuid _repairTarget;
        uint32 _quest = 0;
        bool _finished = false;
        bool _repairFinished = false;
    };
};

class spell_manaforge_interrupt_shutdown : public SpellScriptLoader
{
public:
    spell_manaforge_interrupt_shutdown() : SpellScriptLoader("spell_manaforge_interrupt_shutdown") { }

    class RepairAura : public AuraScript
    {
        PrepareAuraScript(RepairAura);

        void CompleteRepair(AuraEffect const*, AuraEffectHandleModes)
        {
            if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
                return;

            auto* target = GetTarget()->ToCreature();
            Unit* caster = GetCaster();
            auto* technician = caster ? caster->ToTempSummon() : nullptr;
            if (!target || !technician || !technician->IsAlive())
                return;

            auto* repair = CAST_AI(ManaforgeTechnicianAI, technician->AI());
            Unit* summoner = technician->GetSummoner();
            Creature* controller = summoner ? summoner->ToCreature() : nullptr;
            if (!repair || !repair->IsRepairing(*target, GetId()) || !controller)
                return;

            if (auto* shutdown = CAST_AI(npc_manaforge_control_console::npc_manaforge_control_consoleAI, controller->AI()))
                shutdown->RepairFinished(*target);
        }

        void Register() override
        {
            AfterEffectRemove += AuraEffectRemoveFn(RepairAura::CompleteRepair, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
                AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const override { return new RepairAura(); }
};

/*######
## go_manaforge_control_console
######*/

class go_manaforge_control_console : public GameObjectScript
{
public:
    go_manaforge_control_console() : GameObjectScript("go_manaforge_control_console") {}

    struct ConsoleAI : GameObjectAI
    {
        explicit ConsoleAI(GameObject* object) : GameObjectAI(object) { }

        bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
        {
            if (!player || !player->IsAlive() || player->IsSpectator() || !go->isSpawned() || go->GetMapId() != 530 ||
                go->GetGoType() != GAMEOBJECT_TYPE_QUESTGIVER || menuId != go->GetGOInfo()->questgiver.gossipID || option != 0 ||
                !go->InSamePhase(player) || !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !player->IsWithinLOSInMap(go) ||
                go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE))
                return false;

            auto const& menu = player->PlayerTalkClass->GetGossipMenu();
            if (menu.GetMenuId() != menuId || !menu.GetItem(option))
                return false;

            for (Route const& route : Routes)
                if (go->GetEntry() == route.Entry && go->GetDBTableGUIDLow() == route.Spawn && player->HasItemCount(route.Crystal))
                    for (uint32 quest : route.Quests)
                        if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                            return Begin(*player, route, quest);
            return false;
        }

        void UpdateAI(uint32) override
        {
            if (!_controller)
                return;
            Creature const* controller = go->GetMap()->GetCreature(_controller);
            if (!controller || controller->IsDespawn() || !controller->IsAlive())
            {
                _controller.Clear();
                go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
            }
        }

    private:
        struct Route
        {
            uint32 Entry, Spawn, Controller, Crystal;
            uint32 Quests[2];
            Position Destination;
        };

        static inline Route const Routes[] =
        {
            {183770, 9991, ENTRY_BNAAR_C_CONSOLE, 29366, {10299, 10329}, {2918.95f, 4189.98f, 161.88f, 0.34f}},
            {183956, 10190, ENTRY_CORUU_C_CONSOLE, 29396, {10321, 10330}, {2426.77f, 2750.38f, 133.24f, 2.14f}},
            {184311, 10440, ENTRY_DURO_C_CONSOLE, 29397, {10322, 10338}, {2976.48f, 2183.29f, 163.20f, 1.85f}},
            {184312, 10441, ENTRY_ARA_C_CONSOLE, 29411, {10323, 10365}, {4013.71f, 4028.76f, 192.10f, 1.25f}}
        };

        bool Begin(Player& player, Route const& route, uint32 quest)
        {
            Creature* controller = player.SummonCreature(route.Controller, route.Destination, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 125000);
            auto* ai = controller ? dynamic_cast<npc_manaforge_control_console::npc_manaforge_control_consoleAI*>(controller->AI()) : nullptr;
            if (!ai)
            {
                if (controller)
                    controller->DespawnOrUnsummon();
                TC_LOG_ERROR("scripts.ai", "Manaforge console %u could not start controller %u", route.Entry, route.Controller);
                return false;
            }

            if (!ai->Begin(player, *go, quest))
            {
                controller->DespawnOrUnsummon();
                return false;
            }
            _controller = controller->GetGUID();
            go->SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
            player.PlayerTalkClass->ClearMenus();
            player.PlayerTalkClass->SendCloseGossip();
            return true;
        }

        ObjectGuid _controller;
    };

    GameObjectAI* GetAI(GameObject* object) const override { return new ConsoleAI(object); }
};

/*######
## npc_commander_dawnforge
######*/

// The Speech of Dawnforge, Ardonis & Pathaleon
enum eCommanderDawnforgeData
{
    SAY_COMMANDER_DAWNFORGE_1       = 0,
    SAY_ARCANIST_ARDONIS_1          = 0,
    SAY_COMMANDER_DAWNFORGE_2       = 1,
    SAY_PATHALEON_CULATOR_IMAGE_1   = 0,
    SAY_COMMANDER_DAWNFORGE_3       = 2,
    SAY_PATHALEON_CULATOR_IMAGE_2   = 1,
    SAY_PATHALEON_CULATOR_IMAGE_2_1 = 2,
    SAY_PATHALEON_CULATOR_IMAGE_2_2 = 3,
    SAY_COMMANDER_DAWNFORGE_4       = 3,
    SAY_ARCANIST_ARDONIS_2          = 1,
    SAY_COMMANDER_DAWNFORGE_5       = 4,

    QUEST_INFO_GATHERING            = 10198,
    SPELL_SUNFURY_DISGUISE          = 34603,
};

// Entries of Arcanist Ardonis, Commander Dawnforge, Pathaleon the Curators Image
const uint32 CreatureEntry[3] =
{
    19830,                                                // Ardonis
    19831,                                                // Dawnforge
    21504                                                 // Pathaleon
};

class npc_commander_dawnforge : public CreatureScript
{
public:
    npc_commander_dawnforge() : CreatureScript("npc_commander_dawnforge") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_commander_dawnforgeAI(creature);
    }

    struct npc_commander_dawnforgeAI : public ScriptedAI
    {
        npc_commander_dawnforgeAI(Creature* creature) : ScriptedAI(creature) { Reset(); }

        ObjectGuid PlayerGUID;
        ObjectGuid ardonisGUID;
        ObjectGuid pathaleonGUID;

        uint32 Phase;
        uint32 PhaseSubphase;
        uint32 Phase_Timer;
        bool isEvent;

        float angle_dawnforge;
        float angle_ardonis;

        void Reset() override
        {
            PlayerGUID.Clear();
            ardonisGUID.Clear();
            pathaleonGUID.Clear();

            Phase = 1;
            PhaseSubphase = 0;
            Phase_Timer = 4000;
            isEvent = false;
        }

        void EnterCombat(Unit* /*who*/) override {}

        void JustSummoned(Creature* summoned) override
        {
            pathaleonGUID = summoned->GetGUID();
        }

        // Emote Ardonis and Pathaleon
        void Turn_to_Pathaleons_Image()
        {
            Creature* ardonis = Unit::GetCreature(*me, ardonisGUID);
            Creature* pathaleon = Unit::GetCreature(*me, pathaleonGUID);
            Player* player = Unit::GetPlayer(*me, PlayerGUID);

            if (!ardonis || !pathaleon || !player)
                return;

            //Calculate the angle to Pathaleon
            angle_dawnforge = me->GetAngle(pathaleon->GetPositionX(), pathaleon->GetPositionY());
            angle_ardonis = ardonis->GetAngle(pathaleon->GetPositionX(), pathaleon->GetPositionY());

            //Turn Dawnforge and update
            me->SetOrientation(angle_dawnforge);
            me->SendUpdateToPlayer(player);
            //Turn Ardonis and update
            ardonis->SetOrientation(angle_ardonis);
            ardonis->SendUpdateToPlayer(player);

            //Set them to kneel
            me->SetStandState(UNIT_STAND_STATE_KNEEL);
            ardonis->SetStandState(UNIT_STAND_STATE_KNEEL);
        }

        //Set them back to each other
        void Turn_to_eachother()
        {
            if (Unit* ardonis = Unit::GetUnit(*me, ardonisGUID))
            {
                Player* player = Unit::GetPlayer(*me, PlayerGUID);

                if (!player)
                    return;

                angle_dawnforge = me->GetAngle(ardonis->GetPositionX(), ardonis->GetPositionY());
                angle_ardonis = ardonis->GetAngle(me->GetPositionX(), me->GetPositionY());

                //Turn Dawnforge and update
                me->SetOrientation(angle_dawnforge);
                me->SendUpdateToPlayer(player);
                //Turn Ardonis and update
                ardonis->SetOrientation(angle_ardonis);
                ardonis->SendUpdateToPlayer(player);

                //Set state
                me->SetStandState(UNIT_STAND_STATE_STAND);
                ardonis->SetStandState(UNIT_STAND_STATE_STAND);
            }
        }

        bool CanStartEvent(Player* player)
        {
            if (!isEvent)
            {
                Creature* ardonis = me->FindNearestCreature(CreatureEntry[0], 10.0f);
                if (!ardonis)
                    return false;

                ardonisGUID = ardonis->GetGUID();
                PlayerGUID = player->GetGUID();

                isEvent = true;

                Turn_to_eachother();
                return true;
            }

            TC_LOG_DEBUG("scripts", "npc_commander_dawnforge event already in progress, need to wait.");
            return false;
        }

        void UpdateAI(uint32 diff) override
        {
            //Is event even running?
            if (!isEvent)
                return;

            //Phase timing
            if (Phase_Timer >= diff)
            {
                Phase_Timer -= diff;
                return;
            }

            Creature* ardonis = Unit::GetCreature(*me, ardonisGUID);
            Creature* pathaleon = Unit::GetCreature(*me, pathaleonGUID);
            Player* player = Unit::GetPlayer(*me, PlayerGUID);

            if (!ardonis || !player)
            {
                Reset();
                return;
            }

            if (Phase > 4 && !pathaleon)
            {
                Reset();
                return;
            }

            //Phase 1 Dawnforge say
            switch (Phase)
            {
            case 1:
                Talk(SAY_COMMANDER_DAWNFORGE_1);
                ++Phase;
                Phase_Timer = 16000;
                break;
                //Phase 2 Ardonis say
            case 2:
                ardonis->AI()->Talk(SAY_ARCANIST_ARDONIS_1);
                ++Phase;
                Phase_Timer = 16000;
                break;
                //Phase 3 Dawnforge say
            case 3:
                Talk(SAY_COMMANDER_DAWNFORGE_2);
                ++Phase;
                Phase_Timer = 16000;
                break;
                //Phase 4 Pathaleon spawns up to phase 9
            case 4:
                //spawn pathaleon's image
                me->SummonCreature(CreatureEntry[2], 2325.851563f, 2799.534668f, 133.084229f, 6.038996f, TEMPSUMMON_TIMED_DESPAWN, 90000);
                ++Phase;
                Phase_Timer = 500;
                break;
                //Phase 5 Pathaleon say
            case 5:
                pathaleon->AI()->Talk(SAY_PATHALEON_CULATOR_IMAGE_1);
                ++Phase;
                Phase_Timer = 6000;
                break;
                //Phase 6
            case 6:
                switch (PhaseSubphase)
                {
                    //Subphase 1: Turn Dawnforge and Ardonis
                case 0:
                    Turn_to_Pathaleons_Image();
                    ++PhaseSubphase;
                    Phase_Timer = 8000;
                    break;
                    //Subphase 2 Dawnforge say
                case 1:
                    Talk(SAY_COMMANDER_DAWNFORGE_3);
                    PhaseSubphase = 0;
                    ++Phase;
                    Phase_Timer = 8000;
                    break;
                }
                break;
                //Phase 7 Pathaleons say 3 Sentence, every sentence need a subphase
            case 7:
                switch (PhaseSubphase)
                {
                    //Subphase 1
                case 0:
                    pathaleon->AI()->Talk(SAY_PATHALEON_CULATOR_IMAGE_2);
                    ++PhaseSubphase;
                    Phase_Timer = 12000;
                    break;
                    //Subphase 2
                case 1:
                    pathaleon->AI()->Talk(SAY_PATHALEON_CULATOR_IMAGE_2_1);
                    ++PhaseSubphase;
                    Phase_Timer = 16000;
                    break;
                    //Subphase 3
                case 2:
                    pathaleon->AI()->Talk(SAY_PATHALEON_CULATOR_IMAGE_2_2);
                    PhaseSubphase = 0;
                    ++Phase;
                    Phase_Timer = 10000;
                    break;
                }
                break;
                //Phase 8 Dawnforge & Ardonis say
            case 8:
                Talk(SAY_COMMANDER_DAWNFORGE_4);
                ardonis->AI()->Talk(SAY_ARCANIST_ARDONIS_2);
                ++Phase;
                Phase_Timer = 4000;
                break;
                //Phase 9 Pathaleons Despawn, Reset Dawnforge & Ardonis angle
            case 9:
                Turn_to_eachother();
                //hide pathaleon, unit will despawn shortly
                pathaleon->SetVisible(false);
                PhaseSubphase = 0;
                ++Phase;
                Phase_Timer = 3000;
                break;
                //Phase 10 Dawnforge say
            case 10:
                Talk(SAY_COMMANDER_DAWNFORGE_5);
                player->AreaExploredOrEventHappens(QUEST_INFO_GATHERING);
                Reset();
                break;
            }
         }
    };
};

class at_commander_dawnforge : public AreaTriggerScript
{
public:
    at_commander_dawnforge() : AreaTriggerScript("at_commander_dawnforge") {}

    bool OnTrigger(Player* player, const AreaTriggerEntry* /*at*/, bool /*enter*/) override
    {
        //if player lost aura or not have at all, we should not try start event.
        if (!player->HasAura(SPELL_SUNFURY_DISGUISE))
            return false;

        if (player->IsAlive() && player->GetQuestStatus(QUEST_INFO_GATHERING) == QUEST_STATUS_INCOMPLETE)
        {
            Creature* Dawnforge = player->FindNearestCreature(CreatureEntry[1], 30.0f);
            if (!Dawnforge)
                return false;

            if (CAST_AI(npc_commander_dawnforge::npc_commander_dawnforgeAI, Dawnforge->AI())->CanStartEvent(player))
                return true;
        }
        return false;
    }
};

/*######
## npc_professor_dabiri
######*/
enum eProfessorDabiriData
{
    SPELL_PHASE_DISTRUPTOR  = 35780,
    ITEM_PHASE_DISRUPTOR    = 29778,

    WHISPER_DABIRI          = 0,

    QUEST_DIMENSIUS         = 10439,
    QUEST_ON_NETHERY_WINGS  = 10438,
};

#define GOSSIP_ITEM "I need a new phase distruptor, Professor"

class npc_professor_dabiri : public CreatureScript
{
public:
    npc_professor_dabiri() : CreatureScript("npc_professor_dabiri") {}

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_DIMENSIUS)
            creature->AI()->Talk(WHISPER_DABIRI, player->GetGUID());

        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();

        if (sender == GOSSIP_SENDER_MAIN && action == GOSSIP_ACTION_INFO_DEF+1)
        {
            if (player->GetQuestStatus(QUEST_ON_NETHERY_WINGS) == QUEST_STATUS_INCOMPLETE && !player->HasItemCount(ITEM_PHASE_DISRUPTOR))
                creature->CastSpell(player, SPELL_PHASE_DISTRUPTOR, false);
            player->CLOSE_GOSSIP_MENU();
        }

        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (player->GetQuestStatus(QUEST_ON_NETHERY_WINGS) == QUEST_STATUS_INCOMPLETE && !player->HasItemCount(ITEM_PHASE_DISRUPTOR))
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_ITEM, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+1);

        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());

        return true;
    }
};

/*######
## mob_phase_hunter
######*/

enum ePhaseHunterData
{
    QUEST_RECHARGING_THE_BATTERIES  = 10190,

    NPC_PHASE_HUNTER_ENTRY          = 18879,
    NPC_DRAINED_PHASE_HUNTER_ENTRY  = 19595,

    EMOTE_WEAK                      = 0,

    // Spells
    SPELL_RECHARGING_BATTERY        = 34219,
    SPELL_PHASE_SLIP                = 36574,
    SPELL_MANA_BURN                 = 13321,
    SPELL_MATERIALIZE               = 34804,
    SPELL_DE_MATERIALIZE            = 34814,
};

class mob_phase_hunter : public CreatureScript
{
public:
    mob_phase_hunter() : CreatureScript("mob_phase_hunter") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_phase_hunterAI (creature);
    }

    struct mob_phase_hunterAI : public ScriptedAI
    {
        mob_phase_hunterAI(Creature* creature) : ScriptedAI(creature) {}

        bool Weak;
        bool Materialize;
        bool Drained;
        uint8 WeakPercent;

        Player* player;
        ObjectGuid PlayerGUID;

        uint32 ManaBurnTimer;

        void Reset() override
        {
            Weak = false;
            Materialize = false;
            Drained = false;
            WeakPercent = 25 + (rand() % 16); // 25-40

            PlayerGUID.Clear();

            ManaBurnTimer = 5000 + (rand() % 3 * 1000); // 5-8 sec cd

            if (me->GetEntry() == NPC_DRAINED_PHASE_HUNTER_ENTRY)
                me->UpdateEntry(NPC_PHASE_HUNTER_ENTRY);
        }

        void EnterCombat(Unit* who) override
        {
            if (Player* controllingPlayer = who->GetCharmerOrOwnerPlayerOrPlayerItself())
                PlayerGUID = controllingPlayer->GetGUID();
        }

        //void SpellHit(Unit* /*caster*/, const SpellInfo* /*spell*/)
        //{
        //    DoCast(me, SPELL_DE_MATERIALIZE);
        //}

        void UpdateAI(uint32 diff) override
        {
            if (!Materialize)
            {
                DoCast(SPELL_MATERIALIZE);
                Materialize = true;
            }

            if (me->HasAuraType(SPELL_AURA_MOD_DECREASE_SPEED) || me->HasUnitState(UNIT_STATE_ROOT)) // if the mob is rooted/slowed by spells eg.: Entangling Roots, Frost Nova, Hamstring, Crippling Poison, etc. => remove it
                DoCast(SPELL_PHASE_SLIP);

            if (!UpdateVictim())
                return;

            // some code to cast spell Mana Burn on random target which has mana
            if (ManaBurnTimer <= diff)
            {
                std::list<HostileReference*> AggroList = me->getThreatManager().getThreatList();
                std::list<Unit*> UnitsWithMana;

                for (std::list<HostileReference*>::const_iterator itr = AggroList.begin(); itr != AggroList.end(); ++itr)
                {
                    if (Unit* unit = Unit::GetUnit(*me, (*itr)->getUnitGuid()))
                    {
                        if (unit->GetCreateMana() > 0)
                            UnitsWithMana.push_back(unit);
                    }
                }
                if (!UnitsWithMana.empty())
                {
                    DoCast(Trinity::Containers::SelectRandomContainerElement(UnitsWithMana), SPELL_MANA_BURN);
                    ManaBurnTimer = 8000 + (rand() % 10 * 1000); // 8-18 sec cd
                }
                else
                    ManaBurnTimer = 3500;
            }
            else
                ManaBurnTimer -= diff;

            if (Player* player = Unit::GetPlayer(*me, PlayerGUID)) // start: support for quest 10190
            {
                if (!Weak && HealthBelowPct(WeakPercent)
                    && player->GetQuestStatus(QUEST_RECHARGING_THE_BATTERIES) == QUEST_STATUS_INCOMPLETE)
                {
                    Talk(EMOTE_WEAK);
                    Weak = true;
                }
                if (Weak && !Drained && me->HasAura(SPELL_RECHARGING_BATTERY))
                {
                    Drained = true;
                    int32 uHpPct = int32(me->GetHealthPct());

                    me->UpdateEntry(NPC_DRAINED_PHASE_HUNTER_ENTRY);

                    me->SetHealth(me->CountPctFromMaxHealth(uHpPct));
                    me->LowerPlayerDamageReq(me->GetMaxHealth() - me->GetHealth());
                    me->SetInCombatWith(player);
                }
            } // end: support for quest 10190

            DoMeleeAttackIfReady();
        }
    };
};

/*######
## npc_bessy
######*/
enum eBessyData
{
    Q_ALMABTRIEB    = 10337,
    N_THADELL       = 20464,
    SPAWN_FIRST     = 20512,
    SPAWN_SECOND    = 19881,
    SAY_THADELL_1   = 0,
    SAY_THADELL_2   = 1,
};

class npc_bessy : public CreatureScript
{
public:
    npc_bessy() : CreatureScript("npc_bessy") {}

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == Q_ALMABTRIEB)
        {
            creature->setFaction(113);
            creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            CAST_AI(npc_escortAI, (creature->AI()))->Start(true, false, player->GetGUID());
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_bessyAI(creature);
    }

    struct npc_bessyAI : public npc_escortAI
    {
        npc_bessyAI(Creature* creature) : npc_escortAI(creature) {}

        void JustDied(Unit* /*killer*/) override
        {
            if (Player* player = GetPlayerForEscort())
                player->FailQuest(Q_ALMABTRIEB);
        }

        void WaypointReached(uint32 waypointId) override
        {
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            switch (waypointId)
            {
                case 3: //first spawn
                    me->SummonCreature(SPAWN_FIRST, 2449.67f, 2183.11f, 96.85f, 6.20f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                    me->SummonCreature(SPAWN_FIRST, 2449.53f, 2184.43f, 96.36f, 6.27f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                    me->SummonCreature(SPAWN_FIRST, 2449.85f, 2186.34f, 97.57f, 6.08f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                    break;
                case 7:
                    me->SummonCreature(SPAWN_SECOND, 2309.64f, 2186.24f, 92.25f, 6.06f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                    me->SummonCreature(SPAWN_SECOND, 2309.25f, 2183.46f, 91.75f, 6.22f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                    break;
                case 12:
                    player->GroupEventHappens(Q_ALMABTRIEB, me);
                    if (me->FindNearestCreature(N_THADELL, 30))
                        Talk(SAY_THADELL_1);
                    break;
                case 13:
                    if (me->FindNearestCreature(N_THADELL, 30))
                        Talk(SAY_THADELL_2, player->GetGUID());
                    break;
            }
        }

        void JustSummoned(Creature* summoned) override
        {
            summoned->AI()->AttackStart(me);
        }

        void Reset() override
        {
            me->RestoreFaction();
        }
    };
};

/*######
## npc_maxx_a_million
######*/

enum
{
    QUEST_MARK_V_IS_ALIVE = 10191,
    GO_DRAENEI_MACHINE = 183771
};

class npc_maxx_a_million_escort : public CreatureScript
{
public:
    npc_maxx_a_million_escort() : CreatureScript("npc_maxx_a_million_escort") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_maxx_a_million_escortAI(creature);
    }

    struct npc_maxx_a_million_escortAI : public npc_escortAI
    {
        npc_maxx_a_million_escortAI(Creature* creature) : npc_escortAI(creature) {}

        bool bTake;
        uint32 uiTakeTimer;

        void Reset() override
        {
            bTake=false;
            uiTakeTimer=3000;
        }

        void WaypointReached(uint32 waypointId) override
        {
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            switch (waypointId)
            {
                case 7:
                case 17:
                case 29:
                    //Find Object and "work"
                    if (GetClosestGameObjectWithEntry(me, GO_DRAENEI_MACHINE, INTERACTION_DISTANCE))
                    {
                        // take the GO -> animation
                        me->HandleEmoteCommand(EMOTE_STATE_LOOT);
                        SetEscortPaused(true);
                        bTake=true;
                    }
                    break;
                case 36: //return and quest_complete
                    player->CompleteQuest(QUEST_MARK_V_IS_ALIVE);
                    break;
            }
        }

        void JustDied(Unit* /*killer*/) override
        {
            if (Player* player = GetPlayerForEscort())
                player->FailQuest(QUEST_MARK_V_IS_ALIVE);
        }

        void UpdateAI(uint32 uiDiff) override
        {
            npc_escortAI::UpdateAI(uiDiff);

            if (bTake)
            {
                if (uiTakeTimer < uiDiff)
                {
                    me->HandleEmoteCommand(EMOTE_STATE_NONE);
                    if (GameObject* go = GetClosestGameObjectWithEntry(me, GO_DRAENEI_MACHINE, INTERACTION_DISTANCE))
                    {
                        SetEscortPaused(false);
                        bTake=false;
                        uiTakeTimer = 3000;
                        go->Delete();
                    }
                }
                else
                    uiTakeTimer -= uiDiff;
            }
            DoMeleeAttackIfReady();
        }
    };

    bool OnQuestAccept(Player* player, Creature* creature, const Quest* quest) override
    {
        if (quest->GetQuestId() == QUEST_MARK_V_IS_ALIVE)
        {
            if (npc_maxx_a_million_escortAI* pEscortAI = CAST_AI(npc_maxx_a_million_escort::npc_maxx_a_million_escortAI, creature->AI()))
            {
                creature->setFaction(113);
                pEscortAI->Start(false, false, player->GetGUID());
            }
        }
        return true;
    }
};

/*######
## go_captain_tyralius_prison
######*/

enum CaptainTyralius
{
    NPC_CAPTAIN_TYRALIUS    = 20787,
    SAY_FREE                = 0
};

class go_captain_tyralius_prison : public GameObjectScript
{
    public:
        go_captain_tyralius_prison() : GameObjectScript("go_captain_tyralius_prison") {}

        bool OnGossipHello(Player* player, GameObject* go) override
        {
            if (Creature* tyralius = go->FindNearestCreature(NPC_CAPTAIN_TYRALIUS, 1.0f))
            {
                go->UseDoorOrButton();

                player->KilledMonsterCredit(NPC_CAPTAIN_TYRALIUS, ObjectGuid::Empty);

                tyralius->AI()->Talk(SAY_FREE);
                tyralius->DespawnOrUnsummon(8000);
            }
            return true;
        }
};

namespace
{
using namespace ProtectorateDemolition;

class ProtectorateDemolitionistAI : public SmartAI
{
public:
    explicit ProtectorateDemolitionistAI(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || FindOwner() != owner || owner->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (Group const* group = owner->GetGroup())
            _group = group->GetGUID();
        _stage = Stage::Introduction;
        _remaining = 4000;
        me->SetReactState(REACT_DEFENSIVE);
        me->CastSpell(me, 12980, true);
        Talk(0);
    }

    void EnterCombat(Unit* attacker) override
    {
        SmartAI::EnterCombat(attacker);
        if (_stage == Stage::Escort || _stage == Stage::Planting)
            Talk(6);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        SmartAI::MovementInform(type, point);
        if (type != POINT_MOTION_TYPE || !HasEscortState(SMART_ESCORT_ESCORTING))
            return;

        if (_stage == Stage::Escort)
        {
            switch (point)
            {
                case 4:
                    PausePath(4000);
                    Talk(1);
                    break;
                case 6:
                    Talk(2);
                    break;
                case 7:
                    PausePath(4000);
                    Talk(3);
                    break;
                case 10:
                    _stage = Stage::Planting;
                    _remaining = 3500;
                    PausePath(300000);
                    SetCombatMove(false);
                    Talk(4);
                    me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_WORK);
                    break;
            }
        }
        else if (_stage == Stage::Departure && point == 11)
            Complete();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == Stage::Inactive || _stage == Stage::Failed)
            return;
        if (_stage == Stage::Finished)
        {
            if (AdvanceTimer(diff))
            {
                me->CastSpell(me, 35517, true);
                me->DespawnOrUnsummon(2000);
                _stage = Stage::Inactive;
            }
            return;
        }

        Player* owner = FindOwner();
        if (!owner || owner->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || !owner->IsAlive())
        {
            Fail(owner);
            return;
        }

        // Brief movement interruptions are recoverable. A lost escort can be retried at Ameer.
        if (me->IsWithinDistInMap(owner, 65.0f))
            _separated = 0;
        else if ((_separated += diff) >= 20000)
        {
            Fail(owner);
            return;
        }
        if ((_elapsed += diff) >= 300000)
        {
            Fail(owner);
            return;
        }

        if (_stage == Stage::Introduction && AdvanceTimer(diff))
        {
            if (!StartPath(false, Demolitionist))
            {
                Fail(owner);
                return;
            }
            _stage = Stage::Escort;
        }
        if (_stage == Stage::Planting && AdvanceTimer(diff))
        {
            if (!_ambushStarted)
            {
                _ambushStarted = true;
                if (!SpawnAmbush())
                {
                    Fail(owner);
                    return;
                }
                _remaining = 13500;
            }
            else
            {
                _stage = Stage::Departure;
                me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_ONESHOT_NONE);
                Talk(5);
                SetRun(true);
                SetCombatMove(true);
                RemoveEscortState(SMART_ESCORT_PAUSED);
            }
        }

        if (_ambushStarted && _surgeTimer <= diff)
        {
            for (ObjectGuid const& guid : _ambushers)
                if (Creature* ambusher = me->GetMap()->GetCreature(guid); ambusher && ambusher->IsAlive())
                    if (Unit* victim = ambusher->getVictim())
                        ambusher->CastSpell(victim, 36517, false);
            _surgeTimer = 10000;
        }
        else if (_ambushStarted)
            _surgeTimer -= diff;
        SmartAI::UpdateAI(diff);
    }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        if (_stage != Stage::Finished)
            Fail(FindOwner());
    }

private:
    enum class Stage { Inactive, Introduction, Escort, Planting, Departure, Finished, Failed };

    Player* FindOwner() const
    {
        auto const scope = me->GetQuestObjectScope().lock();
        TempSummon const* actor = me->ToTempSummon();
        if (!scope || scope->Cancelled || !actor || actor->GetSummonerGUID() != scope->Owner ||
            me->GetMapId() != MapId || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonSpell)
            return nullptr;

        Player* owner = ObjectAccessor::GetPlayer(*me, scope->Owner);
        if (!owner || !me->IsInMap(owner) || !me->InSamePhase(owner) ||
            owner->GetQuestCancellationReceipt(QuestId) != scope->CancellationReceipt())
            return nullptr;
        return owner;
    }

    bool AdvanceTimer(uint32 diff)
    {
        _remaining -= std::min(_remaining, diff);
        return !_remaining;
    }

    bool SpawnAmbush()
    {
        Position const positions[] = {
            {3866.84f, 2321.75f, 113.736f, 0.120686f},
            {3879.27f, 2321.94f, 115.065f, 3.13727f}
        };
        GuidUnorderedSet viewers;
        if (!_group.IsEmpty())
            viewers.insert(_group);
        for (size_t i = 0; i < _ambushers.size(); ++i)
        {
            TempSummon* ambusher = me->SummonCreature(20474, positions[i], TEMPSUMMON_TIMED_DESPAWN, 30000, 0, ObjectGuid::Empty, &viewers);
            if (!ambusher || !ambusher->AI())
            {
                TC_LOG_ERROR("scripts.ai", "Protectorate Demolitionist could not summon both Nexus-Stalkers for quest %u", QuestId);
                return false;
            }

            _ambushers[i] = ambusher->GetGUID();
            ambusher->CastSpell(ambusher, 17673, true);
            ambusher->CastSpell(ambusher, 36515, true);
            ambusher->AI()->Talk(0);
            ambusher->AI()->AttackStart(me);
        }
        return true;
    }

    void ClearAmbushers()
    {
        for (ObjectGuid& guid : _ambushers)
        {
            if (Creature* ambusher = me->GetMap()->GetCreature(guid))
                ambusher->DespawnOrUnsummon();
            guid.Clear();
        }
    }

    void Complete()
    {
        Player* owner = FindOwner();
        Quest const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
        if (!owner || !quest || !quest->GetObjectives().empty() || !quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT))
        {
            Fail(owner);
            return;
        }

        auto canCredit = [&](Player const& player)
        {
            return player.IsAlive() && me->IsWithinDistInMap(&player, 40.0f) && me->InSamePhase(&player) &&
                player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
        };
        if (!canCredit(*owner))
        {
            Fail(owner);
            return;
        }
        auto credit = [&](Player* player)
        {
            player->CompleteQuest(QuestId);
            if (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE)
                player->SendQuestComplete(quest);
        };

        _stage = Stage::Finished;
        _remaining = 4000;
        credit(owner);
        if (Group const* group = owner->GetGroup(); group && group->GetGUID() == _group)
            group->BroadcastWorker([&](Player* member)
            {
                if (member && member != owner && canCredit(*member))
                    credit(member);
            });
        owner->RemoveAurasDueToSpell(SummonSpell);
        ClearAmbushers();
        Talk(7);
    }

    void Fail(Player* owner)
    {
        _stage = Stage::Failed;
        ClearAmbushers();
        if (owner)
        {
            if (owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE)
                owner->FailQuest(QuestId);
            owner->RemoveAurasDueToSpell(SummonSpell);
        }
        me->DespawnOrUnsummon();
    }

    Stage _stage = Stage::Inactive;
    ObjectGuid _group;
    std::array<ObjectGuid, 2> _ambushers{};
    uint32 _remaining = 0;
    uint32 _elapsed = 0;
    uint32 _separated = 0;
    uint32 _surgeTimer = 5000;
    bool _ambushStarted = false;
};

class npc_protectorate_demolitionist : public CreatureScript
{
public:
    npc_protectorate_demolitionist() : CreatureScript("npc_protectorate_demolitionist") { }

    CreatureAI* GetAI(Creature* creature) const override { return new ProtectorateDemolitionistAI(creature); }
};

class spell_elemental_power_extractor : public SpellScriptLoader
{
public:
    spell_elemental_power_extractor() : SpellScriptLoader("spell_elemental_power_extractor") { }

    class ExtractionAura : public AuraScript
    {
        PrepareAuraScript(ExtractionAura);

        bool Validate(SpellInfo const*) override
        {
            return ValidateSpellInfo({ ElementalPowerExtraction::SummonChest });
        }

        void RecordExtraction(AuraEffect const*, AuraEffectHandleModes)
        {
            using namespace ElementalPowerExtraction;
            auto* caster = GetCaster();
            auto* player = caster ? caster->ToPlayer() : nullptr;
            auto* creature = GetTarget()->ToCreature();
            auto const* item = player ? player->GetItemByGuid(GetAura()->GetCastItemGUID()) : nullptr;
            if (item && item->GetEntry() == Extractor && creature && creature->IsAlive() && IsElemental(*creature) && NeedsPower(*player))
                _attempt = player->GetQuestCancellationReceipt(ElementalPowerExtraction::Quest);
        }

        void ReleasePower(AuraEffect const*, AuraEffectHandleModes)
        {
            using namespace ElementalPowerExtraction;
            if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
                return;

            auto const attempt = _attempt.lock();
            auto* caster = GetCaster();
            auto* marker = caster ? caster->ToPlayer() : nullptr;
            auto* corpse = GetTarget()->ToCreature();
            if (!attempt || attempt->load(std::memory_order_acquire) || !marker || !corpse ||
                attempt != marker->GetQuestCancellationReceipt(ElementalPowerExtraction::Quest) || !CanPublish(*corpse, *marker))
                return;

            // The original death event uses an ordinary triggered cast from the corpse.
            auto const result = corpse->CastSpell(corpse, SummonChest, true, nullptr, nullptr, marker->GetGUID());
            if (result != SPELL_CAST_OK)
                TC_LOG_WARN("scripts", "Elemental Power: creature %u could not cast %u on death (result %u)",
                    corpse->GetEntry(), SummonChest, unsigned(result));
        }

        void Register() override
        {
            AfterEffectApply += AuraEffectApplyFn(ExtractionAura::RecordExtraction, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
            AfterEffectRemove += AuraEffectRemoveFn(ExtractionAura::ReleasePower, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        }

        std::weak_ptr<QuestCancellationReceipt const> _attempt;
    };

    AuraScript* GetAuraScript() const override { return new ExtractionAura(); }
};
}

#include "netherstorm_salhadaar.h"
#include "netherstorm_socrethar_aldor.h"
#include "netherstorm_dimensius.h"

void AddSC_netherstorm_dimensius()
{
    new NetherstormDimensius::SaeedScript();
    new NetherstormDimensius::DimensiusScript();
    new NetherstormDimensius::FeederScript();
    using NetherstormDimensius::spell_dimensius_consume_soldier;
    RegisterSpellScript(spell_dimensius_consume_soldier);
}

void AddSC_netherstorm_dabiri()
{
    new npc_professor_dabiri();
}

void AddSC_netherstorm_socrethar_aldor()
{
    new NetherstormSocretharAldor::npc_aldor_socrethar_trigger();
    new NetherstormSocretharAldor::npc_aldor_socrethar_boss();
    new NetherstormSocretharAldor::npc_aldor_socrethar_adyen();
    using NetherstormSocretharAldor::spell_aldor_socrethar_scene;
    RegisterSpellScript(spell_aldor_socrethar_scene);
}

void AddSC_netherstorm()
{
    new go_manaforge_control_console();
    new npc_manaforge_control_console();
    new spell_manaforge_interrupt_shutdown();
    new npc_commander_dawnforge();
    new at_commander_dawnforge();
    AddSC_netherstorm_dabiri();
    AddSC_netherstorm_dimensius();
    new mob_phase_hunter();
    new npc_bessy();
    new npc_maxx_a_million_escort();
    new go_captain_tyralius_prison();
    new npc_protectorate_demolitionist();
    new spell_elemental_power_extractor();
    new NetherstormSalhadaar::npc_nexus_king_salhadaar();
    new NetherstormSalhadaar::go_protectorate_disruptor();
    using NetherstormSalhadaar::spell_protectorate_disruptor;
    RegisterSpellScript(spell_protectorate_disruptor);
    AddSC_netherstorm_socrethar_aldor();
}
