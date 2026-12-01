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
#include "DB2Stores.h"
#include "GameObjectAI.h"
#include "Group.h"
#include "Item.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "QuestData.h"
#include "QuestItemObjectUse.h"
#include "QuestObjectScope.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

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

namespace
{
constexpr uint32 DemonPortalGuardian = 11937;

struct go_desolace_demon_portal : GameObjectAI
{
    explicit go_desolace_demon_portal(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        auto binding = QuestItemObjectUse::ForObject(go->GetEntry());
        if (_guardian || !binding || !QuestItemObjectUse::CanUse(go, player, *binding))
            return true;

        uint32 const quest = QuestItemObjectUse::ActiveQuest(player, *binding);
        Position const position = go->GetPosition();
        Map* map = go->GetMap();
        auto guardian = std::make_unique<TempSummon>(nullptr, player, false);
        if (!guardian->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, go->GetPhaseMask(),
            DemonPortalGuardian, 0, 0, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        {
            TC_LOG_ERROR("scripts", "Portals of the Legion: failed to create the guardian for portal %u", go->GetEntry());
            return true;
        }
        guardian->SetHomePosition(position);
        guardian->SetPhaseId(go->GetPhases(), false);
        player->BindQuestObject(quest, guardian.get(), false);
        if (Group* group = player->GetGroup())
            for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                if (Player* member = reference->getSource(); member && member != player &&
                    member->IsInMap(go) && member->InSamePhase(go) && QuestItemObjectUse::ActiveQuest(member, *binding) &&
                    member->IsAtGroupRewardDistance(go))
                    guardian->AddPlayerInPersonnalVisibilityList(member->GetGUID());
        guardian->InitStats(120000);
        guardian->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        if (!map->AddToMap(static_cast<Creature*>(guardian.get())))
        {
            TC_LOG_ERROR("scripts", "Portals of the Legion: failed to publish the guardian for portal %u", go->GetEntry());
            return true;
        }

        auto* published = guardian.release();
        _guardian = published->GetGUID();
        published->InitSummon();
        if (published->AI())
            published->AI()->AttackStart(player);
        return false;
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!_guardian)
            return;
        Creature const* guardian = ObjectAccessor::GetCreature(*go, _guardian);
        if (guardian && guardian->IsAlive() && !guardian->IsQuestObjectExpired())
            return;

        _guardian.Clear();
        go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
        if (guardian && !guardian->IsAlive() && !guardian->IsQuestObjectExpired())
            go->SetLootState(GO_JUST_DEACTIVATED);
        else
        {
            go->SetGoState(GO_STATE_READY);
            go->SetLootState(GO_READY);
        }
    }

private:
    ObjectGuid _guardian;
};

constexpr uint32 PalaceArrival = 14195;
constexpr uint32 Firestarter = 14196;
constexpr uint32 RiderOnTheStorm = 14198;
constexpr uint32 Sargeron = 603;
constexpr uint32 ElunesReflection = 67404;
constexpr uint32 VortexGem = 48110;
constexpr uint32 RagingVortexGem = 48249;
constexpr uint32 VortexSummon = 67410;
constexpr uint32 WispyVortex = 35386;
constexpr uint32 VortexCredit = 67431;
constexpr uint32 DiscipleOfElune = 35384;

bool InSargeron(Player const* player)
{
    return player && player->IsAlive() && player->GetMapId() == 1 && player->GetAreaId() == Sargeron;
}

class go_desolace_vortex_runestone : public GameObjectScript
{
public:
    go_desolace_vortex_runestone() : GameObjectScript("go_desolace_vortex_runestone") { }

    bool OnGossipHello(Player* player, GameObject* runestone) override
    {
        if (!CanUse(player, runestone))
            return false;

        uint32 const action = MissingGem(player);
        if (!action)
            return false;

        player->PrepareGossipMenu(runestone, runestone->GetGOInfo()->questgiver.gossipID);
        auto text = sBroadcastTextStore.LookupEntry(action == 67432 ? 35564 : 35695);
        if (!text)
            return false;
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(text, player->GetSession()->GetSessionDbLocaleIndex()),
            GOSSIP_SENDER_MAIN, action);
        player->SendPreparedGossip(runestone);
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* runestone, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || !CanUse(player, runestone) || !action || action != MissingGem(player))
            return false;

        runestone->CastSpell(player, action);
        player->CLOSE_GOSSIP_MENU();
        return true;
    }

private:
    static bool CanUse(Player* player, GameObject const* runestone)
    {
        return InSargeron(player) && runestone->GetDBTableGUIDLow() == 53977 && runestone->isSpawned() &&
            runestone->IsWithinDistInMap(player, runestone->GetInteractionDistance()) && runestone->IsWithinLOSInMap(player);
    }

    static uint32 MissingGem(Player* player)
    {
        if (player->GetQuestStatus(Firestarter) == QUEST_STATUS_INCOMPLETE && !player->HasItemCount(VortexGem, 1, true))
            return 67432;
        if (player->GetQuestStatus(RiderOnTheStorm) == QUEST_STATUS_INCOMPLETE && !player->HasItemCount(RagingVortexGem, 1, true))
            return 67500;
        return 0;
    }
};

class npc_desolace_palace_arrival : public ScriptedAI
{
public:
    explicit npc_desolace_palace_arrival(Creature* creature) : ScriptedAI(creature)
    {
        SetCanSeeEvenInPassiveMode(true);
    }

    void MoveInLineOfSight(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (InSargeron(player) && player->GetQuestStatus(PalaceArrival) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestObjectiveData(PalaceArrival, me->GetEntry()) && me->IsWithinDistInMap(player, 20.0f) && me->IsWithinLOSInMap(player))
            me->CastSpell(player, 67405, true);
    }
};

class npc_desolace_wispy_vortex : public ScriptedAI
{
public:
    explicit npc_desolace_wispy_vortex(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* owner) override
    {
        Player* player = owner->ToPlayer();
        if (!InSargeron(player) || player->GetQuestStatus(Firestarter) != QUEST_STATUS_INCOMPLETE ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != VortexSummon)
        {
            me->DespawnOrUnsummon();
            return;
        }

        _owner = player->GetGUID();
        player->BindQuestObject(Firestarter, me);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        me->CastSpell(me, 67409, true);
        me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, me->GetFollowAngle());
    }

    void Absorb(Player* player, Creature const* disciple)
    {
        if (_owner != player->GetGUID() || me->IsQuestObjectExpired() || !me->IsAlive() || disciple->IsAlive() ||
            !me->IsWithinDistInMap(disciple, 25.0f) || !me->IsWithinLOSInMap(disciple) || _seventhDeath)
            return;

        uint32 const stageVisuals[] = {67412, 67421, 67422, 67423, 67425};
        if (_absorbed < std::size(stageVisuals))
        {
            me->CastSpell(me, stageVisuals[_absorbed], true);
            me->SetObjectScale(_initialScale * (1.0f + 0.20f * (_absorbed + 1)));
        }

        if (++_absorbed == 7)
        {
            _seventhDeath = true;
            me->CastSpell(player, VortexCredit, true);
            if (player->GetQuestObjectiveData(Firestarter, 35392))
                me->DespawnOrUnsummon(1000);
            else
            {
                --_absorbed;
                _seventhDeath = false;
                TC_LOG_WARN("scripts", "Firestarter: the native 67431 credit was not acknowledged after seven Disciple deaths");
            }
        }
    }

    void InitializeAI() override
    {
        ScriptedAI::InitializeAI();
        _initialScale = me->GetObjectScale();
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!InSargeron(player) || !me->IsWithinDistInMap(player, 60.0f) || me->IsQuestObjectExpired() ||
            (!_seventhDeath && player->GetQuestStatus(Firestarter) != QUEST_STATUS_INCOMPLETE))
            me->DespawnOrUnsummon();
    }

private:
    ObjectGuid _owner;
    float _initialScale = 1.0f;
    uint8 _absorbed = 0;
    bool _seventhDeath = false;
};

Creature* FindFirestarterVortex(Player* player)
{
    for (ObjectGuid const& guid : *player->GetSummonList(WispyVortex))
        if (Creature* vortex = ObjectAccessor::GetCreature(*player, guid); vortex && vortex->IsAlive() && !vortex->IsQuestObjectExpired())
            return vortex;
    return nullptr;
}

class npc_desolace_disciple_of_elune : public ScriptedAI
{
public:
    explicit npc_desolace_disciple_of_elune(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* killer) override
    {
        Player* owner = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!owner || !me->IsDamageEnoughForLootingAndReward())
            return;

        if (Player* recipient = me->GetLootRecipient())
            owner = recipient;
        auto absorb = [&](Player* player)
        {
            Quest const* quest = sQuestDataStore->GetQuestTemplate(Firestarter);
            if (!quest || !InSargeron(player) || !player->CanContact() || !player->InSamePhase(me) || !player->HasAura(ElunesReflection) ||
                player->GetQuestStatus(Firestarter) != QUEST_STATUS_INCOMPLETE || !player->IsAtGroupRewardDistance(me) ||
                (player->GetGroup() && player->GetGroup()->isRaidGroup() && !quest->IsAllowedInRaid(me->GetMap()->GetDifficultyID())))
                return;

            if (Creature* vortex = FindFirestarterVortex(player))
                if (auto* controller = dynamic_cast<npc_desolace_wispy_vortex*>(vortex->AI()))
                    controller->Absorb(player, me);
        };

        if (Group* group = owner->GetGroup())
            for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
                absorb(reference->getSource());
        else
            absorb(owner);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

class spell_desolace_vortex_gem : public SpellScript
{
    PrepareSpellScript(spell_desolace_vortex_gem);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        Item const* gem = GetCastItem();
        if (!InSargeron(player) || !gem || gem->GetEntry() != VortexGem || !player->HasAura(ElunesReflection) ||
            player->GetQuestStatus(Firestarter) != QUEST_STATUS_INCOMPLETE || FindFirestarterVortex(player))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_desolace_vortex_gem::CheckCast);
    }
};
}

void AddSC_desolace()
{
    new npc_aged_dying_ancient_kodo();
    RegisterGameObjectAI(go_desolace_demon_portal);
    new go_desolace_vortex_runestone();
    RegisterCreatureAI(npc_desolace_palace_arrival);
    RegisterCreatureAI(npc_desolace_wispy_vortex);
    RegisterCreatureAI(npc_desolace_disciple_of_elune);
    RegisterSpellScript(spell_desolace_vortex_gem);
}
