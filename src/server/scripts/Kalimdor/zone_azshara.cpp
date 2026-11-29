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
SDName: Azshara
SD%Complete: 0
SDComment: Quest support:
SDCategory: Azshara
EndScriptData */

/* ContentData
EndContentData */

#include "ScriptMgr.h"
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "ConditionMgr.h"
#include "GameObject.h"
#include "GossipDef.h"
#include "Group.h"
#include "Item.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 RatExperiment = 14388;
constexpr uint32 GormunganSpawn = 250495;
constexpr uint32 GormunganMenu = 10780;
constexpr uint32 SqueakOption = 2;
constexpr uint32 RocketwayRat = 36437;
constexpr uint32 RatVehicle = 519;
constexpr uint32 Shrunkified = 68710;
constexpr uint32 ScareStun = 68749;
constexpr uint32 ScaredCredit = 36438;

bool HasRatExperiment(Player const& player)
{
    return player.IsAlive() && player.HasAura(Shrunkified) &&
        player.GetQuestStatus(RatExperiment) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(RatExperiment) < MAX_QUEST_LOG_SIZE;
}

struct npc_azsharite_rocketway_rat : SmartAI
{
    explicit npc_azsharite_rocketway_rat(Creature* creature) : SmartAI(creature) { }

    bool HasExperimentRider(Player const& player) const
    {
        Vehicle const* vehicle = me->GetVehicleKit();
        return _attempt && !_attempt->load() && _driver == player.GetGUID() &&
            HasRatExperiment(player) && me->IsAlive() && !me->IsDespawn() &&
            vehicle && vehicle->GetVehicleInfo()->ID == RatVehicle &&
            player.GetVehicle() == vehicle && vehicle->GetPassenger(0) == &player;
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        SmartAI::PassengerBoarded(passenger, seat, apply);
        if (seat != 0)
            return;

        _driver.Clear();
        _attempt.reset();
        if (Player* player = apply && passenger ? passenger->ToPlayer() : nullptr)
            if (me->GetMapId() == 1 && me->GetDBTableGUIDLow() && HasRatExperiment(*player))
            {
                _driver = player->GetGUID();
                _attempt = player->GetQuestCancellationReceipt(RatExperiment);
            }
    }

    void UpdateLifecycle(uint32 /*diff*/) override
    {
        // A controlled vehicle can temporarily run PossessedAI. Its original
        // AI still receives lifecycle updates from Creature::Update.
        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* passenger = vehicle->GetPassenger(0))
            {
                Player* player = passenger->ToPlayer();
                if (!player || !HasExperimentRider(*player))
                    passenger->ExitVehicle();
            }
    }

private:
    ObjectGuid _driver;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

Creature* GetRiddenExperimentRat(Player* player)
{
    Creature* rat = player ? player->GetVehicleCreatureBase() : nullptr;
    if (!rat || rat->GetEntry() != RocketwayRat)
        return nullptr;

    auto* ai = CAST_AI(npc_azsharite_rocketway_rat, rat->GetDisabledAI() ? rat->GetDisabledAI() : rat->AI());
    return ai && ai->HasExperimentRider(*player) ? rat : nullptr;
}

class condition_azsharite_rider : public ConditionScript
{
public:
    condition_azsharite_rider() : ConditionScript("condition_azsharite_rider") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        WorldObject* player = source.mConditionTargets[0];
        return player && GetRiddenExperimentRat(player->ToPlayer());
    }
};

struct npc_azsharite_gormungan : SmartAI
{
    explicit npc_azsharite_gormungan(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != GormunganMenu || option != SqueakOption)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }

        Creature* rat = GetRiddenExperimentRat(player);
        if (!rat || !me->IsAlive() || me->GetDBTableGUIDLow() != GormunganSpawn || me->GetMapId() != 1 ||
            player->GetNPCIfCanInteractWith(me->GetGUID(), UNIT_NPC_FLAG_GOSSIP) != me ||
            !me->IsWithinDistInMap(rat, INTERACTION_DISTANCE) || player->GetQuestObjectiveData(RatExperiment, ScaredCredit))
            return;

        GossipMenu const& shown = player->PlayerTalkClass->GetGossipMenu();
        Quest const* quest = sQuestDataStore->GetQuestTemplate(RatExperiment);
        Group const* group = player->GetGroup();
        if (shown.GetMenuId() != menu || !shown.GetItem(option) || !quest ||
            (group && group->isRaidGroup() && !quest->IsAllowedInRaid(me->GetMap()->GetDifficultyID())))
            return;

        // The native stun targets seat zero of its caster. Cast it while the
        // player still occupies the seat and let the real death eject the rider.
        if (rat->CastSpell(rat, ScareStun, true) != SPELL_CAST_OK ||
            !player->HasAura(ScareStun, rat->GetGUID()) || GetRiddenExperimentRat(player) != rat)
            return;

        rat->Kill(rat);
        if (!rat->IsAlive())
            SmartAI::sGossipSelect(player, menu, option);
    }
};

constexpr uint32 StoneCold = 14165;
constexpr uint32 Miner = 35257;
constexpr uint32 Horzak = 35091;
constexpr uint32 Stonified = 67023;
constexpr uint32 Lugging = 67032;
constexpr uint32 Refleshification = 67362;
constexpr uint32 RideVehicle = 46598;
constexpr uint32 CarryVehicle = 464;
constexpr uint32 DeliveryObjective = 267630;

QuestObjective const* StoneColdDelivery(Quest const* quest)
{
    if (!quest || quest->GetObjectives().size() != 1)
        return nullptr;
    QuestObjective const& objective = quest->GetObjectives().front();
    return objective.ID == DeliveryObjective && objective.Type == QUEST_OBJECTIVE_AREATRIGGER && objective.StorageIndex == 0
        ? &objective : nullptr;
}

bool NeedsStoneColdDelivery(Player const& player)
{
    Quest const* quest = sQuestDataStore->GetQuestTemplate(StoneCold);
    QuestObjective const* objective = StoneColdDelivery(quest);
    QuestStatus status = player.GetQuestStatus(StoneCold);
    return objective && (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
        !player.GetQuestRewardStatus(StoneCold) && player.FindQuestSlot(StoneCold) < MAX_QUEST_LOG_SIZE &&
        !player.GetQuestObjectiveData(quest, objective->StorageIndex);
}

bool HasMinerVehicle(Vehicle const* vehicle)
{
    return vehicle && vehicle->GetVehicleInfo()->ID == CarryVehicle;
}

struct npc_stone_cold_miner : SmartAI
{
    explicit npc_stone_cold_miner(Creature* creature) : SmartAI(creature) { }

    bool CanStartCarry(Player const& player) const
    {
        return CanUseMiner(player) && !player.GetVehicleKit() && !player.HasAura(Lugging);
    }

    bool BeginCarry(Player& player, Aura* aura)
    {
        if (!CanUseMiner(player) || !HasMinerVehicle(player.GetVehicleKit()) || !aura)
            return false;
        _attempt = player.GetQuestCancellationReceipt(StoneCold);
        if (!_attempt || _attempt->load())
        {
            _attempt.reset();
            return false;
        }

        _carrier = player.GetGUID();
        _carryAura = aura;
        _auraApplied = aura->GetApplyMSTime();
        _boardWindow = 2000;
        if (me->CastSpell(&player, RideVehicle, true) != SPELL_CAST_OK)
            EndCarry(&player, false);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_attempt)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _carrier);
            if (!player || !player->IsAlive() || _attempt->load() || !NeedsStoneColdDelivery(*player) ||
                !FindCarryAura(*player) || !HasMinerVehicle(player->GetVehicleKit()))
                EndCarry(player, false);
            else if (IsCarriedBy(*player))
            {
                if (!_boarded)
                {
                    _boarded = true;
                    me->RemoveAurasDueToSpell(Stonified);
                }
            }
            else if (_boarded || _boardWindow <= diff)
                EndCarry(player, false);
            else
                _boardWindow -= diff;
        }
        if (me->IsAlive() && !me->IsDespawn())
            SmartAI::UpdateAI(diff);
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id != 0 || value != 1)
        {
            SmartAI::SetData(id, value);
            return;
        }

        Player* player = _attempt && !_attempt->load() ? ObjectAccessor::GetPlayer(*me, _carrier) : nullptr;
        if (!player || !player->IsAlive() || !me->IsAlive() || !NeedsStoneColdDelivery(*player) ||
            !FindCarryAura(*player) || !IsCarriedBy(*player))
            return;

        Creature* horzak = me->FindNearestCreature(Horzak, 6.0f);
        if (!horzak || (horzak->GetDBTableGUIDLow() != 201881 && horzak->GetDBTableGUIDLow() != 250493) ||
            !horzak->IsWithinDistInMap(player, 6.0f))
            return;

        Quest const* quest = sQuestDataStore->GetQuestTemplate(StoneCold);
        player->SetQuestObjectiveData(quest, StoneColdDelivery(quest), 1);
        // The native event flag represents this explicit delivery. CanCompleteQuest
        // requires event quests to have received CompleteQuest already.
        player->CompleteQuest(StoneCold);
        EndCarry(player, true);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (!_attempt || !spell || spell->Id != Refleshification)
            SmartAI::SpellHit(caster, spell);
    }

    void JustDied(Unit* killer) override
    {
        if (_attempt)
            EndCarry(ObjectAccessor::GetPlayer(*me, _carrier), false);
        SmartAI::JustDied(killer);
    }

private:
    bool CanUseMiner(Player const& player) const
    {
        return !_attempt && me->GetEntry() == Miner && me->GetDBTableGUIDLow() && me->GetMapId() == 1 &&
            me->GetZoneId() == 16 && me->IsAlive() && !me->IsDespawn() && !me->GetVehicle() && me->HasAura(Stonified) &&
            player.IsAlive() && !player.GetVehicle() && NeedsStoneColdDelivery(player) &&
            me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && me->IsWithinLOSInMap(&player);
    }

    bool IsCarriedBy(Player const& player) const
    {
        Vehicle const* vehicle = player.GetVehicleKit();
        return HasMinerVehicle(vehicle) && me->GetVehicle() == vehicle && vehicle->GetPassenger(0) == me;
    }

    Aura* FindCarryAura(Player& player) const
    {
        Aura* aura = player.GetAura(Lugging, player.GetGUID());
        return aura && aura == _carryAura && aura->GetApplyMSTime() == _auraApplied ? aura : nullptr;
    }

    void EndCarry(Player* player, bool delivered)
    {
        bool const wasCarried = _boarded || (player && IsCarriedBy(*player));
        Aura* aura = player ? FindCarryAura(*player) : nullptr;
        _attempt.reset();
        _carrier.Clear();
        _carryAura = nullptr;
        _boarded = false;

        if (aura)
        {
            Vehicle const* vehicle = player->GetVehicleKit();
            if (!vehicle || (HasMinerVehicle(vehicle) && (!vehicle->GetPassenger(0) || vehicle->GetPassenger(0) == me)))
                player->RemoveAura(aura);
        }
        if (me->IsAlive() && (delivered || wasCarried))
            me->DespawnOrUnsummon(0, delivered ? Seconds::zero() : Seconds(1));
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    ObjectGuid _carrier;
    Aura const* _carryAura = nullptr;
    uint32 _auraApplied = 0;
    uint32 _boardWindow = 0;
    bool _boarded = false;
};

class spell_stone_cold_lugging : public SpellScript
{
    PrepareSpellScript(spell_stone_cold_lugging);

    npc_stone_cold_miner* GetMiner() const
    {
        Creature* miner = ObjectAccessor::GetCreature(*GetCaster(), GetOriginalTargetGUID());
        return miner && miner->IsAIEnabled ? CAST_AI(npc_stone_cold_miner, miner->AI()) : nullptr;
    }

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        auto* miner = GetMiner();
        return player && miner && miner->CanStartCarry(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void BoardMiner()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;
        auto* miner = GetMiner();
        Aura* aura = player->GetAura(Lugging, player->GetGUID());
        if (aura && (!miner || !miner->BeginCarry(*player, aura)) &&
            (!player->GetVehicleKit() || HasMinerVehicle(player->GetVehicleKit())))
            player->RemoveAura(aura);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stone_cold_lugging::CheckCast);
        AfterCast += SpellCastFn(spell_stone_cold_lugging::BoardMiner);
    }
};

class player_stone_cold_recovery : public PlayerScript
{
public:
    player_stone_cold_recovery() : PlayerScript("player_stone_cold_recovery") { }

    void OnLogin(Player* player) override
    {
        RemoveCarryAura(*player);
        if (player->GetQuestStatus(StoneCold) == QUEST_STATUS_COMPLETE && NeedsStoneColdDelivery(*player))
            player->IncompleteQuest(StoneCold);
    }

    void OnBeforeLogout(Player* player) override { RemoveCarryAura(*player); }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() != 1)
            RemoveCarryAura(*player);
    }

private:
    static void RemoveCarryAura(Player& player)
    {
        if (!player.GetVehicleKit() || HasMinerVehicle(player.GetVehicleKit()))
            player.RemoveAurasDueToSpell(Lugging, player.GetGUID());
    }
};

constexpr uint32 HackingTheConstruct = 14430;
constexpr uint32 ArcaneConstruct = 36599;
constexpr uint32 ArcaneConstructSpawn = 99403;
constexpr uint32 ArcaneChaos = 68998;
constexpr uint32 ConstructVolley = 1;

struct npc_hacking_arcane_construct : SmartAI
{
    explicit npc_hacking_arcane_construct(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != ArcaneConstruct || option != 0)
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }

        if (!player || _attempt || !IsQuestConstruct() || !me->IsAlive() || me->isInCombat() ||
            HasEscortState(SMART_ESCORT_ESCORTING) || !CanParticipate(*player) ||
            player->GetNPCIfCanInteractWith(me->GetGUID(), UNIT_NPC_FLAG_GOSSIP) != me)
            return;

        GossipMenu const& shown = player->PlayerTalkClass->GetGossipMenu();
        auto attempt = player->GetQuestCancellationReceipt(HackingTheConstruct);
        if (shown.GetMenuId() != menu || !shown.GetItem(option) || !attempt || attempt->load())
            return;

        _attempt = std::move(attempt);
        _owner = player->GetGUID();
        _startWindow = 10000;
        _routeWindow = 150000;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        player->PlayerTalkClass->SendCloseGossip();
        SmartAI::sGossipSelect(player, menu, option);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (_attempt && type == POINT_MOTION_TYPE && GetScript()->GetPathId() == ArcaneConstruct &&
            id == _reachedPoint + 1 && id <= 4)
            _reachedPoint = id;
        SmartAI::MovementInform(type, id);
    }

    void SetData(uint32 id, uint32 point) override
    {
        if (id != ConstructVolley)
        {
            SmartAI::SetData(id, point);
            return;
        }

        if (!FindOwner() || !me->IsAlive() || GetScript()->GetPathId() != ArcaneConstruct ||
            !HasEscortState(SMART_ESCORT_PAUSED) || (point != 2 && point != 4) ||
            point != _reachedPoint || point != _lastVolley + 2 || _pendingVolley)
            return;

        _pendingVolley = point;
        _castWindow = 2000;
        if (me->CastSpell(me, ArcaneChaos, true) != SPELL_CAST_OK)
            _castWindow = 0;
    }

    bool HasPendingVolley() const { return _pendingVolley && FindOwner() && me->IsAlive(); }

    void AcknowledgeVolley()
    {
        if (HasPendingVolley())
        {
            _lastVolley = _pendingVolley;
            _pendingVolley = 0;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_attempt && (!FindOwner() || _routeWindow <= diff || (_pendingVolley && _castWindow <= diff)))
        {
            CancelRoute();
            return;
        }

        if (_attempt)
        {
            _routeWindow -= diff;
            if (_pendingVolley)
                _castWindow -= diff;
        }

        SmartAI::UpdateAI(diff);
        if (!_attempt)
            return;

        if (GetScript()->GetPathId() == ArcaneConstruct)
        {
            _startWindow = 0;
            return;
        }

        if (_startWindow > diff)
        {
            _startWindow -= diff;
            return;
        }

        Player* owner = FindOwner();
        if (owner && _reachedPoint == 4 && _lastVolley == 4)
            FinishRoute(*owner);
        else if (!owner || _pendingVolley != 4)
            CancelRoute();
    }

    void JustDied(Unit* killer) override
    {
        if (_attempt)
            ClearRoute();
        SmartAI::JustDied(killer);
    }

    bool IsQuestConstruct() const
    {
        return me->GetEntry() == ArcaneConstruct && me->GetDBTableGUIDLow() == ArcaneConstructSpawn && me->GetMapId() == 1;
    }

private:
    bool CanParticipate(Player const& player) const
    {
        Quest const* quest = sQuestDataStore->GetQuestTemplate(HackingTheConstruct);
        Group const* group = player.GetGroup();
        return quest && quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) && quest->GetObjectives().empty() &&
            player.IsAlive() && player.GetQuestStatus(HackingTheConstruct) == QUEST_STATUS_INCOMPLETE &&
            player.FindQuestSlot(HackingTheConstruct) < MAX_QUEST_LOG_SIZE &&
            (!group || !group->isRaidGroup() || quest->IsAllowedInRaid(me->GetMap()->GetDifficultyID()));
    }

    Player* FindOwner() const
    {
        Player* player = _attempt && !_attempt->load() ? ObjectAccessor::GetPlayer(*me, _owner) : nullptr;
        return player && CanParticipate(*player) && me->IsWithinDistInMap(player, 100.0f) ? player : nullptr;
    }

    void FinishRoute(Player& owner)
    {
        ClearRoute();
        Quest const* quest = sQuestDataStore->GetQuestTemplate(HackingTheConstruct);
        auto complete = [quest](Player& player)
        {
            player.CompleteQuest(HackingTheConstruct);
            if (player.GetQuestStatus(HackingTheConstruct) == QUEST_STATUS_COMPLETE)
                player.SendQuestComplete(quest);
        };
        if (Group* group = owner.GetGroup())
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
            if (Player* member = ref->getSource())
                    if (member != &owner && member->GetMap() == me->GetMap() && me->InSamePhase(member) &&
                        member->IsAtGroupRewardDistance(me) && CanParticipate(*member))
                        complete(*member);

        complete(owner);
        me->Kill(me);
    }

    void ClearRoute()
    {
        _attempt.reset();
        _owner.Clear();
        _reachedPoint = 0;
        _lastVolley = 0;
        _pendingVolley = 0;
        GetScript()->CancelPendingActions();
        GetScript()->SetPathId(0);
        StopPath(0, 0, true);
    }

    void CancelRoute()
    {
        ClearRoute();
        me->DespawnOrUnsummon(0, Seconds(1));
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    ObjectGuid _owner;
    uint32 _startWindow = 0;
    uint32 _routeWindow = 0;
    uint32 _castWindow = 0;
    uint32 _reachedPoint = 0;
    uint32 _lastVolley = 0;
    uint32 _pendingVolley = 0;
};

class spell_hacking_construct_arcane_chaos : public SpellScript
{
    PrepareSpellScript(spell_hacking_construct_arcane_chaos);

    npc_hacking_arcane_construct* GetConstruct()
    {
        Creature* construct = GetCaster()->ToCreature();
        return construct && construct->IsAIEnabled ? CAST_AI(npc_hacking_arcane_construct, construct->AI()) : nullptr;
    }

    bool Load() override
    {
        auto* construct = GetConstruct();
        return construct && construct->IsQuestConstruct();
    }

    SpellCastResult CheckCast()
    {
        auto* construct = GetConstruct();
        return construct && construct->HasPendingVolley() ? SPELL_CAST_OK : SPELL_FAILED_NOT_READY;
    }

    void SelectInvestigators(std::list<WorldObject*>& targets)
    {
        // Arcane Chaos searches around its caster regardless of its explicit target.
        // Keep the two original investigator types in the native area selection.
        targets.remove_if([](WorldObject* target)
        {
            Creature* creature = target->ToCreature();
            return !creature || !creature->IsAlive() || (creature->GetEntry() != 36592 && creature->GetEntry() != 36593);
        });
    }

    void AfterVolley()
    {
        if (auto* construct = GetConstruct())
            construct->AcknowledgeVolley();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hacking_construct_arcane_chaos::CheckCast);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hacking_construct_arcane_chaos::SelectInvestigators, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        AfterCast += SpellCastFn(spell_hacking_construct_arcane_chaos::AfterVolley);
    }

};

class spell_hand_me_downs_supplies : public SpellScript
{
    PrepareSpellScript(spell_hand_me_downs_supplies);

    static constexpr uint32 Quest = 14469;
    static constexpr uint32 DeadSoldier = 36756;
    static constexpr uint32 CreatePack = 69261;
    static constexpr uint32 Pack = 49599;

    bool Validate(SpellInfo const*) override
    {
        if (!ValidateSpellInfo({CreatePack}))
            return false;
        SpellEffectInfo const* effect = sSpellMgr->GetSpellInfo(CreatePack)->GetEffect(EFFECT_0);
        return effect && effect->Effect == SPELL_EFFECT_CREATE_ITEM && effect->ItemType == Pack;
    }

    static bool CanCollect(Player const& player, Creature const& source)
    {
        return source.GetDBTableGUIDLow() && source.GetMapId() == 1 && source.GetZoneId() == 16 &&
            source.IsInWorld() && !source.IsDespawn() && source.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) &&
            player.IsAlive() && player.IsWithinDistInMap(&source, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&source) &&
            player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(Quest) < MAX_QUEST_LOG_SIZE &&
            player.HasQuestForItem(Pack);
    }

    SpellCastResult CheckCast()
    {
        Unit* target = GetExplTargetUnit();
        if (!target || target->GetEntry() != DeadSoldier)
            return SPELL_CAST_OK;

        Creature* source = target->ToCreature();
        Player* player = GetCaster()->ToPlayer();
        return source && player && CanCollect(*player, *source) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Collect()
    {
        Creature* source = GetHitCreature();
        Player* player = GetCaster()->ToPlayer();
        if (!source || source->GetEntry() != DeadSoldier || !player || !CanCollect(*player, *source))
            return;

        ItemPosCountVec destination;
        InventoryResult result = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, Pack, 1);
        if (result != EQUIP_ERR_OK)
        {
            player->SendEquipError(result, nullptr, nullptr, Pack);
            return;
        }

        // The cover spell is still executing. Run the instant item effect now
        // and acknowledge only the pack actually stored by the native spell.
        uint32 const before = player->GetItemCount(Pack);
        if (player->CastSpell(player, CreatePack, true) == SPELL_CAST_OK && player->GetItemCount(Pack) > before)
            source->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hand_me_downs_supplies::CheckCast);
        AfterHit += SpellHitFn(spell_hand_me_downs_supplies::Collect);
    }
};

constexpr uint32 WingsOfSteel = 37139;
constexpr uint32 WingsOfSteelVehicle = 490;
constexpr uint32 WingsLandingPoint = 17;
constexpr uint32 WingsSlowFall = 12438;
constexpr uint32 WingsEject = 68576;
constexpr uint8 MaxWingsLandingAttempts = 4;

struct npc_wings_of_steel : SmartAI
{
    explicit npc_wings_of_steel(Creature* creature) : SmartAI(creature) { }

    bool CanBoard() const
    {
        Vehicle const* vehicle = GetWingsVehicle();
        return vehicle && !_arrived && me->IsAlive() && !me->IsDespawn() && !vehicle->GetPassenger(0);
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (_arrived && seat == 0 && apply)
        {
            // A native join queued before arrival may complete after it.
            // Let the join finish before running the protected exit again.
            SetDespawnTime(0);
            _returnScheduled = false;
            _landingAttempts = 0;
            _retryDelay = 1;
            return;
        }

        SmartAI::PassengerBoarded(passenger, seat, apply);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        bool const landing = !_arrived && type == POINT_MOTION_TYPE && point == WingsLandingPoint &&
            HasEscortState(SMART_ESCORT_ESCORTING) && GetScript()->GetPathId() == WingsOfSteel && GetWingsVehicle();
        SmartAI::MovementInform(type, point);
        if (landing)
        {
            _arrived = true;
            LandPassenger();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (!_arrived || _returnScheduled || me->IsDespawn())
            return;

        Vehicle const* vehicle = GetWingsVehicle();
        if (vehicle && !vehicle->GetPassenger(0))
            ScheduleReturn();
        else if (_retryDelay)
        {
            if (_retryDelay > diff)
                _retryDelay -= diff;
            else
                LandPassenger();
        }
    }

    void JustRespawned() override
    {
        _arrived = false;
        _returnScheduled = false;
        _landingAttempts = 0;
        _retryDelay = 0;
        SmartAI::JustRespawned();
    }

private:
    Vehicle* GetWingsVehicle() const
    {
        Vehicle* vehicle = me->GetVehicleKit();
        return me->GetEntry() == WingsOfSteel && me->GetMapId() == 1 && me->GetDBTableGUIDLow() && vehicle &&
            vehicle->GetVehicleInfo()->ID == WingsOfSteelVehicle ? vehicle : nullptr;
    }

    void LandPassenger()
    {
        _retryDelay = 0;
        Vehicle* vehicle = GetWingsVehicle();
        if (!vehicle)
            return;

        Unit* occupant = vehicle->GetPassenger(0);
        if (!occupant)
        {
            ScheduleReturn();
            return;
        }

        ++_landingAttempts;
        if (Player* rider = occupant->ToPlayer(); rider && rider->IsAlive() && rider->GetVehicle() == vehicle)
        {
            if (_landingAttempts == 1 || !rider->HasAura(WingsSlowFall, rider->GetGUID()))
                rider->CastSpell(rider, WingsSlowFall, true);

            if (rider->HasAura(WingsSlowFall, rider->GetGUID()) && vehicle->GetPassenger(0) == rider)
            {
                me->CastSpell(me, WingsEject, true);
                if (!vehicle->GetPassenger(0) && rider->GetVehicle() != vehicle)
                {
                    ScheduleReturn();
                    return;
                }
            }
        }

        if (_landingAttempts < MaxWingsLandingAttempts)
            _retryDelay = 250;
        else
            TC_LOG_WARN("scripts", "Wings of Steel: landing could not safely detach the passenger of spawn " UI64FMTD ".", me->GetDBTableGUIDLow());
    }

    void ScheduleReturn()
    {
        _returnScheduled = true;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        SetDespawnTime(2001);
        StartDespawn();
    }

    uint32 _retryDelay = 0;
    uint8 _landingAttempts = 0;
    bool _arrived = false;
    bool _returnScheduled = false;
};

class condition_wings_of_steel_boarding : public ConditionScript
{
public:
    condition_wings_of_steel_boarding() : ConditionScript("condition_wings_of_steel_boarding") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        WorldObject* clicker = source.mConditionTargets[0];
        WorldObject* clicked = source.mConditionTargets[1];
        Creature* wings = clicked ? clicked->ToCreature() : nullptr;
        auto* ai = wings && wings->IsAIEnabled ? CAST_AI(npc_wings_of_steel, wings->AI()) : nullptr;
        return clicker && clicker->IsPlayer() && ai && ai->CanBoard();
    }
};

constexpr uint32 PushTheButton = 14477;
constexpr uint32 GoblinDetonator = 196870;
constexpr uint64 DetonatorSpawn = 181401;
constexpr uint32 Gorek = 36662;
constexpr uint64 GorekSpawn = 3101072;

constexpr uint32 IceCold = 14261;
constexpr uint32 SableDrake = 36640;
constexpr uint32 Cryomatic = 49596;
constexpr uint32 FreezeLens = 69230;
constexpr uint32 Frozen = 69202;
constexpr uint32 FrozenStun = 163091;

struct npc_ice_cold_sable_drake : SmartAI
{
    explicit npc_ice_cold_sable_drake(Creature* creature) : SmartAI(creature) { }

    bool CanFreeze(Player const& player) const
    {
        return !_freezer && me->IsAlive() && me->GetEntry() == SableDrake && me->GetDBTableGUIDLow() &&
            me->GetMapId() == 1 && me->GetZoneId() == 16 && Eligible(player);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        SmartAI::SpellHit(caster, spell);
        if (!spell || spell->Id != FreezeLens)
            return;

        auto* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || !CanFreeze(*player) || !me->HasAura(FreezeLens, player->GetGUID()))
            return;

        _freezer = player->GetGUID();
        _attempt = player->GetQuestCancellationReceipt(IceCold);
        _timer = 7000;
        me->AddAura(Frozen, me);
        me->AddAura(FrozenStun, me);
    }

    void Reset() override
    {
        CancelFreeze();
        SmartAI::Reset();
    }

    void JustDied(Unit* killer) override
    {
        ClearFreeze();
        SmartAI::JustDied(killer);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (!_freezer || !me->IsAlive())
            return;

        auto attempt = _attempt.lock();
        auto* player = ObjectAccessor::GetPlayer(*me, _freezer);
        if (!attempt || attempt->load(std::memory_order_acquire) || !player || !Eligible(*player))
        {
            CancelFreeze();
            return;
        }

        if (diff < _timer)
        {
            _timer -= diff;
            return;
        }

        // A normal tap already supplies its player and group through Unit::Kill.
        // Untapped Cryomatic deaths use the quest event credit without adding combat loot.
        bool const nativeTap = me->IsDamageEnoughForLootingAndReward() && me->GetLootRecipient();
        ClearFreeze();
        me->Kill(me);
        if (!me->IsAlive() && !nativeTap && !attempt->load(std::memory_order_acquire) && Eligible(*player))
        {
            // The generic creature-event helper tries talk credit for the owner first.
            // Use the real corpse for kill attribution and native group range instead.
            auto const reward = [this](Player* member)
            {
                if (member && member->IsInWorld() && (member->IsAlive() || !member->GetCorpse()) &&
                    me->InSamePhase(member) && member->IsAtGroupRewardDistance(me))
                    member->KilledMonsterCredit(SableDrake, me->GetGUID());
            };
            if (auto* group = player->GetGroup())
                group->BroadcastWorker(reward);
            else
                reward(player);
        }
    }

private:
    ObjectGuid _freezer;
    std::weak_ptr<QuestCancellationReceipt const> _attempt;
    uint32 _timer = 0;

    bool Eligible(Player const& player) const
    {
        return player.IsInWorld() && player.IsAlive() && me->IsInMap(&player) && me->InSamePhase(&player) &&
            player.GetQuestStatus(IceCold) == QUEST_STATUS_INCOMPLETE;
    }

    void ClearFreeze()
    {
        _freezer.Clear();
        _attempt.reset();
        _timer = 0;
    }

    void CancelFreeze()
    {
        if (!_freezer)
            return;

        ObjectGuid const caster = _freezer;
        ClearFreeze();
        me->RemoveAurasDueToSpell(FreezeLens, caster);
        me->RemoveAurasDueToSpell(Frozen, me->GetGUID());
        me->RemoveAurasDueToSpell(Frozen, caster);
        me->RemoveAurasDueToSpell(FrozenStun, me->GetGUID());
    }
};

class spell_ice_cold_cryomatic : public SpellScript
{
    PrepareSpellScript(spell_ice_cold_cryomatic);

    SpellCastResult CheckCast()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* item = GetCastItem();
        auto* target = GetExplTargetUnit();
        auto* creature = target ? target->ToCreature() : nullptr;
        auto* drake = creature && creature->IsAIEnabled ? CAST_AI(npc_ice_cold_sable_drake, creature->AI()) : nullptr;
        return player && item && item->GetEntry() == Cryomatic && drake && drake->CanFreeze(*player)
            ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_ice_cold_cryomatic::CheckCast);
    }
};

class go_azshara_goblin_detonator : public GameObjectScript
{
public:
    go_azshara_goblin_detonator() : GameObjectScript("go_azshara_goblin_detonator") { }

    bool OnGossipHello(Player* player, GameObject* button) override
    {
        if (button->GetEntry() != GoblinDetonator || button->GetDBTableGUIDLow() != DetonatorSpawn ||
            button->GetMapId() != 1)
            return false;

        QuestStatus const status = player->GetQuestStatus(PushTheButton);
        if ((status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE) ||
            player->FindQuestSlot(PushTheButton) >= MAX_QUEST_LOG_SIZE ||
            player->GetQuestObjectiveData(PushTheButton, GoblinDetonator) ||
            !player->IsAlive() || !button->isSpawned() || button->getLootState() != GO_READY ||
            !button->IsWithinDistInMap(player, button->GetInteractionDistance()) ||
            !button->IsWithinLOSInMap(player) ||
            button->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE))
            return true;

        // Older logs could reach COMPLETE on acceptance with no detonation.
        if (status == QUEST_STATUS_COMPLETE)
            player->IncompleteQuest(PushTheButton);

        button->UseDoorOrButton(0, false, player);
        player->KillCreditGO(GoblinDetonator, button->GetGUID());

        ObjectGuid const speaker = ObjectGuid::Create<HighGuid::Creature>(1, Gorek, GorekSpawn);
        if (Creature* gorek = button->GetMap()->GetCreature(speaker))
            if (gorek->IsAlive() && gorek->IsWithinDistInMap(player, 15.0f))
                sCreatureTextMgr->SendChat(gorek, 0, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);

        player->AddQuestDelayedEvent(PushTheButton, 5500, [player, speaker]
        {
            if (!player->IsInWorld() || !player->IsAlive() || player->GetMapId() != 1 ||
                player->GetQuestStatus(PushTheButton) != QUEST_STATUS_COMPLETE ||
                !player->GetQuestObjectiveData(PushTheButton, GoblinDetonator))
                return;

            if (Creature* gorek = player->GetMap()->GetCreature(speaker))
                if (gorek->IsAlive() && gorek->IsWithinDistInMap(player, 15.0f))
                    sCreatureTextMgr->SendChat(gorek, 1, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
        });
        return true;
    }
};
}

void AddSC_azshara()
{
    new go_azshara_goblin_detonator();
    new condition_azsharite_rider();
    new condition_wings_of_steel_boarding();
    new player_stone_cold_recovery();
    RegisterCreatureAI(npc_azsharite_gormungan);
    RegisterCreatureAI(npc_azsharite_rocketway_rat);
    RegisterCreatureAI(npc_hacking_arcane_construct);
    RegisterCreatureAI(npc_wings_of_steel);
    RegisterCreatureAI(npc_stone_cold_miner);
    RegisterCreatureAI(npc_ice_cold_sable_drake);
    RegisterSpellScript(spell_stone_cold_lugging);
    RegisterSpellScript(spell_hacking_construct_arcane_chaos);
    RegisterSpellScript(spell_hand_me_downs_supplies);
    RegisterSpellScript(spell_ice_cold_cryomatic);
}
