#ifndef LEGIONCORE_LOST_ISLES_WEED_WHACKER_H
#define LEGIONCORE_LOST_ISLES_WEED_WHACKER_H

#include "Item.h"
#include "QuestObjectScope.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "Vehicle.h"

namespace LostIslesWeedWhacker
{
constexpr uint32 MapId = 648;
constexpr uint32 Vale = 4780;
constexpr uint32 QuestId = 14236;
constexpr uint32 Tool = 49108;
constexpr uint32 Mower = 68212;
constexpr uint32 Damage = 68213;
constexpr uint32 Beam = 68214;
constexpr uint32 SummonChanneler = 68216;
constexpr uint32 Ride = 68217;
constexpr uint32 Buff = 68824;
constexpr uint32 Channeler = 35903;
constexpr uint32 MowerVehicle = 493;
constexpr uint32 ChannelerSeat = 5546;

inline bool CanMaintain(Player const* player)
{
    if (!player || !player->IsInWorld() || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() ||
        player->GetMapId() != MapId || player->GetAreaId() != Vale || !player->HasItemCount(Tool, 1))
        return false;
    auto const status = player->GetQuestStatus(QuestId);
    return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
}

inline bool IsValePlant(WorldObject const* target)
{
    if (!target || target->GetMapId() != MapId || target->GetAreaId() != Vale)
        return false;
    uint32 const entry = target->GetEntry();
    return entry == 35896 || entry == 35897 || entry == 35995;
}

struct npc_lost_isles_weed_whacker_channel : ScriptedAI
{
    explicit npc_lost_isles_weed_whacker_channel(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonChanneler || !CanMaintain(player) ||
            !player->HasAura(Mower, player->GetGUID()) || !player->GetVehicleKit() ||
            player->GetVehicleKit()->GetVehicleInfo()->ID != MowerVehicle)
            return;

        auto* vehicle = player->GetVehicleKit();
        auto const seat = vehicle->Seats.find(0);
        if (seat == vehicle->Seats.end() || seat->second.SeatInfo->ID != ChannelerSeat || seat->second.Passenger.Guid)
            return;

        player->BindQuestObject(QuestId, me);
        me->SetReactState(REACT_PASSIVE);
        // Vehicle 493 reserves seat zero for the channeler. It cannot be selected as an ordinary free seat.
        me->CastCustomSpell(Ride, SPELLVALUE_BASE_POINT0, 1, player, true);
    }

    void UpdateLifecycle(uint32) override
    {
        if (_beamStarted)
            return;
        auto* summon = me->ToTempSummon();
        auto* owner = summon ? summon->GetSummoner() : nullptr;
        if (owner && me->GetVehicleBase() == owner)
        {
            _beamStarted = true;
            me->CastSpell(owner, Beam, true);
        }
    }

private:
    bool _beamStarted = false;
};

class spell_weed_whacker : public SpellScript
{
    PrepareSpellScript(spell_weed_whacker);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({Mower, Damage, Beam, SummonChanneler, Ride, Buff});
    }

    SpellCastResult CheckUse()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* item = GetCastItem();
        if (!player || !item || item->GetEntry() != Tool || item->GetOwnerGUID() != player->GetGUID())
            return SPELL_FAILED_CASTER_AURASTATE;
        if (player->HasAura(Mower, player->GetGUID()))
            return SPELL_CAST_OK;
        if (!CanMaintain(player) || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            player->GetVehicle() || player->GetVehicleKit())
            return SPELL_FAILED_CASTER_AURASTATE;
        return SPELL_CAST_OK;
    }

    void Toggle(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (CheckUse() != SPELL_CAST_OK)
            return;
        auto* player = GetCaster()->ToPlayer();
        if (player->HasAura(Mower, player->GetGUID()))
            player->RemoveAurasDueToSpell(Mower, player->GetGUID());
        else
            player->CastSpell(player, Mower, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_weed_whacker::CheckUse);
        OnEffectHitTarget += SpellEffectFn(spell_weed_whacker::Toggle, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class aura_lost_isles_weed_whacker : public AuraScript
{
    PrepareAuraScript(aura_lost_isles_weed_whacker);

    bool Load() override
    {
        auto* unit = GetUnitOwner();
        return unit && unit->ToPlayer() && unit->GetGUID() == GetCasterGUID();
    }

    void StartChannel(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* player = GetTarget()->ToPlayer();
        if (!CanMaintain(player) || !player->GetVehicleKit() || player->GetVehicleKit()->GetVehicleInfo()->ID != MowerVehicle)
            return;

        _attempt = player->GetQuestCancellationReceipt(QuestId);
        if (auto const result = player->CastSpell(player, SummonChanneler, true); result != SPELL_CAST_OK)
            TC_LOG_DEBUG("scripts", "Weed Whacker: failed to summon the channel actor (%u)", uint32(result));
    }

    void Update(uint32)
    {
        auto* player = GetUnitOwner()->ToPlayer();
        if (!CanMaintain(player) || !_attempt || _attempt->load() || _attempt != player->GetQuestCancellationReceipt(QuestId))
            GetAura()->Remove();
    }

    void StopChannel(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* player = GetTarget()->ToPlayer();
        if (auto* map = player->FindMap())
        {
            auto const summons = *player->GetSummonList(Channeler);
            for (auto const& guid : summons)
                if (auto* creature = map->GetCreature(guid); creature && creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonChanneler)
                {
                    player->RemoveAurasDueToSpell(Ride, guid);
                    player->RemoveAurasDueToSpell(Beam, guid);
                    creature->DespawnOrUnsummon();
                }
        }
        player->RemoveAurasDueToSpell(Buff, player->GetGUID());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(aura_lost_isles_weed_whacker::StartChannel, EFFECT_0, SPELL_AURA_SET_VEHICLE_ID, AURA_EFFECT_HANDLE_REAL);
        OnAuraUpdate += AuraUpdateFn(aura_lost_isles_weed_whacker::Update);
        OnEffectRemove += AuraEffectRemoveFn(aura_lost_isles_weed_whacker::StopChannel, EFFECT_0, SPELL_AURA_SET_VEHICLE_ID, AURA_EFFECT_HANDLE_REAL);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class spell_lost_isles_weed_whacker_damage : public SpellScript
{
    PrepareSpellScript(spell_lost_isles_weed_whacker_damage);

    void SelectPlants(std::list<WorldObject*>& targets)
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* trigger = GetTriggeredAuraEff();
        if (!CanMaintain(player) || !trigger || trigger->GetId() != Mower ||
            trigger->GetBase() != player->GetAura(Mower, player->GetGUID()))
        {
            targets.clear();
            return;
        }
        targets.remove_if([](WorldObject const* target) { return !IsValePlant(target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lost_isles_weed_whacker_damage::SelectPlants, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lost_isles_weed_whacker_damage::SelectPlants, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};
}

#endif
