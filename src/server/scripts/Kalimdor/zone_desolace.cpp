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
SDName: Desolace
SD%Complete: 100
SDComment: Quest support: 5561, 5581
SDCategory: Desolace
EndScriptData */

/* ContentData
npc_aged_dying_ancient_kodo
go_demon_portal
EndContentData */

#include "ScriptMgr.h"
#include "ObjectAccessor.h"
#include "QuestObjectScope.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"

enum DyingKodo
{
    SAY_SMEED_HOME                  = 0,

    QUEST_KODO                      = 5561,
    ITEM_KODO_KOMBOBULATOR          = 13892,

    NPC_SMEED                       = 11596,
    SPAWN_SMEED                     = 173285,
    NPC_AGED_KODO                   = 4700,
    NPC_DYING_KODO                  = 4701,
    NPC_ANCIENT_KODO                = 4702,
    NPC_TAMED_KODO                  = 11627,

    SPELL_KODO_KOMBO_ITEM           = 18153,
    SPELL_KODO_KOMBO_PLAYER_BUFF    = 18172,
    SPELL_KODO_KOMBO_DESPAWN_BUFF   = 18377,
    SPELL_KODO_KOMBO_GOSSIP         = 18362

};

class npc_aged_dying_ancient_kodo : public CreatureScript
{
public:
    npc_aged_dying_ancient_kodo() : CreatureScript("npc_aged_dying_ancient_kodo") { }

    struct npc_aged_dying_ancient_kodoAI : public ScriptedAI
    {
        npc_aged_dying_ancient_kodoAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override
        {
            if (_attempt && !_delivered)
                RestoreWildKodo();
            else if (me->GetEntry() != NPC_TAMED_KODO)
                ClearEscort();
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_attempt)
                ScriptedAI::UpdateAI(diff);
            else if (!_delivered && !FindTamer())
                RestoreWildKodo();
        }

        void JustDied(Unit*) override { ClearEscort(); }

        void MoveInLineOfSight(Unit* who) override
        {
            auto smeed = who->ToCreature();
            if (_smeed || !smeed || smeed->GetEntry() != NPC_SMEED || smeed->GetDBTableGUIDLow() != SPAWN_SMEED ||
                !smeed->IsAlive() || !me->IsWithinDistInMap(smeed, 10.0f) || !FindTamer())
                return;

            DoCast(me, SPELL_KODO_KOMBO_GOSSIP, true);
            if (!me->HasAura(SPELL_KODO_KOMBO_GOSSIP))
                return;

            _smeed = smeed->GetGUID();
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveIdle();
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            smeed->AI()->Talk(SAY_SMEED_HOME, _tamer);
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            Player* player = caster ? caster->ToPlayer() : nullptr;
            uint32 entry = me->GetEntry();
            if (spell->Id != SPELL_KODO_KOMBO_ITEM || !player || !me->IsAlive() || !player->IsAlive() ||
                me->GetMapId() != 1 || me->GetZoneId() != 405 ||
                (entry != NPC_AGED_KODO && entry != NPC_DYING_KODO && entry != NPC_ANCIENT_KODO) ||
                player->GetQuestStatus(QUEST_KODO) != QUEST_STATUS_INCOMPLETE ||
                player->GetQuestObjectiveData(QUEST_KODO, NPC_TAMED_KODO) >= 3 ||
                !player->HasItemCount(ITEM_KODO_KOMBOBULATOR, 1, false) ||
                player->HasAura(SPELL_KODO_KOMBO_PLAYER_BUFF) || me->HasAura(SPELL_KODO_KOMBO_DESPAWN_BUFF))
                return;

            auto attempt = player->GetQuestCancellationReceipt(QUEST_KODO);
            if (!attempt || !me->UpdateEntry(NPC_TAMED_KODO))
                return;

            _wildEntry = entry;
            _tamer = player->GetGUID();
            _attempt = std::move(attempt);
            me->CombatStop(true);
            me->DeleteThreatList();
            DoCast(me, SPELL_KODO_KOMBO_DESPAWN_BUFF, true);
            DoCast(player, SPELL_KODO_KOMBO_PLAYER_BUFF, true);
            if (!FindTamer())
            {
                RestoreWildKodo();
                return;
            }
            me->setActive(true);
            me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, me->GetFollowAngle());
        }

        bool Inspect(Player& player)
        {
            if (_delivered || FindTamer() != &player || !me->HasAura(SPELL_KODO_KOMBO_GOSSIP) ||
                !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE))
                return false;
            auto smeed = ObjectAccessor::GetCreature(*me, _smeed);
            if (!smeed || !smeed->IsAlive() || !me->IsWithinDistInMap(smeed, 10.0f))
                return false;

            int32 const before = player.GetQuestObjectiveData(QUEST_KODO, NPC_TAMED_KODO);
            player.TalkedToCreature(NPC_TAMED_KODO, me->GetGUID());
            if (player.GetQuestObjectiveData(QUEST_KODO, NPC_TAMED_KODO) <= before)
                return false;

            _delivered = true;
            player.RemoveAurasDueToSpell(SPELL_KODO_KOMBO_PLAYER_BUFF, me->GetGUID());
            me->DespawnOrUnsummon(60000);
            return true;
        }

    private:
        Player* FindTamer() const
        {
            if (!_attempt || _attempt->load(std::memory_order_acquire) ||
                me->GetEntry() != NPC_TAMED_KODO || !me->HasAura(SPELL_KODO_KOMBO_DESPAWN_BUFF))
                return nullptr;
            auto player = ObjectAccessor::GetPlayer(*me, _tamer);
            if (!player || !player->IsAlive() || !me->InSamePhase(player) ||
                player->GetQuestStatus(QUEST_KODO) != QUEST_STATUS_INCOMPLETE ||
                !player->GetAura(SPELL_KODO_KOMBO_PLAYER_BUFF, me->GetGUID()))
                return nullptr;
            return player;
        }

        void ClearEscort()
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _tamer))
                player->RemoveAurasDueToSpell(SPELL_KODO_KOMBO_PLAYER_BUFF, me->GetGUID());
            _attempt.reset();
            _tamer.Clear();
            _smeed.Clear();
            _wildEntry = 0;
            _delivered = false;
        }

        void RestoreWildKodo()
        {
            uint32 const entry = _wildEntry;
            ClearEscort();
            me->RemoveAurasDueToSpell(SPELL_KODO_KOMBO_GOSSIP);
            me->RemoveAurasDueToSpell(SPELL_KODO_KOMBO_DESPAWN_BUFF);
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            me->setActive(false);
            if (entry && me->IsAlive() && me->UpdateEntry(entry))
                me->GetMotionMaster()->MoveTargetedHome();
        }

        std::shared_ptr<QuestCancellationReceipt const> _attempt;
        ObjectGuid _tamer;
        ObjectGuid _smeed;
        uint32 _wildEntry = 0;
        bool _delivered = false;
    };

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        auto ai = CAST_AI(npc_aged_dying_ancient_kodoAI, creature->AI());
        if (ai && ai->Inspect(*player))
            player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_aged_dying_ancient_kodoAI(creature);
    }

};

/*######
## go_demon_portal
######*/

enum DemonPortal
{
    NPC_DEMON_GUARDIAN          = 11937,

    QUEST_PORTAL_OF_THE_LEGION  = 5581,
};

class go_demon_portal : public GameObjectScript
{
    public:
        go_demon_portal() : GameObjectScript("go_demon_portal") { }

        bool OnGossipHello(Player* player, GameObject* go)
        {
            if (player->GetQuestStatus(QUEST_PORTAL_OF_THE_LEGION) == QUEST_STATUS_INCOMPLETE && !go->FindNearestCreature(NPC_DEMON_GUARDIAN, 5.0f, true))
            {
                if (Creature* guardian = player->SummonCreature(NPC_DEMON_GUARDIAN, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), 0.0f, TEMPSUMMON_DEAD_DESPAWN, 0))
                    guardian->AI()->AttackStart(player);
            }

            return true;
        }
};

void AddSC_desolace()
{
    new npc_aged_dying_ancient_kodo();
    //new go_demon_portal();
}
