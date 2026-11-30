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
SDName: Eastern_Plaguelands
SD%Complete: 100
SDComment: Quest support: 5211, 5742. Special vendor Augustus the Touched
SDCategory: Eastern Plaguelands
EndScriptData */

/* ContentData
mobs_ghoul_flayer
npc_augustus_the_touched
npc_darrowshire_spirit
npc_tirion_fordring
EndContentData */

#include "ScriptMgr.h"
#include "ObjectAccessor.h"
#include "PlaguewoodRescue.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

class mobs_ghoul_flayer : public CreatureScript
{
public:
    mobs_ghoul_flayer() : CreatureScript("mobs_ghoul_flayer") { }

    struct mobs_ghoul_flayerAI : public ScriptedAI
    {
        mobs_ghoul_flayerAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() {}

        void EnterCombat(Unit* /*who*/) {}

        void JustDied(Unit* killer)
        {
            if (killer && killer->GetCharmerOrOwnerPlayerOrPlayerItself())
                me->SummonCreature(11064, 0.0f, 0.0f, 0.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 60000);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mobs_ghoul_flayerAI (creature);
    }
};

/*######
## npc_augustus_the_touched
######*/

class npc_augustus_the_touched : public CreatureScript
{
public:
    npc_augustus_the_touched() : CreatureScript("npc_augustus_the_touched") { }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == GOSSIP_ACTION_TRADE)
            player->GetSession()->SendListInventory(creature->GetGUID());
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (creature->isVendor() && player->GetQuestRewardStatus(6164))
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::Vendor, GOSSIP_TEXT_BROWSE_GOODS, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_TRADE);

        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }
};

/*######
## npc_darrowshire_spirit
######*/

#define SPELL_SPIRIT_SPAWNIN    17321

class npc_darrowshire_spirit : public CreatureScript
{
public:
    npc_darrowshire_spirit() : CreatureScript("npc_darrowshire_spirit") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        player->SEND_GOSSIP_MENU(3873, creature->GetGUID());
        player->TalkedToCreature(creature->GetEntry(), creature->GetGUID());
        creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_darrowshire_spiritAI (creature);
    }

    struct npc_darrowshire_spiritAI : public ScriptedAI
    {
        npc_darrowshire_spiritAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset()
        {
            DoCast(me, SPELL_SPIRIT_SPAWNIN);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        }

        void EnterCombat(Unit* /*who*/) {}
    };
};

/*######
## npc_tirion_fordring
######*/

#define GOSSIP_HELLO    "I am ready to hear your tale, Tirion."
#define GOSSIP_SELECT1  "Thank you, Tirion.  What of your identity?"
#define GOSSIP_SELECT2  "That is terrible."
#define GOSSIP_SELECT3  "I will, Tirion."

class npc_tirion_fordring : public CreatureScript
{
public:
    npc_tirion_fordring() : CreatureScript("npc_tirion_fordring") { }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        switch (action)
        {
            case GOSSIP_ACTION_INFO_DEF+1:
                player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_SELECT1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2);
                player->SEND_GOSSIP_MENU(4493, creature->GetGUID());
                break;
            case GOSSIP_ACTION_INFO_DEF+2:
                player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_SELECT2, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 3);
                player->SEND_GOSSIP_MENU(4494, creature->GetGUID());
                break;
            case GOSSIP_ACTION_INFO_DEF+3:
                player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_SELECT3, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 4);
                player->SEND_GOSSIP_MENU(4495, creature->GetGUID());
                break;
            case GOSSIP_ACTION_INFO_DEF+4:
                player->CLOSE_GOSSIP_MENU();
                player->AreaExploredOrEventHappens(5742);
                break;
        }
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (player->GetQuestStatus(5742) == QUEST_STATUS_INCOMPLETE && player->getStandState() == UNIT_STAND_STATE_SIT)
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_HELLO, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+1);

        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());

        return true;
    }
};

namespace
{
using namespace PlaguewoodRescue;

enum RescueActor : uint32
{
    Captive = 45955,
    Baroness = 45956,
    Tarenar = 45957,
    Argus = 45958,
    Fiona = 45959,
    Rimblat = 45960,
    Doppelganger = 45978
};

Position const TarenarArrival{3007.5f, -3440.0f, 149.708f};
Position const RescueExit{3008.0f, -3438.0f, 149.708f, 1.4f};

struct npc_plaguewood_rescue_combat : ScriptedAI
{
    explicit npc_plaguewood_rescue_combat(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType type) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (damage && type == DIRECT_DAMAGE && scope && !me->IsQuestObjectExpired() &&
            victim->GetEntry() == Baroness && victim->GetQuestObjectScope().lock() == scope)
        {
            // These cinematic templates use different health and damage curves.
            // A landed caravan swing needs to contribute on the Baroness's scale.
            damage = std::max(damage, uint32(std::min<int64>(victim->GetMaxHealth() / 28, UINT32_MAX)));
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->HasQuestObjectScope() && !me->IsQuestObjectExpired() && UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

struct npc_plaguewood_rescued_gidwin : ScriptedAI
{
    explicit npc_plaguewood_rescued_gidwin(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (me->GetDBTableGUIDLow() != 260810 || !seer || !seer->IsPlayer())
            return true;
        Player const* player = seer->ToPlayer();
        return player->GetQuestStatus(PlaguewoodRescue::Quest) == QUEST_STATUS_COMPLETE ||
            player->GetQuestRewardStatus(PlaguewoodRescue::Quest);
    }
};

struct npc_plaguewood_rescue_camera : ScriptedAI
{
    explicit npc_plaguewood_rescue_camera(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (!summoner || !summoner->IsPlayer() || !scope || scope->Owner != summoner->GetGUID())
            return;

        _owner = summoner->GetGUID();
        _entrance = summoner->GetPosition();
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (seat != 0 || !passenger || passenger->GetGUID() != _owner)
            return;
        if (!apply)
        {
            Close(nullptr);
            return;
        }

        auto player = passenger->ToPlayer();
        if (_closing || _boarded || !player || player->GetVehicleBase() != me ||
            player->GetQuestStatus(PlaguewoodRescue::Quest) != QUEST_STATUS_INCOMPLETE || me->IsQuestObjectExpired())
            return;

        _boarded = true;
        _remaining = Lifetime;
        _events.ScheduleEvent(Introduction, 250);
    }

    void CalcExitVehiclePos(Position& position) override
    {
        if (_boarded)
            position = _rescued ? RescueExit : _entrance;
    }

    void JustSummoned(Creature* actor) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (_closing || !scope || actor->GetQuestObjectScope().lock() != scope)
        {
            actor->DespawnOrUnsummon();
            return;
        }

        _actors.emplace(actor->GetEntry(), actor->GetGUID());
        actor->SetReactState(REACT_PASSIVE);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }

    void SummonedCreatureDies(Creature* actor, Unit* killer) override
    {
        if (!_fighting || _closing || actor != Find(Baroness) || !killer)
            return;

        Player const* creditedPlayer = killer->GetCharmerOrOwnerPlayerOrPlayerItself();
        if ((!creditedPlayer || creditedPlayer->GetGUID() != _owner) &&
            killer != Find(Tarenar) && killer != Find(Argus) && killer != Find(Fiona) && killer != Find(Rimblat) &&
            killer != Find(Doppelganger))
            return;

        _fighting = false;
        if (Creature* gidwin = Find(Captive); gidwin && gidwin->IsAlive())
        {
            gidwin->SetStandState(UNIT_STAND_STATE_STAND);
            gidwin->AI()->Talk(0, _owner);
            _events.ScheduleEvent(Rescue, 2500);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_closing)
            return;
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || player->IsBeingTeleported() || _remaining <= diff ||
            me->IsQuestObjectExpired() || player->GetQuestStatus(PlaguewoodRescue::Quest) != QUEST_STATUS_INCOMPLETE ||
            (_boarded && player->GetVehicleBase() != me))
        {
            if (player && player->GetVehicleBase() == me && _remaining <= diff)
                TC_LOG_WARN("scripts", "Plaguewood rescue timed out before the owner could free Gidwin");
            Close(player);
            return;
        }

        _remaining -= diff;
        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case Introduction:
            {
                Creature* gidwin = Summon(Captive, 85649);
                Creature* baroness = Summon(Baroness, 85650);
                if (!gidwin || !baroness)
                {
                    Close(player);
                    break;
                }
                gidwin->SetStandState(UNIT_STAND_STATE_DEAD);
                baroness->AI()->Talk(0, _owner);
                _events.ScheduleEvent(Reinforcements, 6500);
                break;
            }
            case Reinforcements:
            {
                Creature* tarenar = Summon(Tarenar, 85651);
                Creature* fiona = Summon(Fiona, 85652);
                Creature* argus = Summon(Argus, 85655);
                Creature* copy = Summon(Doppelganger, 85680);
                if (!tarenar || !fiona || !argus || !copy)
                {
                    Close(player);
                    break;
                }
                player->AddAura(85682, copy);
                tarenar->AI()->Talk(0, _owner);
                tarenar->GetMotionMaster()->MovePoint(1, TarenarArrival);
                fiona->GetMotionMaster()->MovePoint(1, 3009.5f, -3442.0f, 149.708f);
                argus->GetMotionMaster()->MovePoint(1, 3004.0f, -3441.0f, 149.708f);
                copy->GetMotionMaster()->MovePoint(1, 3002.0f, -3440.0f, 149.708f);
                if (player->GetQuestRewardStatus(27561))
                    if (Creature* rimblat = Summon(Rimblat, 85653))
                        rimblat->GetMotionMaster()->MovePoint(1, 3010.5f, -3438.5f, 149.708f);
                _events.ScheduleEvent(ReinforcementsArrive, 500);
                break;
            }
            case ReinforcementsArrive:
            {
                Creature* tarenar = Find(Tarenar);
                Creature* baroness = Find(Baroness);
                if (!tarenar || !baroness || !tarenar->IsAlive() || !baroness->IsAlive())
                {
                    Close(player);
                    break;
                }
                if (!tarenar->IsWithinDist3d(&TarenarArrival, 2.0f))
                {
                    _events.ScheduleEvent(ReinforcementsArrive, 500);
                    break;
                }

                _fighting = true;
                baroness->setFaction(14);
                baroness->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                baroness->SetReactState(REACT_AGGRESSIVE);
                for (uint32 entry : {Tarenar, Fiona, Argus, Rimblat, Doppelganger})
                    if (Creature* ally = Find(entry); ally && ally->IsAlive())
                    {
                        ally->setFaction(player->getFaction());
                        ally->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                        ally->SetReactState(REACT_AGGRESSIVE);
                        ally->AI()->AttackStart(baroness);
                    }
                baroness->AI()->AttackStart(tarenar);
                break;
            }
            case Rescue:
                _rescued = true;
                player->KilledMonsterCredit(Credit);
                player->UpdateVisibilityForPlayer();
                Close(player);
                break;
        }
    }

    void Close(Player* player)
    {
        if (_closing)
            return;
        _closing = true;
        if (player && player->GetVehicleBase() == me)
            player->ExitVehicle();
        for (auto const& [entry, guid] : _actors)
            if (Creature* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

private:
    enum Stage : uint32 { Introduction = 1, Reinforcements, ReinforcementsArrive, Rescue };
    Creature* Find(uint32 entry) const
    {
        auto found = _actors.find(entry);
        return found == _actors.end() ? nullptr : ObjectAccessor::GetCreature(*me, found->second);
    }

    Creature* Summon(uint32 entry, uint32 spell)
    {
        me->CastSpell(me, spell, true);
        if (Creature* actor = Find(entry))
            return actor;

        TC_LOG_WARN("scripts", "Plaguewood rescue spell %u did not publish scoped actor %u", spell, entry);
        return nullptr;
    }

    ObjectGuid _owner;
    Position _entrance;
    std::unordered_map<uint32, ObjectGuid> _actors;
    EventMap _events;
    uint32 _remaining = 5000;
    bool _boarded = false;
    bool _closing = false;
    bool _fighting = false;
    bool _rescued = false;
};

class at_plaguewood_rescue : public AreaTriggerScript
{
public:
    at_plaguewood_rescue() : AreaTriggerScript("at_plaguewood_rescue") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger, bool enter) override
    {
        if (!enter || trigger->ID != Trigger || !CanEnter(player))
            return false;
        player->CastSpell(player, SummonCamera, true);
        return true;
    }
};

class player_plaguewood_rescue : public PlayerScript
{
public:
    player_plaguewood_rescue() : PlayerScript("player_plaguewood_rescue") { }

    void OnBeforeLogout(Player* player) override
    {
        Creature* camera = player->GetVehicleCreatureBase();
        if (camera && camera->GetEntry() == Camera && camera->HasQuestObjectScope() && camera->IsAIEnabled)
            if (auto* ai = dynamic_cast<npc_plaguewood_rescue_camera*>(camera->AI()))
            {
                Position destination = player->GetPosition();
                ai->CalcExitVehiclePos(destination);
                ai->Close(player);
                player->StopMoving();
                player->UpdatePosition(destination, true);
            }
    }
};
}

void AddSC_eastern_plaguelands()
{
    new mobs_ghoul_flayer();
    new npc_augustus_the_touched();
    //new npc_darrowshire_spirit();
    new npc_tirion_fordring();
    RegisterCreatureAI(npc_plaguewood_rescue_combat);
    RegisterCreatureAI(npc_plaguewood_rescued_gidwin);
    RegisterCreatureAI(npc_plaguewood_rescue_camera);
    new at_plaguewood_rescue();
    new player_plaguewood_rescue();
}
