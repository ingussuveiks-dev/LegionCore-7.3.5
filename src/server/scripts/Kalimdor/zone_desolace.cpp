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
#include "ConditionMgr.h"
#include "DB2Stores.h"
#include "DesolaceVortexFlight.h"
#include "GameObjectAI.h"
#include "GameTime.h"
#include "Group.h"
#include "Item.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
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

namespace VortexFlight = DesolaceVortexFlight;

Position const VortexLanding{-431.5f, 2225.5f, 89.2f, 0.9f};
constexpr uint32 VortexGemCast = 67501;
constexpr uint32 VortexBoard = 67510;

class spell_desolace_raging_vortex_gem : public SpellScript
{
    PrepareSpellScript(spell_desolace_raging_vortex_gem);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        Item const* gem = GetCastItem();
        if (!gem || gem->GetEntry() != VortexFlight::Gem || !VortexFlight::CanStart(player))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto starter = GetCaster()->FindNearestCreature(VortexFlight::Starter, 18.0f);
        if (!starter || starter->GetDBTableGUIDLow() != VortexFlight::StarterSpawn || !player->IsWithinLOSInMap(starter))
            return SPELL_FAILED_NO_VALID_TARGETS;
        return SPELL_CAST_OK;
    }

    void Summon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Creature* starter = GetHitCreature();
        Player* player = GetCaster()->ToPlayer();
        if (starter && starter->GetDBTableGUIDLow() == VortexFlight::StarterSpawn && starter->IsAlive() &&
            VortexFlight::CanStart(player) && player->IsWithinDistInMap(starter, 18.0f))
            player->CastSpell(starter, VortexFlight::Summon, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_desolace_raging_vortex_gem::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_desolace_raging_vortex_gem::Summon, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

class npc_desolace_raging_vortex : public ScriptedAI
{
public:
    explicit npc_desolace_raging_vortex(Creature* creature) : ScriptedAI(creature) { }

    void OnCharmed(bool /*apply*/) override { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (!summoner || !summoner->IsPlayer() || !scope || scope->Owner != summoner->GetGUID() || !me->GetVehicleKit())
        {
            me->DespawnOrUnsummon(1);
            return;
        }

        _owner = summoner->GetGUID();
        me->SetPhaseMask(me->GetPhaseMask() | PHASEMASK_NORMAL, false);
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->CastSpell(me, 67505, true);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (!apply && seat == 0 && passenger->GetGUID() == _owner)
            _detached = true;
    }

    Player* GetActiveRider() const
    {
        Player* rider = VortexFlight::GetRider(me);
        return _stage == Stage::Attack && rider && rider->IsAlive() &&
            rider->GetQuestStatus(VortexFlight::Quest) == QUEST_STATUS_INCOMPLETE ? rider : nullptr;
    }

    void UpdateAI(uint32 diff) override
    {
        Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || !owner->IsAlive() || owner->IsBeingTeleported() || me->IsQuestObjectExpired() || _detached ||
            owner->FindQuestSlot(VortexFlight::Quest) >= MAX_QUEST_LOG_SIZE)
        {
            Close(owner);
            return;
        }

        Player* rider = VortexFlight::GetRider(me);
        if (_stage == Stage::Board)
        {
            if (rider)
            {
                rider->RemoveAurasDueToSpell(VortexGemCast);
                me->SetPhaseMask(PHASEMASK_NORMAL, false);
                me->RemovePhase(170);
                rider->SetClientControl(me, false);
                me->SetCanFly(true);
                me->SetDisableGravity(true);
                LaunchAttack(true);
                return;
            }
            if (_timer > diff)
                _timer -= diff;
            else if (_boardAttempts < 3 && !owner->GetVehicle() && owner->IsWithinDistInMap(me, 16.0f))
            {
                ++_boardAttempts;
                _timer = 1000;
                owner->CastCustomSpell(VortexBoard, SPELLVALUE_BASE_POINT0, 1, me, true);
            }
            else
                Close(owner);
            return;
        }

        if (!rider || me->movespline->GetId() != _spline)
        {
            Close(owner);
            return;
        }

        if (_stage == Stage::Return)
        {
            if (me->movespline->Finalized())
                Close(owner);
            return;
        }

        if (owner->GetQuestStatus(VortexFlight::Quest) == QUEST_STATUS_COMPLETE)
        {
            LaunchReturn(true);
            return;
        }
        if (me->movespline->Finalized())
        {
            if (_circuits < 3)
                LaunchAttack(false);
            else
                LaunchReturn(false);
            return;
        }
        if (_timer > diff)
            _timer -= diff;
        else
        {
            _timer = 800;
            me->CastSpell(me, VortexFlight::Knockback, true);
        }
    }

    void CalcExitVehiclePos(Position& position) override
    {
        position.Relocate(_stage == Stage::Return && _finished && me->movespline->Finalized() &&
            me->IsWithinDist3d(&VortexLanding, 4.0f) ? VortexLanding : VortexFlight::Ruin);
    }

    void Close(Player* rider)
    {
        if (rider && rider->GetVehicleBase() == me)
            rider->ExitVehicle();
        me->DespawnOrUnsummon(1);
    }

private:
    enum class Stage { Board, Attack, Return };

    void LaunchAttack(bool first)
    {
        Movement::PointsArray path;
        if (first)
        {
            path.emplace_back(-30.0f, 1196.0f, 146.0f);
            path.emplace_back(63.0f, 1223.0f, 197.0f);
        }
        // The surviving Nijel's Point air waypoints are stored as creature
        // placements. Cross the southern merchants before the northern circuit.
        path.emplace_back(94.0f, 1241.0f, 188.0f);
        path.emplace_back(135.0f, 1189.0f, 190.0f);
        path.emplace_back(186.0f, 1160.0f, 191.0f);
        path.emplace_back(192.0f, 1206.0f, 197.0f);
        for (uint32 guid : {173470u, 173472u, 173471u, 173479u, 173473u, 173478u, 173477u, 173475u, 173474u, 173476u})
        {
            CreatureData const* point = sObjectMgr->GetCreatureData(guid);
            if (!point || point->id != 35561 || point->mapid != VortexFlight::MapId)
            {
                TC_LOG_ERROR("scripts", "Rider on the Storm: missing Nijel's Point waypoint %u", guid);
                Close(ObjectAccessor::GetPlayer(*me, _owner));
                return;
            }
            path.emplace_back(point->posX, point->posY, point->posZ);
        }
        ++_circuits;
        _stage = Stage::Attack;
        Launch(path, 15.0f);
    }

    void LaunchReturn(bool complete)
    {
        Movement::PointsArray path;
        path.emplace_back(me->GetPositionX(), me->GetPositionY(), 275.0f);
        if (complete)
        {
            path.emplace_back(60.0f, 1575.0f, 275.0f);
            path.emplace_back(-338.0f, 2085.0f, 258.0f);
            path.emplace_back(-421.0f, 2230.0f, 152.0f);
            path.emplace_back(VortexLanding.GetPositionX(), VortexLanding.GetPositionY(), VortexLanding.GetPositionZ());
        }
        else
        {
            path.emplace_back(-36.0f, 1191.0f, 217.0f);
            path.emplace_back(VortexFlight::Ruin.GetPositionX(), VortexFlight::Ruin.GetPositionY(), VortexFlight::Ruin.GetPositionZ());
        }
        _stage = Stage::Return;
        _finished = complete;
        Launch(path, 30.0f);
    }

    void Launch(Movement::PointsArray& path, float speed)
    {
        path.insert(path.begin(), G3D::Vector3(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()));
        Movement::MoveSplineInit movement(*me);
        movement.MovebyPath(path);
        movement.SetFly();
        movement.SetUncompressed();
        movement.SetVelocity(speed);
        if (movement.Launch() > 0)
            _spline = me->movespline->GetId();
        else
        {
            TC_LOG_ERROR("scripts", "Rider on the Storm: could not launch the vortex flight spline");
            Close(ObjectAccessor::GetPlayer(*me, _owner));
        }
    }

    ObjectGuid _owner;
    Stage _stage = Stage::Board;
    uint32 _timer = 1;
    uint32 _spline = 0;
    uint8 _boardAttempts = 0;
    uint8 _circuits = 0;
    bool _detached = false;
    bool _finished = false;
};

class spell_desolace_vortex_strike : public SpellScript
{
    PrepareSpellScript(spell_desolace_vortex_strike);

    Player* GetRider() const
    {
        Creature* vortex = GetCaster()->ToCreature();
        auto controller = vortex && vortex->IsAIEnabled ? dynamic_cast<npc_desolace_raging_vortex*>(vortex->AI()) : nullptr;
        return controller ? controller->GetActiveRider() : nullptr;
    }

    SpellCastResult CheckCast()
    {
        if (!GetRider())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        if (GetSpellInfo()->Id == VortexFlight::Flashfire)
        {
            Unit* target = GetExplTargetUnit();
            if (!VortexFlight::IsTarget(target ? target->ToCreature() : nullptr, VortexFlight::Merchant) || !target->IsAlive())
                return SPELL_FAILED_BAD_TARGETS;
        }
        return SPELL_CAST_OK;
    }

    void FilterKnockback(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !VortexFlight::IsTarget(target->ToCreature(), VortexFlight::Defender); });
    }

    void Burn(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Player* rider = GetRider();
        Creature* target = GetHitCreature();
        bool const flashfire = GetSpellInfo()->Id == VortexFlight::Flashfire;
        if (!rider || !VortexFlight::IsTarget(target, flashfire ? VortexFlight::Merchant : VortexFlight::Defender) ||
            !target->IsAlive() || !GetCaster()->InSamePhase(target) || !GetCaster()->IsWithinLOSInMap(target))
            return;

        uint32 const health = std::max(target->GetHealth(), target->GetHealth(rider));
        uint32 const corpseDelay = target->GetCorpseDelay();
        if (flashfire)
            target->SetCorpseDelay(6);
        GetCaster()->DealDamage(target, health, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, GetSpellInfo());
        if (flashfire)
            target->SetCorpseDelay(corpseDelay);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_desolace_vortex_strike::CheckCast);
        if (m_scriptSpellId == VortexFlight::Flashfire)
            OnEffectHitTarget += SpellEffectFn(spell_desolace_vortex_strike::Burn, EFFECT_0, SPELL_EFFECT_DUMMY);
        else
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_desolace_vortex_strike::FilterKnockback, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
            OnEffectHitTarget += SpellEffectFn(spell_desolace_vortex_strike::Burn, EFFECT_1, SPELL_EFFECT_DUMMY);
        }
    }
};

class player_desolace_raging_vortex : public PlayerScript
{
public:
    player_desolace_raging_vortex() : PlayerScript("player_desolace_raging_vortex") { }

    void OnBeforeLogout(Player* player) override
    {
        Creature* vortex = player->GetVehicleCreatureBase();
        if (!vortex || vortex->GetEntry() != VortexFlight::Vortex || !vortex->IsAIEnabled || VortexFlight::GetRider(vortex) != player)
            return;
        if (auto controller = dynamic_cast<npc_desolace_raging_vortex*>(vortex->AI()))
        {
            Position exit;
            controller->CalcExitVehiclePos(exit);
            controller->Close(player);
            player->GetMap()->PlayerRelocation(player, exit.GetPositionX(), exit.GetPositionY(), exit.GetPositionZ(), exit.GetOrientation());
        }
    }
};

constexpr uint32 Desolace = 405;
constexpr uint32 GoingDeep = 14260;
constexpr uint32 WetterThanWet = 14264;
constexpr uint32 DeepImpact = 14268;
constexpr uint32 MysterySolved = 14282;
constexpr uint32 SlitherbladeCharm = 49064;
constexpr uint32 SlitherbladeTrident = 49088;
constexpr uint32 SlitherbladeStaff = 49092;
constexpr uint32 AncientRubble = 195652;
constexpr uint32 NagaMale = 68086;
constexpr uint32 NagaFemale = 68165;
constexpr uint32 NagaBreath = 68121;

bool CanWearSlitherbladeDisguise(Player const* player)
{
    return player && player->IsAlive() && player->GetMapId() == 1 && player->GetZoneId() == Desolace &&
        !player->GetQuestRewardStatus(MysterySolved) && (player->IsActiveQuest(GoingDeep) ||
        player->GetQuestRewardStatus(GoingDeep) || player->IsActiveQuest(WetterThanWet) ||
        player->IsActiveQuest(DeepImpact) || player->IsActiveQuest(MysterySolved));
}

bool IsSlitherbladeNaga(Player const* player)
{
    return player && player->HasAura(NagaBreath) && (player->HasAura(NagaMale) || player->HasAura(NagaFemale));
}

class spell_desolace_slitherblade_charm : public SpellScript
{
    PrepareSpellScript(spell_desolace_slitherblade_charm);

    SpellCastResult CheckCast()
    {
        Item const* charm = GetCastItem();
        return charm && charm->GetEntry() == SlitherbladeCharm && CanWearSlitherbladeDisguise(GetCaster()->ToPlayer()) ?
            SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void ApplyDisguise(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (Player* player = GetHitPlayer(); player && CanWearSlitherbladeDisguise(player))
        {
            bool const female = player->getGender() == GENDER_FEMALE;
            player->RemoveAurasDueToSpell(female ? NagaMale : NagaFemale);
            player->CastSpell(player, female ? NagaFemale : NagaMale, true);
        }
    }

    void CheckDisguiseCredit(SpellEffIndex index)
    {
        if (!IsSlitherbladeNaga(GetHitPlayer()))
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_desolace_slitherblade_charm::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_desolace_slitherblade_charm::ApplyDisguise, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget += SpellEffectFn(spell_desolace_slitherblade_charm::CheckDisguiseCredit, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }
};

class spell_desolace_slitherblade_disguise : public AuraScript
{
    PrepareAuraScript(spell_desolace_slitherblade_disguise);

    void CheckArea(uint32 diff, AuraEffect* /*effect*/)
    {
        if (diff < _timer)
        {
            _timer -= diff;
            return;
        }
        _timer = 1000;
        if (Unit* target = GetUnitOwner(); target && !CanWearSlitherbladeDisguise(target->ToPlayer()))
            target->RemoveAurasDueToSpell(GetId());
    }

    void Register() override
    {
        OnEffectUpdate += AuraEffectUpdateFn(spell_desolace_slitherblade_disguise::CheckArea, EFFECT_0, SPELL_AURA_TRANSFORM);
    }

private:
    uint32 _timer = 1000;
};

class spell_desolace_naga_breath : public AuraScript
{
    PrepareAuraScript(spell_desolace_naga_breath);

    // The native kill reward dispatch checks the actual Servant and each
    // recipient's disguise. This generic Kill proc has no victim restriction.
    bool CheckKill(ProcEventInfo& /*event*/) { return false; }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_desolace_naga_breath::CheckKill);
    }
};

class condition_desolace_missing_slitherblade_charm : public ConditionScript
{
public:
    condition_desolace_missing_slitherblade_charm() : ConditionScript("condition_desolace_missing_slitherblade_charm") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        Player const* player = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr;
        return CanWearSlitherbladeDisguise(player) && !player->HasItemCount(SlitherbladeCharm, 1, true);
    }
};

class npc_desolace_valishj : public CreatureScript
{
public:
    npc_desolace_valishj() : CreatureScript("npc_desolace_valishj") { }

    bool OnGossipHello(Player* player, Creature* valishj) override
    {
        if (!NeedsTrident(player, valishj))
            return false;
        player->PrepareGossipMenu(valishj, valishj->GetCreatureTemplate()->GossipMenuId, true);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "I need another Slitherblade Trident.", GOSSIP_SENDER_MAIN, 94326);
        player->SendPreparedGossip(valishj);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* valishj, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != 94326 || !NeedsTrident(player, valishj))
            return false;
        valishj->CastSpell(player, action, true);
        player->CLOSE_GOSSIP_MENU();
        return true;
    }

private:
    static bool NeedsTrident(Player* player, Creature const* valishj)
    {
        return valishj->GetDBTableGUIDLow() == 175794 && CanWearSlitherbladeDisguise(player) && IsSlitherbladeNaga(player) &&
            player->GetQuestStatus(WetterThanWet) == QUEST_STATUS_INCOMPLETE && !player->HasItemCount(SlitherbladeTrident, 1, true);
    }
};

class go_desolace_ancient_rubble : public GameObjectAI
{
public:
    explicit go_desolace_ancient_rubble(GameObject* object) : GameObjectAI(object) { }

    bool CanShatter(Player const* player) const
    {
        auto prior = _shattered.find(player->GetGUID());
        return go->GetDBTableGUIDLow() && go->isSpawned() && player->InSamePhase(go) && player->IsWithinLOSInMap(go) &&
            (prior == _shattered.end() || IsElapsed(prior->second, GameTime::GetGameTime()));
    }

    void Shatter(Player* player)
    {
        if (!CanShatter(player))
            return;

        auto attempt = player->GetQuestCancellationReceipt(DeepImpact);
        if (!attempt)
            return;

        constexpr float offsets[4][2] = {{1.3f, 0.6f}, {-1.0f, 1.0f}, {0.5f, -1.3f}, {-0.9f, -1.0f}};
        std::array<std::unique_ptr<GameObject>, 4> fragments;
        Map* map = go->GetMap();
        auto const guidGenerator = sObjectMgr->GetGenerator<HighGuid::GameObject>();
        for (size_t index = 0; index != fragments.size(); ++index)
        {
            Position pos = go->GetPosition();
            pos.m_positionX += offsets[index][0];
            pos.m_positionY += offsets[index][1];
            auto fragment = std::make_unique<GameObject>();
            if (!fragment->Create(guidGenerator->Generate(), 195656 + uint32(index), map, go->GetPhaseMask(), pos,
                G3D::Quat(0, 0, 0, 1), 100, GO_STATE_READY))
                return;

            fragment->SetPhaseId(go->GetPhases(), false);
            fragment->SetSpellId(68202 + uint32(index));
            fragment->SetRespawnTime(FragmentLifetime);
            player->BindQuestObject(DeepImpact, fragment.get());
            if (!fragment->EnableQuestScopedCollision())
                return;
            fragment->loot.SetGUID(ObjectGuid::Create<HighGuid::LootObject>(map->GetId(), fragment->GetEntry(),
                sObjectMgr->GetGenerator<HighGuid::LootObject>()->Generate()));
            fragment->SetLootState(GO_READY);
            fragments[index] = std::move(fragment);
        }

        std::array<GameObject*, 4> published = {};
        for (size_t index = 0; index != fragments.size(); ++index)
        {
            auto& fragment = fragments[index];
            player->AddGameObject(fragment.get());
            if (!map->AddToMap(fragment.get()))
            {
                player->RemoveGameObject(fragment.get(), false);
                for (GameObject* existing : published)
                    if (existing)
                        player->RemoveGameObject(existing, true);
                TC_LOG_WARN("scripts", "Deep Impact: failed to publish the fragments from rubble spawn %u", uint32(go->GetDBTableGUIDLow()));
                return;
            }
            published[index] = fragment.release();
        }

        time_t const now = GameTime::GetGameTime();
        for (auto itr = _shattered.begin(); itr != _shattered.end();)
            if (IsElapsed(itr->second, now))
                itr = _shattered.erase(itr);
            else
                ++itr;
        _shattered[player->GetGUID()] = {now + FragmentLifetime, attempt};
        player->CastSpell(player, 68191, true);
    }

private:
    static constexpr uint32 FragmentLifetime = 120;

    struct ShatteredPile
    {
        time_t Expires;
        std::weak_ptr<QuestCancellationReceipt const> Attempt;
    };

    static bool IsElapsed(ShatteredPile const& pile, time_t now)
    {
        auto attempt = pile.Attempt.lock();
        return pile.Expires <= now || !attempt || attempt->load();
    }

    std::unordered_map<ObjectGuid, ShatteredPile> _shattered;
};

class spell_desolace_shatter_rubble : public SpellScript
{
    PrepareSpellScript(spell_desolace_shatter_rubble);

    GameObject* FindRubble(Player* player)
    {
        if (!CanWearSlitherbladeDisguise(player) || !IsSlitherbladeNaga(player) ||
            player->GetQuestStatus(DeepImpact) != QUEST_STATUS_INCOMPLETE || !player->HasItemCount(SlitherbladeStaff, 1, false))
            return nullptr;

        std::list<GameObject*> piles;
        player->GetGameObjectListWithEntryInGrid(piles, AncientRubble, GetSpellInfo()->GetMaxRange(true, player));
        GameObject* nearest = nullptr;
        for (GameObject* pile : piles)
            if (auto* controller = dynamic_cast<go_desolace_ancient_rubble*>(pile->AI()); controller && controller->CanShatter(player) &&
                (!nearest || player->GetDistanceOrder(pile, nearest)))
                nearest = pile;
        return nearest;
    }

    SpellCastResult CheckCast()
    {
        return FindRubble(GetCaster()->ToPlayer()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectRubble(WorldObject*& target)
    {
        target = FindRubble(GetCaster()->ToPlayer());
    }

    void ShatterRubble(SpellEffIndex /*index*/)
    {
        if (GameObject* rubble = GetHitGObj())
            if (auto* controller = dynamic_cast<go_desolace_ancient_rubble*>(rubble->AI()))
                controller->Shatter(GetCaster()->ToPlayer());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_desolace_shatter_rubble::CheckCast);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_desolace_shatter_rubble::SelectRubble, EFFECT_0, TARGET_GAMEOBJECT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_desolace_shatter_rubble::ShatterRubble, EFFECT_0, SPELL_EFFECT_DUMMY);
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
    RegisterSpellScript(spell_desolace_raging_vortex_gem);
    RegisterCreatureAI(npc_desolace_raging_vortex);
    RegisterSpellScript(spell_desolace_vortex_strike);
    new player_desolace_raging_vortex();
    RegisterSpellScript(spell_desolace_slitherblade_charm);
    RegisterAuraScript(spell_desolace_slitherblade_disguise);
    RegisterAuraScript(spell_desolace_naga_breath);
    new condition_desolace_missing_slitherblade_charm();
    new npc_desolace_valishj();
    RegisterGameObjectAI(go_desolace_ancient_rubble);
    RegisterSpellScript(spell_desolace_shatter_rubble);
}
