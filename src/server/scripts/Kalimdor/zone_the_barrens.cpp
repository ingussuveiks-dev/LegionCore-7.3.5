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
SDName: The_Barrens
SD%Complete: 90
SDComment: Quest support: 863
SDCategory: Barrens
EndScriptData */

/* ContentData
npc_wizzlecrank_shredder
EndContentData */

#include "BaeldunRescue.h"
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Frazzlecraz.h"
#include "GossipDef.h"
#include "Group.h"
#include "HonoringDead.h"
#include "Item.h"
#include "Map.h"
#include "MarleyFlight.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "QuestData.h"
#include "QuestItemChestAI.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

/*#####
## npc_wizzlecrank_shredder
#####*/

enum Wizzlecrank
{
    SAY_START           = -1000298,
    SAY_STARTUP1        = -1000299,
    SAY_STARTUP2        = -1000300,
    SAY_MERCENARY       = -1000301,
    SAY_PROGRESS_1      = -1000302,
    SAY_PROGRESS_2      = -1000303,
    SAY_PROGRESS_3      = -1000304,
    SAY_END             = -1000305,

    QUEST_ESCAPE        = 863,
    FACTION_RATCHET     = 637,
    NPC_PILOT_WIZZ      = 3451,
    NPC_MERCENARY       = 3282,
};

class npc_wizzlecrank_shredder : public CreatureScript
{
public:
    npc_wizzlecrank_shredder() : CreatureScript("npc_wizzlecrank_shredder") { }

    struct npc_wizzlecrank_shredderAI : public npc_escortAI
    {
        npc_wizzlecrank_shredderAI(Creature* creature) : npc_escortAI(creature)
        {
            IsPostEvent = false;
            PostEventTimer = 1000;
            PostEventCount = 0;
        }

        bool IsPostEvent;
        uint32 PostEventTimer;
        uint32 PostEventCount;

        void Reset()
        {
            if (!HasEscortState(STATE_ESCORT_ESCORTING))
            {
                if (me->getStandState() == UNIT_STAND_STATE_DEAD)
                     me->SetStandState(UNIT_STAND_STATE_STAND);

                IsPostEvent = false;
                PostEventTimer = 1000;
                PostEventCount = 0;
            }
        }

        void WaypointReached(uint32 waypointId)
        {
            switch (waypointId)
            {
                case 0:
                    DoScriptText(SAY_STARTUP1, me);
                    break;
                case 9:
                    SetRun(false);
                    break;
                case 17:
                    if (Creature* temp = me->SummonCreature(NPC_MERCENARY, 1128.489f, -3037.611f, 92.701f, 1.472f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 120000))
                    {
                        DoScriptText(SAY_MERCENARY, temp);
                        me->SummonCreature(NPC_MERCENARY, 1160.172f, -2980.168f, 97.313f, 3.690f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 120000);
                    }
                    break;
                case 24:
                    IsPostEvent = true;
                    break;
            }
        }

        void WaypointStart(uint32 PointId)
        {
            Player* player = GetPlayerForEscort();

            if (!player)
                return;

            switch (PointId)
            {
                case 9:
                    DoScriptText(SAY_STARTUP2, me, player);
                    break;
                case 18:
                    DoScriptText(SAY_PROGRESS_1, me, player);
                    SetRun();
                    break;
            }
        }

        void JustSummoned(Creature* summoned)
        {
            if (summoned->GetEntry() == NPC_PILOT_WIZZ)
                me->SetStandState(UNIT_STAND_STATE_DEAD);

            if (summoned->GetEntry() == NPC_MERCENARY)
                summoned->AI()->AttackStart(me);
        }

        void UpdateEscortAI(const uint32 Diff)
        {
            if (!UpdateVictim())
            {
                if (IsPostEvent)
                {
                    if (PostEventTimer <= Diff)
                    {
                        switch (PostEventCount)
                        {
                            case 0:
                                DoScriptText(SAY_PROGRESS_2, me);
                                break;
                            case 1:
                                DoScriptText(SAY_PROGRESS_3, me);
                                break;
                            case 2:
                                DoScriptText(SAY_END, me);
                                break;
                            case 3:
                                if (Player* player = GetPlayerForEscort())
                                {
                                    player->GroupEventHappens(QUEST_ESCAPE, me);
                                    me->SummonCreature(NPC_PILOT_WIZZ, 0.0f, 0.0f, 0.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 180000);
                                }
                                break;
                        }

                        ++PostEventCount;
                        PostEventTimer = 5000;
                    }
                    else
                        PostEventTimer -= Diff;
                }

                return;
            }

            DoMeleeAttackIfReady();
        }
    };

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest)
    {
        if (quest->GetQuestId() == QUEST_ESCAPE)
        {
            creature->setFaction(FACTION_RATCHET);
            if (npc_escortAI* pEscortAI = CAST_AI(npc_wizzlecrank_shredder::npc_wizzlecrank_shredderAI, creature->AI()))
                pEscortAI->Start(true, false, player->GetGUID());
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_wizzlecrank_shredderAI(creature);
    }

};

namespace CrossroadsDelivery
{
    constexpr uint32 QuestId = 13975;
    constexpr uint32 Credit = 65892;
    constexpr uint32 Sweeper = 46714;
    constexpr uint32 Rocco = 34578;
    constexpr uint32 Kodo = 34577;
    constexpr uint32 SummonKodo = 65662;
    constexpr uint32 Raider = 34594;
    constexpr uint32 ArrivalPoint = 23;
    constexpr int8 RiderSeat = 0;
    Position const Arrival{-453.165f, -2652.06f, 95.5692f, 0.0f};

    bool HasDelivery(Player const* player)
    {
        return player && player->IsAlive() && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            player->HasItemCount(Sweeper, 1, false);
    }

    Creature const* FindKodo(Player* player)
    {
        for (ObjectGuid const& guid : *player->GetSummonList(Kodo))
            if (Creature const* kodo = ObjectAccessor::GetCreature(*player, guid))
                if (kodo->IsAlive() && kodo->HasQuestObjectScope() && !kodo->IsQuestObjectExpired())
                    return kodo;
        return nullptr;
    }
}

struct npc_barrens_rocco_delivery : SmartAI
{
    explicit npc_barrens_rocco_delivery(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        using namespace CrossroadsDelivery;
        if (menu != Rocco || option != 0 || !HasDelivery(player) || player->GetVehicle() ||
            player->GetQuestObjectiveData(QuestId, Credit) || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE))
            return;

        player->PlayerTalkClass->SendCloseGossip();
        if (!FindKodo(player) && player->CastSpell(player, SummonKodo, true) == SPELL_CAST_OK && FindKodo(player))
            SmartAI::sGossipSelect(player, menu, option);
    }
};

struct npc_barrens_delivery_kodo : SmartAI
{
    explicit npc_barrens_delivery_kodo(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        using namespace CrossroadsDelivery;
        auto player = summoner->ToPlayer();
        if (!HasDelivery(player) || !me->HasQuestObjectScope() ||
            me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonKodo)
        {
            me->DespawnOrUnsummon(1);
            return;
        }

        _rider = player->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        SetAutoAttack(false);
        SetCombatMove(false);
        SmartAI::IsSummonedBy(summoner);
    }

    bool CanBoard(Player const* player) const
    {
        using namespace CrossroadsDelivery;
        auto vehicle = me->GetVehicleKit();
        return !_boarded && !_arrived && me->IsAlive() && !me->IsQuestObjectExpired() && vehicle &&
            vehicle->HasEmptySeat(RiderSeat) && HasDelivery(player) && player->GetGUID() == _rider &&
            !player->GetQuestObjectiveData(QuestId, Credit) && !player->GetVehicle() &&
            !me->HasAuraTypeWithCaster(SPELL_AURA_CONTROL_VEHICLE, _rider);
    }

    bool HasActiveRider() const
    {
        using namespace CrossroadsDelivery;
        auto vehicle = me->GetVehicleKit();
        auto passenger = vehicle ? vehicle->GetPassenger(RiderSeat) : nullptr;
        return _boarded && !_arrived && !me->IsQuestObjectExpired() && passenger &&
            passenger->GetGUID() == _rider && HasDelivery(passenger->ToPlayer());
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        using namespace CrossroadsDelivery;
        if (passenger->GetGUID() != _rider || seat != RiderSeat || (apply && !HasDelivery(passenger->ToPlayer())))
        {
            if (apply)
            {
                auto guid = passenger->GetGUID();
                me->AddDelayedEvent(1, [kodo = me, guid] {
                    if (Unit* rider = ObjectAccessor::GetUnit(*kodo, guid))
                        if (rider->GetVehicleBase() == kodo)
                            rider->ExitVehicle();
                });
            }
            return;
        }

        if (!apply)
        {
            if (_boarded && !_arrived)
                me->DespawnOrUnsummon(1);
            _boarded = false;
            return;
        }

        if (_boarded || _arrived || me->IsQuestObjectExpired())
            return;
        _boarded = true;
        SmartAI::PassengerBoarded(passenger, seat, true);
        if (!HasEscortState(SMART_ESCORT_ESCORTING))
        {
            TC_LOG_WARN("scripts", "Caravan delivery: kodo 34577 could not start its native waypoint path");
            me->DespawnOrUnsummon(1);
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        using namespace CrossroadsDelivery;
        if (point == ArrivalPoint && type == POINT_MOTION_TYPE && HasEscortState(SMART_ESCORT_ESCORTING) &&
            me->GetExactDist(&Arrival) < 4.0f && HasActiveRider())
        {
            auto player = me->GetVehicleKit()->GetPassenger(RiderSeat)->ToPlayer();
            player->KilledMonsterCredit(Credit);
            if (player->GetQuestObjectiveData(QuestId, Credit))
            {
                _arrived = true;
                // The legacy quest-event effect marks every objective. The
                // real delivery only completes after seated arrival and credit.
                player->CompleteQuest(QuestId);
            }
        }

        SmartAI::MovementInform(type, point);
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace CrossroadsDelivery;
        if (!_arrived)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _rider);
            if (!HasDelivery(player) || me->IsQuestObjectExpired() || (_boarded && !HasActiveRider()) ||
                (!_boarded && _mountWindow <= diff))
            {
                me->DespawnOrUnsummon(1);
                return;
            }
            if (!_boarded)
                _mountWindow -= diff;
        }
        SmartAI::UpdateAI(diff);
    }

private:
    ObjectGuid _rider;
    uint32 _mountWindow = 45000;
    bool _boarded = false;
    bool _arrived = false;
};

class condition_barrens_delivery_rider : public ConditionScript
{
public:
    condition_barrens_delivery_rider() : ConditionScript("condition_barrens_delivery_rider") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto actor = source.mConditionTargets[1] ? source.mConditionTargets[1]->ToCreature() : nullptr;
        auto ai = actor && actor->IsAIEnabled ? CAST_AI(npc_barrens_delivery_kodo, actor->AI()) : nullptr;
        return ai && ai->CanBoard(source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr);
    }
};

class player_barrens_delivery_recovery : public PlayerScript
{
public:
    player_barrens_delivery_recovery() : PlayerScript("player_barrens_delivery_recovery") { }

    void OnLogin(Player* player) override
    {
        using namespace CrossroadsDelivery;
        if (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !player->GetQuestRewardStatus(QuestId) &&
            player->GetQuestObjectiveData(QuestId, Credit) < 1)
            player->IncompleteQuest(QuestId);
    }
};

class spell_barrens_delivery_sweeper : public SpellScript
{
    PrepareSpellScript(spell_barrens_delivery_sweeper);

    SpellCastResult CheckCast()
    {
        using namespace CrossroadsDelivery;
        if (GetCaster()->GetEntry() != Kodo)
            return SPELL_CAST_OK;

        auto ai = CAST_AI(npc_barrens_delivery_kodo, GetCaster()->GetAI());
        if (!ai || !ai->HasActiveRider())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        if (m_scriptSpellId == 96791)
        {
            Unit* target = GetExplTargetUnit();
            if (!target || target->GetEntry() != Raider)
                return SPELL_FAILED_BAD_TARGETS;
        }
        else if (!FindRaider())
            return SPELL_FAILED_NO_VALID_TARGETS;
        return SPELL_CAST_OK;
    }

    Creature* FindRaider()
    {
        auto caster = GetCaster();
        auto target = caster->FindNearestCreature(CrossroadsDelivery::Raider,
            GetSpellInfo()->GetMaxRange(false, caster), true);
        return target && caster->IsWithinLOSInMap(target) ? target : nullptr;
    }

    void SelectRaider(WorldObject*& target)
    {
        if (GetCaster()->GetEntry() == CrossroadsDelivery::Kodo)
            target = FindRaider();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_barrens_delivery_sweeper::CheckCast);
        if (m_scriptSpellId == 96792)
            OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_barrens_delivery_sweeper::SelectRaider, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

namespace
{
constexpr uint32 ClubFooteQuest = 14034;
constexpr uint32 FooteMenu = 10556;
constexpr uint32 FooteSpawn = 87316;
constexpr uint32 FooteKnockout = 58951;
constexpr uint32 ShipSchematics = 46827;
constexpr int32 FooteKnockoutDuration = 60000;

class npc_club_foote : public SmartAI
{
public:
    explicit npc_club_foote(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != FooteMenu || option > 1)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }

        if (!player || !player->IsAlive() || !me->IsAlive() ||
            me->GetDBTableGUIDLow() != FooteSpawn || me->GetMapId() != 1 ||
            player->GetNPCIfCanInteractWith(me->GetGUID(), UNIT_NPC_FLAG_GOSSIP) != me ||
            player->GetQuestStatus(ClubFooteQuest) != QUEST_STATUS_INCOMPLETE ||
            player->HasItemCount(ShipSchematics, 1, true))
            return;

        GossipMenu const& shown = player->PlayerTalkClass->GetGossipMenu();
        if (shown.GetMenuId() != menu || !shown.GetItem(option))
            return;

        if (option == 0)
        {
            RestoreStanceAfterKnockout();
            if (me->HasAura(FooteKnockout) ||
                !me->AddAura(FooteKnockout, me, nullptr, 1, FooteKnockoutDuration, FooteKnockoutDuration))
                return;

            _standState = me->getStandState();
            _knockedOut = true;
            me->SetStandState(UNIT_STAND_STATE_DEAD);
            // The original SmartAI rows play the player's emote and notify Sashya.
            SmartAI::sGossipSelect(player, menu, option);
        }
        else if (!_knockedOut || !me->HasAura(FooteKnockout, me->GetGUID()) || !player->AddItem(ShipSchematics, 1))
            return;

        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->SendCloseGossip();
    }

    void UpdateAI(uint32 diff) override
    {
        RestoreStanceAfterKnockout();
        SmartAI::UpdateAI(diff);
    }

    void JustRespawned() override
    {
        RestoreStanceAfterKnockout();
        SmartAI::JustRespawned();
    }

private:
    void RestoreStanceAfterKnockout()
    {
        if (!_knockedOut || me->HasAura(FooteKnockout))
            return;

        _knockedOut = false;
        if (me->getStandState() == UNIT_STAND_STATE_DEAD)
            me->SetStandState(_standState);
    }

    uint8 _standState = UNIT_STAND_STATE_STAND;
    bool _knockedOut = false;
};

constexpr uint32 CentaurDefenseQuest = 13995;
constexpr uint32 GorgalSpawn = 87547;
constexpr uint32 KolkarWrangler = 3272;
constexpr uint32 Kurak = 34635;

class npc_gorgal_centaur_defense : public SmartAI
{
public:
    explicit npc_gorgal_centaur_defense(Creature* creature) : SmartAI(creature), _attackers(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != CentaurDefenseQuest || BeginDefense(player))
            SmartAI::sQuestAccept(player, quest);
    }

    void sGossipHello(Player* player) override
    {
        SmartAI::sGossipHello(player);
        // Talking to the returned questgiver can retry an existing attempt.
        if (BeginDefense(player))
            SmartAI::sQuestAccept(player, sQuestDataStore->GetQuestTemplate(CentaurDefenseQuest));
    }

    void JustSummoned(Creature* creature) override
    {
        SmartAI::JustSummoned(creature);
        if (creature->GetEntry() != KolkarWrangler && creature->GetEntry() != Kurak)
            return;

        if (!_attempt || _victory || (creature->GetEntry() == Kurak && !_boss.IsEmpty()))
        {
            creature->DespawnOrUnsummon();
            return;
        }

        _attackers.Summon(creature);
        if (creature->GetEntry() == Kurak)
            _boss = creature->GetGUID();
    }

    void SummonedCreatureDies(Creature* creature, Unit* /*killer*/) override
    {
        if (creature->IsAlive())
            return;

        // Leave the corpses and native player, pet and group credit alone.
        _attackers.Despawn(creature);
        if (_attempt && !_victory && creature->GetGUID() == _boss)
        {
            _victory = true;
            _remaining = 2000;
        }
    }

    void SummonedCreatureDespawn(Creature* creature) override
    {
        SmartAI::SummonedCreatureDespawn(creature);
        _attackers.Despawn(creature);
        if (!_victory && creature->GetGUID() == _boss)
            _remaining = 0;
    }

    void JustDied(Unit* killer) override
    {
        if (_attempt)
        {
            Player* owner = _victory ? nullptr : GetActiveOwner();
            EndDefense();
            if (owner)
                owner->FailQuest(CentaurDefenseQuest);
        }
        SmartAI::JustDied(killer);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_attempt)
        {
            if (_victory && _remaining <= diff)
            {
                FinishDefense();
                return;
            }
            if (!_victory && (_remaining <= diff || !GetActiveOwner()))
            {
                AbortDefense();
                return;
            }
            _remaining -= diff;
        }
        SmartAI::UpdateAI(diff);
    }

private:
    bool BeginDefense(Player* player)
    {
        if (_attempt || me->GetDBTableGUIDLow() != GorgalSpawn || me->GetMapId() != 1 ||
            !me->IsAlive() || me->IsDespawn() || me->isInCombat() ||
            !me->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER) ||
            !player || !player->IsAlive() || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) ||
            player->GetQuestStatus(CentaurDefenseQuest) != QUEST_STATUS_INCOMPLETE)
            return false;

        _attempt = player->GetQuestCancellationReceipt(CentaurDefenseQuest);
        if (!_attempt)
            return false;
        _owner = player->GetGUID();
        _home = me->GetHomePosition();
        _remaining = 240000;
        return true;
    }

    Player* GetActiveOwner() const
    {
        if (_attempt->load())
            return nullptr;

        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 60.0f) ||
            player->GetQuestStatus(CentaurDefenseQuest) != QUEST_STATUS_INCOMPLETE)
            return nullptr;

        return player;
    }

    void EndDefense()
    {
        _attempt.reset();
        _owner.Clear();
        _boss.Clear();
        _victory = false;
        // StopPath also dispatches WAYPOINT_ENDED on failure. Clear the path
        // ID first so that a canceled final segment cannot start the waves.
        GetScript()->SetPathId(0);
        StopPath(0, 0, true);
        GetScript()->CancelPendingActions();
        me->SetHomePosition(_home);
        _attackers.DespawnAll();
    }

    void FinishDefense()
    {
        EndDefense();
        me->DespawnOrUnsummon();
    }

    void AbortDefense()
    {
        EndDefense();
        me->DespawnOrUnsummon(0, Seconds(1));
    }

    SummonList _attackers;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    ObjectGuid _owner;
    ObjectGuid _boss;
    Position _home;
    uint32 _remaining = 0;
    bool _victory = false;
};
}

struct go_barrens_budding_flower : QuestItemChestAI
{
    explicit go_barrens_budding_flower(GameObject* object) : QuestItemChestAI(object, 24542, 49815, 25028) { }
};

struct npc_barrens_flightmare_gryphon : SmartAI
{
    explicit npc_barrens_flightmare_gryphon(Creature* creature) : SmartAI(creature) { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell && spell->Id == 70885)
        {
            Player* player = caster ? caster->ToPlayer() : nullptr;
            Vehicle* vehicle = me->GetVehicleKit();
            if (!player || !player->IsAlive() || player->GetQuestStatus(24631) != QUEST_STATUS_INCOMPLETE ||
                !player->HasItemCount(50031, 1, false) || !me->IsAlive() || me->GetMapId() != 1 ||
                me->GetZoneId() != 4709 || !me->GetDBTableGUIDLow() || !vehicle || vehicle->GetVehicleInfo()->ID != 613)
                return;

            Unit* passenger = vehicle->GetPassenger(0);
            Creature* rider = passenger ? passenger->ToCreature() : nullptr;
            if (!rider || !rider->IsAlive() || rider->GetEntry() != 37977 || rider->GetVehicleBase() != me)
                return;

            rider->ExitVehicle();
            if (rider->GetVehicle())
                return;

            rider->SetCanFly(false);
            rider->SetDisableGravity(false);
            rider->SetHover(false);
            rider->GetMotionMaster()->MoveFall();
        }

        SmartAI::SpellHit(caster, spell);
    }
};

namespace
{
constexpr uint32 SowingQuest = 24566;
constexpr uint32 SoothingSeeds = 49882;
constexpr uint32 SowSeeds = 70458;
constexpr uint32 DeviateTerrortooth = 37090;
constexpr uint32 DeviatePlainstrider = 37091;

bool CanSowSeeds(Player const* player)
{
    return player && player->IsAlive() && player->GetMapId() == 1 &&
        player->GetQuestStatus(SowingQuest) == QUEST_STATUS_INCOMPLETE && player->HasItemCount(SoothingSeeds, 1);
}

struct npc_barrens_soothing_seeds : SmartAI
{
    using SmartAI::SmartAI;

    bool CanObserve() const
    {
        return !_observed && me->IsAlive() && !me->IsDespawn() && !me->isPet() && !me->isCharmed() &&
            me->GetDBTableGUIDLow() && (me->GetEntry() == DeviateTerrortooth || me->GetEntry() == DeviatePlainstrider);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id == SowSeeds)
        {
            if (!CanSowSeeds(caster->ToPlayer()) || !CanObserve())
                return;

            _observed = true;
        }

        SmartAI::SpellHit(caster, spell);
    }

    void JustRespawned() override
    {
        _observed = false;
        SmartAI::JustRespawned();
    }

private:
    bool _observed = false;
};

constexpr uint32 BramblestaffQuest = 25027;
constexpr uint32 BramblestaffItem = 52073;
constexpr uint32 ThreeTooth = 38941;
constexpr uint32 DeviateCrone = 38940;
constexpr uint32 MercilessJungleVine = 38942;
constexpr uint32 SummonJungleVine = 73136;
constexpr uint32 CroneStun = 65918;

class npc_barrens_three_tooth : public SmartAI
{
public:
    explicit npc_barrens_three_tooth(Creature* creature) : SmartAI(creature) { }

    bool CanUseStaff(Player* player) const
    {
        return player && player->IsAlive() && player->GetQuestStatus(BramblestaffQuest) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestObjectiveData(BramblestaffQuest, ThreeTooth) && me->GetEntry() == ThreeTooth &&
            me->GetDBTableGUIDLow() == 90293 && me->IsAlive() && !me->IsInEvadeMode() && !_player &&
            (!me->hasLootRecipient() || me->isTappedBy(player));
    }

    void UseStaff(Player* player)
    {
        if (!CanUseStaff(player))
            return;

        _receipt = player->GetQuestCancellationReceipt(BramblestaffQuest);
        if (!_receipt)
            return;

        _player = player->GetGUID();
        _summoning = true;
        me->CastSpell(me, SummonJungleVine, true);
        _summoning = false;
        if (!_vine)
            ClearStaffUse();
    }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        if (!_summoning || _vine || summon->GetEntry() != MercilessJungleVine)
            return;

        TempSummon* vine = summon->ToTempSummon();
        if (!vine)
            return;

        _vine = vine->GetGUID();
        _time = 1500;
        vine->SetReactState(REACT_PASSIVE);
        vine->DespawnOrUnsummon(12000);
        me->EnterVehicle(vine, 0);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_player)
        {
            SmartAI::UpdateAI(diff);
            return;
        }

        Player* player = ObjectAccessor::GetPlayer(*me, _player);
        Creature* vine = ObjectAccessor::GetCreature(*me, _vine);
        if (!player || !player->IsAlive() || _receipt->load() ||
            player->GetQuestStatus(BramblestaffQuest) != QUEST_STATUS_INCOMPLETE ||
            player->GetQuestObjectiveData(BramblestaffQuest, ThreeTooth) ||
            !me->IsWithinDistInMap(player, 45.0f) || !vine || !vine->IsAlive() ||
            (me->hasLootRecipient() && !me->isTappedBy(player)))
        {
            ClearStaffUse();
            return;
        }

        if (!_boarded && me->GetVehicleBase() == vine)
        {
            _boarded = true;
            _time = 8000;
            std::list<Creature*> crones;
            me->GetCreatureListWithEntryInGrid(crones, DeviateCrone, 20.0f);
            for (Creature* crone : crones)
                if (crone->IsAlive())
                    vine->CastSpell(crone, CroneStun, true);
        }

        if (diff < _time && (!_boarded || me->GetVehicleBase() == vine))
        {
            _time -= diff;
            return;
        }

        bool const completed = _boarded && me->GetVehicleBase() == vine;
        ClearStaffUse();
        if (completed)
        {
            // The vine executes its actual passenger. Preserve any eligible existing tap.
            if (!me->hasLootRecipient())
                me->SetLootRecipient(player);
            me->LowerPlayerDamageReq(me->GetHealth());
            player->Kill(me, false);
        }
    }

    void Reset() override
    {
        ClearStaffUse();
        SmartAI::Reset();
    }

    void JustDied(Unit* killer) override
    {
        ClearStaffUse();
        SmartAI::JustDied(killer);
    }

private:
    void ClearStaffUse()
    {
        Creature* vine = _vine ? ObjectAccessor::GetCreature(*me, _vine) : nullptr;
        _vine.Clear();
        _player.Clear();
        _receipt.reset();
        _boarded = false;
        _time = 0;
        if (vine)
        {
            if (me->GetVehicleBase() == vine)
                me->ExitVehicle();
            if (TempSummon* temporary = vine->ToTempSummon())
                temporary->UnSummon();
        }
    }

    ObjectGuid _player;
    ObjectGuid _vine;
    std::shared_ptr<QuestCancellationReceipt const> _receipt;
    uint32 _time = 0;
    bool _summoning = false;
    bool _boarded = false;
};

class spell_barrens_bramblestaff : public SpellScript
{
    PrepareSpellScript(spell_barrens_bramblestaff);

    SpellCastResult CheckCast()
    {
        Item const* item = GetCastItem();
        if (!item || item->GetEntry() != BramblestaffItem)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        Creature* target = GetExplTargetUnit() ? GetExplTargetUnit()->ToCreature() : nullptr;
        auto* ai = target ? dynamic_cast<npc_barrens_three_tooth*>(target->AI()) : nullptr;
        return ai && ai->CanUseStaff(GetCaster()->ToPlayer()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void UseStaff(SpellEffIndex /*index*/)
    {
        if (Creature* target = GetHitCreature())
            if (auto* ai = dynamic_cast<npc_barrens_three_tooth*>(target->AI()))
                ai->UseStaff(GetCaster()->ToPlayer());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_barrens_bramblestaff::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_barrens_bramblestaff::UseStaff, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_barrens_soothing_seeds : public SpellScript
{
    PrepareSpellScript(spell_barrens_soothing_seeds);

    SpellCastResult CheckCast()
    {
        Item const* item = GetCastItem();
        if (!item || item->GetEntry() != SoothingSeeds || !CanSowSeeds(GetCaster()->ToPlayer()))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        Creature* beast = GetExplTargetUnit() ? GetExplTargetUnit()->ToCreature() : nullptr;
        auto const* ai = beast ? dynamic_cast<npc_barrens_soothing_seeds const*>(beast->AI()) : nullptr;
        return ai && ai->CanObserve() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_barrens_soothing_seeds::CheckCast);
    }
};

Creature* FindFuneralCorpse(Player const* player)
{
    if (!player || player->GetMapId() != 1)
        return nullptr;

    Creature* nearest = nullptr;
    for (HonoringDead::Rite const& rite : HonoringDead::Rites)
    {
        Creature* corpse = player->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, rite.Corpse, rite.Spawn));
        if (HonoringDead::NeedsRite(player, corpse, rite) && (!nearest || player->GetDistanceOrder(corpse, nearest)))
            nearest = corpse;
    }
    return nearest;
}

class spell_barrens_funeral_rites : public SpellScript
{
    PrepareSpellScript(spell_barrens_funeral_rites);

    SpellCastResult CheckCast()
    {
        Item const* item = GetCastItem();
        if (!item || item->GetEntry() != HonoringDead::TotemItem)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return FindFuneralCorpse(GetCaster()->ToPlayer()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void SelectCorpse(WorldObject*& target)
    {
        target = FindFuneralCorpse(GetCaster()->ToPlayer());
    }

    void Eulogize(SpellEffIndex /*index*/)
    {
        Creature* corpse = GetHitCreature();
        Player* player = GetCaster()->ToPlayer();
        for (HonoringDead::Rite const& rite : HonoringDead::Rites)
            if (HonoringDead::NeedsRite(player, corpse, rite))
            {
                corpse->CastSpell(corpse, rite.SummonSpell, true, nullptr, nullptr, player->GetGUID());
                return;
            }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_barrens_funeral_rites::CheckCast);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_barrens_funeral_rites::SelectCorpse, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_barrens_funeral_rites::Eulogize, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct npc_barrens_funeral_spirit : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void IsSummonedBy(Unit* summoner) override
    {
        TempSummon* spirit = me->ToTempSummon();
        if (!spirit || !me->HasQuestObjectScope() || me->IsQuestObjectExpired())
            return;

        Player* player = summoner ? summoner->ToPlayer() : nullptr;
        Creature* corpse = me->GetMap()->GetCreature(me->GetTargetGUID());
        for (HonoringDead::Rite const& rite : HonoringDead::Rites)
            if (rite.Spirit == me->GetEntry() && rite.SummonSpell == me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) &&
                HonoringDead::NeedsRite(player, corpse, rite))
            {
                me->CastSpell(me, HonoringDead::SpiritAura, true);
                if (rite.Spirit == 37758)
                    me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_COWER);
                sCreatureTextMgr->SendChat(me, 0, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
                if (rite.Spirit == 37756)
                    me->HandleEmoteCommand(EMOTE_ONESHOT_BOW);
                if (rite.Spirit == HonoringDead::OmusaSpirit)
                    me->AddDelayedEvent(4500, [this, listener = player->GetGUID()]
                    {
                        if (me->IsQuestObjectExpired())
                            return;

                        sCreatureTextMgr->SendChat(me, 1, listener, CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
                        me->Mount(HonoringDead::OmusaMountDisplay);
                        me->SetCanFly(true);
                        me->GetMotionMaster()->MoveTakeoff(1, me->GetPositionX() + 8.0f, me->GetPositionY(), me->GetPositionZ() + 24.0f);
                    });

                player->KilledMonsterCredit(rite.Spirit);
                me->DespawnOrUnsummon(12000);
                return;
            }
    }
};

namespace Marley = MarleyFlight;
constexpr uint32 MarleyFlightOption = GOSSIP_ACTION_INFO_DEF + 1;
constexpr float MarleyFlightSpeed = 7.4f;
Movement::PointsArray const MarleyRoute{
    {-4167,-2141,85.4f}, {-4170,-2148,92}, {-4181,-2163,107}, {-4205,-2176,121},
    {-4225,-2190,140}, {-4220,-2222,157}, {-4195,-2247,168}, {-4166,-2266,166},
    {-4140,-2268,154}, {-4121,-2273,151}, {-4102,-2270,152}, {-4080,-2259,159},
    {-4054,-2260,156}, {-4044,-2279,148}, {-4055,-2290,132}, {-4077,-2294,124.90f}
};

class spell_marley_board : public SpellScript
{
    PrepareSpellScript(spell_marley_board);

    void Filter(std::list<WorldObject*>& targets)
    {
        Player* player = GetCaster()->ToPlayer();
        ObjectGuid const planeGuid = GetOriginalTargetGUID();
        targets.remove_if([player, planeGuid](WorldObject const* target)
        {
            Unit const* plane = target->ToUnit();
            if (!player || !plane || plane->GetGUID() != planeGuid || !Marley::IsFlightPlane(*plane) ||
                plane->IsQuestObjectExpired() || !plane->GetVehicleKit())
                return true;
            auto scope = plane->GetQuestObjectScope().lock();
            return !scope || scope->Owner != player->GetGUID();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_marley_board::Filter, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class npc_marley_flight_giver : public CreatureScript
{
public:
    npc_marley_flight_giver() : CreatureScript("npc_marley_flight_giver") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!Marley::CanStart(*player, *creature))
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(creature->GetGUID());
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "I'm ready to fly.", GOSSIP_SENDER_MAIN, MarleyFlightOption);
        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != MarleyFlightOption)
            return false;
        if (Marley::CanStart(*player, *creature))
        {
            player->CLOSE_GOSSIP_MENU();
            creature->CastSpell(player, Marley::ForceLaunch, true);
        }
        return true;
    }
};

struct npc_marley_flight_controller : ScriptedAI
{
    explicit npc_marley_flight_controller(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (!scope || !summoner || summoner->GetGUID() != scope->Owner || !summoner->IsPlayer())
        {
            me->DespawnOrUnsummon();
            return;
        }

        Position const launch{-4167.0f,-2141.0f,85.4f,5.25f};
        auto plane = me->SummonCreature(Marley::Plane, launch, TEMPSUMMON_TIMED_DESPAWN, Marley::RideTimeout);
        if (!plane)
        {
            TC_LOG_WARN("scripts", "Marley's Final Flight: could not summon the owned flying machine");
            me->DespawnOrUnsummon();
            return;
        }
        _plane = plane->GetGUID();
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto plane = me->GetMap()->GetCreature(_plane);
        if (!plane || plane->IsDespawn())
            me->DespawnOrUnsummon();
    }

private:
    ObjectGuid _plane;
};

struct npc_marley_flying_machine : ScriptedAI
{
    explicit npc_marley_flying_machine(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* source) override
    {
        auto scope = me->GetQuestObjectScope().lock();
        if (scope && source && source->GetEntry() == Marley::Controller && source->GetQuestObjectScope().lock() == scope)
        {
            _owner = scope->Owner;
            me->SetReactState(REACT_PASSIVE);
            me->SetCanFly(true);
            me->SetDisableGravity(true, false);
        }
    }

    void CalcExitVehiclePos(Position& position) override
    {
        if (!_owner.IsEmpty())
            position = _landed ? Marley::Landing : Marley::Start;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_owner.IsEmpty() || me->IsQuestObjectExpired() || _landed)
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || player->IsBeingTeleported() || player->GetQuestStatus(Marley::Quest) != QUEST_STATUS_INCOMPLETE)
        {
            StopFlight(player);
            return;
        }

        if (!_flying)
        {
            if (Marley::Passenger(me) == player)
            {
                _flying = true;
                me->CastSpell(player, Marley::HoldOn, true);
                Movement::MoveSplineInit route(*me);
                route.MovebyPath(MarleyRoute);
                route.SetFly();
                route.SetUncompressed();
                route.SetVelocity(MarleyFlightSpeed);
                route.Launch();
                return;
            }

            if (_boardRemaining <= diff)
            {
                TC_LOG_WARN("scripts", "Marley's Final Flight: the owner did not board the original pilot's machine");
                StopFlight(player);
                return;
            }
            _boardRemaining -= diff;

            if (_boardRetry <= diff)
            {
                if (Unit* pilot = me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(0) : nullptr;
                    pilot && pilot->GetEntry() == Marley::Pilot && pilot->GetQuestObjectScope().lock() == me->GetQuestObjectScope().lock())
                    me->CastSpell(player, Marley::ForceBoard, true);
                _boardRetry = 500;
            }
            else
                _boardRetry -= diff;
            return;
        }

        if (Marley::Passenger(me) != player)
        {
            StopFlight(player);
            return;
        }

        uint32 const previous = _flightTime;
        _flightTime += diff;
        if (previous < 33500 && _flightTime >= 33500)
            me->CastSpell(me, Marley::LeftWing, true);
        if (previous < 40000 && _flightTime >= 40000)
            me->CastSpell(me, Marley::RightWing, true);

        if (!me->movespline->Finalized())
            return;
        if (me->GetExactDist(&Marley::Landing) > 1.0f)
        {
            TC_LOG_WARN("scripts", "Marley's Final Flight: the private spline stopped short of its crash site");
            StopFlight(player);
            return;
        }

        me->CastSpell(player, Marley::CreditSpell, true);
        if (player->GetQuestStatus(Marley::Quest) != QUEST_STATUS_COMPLETE)
        {
            TC_LOG_WARN("scripts", "Marley's Final Flight: the real crash arrival did not receive the native objective credit");
            StopFlight(player);
            return;
        }
        _landed = true;
        StopFlight(player);
    }

private:
    void StopFlight(Player* player)
    {
        if (player)
        {
            player->RemoveAurasDueToSpell(Marley::HoldOn, me->GetGUID());
            if (player->GetVehicleBase() == me)
                player->ExitVehicle();
        }
        me->DespawnOrUnsummon(_landed ? 1000 : 0);
    }

    ObjectGuid _owner;
    uint32 _boardRemaining = 8000;
    uint32 _boardRetry = 0;
    uint32 _flightTime = 0;
    bool _flying = false;
    bool _landed = false;
};

struct npc_marley_wounded : ScriptedAI
{
    explicit npc_marley_wounded(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* source) override
    {
        auto player = source ? source->ToPlayer() : nullptr;
        if (!player || !Marley::CanSeeWounded(*player))
        {
            me->DespawnOrUnsummon();
            return;
        }
        _owner = player->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->CastSpell(me, Marley::CrashVictim, true);
        UpdatePose(*player);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !Marley::CanSeeWounded(*player))
        {
            me->DespawnOrUnsummon();
            return;
        }
        UpdatePose(*player);
    }

private:
    void UpdatePose(Player const& player)
    {
        auto const pose = player.GetQuestRewardStatus(Marley::NeedsAle) ? UNIT_STAND_STATE_DEAD : UNIT_STAND_STATE_SIT;
        if (me->getStandState() != pose)
            me->SetStandState(pose);
    }

    ObjectGuid _owner;
};

class player_marley_crash_recovery : public PlayerScript
{
public:
    player_marley_crash_recovery() : PlayerScript("player_marley_crash_recovery") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (!Marley::CanEnterBurningKeep(*player))
        {
            if (player->HasAura(Marley::BurningKeep, player->GetGUID()))
                player->RemoveAurasDueToSpell(Marley::BurningKeep, player->GetGUID());
            if (player->HasAura(BaeldunRescue::FireWard, player->GetGUID()))
                player->RemoveAurasDueToSpell(BaeldunRescue::FireWard, player->GetGUID());
            return;
        }
        if (!player->HasAura(Marley::BurningKeep))
        {
            player->CastSpell(player, Marley::BurningKeep, true);
            return;
        }
        // The player update installs the native mask and phase on its next pass.
        // Publish the private actor only after it can inherit both.
        if (!Marley::CanSeeWounded(*player) || !(player->GetPhaseMask() & Marley::BurningKeepMask) ||
            !player->GetPhases().count(Marley::BurningKeepPhase))
            return;
        for (auto const& guid : *player->GetSummonList(Marley::Wounded))
            if (Creature const* existing = ObjectAccessor::GetCreature(*player, guid); existing && !existing->IsDespawn())
                return;
        // The native summon registry needs summon properties. Preserve its
        // owner identity so returning or reloading cannot duplicate Marley.
        if (auto properties = sSummonPropertiesStore.LookupEntry(Marley::LaunchProperties))
            player->GetMap()->SummonCreature(Marley::Wounded, Marley::Landing, properties, 0, player, ObjectGuid::Empty,
                0, 0, player->GetGUID());
    }

    void OnBeforeLogout(Player* player) override
    {
        Unit* plane = player->GetVehicleBase();
        if (plane && Marley::IsFlightPlane(*plane))
        {
            player->ExitVehicle();
            player->StopMoving();
            player->UpdatePosition(Marley::Start, true);
        }
    }
};

namespace Baeldun = BaeldunRescue;

struct npc_baeldun_burning_debris : ScriptedAI
{
    explicit npc_baeldun_burning_debris(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _rescued = false;
        me->SetReactState(REACT_PASSIVE);
        me->CastSpell(me, Baeldun::DebrisVisual, true);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (spell->Id != Baeldun::Dig || _rescued || !player || !me->IsAlive() || !me->GetDBTableGUIDLow() ||
            me->GetMapId() != Marley::MapId || me->GetAreaId() != Baeldun::Interior || !Baeldun::InBurningKeep(*player) ||
            player->GetQuestStatus(Baeldun::Quest) != QUEST_STATUS_INCOMPLETE || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) ||
            !player->IsWithinLOSInMap(me))
            return;

        Unit* passenger = me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(0) : nullptr;
        TempSummon* survivor = passenger ? passenger->ToTempSummon() : nullptr;
        if (!survivor || survivor->GetEntry() != Baeldun::Survivor || !survivor->IsAlive() ||
            survivor->GetSummonerGUID() != me->GetGUID() || survivor->GetVehicleBase() != me)
            return;

        _rescued = true;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(Baeldun::DebrisVisual);
        survivor->ExitVehicle();
        survivor->GetMotionMaster()->MovePoint(1, *player);
        survivor->DespawnOrUnsummon(3500);

        player->KilledMonsterCredit(Baeldun::Credit, ObjectGuid::Empty, Baeldun::Dig);
        if (Group* group = player->GetGroup())
            for (GroupReference* itr = group->GetFirstMember(); itr; itr = itr->next())
                if (Player* member = itr->getSource(); member && member != player && Baeldun::InBurningKeep(*member) &&
                    member->InSamePhase(me) && member->IsAtGroupRewardDistance(me) &&
                    member->GetQuestStatus(Baeldun::Quest) == QUEST_STATUS_INCOMPLETE)
                    member->KilledMonsterCredit(Baeldun::Credit, ObjectGuid::Empty, Baeldun::Dig);

        me->DespawnOrUnsummon(1500);
    }

private:
    bool _rescued = false;
};

struct go_baeldun_emergency_fire_valve : GameObjectAI
{
    explicit go_baeldun_emergency_fire_valve(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool fromSpell) override
    {
        if (!player || !Baeldun::CanOpenValve(*go, *player) || !fromSpell)
            return true;
        if (auto trap = go->FindNearestGameObject(Baeldun::ValveTrap, 2.0f);
            trap && trap->GetDBTableGUIDLow() && trap->GetGoType() == GAMEOBJECT_TYPE_TRAP &&
            trap->GetGOInfo()->trap.spell == Baeldun::FireCue && trap->CastSpell(player, Baeldun::FireCue) == SPELL_CAST_OK)
            go->UseDoorOrButton(0, false, player);
        return true;
    }
};

class spell_baeldun_emergency_fire_cue : public SpellScript
{
    PrepareSpellScript(spell_baeldun_emergency_fire_cue);

    void Protect(SpellEffIndex /*effect*/)
    {
        Unit* source = GetOriginalCaster();
        auto player = source ? source->ToPlayer() : nullptr;
        auto system = GetHitCreature();
        if (player && Baeldun::InBurningKeep(*player) && GetCaster()->GetEntry() == WORLD_TRIGGER && system &&
            system->GetEntry() == Baeldun::FireSystem && system->GetDBTableGUIDLow() && system->GetAreaId() == Baeldun::Interior &&
            system->IsWithinDistInMap(player, 8.0f) && player->IsWithinLOSInMap(system))
            player->CastSpell(player, Baeldun::FireWard, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_baeldun_emergency_fire_cue::Protect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_baeldun_inferno : public SpellScript
{
    PrepareSpellScript(spell_baeldun_inferno);

    void SelectVisitors(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if ((caster->GetEntry() != Baeldun::FireMedium && caster->GetEntry() != Baeldun::FireLarge) || caster->GetMapId() != Marley::MapId)
            return;
        targets.remove_if([caster](WorldObject const* target)
        {
            auto player = target ? target->ToPlayer() : nullptr;
            return !player || !Baeldun::InBurningKeep(*player) || !player->InSamePhase(caster) || !player->IsWithinLOSInMap(caster);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_baeldun_inferno::SelectVisitors, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

struct go_frazzlecraz_charge : GameObjectAI
{
    explicit go_frazzlecraz_charge(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override { return Arm(player); }
    bool GossipHello(Player* player, bool /*fromUse*/) override { return Arm(player); }

private:
    using Receipt = std::shared_ptr<QuestCancellationReceipt const>;

    Receipt PendingCredit(Player& player)
    {
        if (!player.IsAlive() || player.IsSpectator() || player.GetTeam() != ALLIANCE || !player.InSamePhase(go) ||
            player.GetQuestStatus(Frazzlecraz::Explosives) != QUEST_STATUS_INCOMPLETE)
            return {};
        if (Group const* group = player.GetGroup(); group && group->isRaidGroup())
            if (auto quest = sQuestDataStore->GetQuestTemplate(Frazzlecraz::Explosives);
                !quest || !quest->IsAllowedInRaid(player.GetMap()->GetDifficultyID()))
                return {};

        auto current = player.GetQuestCancellationReceipt(Frazzlecraz::Explosives);
        if (!current || current->load(std::memory_order_acquire))
            return {};
        if (auto previous = _armed.find(player.GetGUID()); previous != _armed.end() &&
            !previous->second->load(std::memory_order_acquire) &&
            (previous->second == current || (player.GetQuestObjectiveData(Frazzlecraz::Explosives, Frazzlecraz::Credit) &&
                player.AdoptQuestCancellationReceipt(Frazzlecraz::Explosives, previous->second))))
            return {};
        return current;
    }

    void Credit(Player& player, Receipt receipt)
    {
        _armed.insert_or_assign(player.GetGUID(), std::move(receipt));
        player.KilledMonsterCredit(Frazzlecraz::Credit);
    }

    bool Arm(Player* player)
    {
        if (!player || go->GetEntry() != Frazzlecraz::Charge || go->GetMapId() != Frazzlecraz::Map ||
            go->GetZoneId() != Frazzlecraz::Zone || !go->GetDBTableGUIDLow() || go->GetGoType() != GAMEOBJECT_TYPE_DOOR ||
            !go->isSpawned() || go->getLootState() != GO_READY || go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE) ||
            player->GetVehicle() || player->IsBeingTeleported() || !player->CanContact() ||
            !player->IsWithinDistInMap(go, go->GetInteractionDistance()) || !player->IsWithinLOSInMap(go))
            return true;
        std::erase_if(_armed, [](auto const& entry) { return entry.second->load(std::memory_order_acquire); });
        auto receipt = PendingCredit(*player);
        if (!receipt)
            return true;

        go->UseDoorOrButton(0, false, player);
        if (go->getLootState() != GO_ACTIVATED)
            return true;
        Credit(*player, std::move(receipt));
        if (Group* group = player->GetGroup())
            for (GroupReference* itr = group->GetFirstMember(); itr; itr = itr->next())
                if (Player* member = itr->getSource(); member && member != player && member->IsAtGroupRewardDistance(go))
                    if (auto memberReceipt = PendingCredit(*member))
                        Credit(*member, std::move(memberReceipt));
        return true;
    }

    std::unordered_map<ObjectGuid, Receipt> _armed;
};

class player_frazzlecraz_cave_in : public PlayerScript
{
public:
    player_frazzlecraz_cave_in() : PlayerScript("player_frazzlecraz_cave_in") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (!Frazzlecraz::CanSeeCaveIn(*player))
            return;
        if (!player->HasAura(Frazzlecraz::SeeCaveIn))
        {
            player->CastSpell(player, Frazzlecraz::SeeCaveIn, true);
            return;
        }
        std::list<GameObject*> blocks;
        player->GetGameObjectListWithEntryInGrid(blocks, Frazzlecraz::CaveIn, 88.0f);
        for (auto block : blocks)
            if (auto scope = block->GetQuestObjectScope().lock(); scope && scope->Owner == player->GetGUID() && !scope->Cancelled)
                return;
        player->SummonGameObject(Frazzlecraz::CaveIn, Frazzlecraz::Entrance, Frazzlecraz::Entrance.GetOrientation(),
            0.0f, 0.0f, 0.0f, 1.0f, 120, player->GetGUID(), nullptr, false);
    }
};
}

void AddSC_the_barrens()
{
    new npc_wizzlecrank_shredder();
    RegisterCreatureAI(npc_barrens_rocco_delivery);
    RegisterCreatureAI(npc_barrens_delivery_kodo);
    RegisterCreatureAI(npc_club_foote);
    RegisterCreatureAI(npc_gorgal_centaur_defense);
    RegisterCreatureAI(npc_barrens_three_tooth);
    RegisterCreatureAI(npc_barrens_soothing_seeds);
    RegisterCreatureAI(npc_barrens_funeral_spirit);
    RegisterCreatureAI(npc_barrens_flightmare_gryphon);
    RegisterCreatureAI(npc_marley_flight_controller);
    RegisterCreatureAI(npc_marley_flying_machine);
    RegisterCreatureAI(npc_marley_wounded);
    RegisterCreatureAI(npc_baeldun_burning_debris);
    RegisterGameObjectAI(go_barrens_budding_flower);
    RegisterGameObjectAI(go_baeldun_emergency_fire_valve);
    RegisterGameObjectAI(go_frazzlecraz_charge);
    new condition_barrens_delivery_rider();
    new player_barrens_delivery_recovery();
    new npc_marley_flight_giver();
    new player_marley_crash_recovery();
    new player_frazzlecraz_cave_in();
    RegisterSpellScript(spell_barrens_delivery_sweeper);
    RegisterSpellScript(spell_barrens_bramblestaff);
    RegisterSpellScript(spell_barrens_soothing_seeds);
    RegisterSpellScript(spell_barrens_funeral_rites);
    RegisterSpellScript(spell_marley_board);
    RegisterSpellScript(spell_baeldun_emergency_fire_cue);
    RegisterSpellScript(spell_baeldun_inferno);
}
