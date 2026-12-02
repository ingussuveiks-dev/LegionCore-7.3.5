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

/* ScriptData
SDName: Terokkar_Forest
SD%Complete: 85
SDComment: Quest support: 9889, 10009, 10873, 10896, 10898, 11096, 10052, 10051. Skettis->Ogri'la Flight
SDCategory: Terokkar Forest
EndScriptData */

/* ContentData
mob_unkor_the_ruthless
mob_infested_root_walker
mob_rotting_forest_rager
mob_netherweb_victim
npc_floon
npc_isla_starmane
npc_slim
EndContentData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "Group.h"
#include "ScriptSystem.h"
#include "GameObject.h"
#include "ConditionMgr.h"
#include "ObjectAccessor.h"
#include "SmartScriptMgr.h"

/*######
## mob_unkor_the_ruthless
######*/
#define FACTION_HOSTILE                 45
#define FACTION_FRIENDLY                35
#define QUEST_DONTKILLTHEFATONE         9889

#define SPELL_PULVERIZE                 2676
//#define SPELL_QUID9889                32174

class mob_unkor_the_ruthless : public CreatureScript
{
public:
    mob_unkor_the_ruthless() : CreatureScript("mob_unkor_the_ruthless") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_unkor_the_ruthlessAI (creature);
    }

    struct mob_unkor_the_ruthlessAI : public ScriptedAI
    {
        mob_unkor_the_ruthlessAI(Creature* creature) : ScriptedAI(creature) {}

        bool CanDoQuest;
        uint32 UnkorUnfriendly_Timer;
        uint32 Pulverize_Timer;

        void Reset() override
        {
            CanDoQuest = false;
            UnkorUnfriendly_Timer = 0;
            Pulverize_Timer = 3000;
            me->SetStandState(UNIT_STAND_STATE_STAND);
            me->setFaction(FACTION_HOSTILE);
        }

        void EnterCombat(Unit* /*who*/) override {}

        void DoNice()
        {
            Talk(0);
            me->setFaction(FACTION_FRIENDLY);
            me->SetStandState(UNIT_STAND_STATE_SIT);
            me->RemoveAllAuras();
            me->DeleteThreatList();
            me->CombatStop(true);
            UnkorUnfriendly_Timer = 60000;
        }

        void DamageTaken(Unit* done_by, uint32 &damage, DamageEffectType /*dmgType*/) override
        {
            if (done_by->IsPlayer())
            {
                if (me->HealthBelowPctDamaged(30, damage))
                {
                    if (Group* group = CAST_PLR(done_by)->GetGroup())
                    {
                        for (GroupReference* itr = group->GetFirstMember(); itr != NULL; itr = itr->next())
                        {
                            Player* groupie = itr->getSource();
                            if (groupie &&
                                groupie->GetQuestStatus(QUEST_DONTKILLTHEFATONE) == QUEST_STATUS_INCOMPLETE &&
                                groupie->GetReqKillOrCastCurrentCount(QUEST_DONTKILLTHEFATONE, 18260) == 10)
                            {
                                groupie->AreaExploredOrEventHappens(QUEST_DONTKILLTHEFATONE);
                                if (!CanDoQuest)
                                    CanDoQuest = true;
                            }
                        }
                    }
                    else if (CAST_PLR(done_by)->GetQuestStatus(QUEST_DONTKILLTHEFATONE) == QUEST_STATUS_INCOMPLETE && CAST_PLR(done_by)->GetReqKillOrCastCurrentCount(QUEST_DONTKILLTHEFATONE, 18260) == 10)
                    {
                        CAST_PLR(done_by)->AreaExploredOrEventHappens(QUEST_DONTKILLTHEFATONE);
                        CanDoQuest = true;
                    }
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (CanDoQuest)
            {
                if (!UnkorUnfriendly_Timer)
                {
                    //DoCast(me, SPELL_QUID9889);        //not using spell for now
                    DoNice();
                }
                else
                {
                    if (UnkorUnfriendly_Timer <= diff)
                    {
                        EnterEvadeMode();
                        return;
                    }
                    else
                        UnkorUnfriendly_Timer -= diff;
                }
            }

            if (!UpdateVictim())
                return;

            if (Pulverize_Timer <= diff)
            {
                DoCast(me, SPELL_PULVERIZE, false);
                Pulverize_Timer = 9000;
            }
            else
                Pulverize_Timer -= diff;

            DoMeleeAttackIfReady();
        }
    };
};

/*######
## mob_infested_root_walker
######*/

class mob_infested_root_walker : public CreatureScript
{
public:
    mob_infested_root_walker() : CreatureScript("mob_infested_root_walker") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_infested_root_walkerAI (creature);
    }

    struct mob_infested_root_walkerAI : public ScriptedAI
    {
        mob_infested_root_walkerAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override {}
        void EnterCombat(Unit* /*who*/) override {}

        void DamageTaken(Unit* done_by, uint32 &damage, DamageEffectType /*dmgType*/)
        {
            if (done_by && done_by->IsPlayer())
                if (me->GetHealth() <= damage)
                    if (rand()%100 < 75)
                        //Summon Wood Mites
                        DoCast(me, 39130, true);
        }
    };
};

/*######
## mob_skywing
######*/
class npc_skywing : public CreatureScript
{
public:
    npc_skywing() : CreatureScript("npc_skywing") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_skywingAI(creature);
    }

    struct npc_skywingAI : public npc_escortAI
    {
    public:
        npc_skywingAI(Creature* creature) : npc_escortAI(creature) {}

        void WaypointReached(uint32 waypointId) override
        {
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            if (waypointId == 8)     
                player->AreaExploredOrEventHappens(10898);
        }

        void EnterCombat(Unit* /*who*/) override {}

        void MoveInLineOfSight(Unit* who) override
        {
            if (HasEscortState(STATE_ESCORT_ESCORTING))
                return;

            if (who->IsPlayer())
            {
                if (CAST_PLR(who)->GetQuestStatus(10898) == QUEST_STATUS_INCOMPLETE)
                {
                    float Radius = 10.0f;

                    if (me->IsWithinDistInMap(who, Radius))
                        Start(false, false, who->GetGUID());
                }
            }
        }

        void Reset() override {}

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
        }
    };
};

/*######
## mob_rotting_forest_rager
######*/

class mob_rotting_forest_rager : public CreatureScript
{
public:
    mob_rotting_forest_rager() : CreatureScript("mob_rotting_forest_rager") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_rotting_forest_ragerAI (creature);
    }

    struct mob_rotting_forest_ragerAI : public ScriptedAI
    {
        mob_rotting_forest_ragerAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override {}
        void EnterCombat(Unit* /*who*/) override {}

        void DamageTaken(Unit* done_by, uint32 &damage, DamageEffectType /*dmgType*/)
        {
            if (done_by->IsPlayer())
                if (me->GetHealth() <= damage)
                    if (rand()%100 < 75)
                        //Summon Lots of Wood Mights
                        DoCast(me, 39134, true);
        }
    };
};

/*######
## mob_netherweb_victim
######*/

#define QUEST_TARGET        22459
//#define SPELL_FREE_WEBBED   38950

const uint32 netherwebVictims[6] =
{
    18470, 16805, 21242, 18452, 22482, 21285
};
class mob_netherweb_victim : public CreatureScript
{
public:
    mob_netherweb_victim() : CreatureScript("mob_netherweb_victim") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_netherweb_victimAI (creature);
    }

    struct mob_netherweb_victimAI : public ScriptedAI
    {
        mob_netherweb_victimAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override {}
        void EnterCombat(Unit* /*who*/) override {}
        void MoveInLineOfSight(Unit* /*who*/) override {}

        void JustDied(Unit* killer) override
        {
            Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!player)
                return;

            if (player->GetQuestStatus(10873) == QUEST_STATUS_INCOMPLETE)
            {
                if (rand()%100 < 25)
                {
                    if (me->SummonCreature(QUEST_TARGET, 0.0f, 0.0f, 0.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000))
                        player->KilledMonsterCredit(QUEST_TARGET, ObjectGuid::Empty);
                }
                else
                    me->SummonCreature(netherwebVictims[rand()%6], 0.0f, 0.0f, 0.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);

                if (rand()%100 < 75)
                    me->SummonCreature(netherwebVictims[rand()%6], 0.0f, 0.0f, 0.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);

                me->SummonCreature(netherwebVictims[rand()%6], 0.0f, 0.0f, 0.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000);
            }
        }
    };
};

/*######
## npc_floon
######*/

#define GOSSIP_FLOON1           "You owe Sim'salabim money. Hand them over or die!"
#define GOSSIP_FLOON2           "Hand over the money or die...again!"

enum eFloon
{
    SPELL_SILENCE           = 6726,
    SPELL_FROSTBOLT         = 9672,
    SPELL_FROST_NOVA        = 11831,

    FACTION_HOSTILE_FL      = 1738,
    QUEST_CRACK_SKULLS      = 10009
};

class npc_floon : public CreatureScript
{
public:
    npc_floon() : CreatureScript("npc_floon") {}

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();

        if (action == GOSSIP_ACTION_INFO_DEF)
        {
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_FLOON2, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+1);
            player->SEND_GOSSIP_MENU(9443, creature->GetGUID());
        }
        if (action == GOSSIP_ACTION_INFO_DEF + 1)
        {
            player->CLOSE_GOSSIP_MENU();
            creature->setFaction(FACTION_HOSTILE_FL);
            creature->AI()->Talk(0, player->GetGUID());
            creature->AI()->AttackStart(player);
        }
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (player->GetQuestStatus(QUEST_CRACK_SKULLS) == QUEST_STATUS_INCOMPLETE)
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_FLOON1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);

        player->SEND_GOSSIP_MENU(9442, creature->GetGUID());
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_floonAI (creature);
    }

    struct npc_floonAI : public ScriptedAI
    {
        npc_floonAI(Creature* creature) : ScriptedAI(creature)
        {
            m_uiNormFaction = creature->getFaction();
        }

        uint32 m_uiNormFaction;
        uint32 Silence_Timer;
        uint32 Frostbolt_Timer;
        uint32 FrostNova_Timer;

        void Reset() override
        {
            Silence_Timer = 2000;
            Frostbolt_Timer = 4000;
            FrostNova_Timer = 9000;
            if (me->getFaction() != m_uiNormFaction)
                me->setFaction(m_uiNormFaction);
        }

        void EnterCombat(Unit* /*who*/) override {}

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            if (Silence_Timer <= diff)
            {
                DoCast(me->getVictim(), SPELL_SILENCE);
                Silence_Timer = 30000;
            } else Silence_Timer -= diff;

            if (FrostNova_Timer <= diff)
            {
                DoCast(me, SPELL_FROST_NOVA);
                FrostNova_Timer = 20000;
            } else FrostNova_Timer -= diff;

            if (Frostbolt_Timer <= diff)
            {
                DoCast(me->getVictim(), SPELL_FROSTBOLT);
                Frostbolt_Timer = 5000;
            } else Frostbolt_Timer -= diff;

            DoMeleeAttackIfReady();
        }
    };
};

/*######
## npc_isla_starmane
######*/
enum eIslaStarmaneData
{
    SAY_PROGRESS_1  = 0,
    SAY_PROGRESS_2  = 1,
    SAY_PROGRESS_3  = 2,
    SAY_PROGRESS_4  = 3,

    QUEST_EFTW_H    = 10052,
    QUEST_EFTW_A    = 10051,
    GO_CAGE         = 182794,
    SPELL_CAT       = 32447,
};

class npc_isla_starmane : public CreatureScript
{
public:
    npc_isla_starmane() : CreatureScript("npc_isla_starmane") {}

    struct npc_isla_starmaneAI : public npc_escortAI
    {
        npc_isla_starmaneAI(Creature* creature) : npc_escortAI(creature) {}

        void WaypointReached(uint32 waypointId) override
        {
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            switch (waypointId)
            {
                case 0:
                    if (GameObject* Cage = me->FindNearestGameObject(GO_CAGE, 10))
                        Cage->SetGoState(GO_STATE_ACTIVE);
                    break;
                case 2:
                    Talk(SAY_PROGRESS_1, player->GetGUID());
                    break;
                case 5:
                    Talk(SAY_PROGRESS_2, player->GetGUID());
                    break;
                case 6:
                    Talk(SAY_PROGRESS_3, player->GetGUID());
                    break;
                case 29:
                    Talk(SAY_PROGRESS_4, player->GetGUID());

                    if (player->GetTeam() == ALLIANCE)
                        player->GroupEventHappens(QUEST_EFTW_A, me);
                    else if (player->GetTeam() == HORDE)
                        player->GroupEventHappens(QUEST_EFTW_H, me);

                    me->SetInFront(player);
                    break;
                case 30:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_WAVE);
                    break;
                case 31:
                    DoCast(SPELL_CAT);
                    me->SetWalk(false);
                    break;
            }
        }

        void Reset() override
        {
            me->RestoreFaction();
        }

        void JustDied(Unit* /*killer*/) override
        {
            if (Player* player = GetPlayerForEscort())
            {
                if (player->GetTeam() == ALLIANCE)
                    player->FailQuest(QUEST_EFTW_A);
                else if (player->GetTeam() == HORDE)
                    player->FailQuest(QUEST_EFTW_H);
            }
        }
    };

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_EFTW_H || quest->GetQuestId() == QUEST_EFTW_A)
        {
            CAST_AI(npc_escortAI, (creature->AI()))->Start(true, false, player->GetGUID());
            creature->setFaction(113);
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_isla_starmaneAI(creature);
    }
};

/*######
## go_skull_pile
######*/
#define GOSSIP_S_DARKSCREECHER_AKKARAI         "Summon Darkscreecher Akkarai"
#define GOSSIP_S_KARROG         "Summon Karrog"
#define GOSSIP_S_GEZZARAK_THE_HUNTRESS         "Summon Gezzarak the Huntress"
#define GOSSIP_S_VAKKIZ_THE_WINDRAGER         "Summon Vakkiz the Windrager"

class go_skull_pile : public GameObjectScript
{
public:
    go_skull_pile() : GameObjectScript("go_skull_pile") {}

    bool OnGossipSelect(Player* player, GameObject* go, uint32 sender, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        switch (sender)
        {
            case GOSSIP_SENDER_MAIN:    SendActionMenu(player, go, action); break;
        }
        return true;
    }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if ((player->GetQuestStatus(11885) == QUEST_STATUS_INCOMPLETE) || player->GetQuestRewardStatus(11885))
        {
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_S_DARKSCREECHER_AKKARAI, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_S_KARROG, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2);
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_S_GEZZARAK_THE_HUNTRESS, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 3);
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_S_VAKKIZ_THE_WINDRAGER, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 4);
        }

        player->SEND_GOSSIP_MENU(go->GetGOInfo()->questgiver.gossipID, go->GetGUID());
        return true;
    }

    void SendActionMenu(Player* player, GameObject* /*go*/, uint32 action)
    {
        switch (action)
        {
            case GOSSIP_ACTION_INFO_DEF + 1:
                  player->CastSpell(player, 40642, false);
                break;
            case GOSSIP_ACTION_INFO_DEF + 2:
                  player->CastSpell(player, 40640, false);
                break;
            case GOSSIP_ACTION_INFO_DEF + 3:
                  player->CastSpell(player, 40632, false);
                break;
            case GOSSIP_ACTION_INFO_DEF + 4:
                  player->CastSpell(player, 40644, false);
                break;
        }
    }
};

/*######
## npc_slim
######*/

enum eSlim
{
    FACTION_CONSORTIUM  = 933
};

class npc_slim : public CreatureScript
{
public:
    npc_slim() : CreatureScript("npc_slim") {}

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();

        if (action == GOSSIP_ACTION_TRADE)
            player->GetSession()->SendListInventory(creature->GetGUID());

        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->isVendor() && player->GetReputationRank(FACTION_CONSORTIUM) >= REP_FRIENDLY)
        {
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::Vendor, GOSSIP_TEXT_BROWSE_GOODS, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_TRADE);
            player->SEND_GOSSIP_MENU(9896, creature->GetGUID());
        }
        else
            player->SEND_GOSSIP_MENU(9895, creature->GetGUID());

        return true;
    }
};

/*########
####npc_akuno
#####*/

enum eAkuno
{
    QUEST_ESCAPING_THE_TOMB = 10887,
    NPC_CABAL_SKRIMISHER    = 21661
};

class npc_akuno : public CreatureScript
{
public:
    npc_akuno() : CreatureScript("npc_akuno") {}

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_ESCAPING_THE_TOMB)
        {
            if (npc_akunoAI* pEscortAI = CAST_AI(npc_akuno::npc_akunoAI, creature->AI()))
                pEscortAI->Start(false, false, player->GetGUID());

            if (player->GetTeamId() == TEAM_ALLIANCE)
                creature->setFaction(FACTION_ESCORT_A_NEUTRAL_PASSIVE);
            else
                creature->setFaction(FACTION_ESCORT_H_NEUTRAL_PASSIVE);
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_akunoAI(creature);
    }

    struct npc_akunoAI : public npc_escortAI
    {
        npc_akunoAI(Creature* creature) : npc_escortAI(creature) {}

        void WaypointReached(uint32 waypointId) override
        {
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            switch (waypointId)
            {
                case 3:
                    me->SummonCreature(NPC_CABAL_SKRIMISHER, -2795.99f, 5420.33f, -34.53f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                    me->SummonCreature(NPC_CABAL_SKRIMISHER, -2793.55f, 5412.79f, -34.53f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 25000);
                    break;
                case 11:
                    if (player->IsPlayer())
                        player->GroupEventHappens(QUEST_ESCAPING_THE_TOMB, me);
                    break;
            }
        }

        void JustSummoned(Creature* summon)
        {
            summon->AI()->AttackStart(me);
        }
    };
};

namespace
{
constexpr uint32 SoulCannonQuest = 11089;
constexpr uint32 SarthisPath = 23093;
constexpr uint32 SarthisFetish = 40164;
constexpr uint32 ArcaneElemental = 23100;

struct SarthisWave
{
    uint32 Point;
    uint32 Spell;
    uint32 Entry;
    uint8 Text;
    uint32 Trigger;
    uint32 Visual;
    uint32 Essence;
    uint32 MinionSpawn;
};

constexpr SarthisWave SarthisWaves[] =
{
    {9, 40129, 23096, 2, 5810, 40136, 40156, 42350},
    {12, 40130, 23097, 4, 5808, 40141, 40187, 42351},
    {21, 40132, 23098, 5, 480399, 40147, 40189, 42352},
    {27, 40133, 23099, 6, 5800, 40148, 40190, 42353},
    {47, 40134, ArcaneElemental, 7, 5809, 0, 0, 0}
};

class condition_sarthis_minion : public ConditionScript
{
public:
    condition_sarthis_minion() : ConditionScript("condition_sarthis_minion") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& info) override
    {
        Creature const* minion = info.mConditionTargets[0] ? info.mConditionTargets[0]->ToCreature() : nullptr;
        if (!minion || minion->GetMapId() != 530 || minion->GetEntry() != 23094)
            return false;

        for (SarthisWave const& wave : SarthisWaves)
            if (condition->SourceEntry == int32(wave.Essence))
                return minion->GetDBTableGUIDLow() == wave.MinionSpawn;
        return false;
    }
};

class npc_sar_this_ritual : public CreatureScript
{
public:
    npc_sar_this_ritual() : CreatureScript("npc_sar_this_ritual") { }

    struct RitualAI : ScriptedAI
    {
        explicit RitualAI(Creature* creature) : ScriptedAI(creature) { }

        void sGossipSelect(Player* player, uint32 menu, uint32 option) override
        {
            if (_owner || _returning || !player || !player->IsAlive() || me->GetMapId() != 530 ||
                me->GetDBTableGUIDLow() != 42349 || menu != 8725 || option != 0 ||
                player->GetQuestStatus(SoulCannonQuest) != QUEST_STATUS_INCOMPLETE ||
                !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
                return;

            WPPath const* path = sSmartWaypointMgr->GetPath(SarthisPath);
            auto attempt = player->GetQuestCancellationReceipt(SoulCannonQuest);
            if (!path || path->size() != 48 || !attempt)
                return;

            player->CLOSE_GOSSIP_MENU();
            _owner = player->GetGUID();
            _attempt = attempt;
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            me->SetWalk(true);
            Talk(0, player->GetGUID());
            MoveTo(1);
        }

        void MovementInform(uint32 type, uint32 point) override
        {
            if (type != POINT_MOTION_TYPE || !_owner || point != _point || _wait != Wait::Moving)
                return;

            if (point == 48)
            {
                _wait = Wait::FinalDeath;
                if (!_summon)
                    Finish();
                return;
            }

            if (point == 6)
            {
                Talk(1);
                _wait = Wait::Fetish;
                _timer = 2000;
                return;
            }

            for (SarthisWave const& wave : SarthisWaves)
            {
                if (wave.Point != point)
                    continue;

                _wave = &wave;
                _wait = Wait::Summon;
                _timer = 60000;
                _visualTimer = wave.Visual ? 3000 : 0;
                Talk(wave.Text);
                if (me->CastSpell(me, wave.Spell, false) != SPELL_CAST_OK)
                    Finish();
                return;
            }

            _wait = Wait::Resume;
            _timer = 1;
        }

        void JustSummoned(Creature* summon) override
        {
            if (!_wave || _wait != Wait::Summon || _summon || summon->GetEntry() != _wave->Entry)
            {
                for (SarthisWave const& wave : SarthisWaves)
                    if (summon->GetEntry() == wave.Entry)
                    {
                        summon->DespawnOrUnsummon();
                        break;
                    }
                return;
            }

            Player* owner = Owner();
            if (!owner)
            {
                summon->DespawnOrUnsummon();
                Finish();
                return;
            }

            _summon = summon->GetGUID();
            summon->setFaction(14);
            if (summon->GetEntry() == ArcaneElemental)
            {
                summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                summon->SetReactState(REACT_PASSIVE);
                summon->CastSpell(summon, 34166, true);
                RemoveFetish();
                summon->AI()->Talk(0);
                _wait = Wait::ArcaneDialogue;
                _timer = 4000;
                return;
            }

            _wait = Wait::WaveDeath;
            summon->AI()->AttackStart(owner);
        }

        void SummonedCreatureDies(Creature* summon, Unit* killer) override
        {
            if (!_wave || summon->GetGUID() != _summon)
                return;

            _summon.Clear();
            Player* owner = Owner();
            Player* credited = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!owner || !credited || (credited != owner && !credited->IsInSameGroupWith(owner)))
            {
                Finish();
                return;
            }

            if (_wave->Entry == ArcaneElemental)
            {
                if (_wait == Wait::FinalDeath)
                    Finish();
                return;
            }

            SpellCastResult const essence = summon->CastSpell(summon, _wave->Essence, true);
            TC_LOG_DEBUG("spells", "Sar'this ritual: acolyte %u cast essence %u with result %u", summon->GetEntry(), _wave->Essence, uint32(essence));
            _involvedMinions.push_back(ObjectGuid::Create<HighGuid::Creature>(530, 23094, _wave->MinionSpawn));
            me->CastStop();
            me->RemoveAurasDueToSpell(_wave->Spell);
            _wave = nullptr;
            _visualTimer = 0;
            Talk(3, owner->GetGUID());
            _wait = Wait::Resume;
            _timer = 2000;
        }

        void SummonedCreatureDespawn(Creature* summon) override
        {
            if (summon->GetGUID() == _summon)
            {
                _summon.Clear();
                Finish();
            }
        }

        void JustReachedHome() override
        {
            if (!_returning)
                return;

            _returning = false;
            me->SetCanFly(false);
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }

        void Reset() override
        {
            if (_owner)
                Finish();
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_owner)
                return;

            Player* owner = Owner();
            if (!owner)
            {
                Finish();
                return;
            }

            if (_visualTimer)
            {
                if (_visualTimer <= diff)
                {
                    _visualTimer = 0;
                    if (Creature* trigger = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(530, 23102, _wave->Trigger));
                        trigger && trigger->IsWithinDistInMap(me, 32.0f))
                        trigger->CastSpell(trigger, _wave->Visual, true);
                }
                else
                    _visualTimer -= diff;
            }

            if (_timer > diff)
            {
                _timer -= diff;
                return;
            }

            switch (_wait)
            {
                case Wait::Fetish:
                    if (me->CastSpell(me, SarthisFetish, false) != SPELL_CAST_OK)
                        Finish();
                    else
                    {
                        _wait = Wait::FetishArrival;
                        _timer = 5000;
                    }
                    break;
                case Wait::FetishArrival:
                    if (GameObject* fetish = me->FindNearestGameObject(185856, 20.0f);
                        fetish && fetish->GetSpellId() == SarthisFetish && fetish->GetSummonerGUID() == me->GetGUID())
                    {
                        _fetish = fetish->GetGUID();
                        MoveTo(_point + 1);
                    }
                    else
                        Finish();
                    break;
                case Wait::Resume:
                    MoveTo(_point + 1);
                    break;
                case Wait::ArcaneDialogue:
                    if (Creature* arcane = me->GetMap()->GetCreature(_summon))
                    {
                        arcane->CastSpell(me, 35519, true);
                        Talk(8);
                        _wait = Wait::ArcaneCombat;
                        _timer = 4000;
                    }
                    else
                        Finish();
                    break;
                case Wait::ArcaneCombat:
                    if (Creature* arcane = me->GetMap()->GetCreature(_summon))
                    {
                        arcane->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                        arcane->SetReactState(REACT_AGGRESSIVE);
                        arcane->AI()->AttackStart(owner);
                        me->SetCanFly(true);
                        MoveTo(48);
                    }
                    else
                        Finish();
                    break;
                default:
                    Finish();
                    break;
            }
        }

    private:
        enum class Wait { Moving, Resume, Fetish, FetishArrival, Summon, WaveDeath, ArcaneDialogue, ArcaneCombat, FinalDeath };

        Player* Owner() const
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _owner);
            if (!player || !player->IsAlive() || !_attempt || _attempt->load(std::memory_order_acquire) ||
                player->GetQuestCancellationReceipt(SoulCannonQuest) != _attempt ||
                player->GetQuestStatus(SoulCannonQuest) != QUEST_STATUS_INCOMPLETE || !me->IsWithinDistInMap(player, 125.0f))
                return nullptr;
            return player;
        }

        void MoveTo(uint32 point)
        {
            WPPath const* path = sSmartWaypointMgr->GetPath(SarthisPath);
            if (!path)
            {
                Finish();
                return;
            }

            auto const next = path->find(point);
            if (next == path->end())
            {
                Finish();
                return;
            }

            _point = point;
            _wait = Wait::Moving;
            _timer = point == 48 ? 60000 : 30000;
            me->GetMotionMaster()->MovePoint(point, next->second->x, next->second->y, next->second->z, point != 48);
        }

        void Finish()
        {
            if (!_owner)
                return;

            ObjectGuid summon = _summon;
            _summon.Clear();
            _owner.Clear();
            _attempt.reset();
            _wave = nullptr;
            _visualTimer = 0;
            _returning = true;
            me->CastStop();
            RemoveFetish();
            for (ObjectGuid const& guid : _involvedMinions)
                if (Creature* minion = me->GetMap()->GetCreature(guid); minion && minion->IsAlive())
                {
                    minion->CastStop();
                    minion->GetMotionMaster()->MoveTargetedHome();
                }
            _involvedMinions.clear();
            if (Creature* active = me->GetMap()->GetCreature(summon); active && active->IsAlive())
                active->DespawnOrUnsummon();
            me->GetMotionMaster()->MoveTargetedHome();
        }

        void RemoveFetish()
        {
            GameObject* object = _fetish ? me->GetMap()->GetGameObject(_fetish) : me->FindNearestGameObject(185856, 20.0f);
            if (object && object->GetSpellId() == SarthisFetish && object->GetSummonerGUID() == me->GetGUID())
                object->Delete();
            _fetish.Clear();
        }

        ObjectGuid _owner;
        ObjectGuid _summon;
        ObjectGuid _fetish;
        std::vector<ObjectGuid> _involvedMinions;
        std::shared_ptr<QuestCancellationReceipt const> _attempt;
        SarthisWave const* _wave = nullptr;
        Wait _wait = Wait::Resume;
        uint32 _point = 0;
        uint32 _timer = 0;
        uint32 _visualTimer = 0;
        bool _returning = false;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new RitualAI(creature); }
};
}

void AddSC_terokkar_forest()
{
    new npc_sar_this_ritual();
    new condition_sarthis_minion();
    new mob_unkor_the_ruthless();
    new mob_infested_root_walker();
    new mob_rotting_forest_rager();
    new mob_netherweb_victim();
    new npc_floon();
    new npc_isla_starmane();
    //new go_skull_pile();
    new npc_skywing();
    new npc_slim();
    new npc_akuno();
}
