#ifndef LEGIONCORE_VASHJIR_WILHAI_SCRIPT_H
#define LEGIONCORE_VASHJIR_WILHAI_SCRIPT_H

#include "MoveSpline.h"
#include "QuestObjectScope.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "VashjirWilhai.h"
#include <cmath>

namespace VashjirWilhai
{
constexpr uint32 TotemItem = 57409;
constexpr uint32 TotemEntry = 42394;
constexpr uint32 SummonTotem = 79127;
constexpr uint32 TotemProperties = 2973;
constexpr uint32 Shrinkage = 79129;
constexpr uint32 ShrinkageBeam = 79139;
constexpr uint32 Trapped = 78326;
constexpr uint32 TentacleVisual = 87815;

inline bool InNightmareDepths(WorldObject const& actor)
{
    return actor.GetMapId() == MapId && actor.GetAreaId() == Area;
}

inline bool CanUseTotem(Player& player)
{
    return player.IsAlive() && !player.HasPendingTeleport() && InNightmareDepths(player) &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

inline bool IsTentacle(Creature const* tentacle)
{
    return tentacle && tentacle->GetEntry() == Tentacle && tentacle->IsAlive() && InNightmareDepths(*tentacle) &&
        TentacleBit(tentacle->GetDBTableGUIDLow());
}

inline Player* TotemOwner(Unit* caster)
{
    auto* totem = caster ? caster->ToTempSummon() : nullptr;
    if (!totem || totem->GetEntry() != TotemEntry || !totem->IsAlive() ||
        totem->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonTotem || !InNightmareDepths(*totem))
        return nullptr;
    auto* owner = totem->GetSummoner();
    auto* player = owner ? owner->ToPlayer() : nullptr;
    auto const scope = totem->GetQuestObjectScope().lock();
    if (!player || !CanUseTotem(*player) || !scope || scope->Cancelled || scope->Owner != player->GetGUID() ||
        scope->CancellationReceipt() != player->GetQuestCancellationReceipt(QuestId))
        return nullptr;
    return player;
}

struct npc_vashjir_tentacle_horror : SmartAI
{
    explicit npc_vashjir_tentacle_horror(Creature* creature) : SmartAI(creature) { }

    void Reset() override
    {
        SmartAI::Reset();
        if (IsTentacle(me) && !me->HasAura(TentacleVisual))
            me->CastSpell(me, TentacleVisual, true);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        SmartAI::SpellHit(caster, spell);
        if (spell->Id != ShrinkageBeam || !IsTentacle(me) || !TotemOwner(caster) || !caster->InSamePhase(me))
            return;
        if (me->UpdateEntry(Shrunken))
        {
            me->RemoveAurasDueToSpell(TentacleVisual);
            me->CastSpell(me, Shrinkage, true);
            SetCombatMove(false);
        }
    }
};

class spell_vashjir_shrinkage_totem : public SpellScript
{
    PrepareSpellScript(spell_vashjir_shrinkage_totem);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ShrinkageBeam}) && sSummonPropertiesStore.LookupEntry(TotemProperties);
    }

    SpellCastResult CheckCast()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* item = GetCastItem();
        if (!player || !item || item->GetEntry() != TotemItem || item->GetOwnerGUID() != player->GetGUID() ||
            !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        if (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE)
            if (auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId))
                player->CanRewardQuest(quest, false);
        if (!CanUseTotem(*player))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        std::list<Creature*> targets;
        auto const* beam = sSpellMgr->GetSpellInfo(ShrinkageBeam);
        auto const radius = beam->GetEffect(EFFECT_0)->CalcRadius(player);
        player->GetCreatureListWithEntryInGrid(targets, Tentacle, radius + 3.f);
        if (std::none_of(targets.begin(), targets.end(), [player](Creature const* target)
            { return IsTentacle(target) && player->InSamePhase(target) && player->IsWithinLOSInMap(target); }))
            return SPELL_FAILED_BAD_TARGETS;
        _receipt = player->GetQuestCancellationReceipt(QuestId);
        return _receipt ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void OnSummon(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* player = GetCaster()->ToPlayer();
        auto const* where = GetHitDest();
        if (!player || !where || !CanUseTotem(*player) || !_receipt || _receipt->load(std::memory_order_acquire) ||
            player->GetQuestCancellationReceipt(QuestId) != _receipt || !player->GetItemByEntry(TotemItem))
            return;
        auto const* properties = sSummonPropertiesStore.LookupEntry(TotemProperties);
        auto const duration = GetSpellInfo()->GetDuration();
        if (properties && duration > 0)
            if (auto* totem = player->GetMap()->SummonCreature(TotemEntry, *where, properties, uint32(duration), player,
                ObjectGuid::Empty, SummonTotem))
            {
                player->BindQuestObject(QuestId, totem, false);
                totem->CastSpell(totem, ShrinkageBeam, true);
            }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_vashjir_shrinkage_totem::CheckCast);
        OnEffectHit += SpellEffectFn(spell_vashjir_shrinkage_totem::OnSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }

    std::shared_ptr<QuestCancellationReceipt const> _receipt;
};

class spell_vashjir_shrinkage_beam : public SpellScript
{
    PrepareSpellScript(spell_vashjir_shrinkage_beam);

    void Select(std::list<WorldObject*>& targets)
    {
        auto* caster = GetCaster();
        if (!TotemOwner(caster))
        {
            targets.clear();
            return;
        }
        targets.remove_if([caster](WorldObject const* target)
        {
            return !target || !IsTentacle(target->ToCreature()) || !caster->InSamePhase(target) || !caster->IsWithinLOSInMap(target);
        });
        if (targets.size() > 1)
        {
            auto const nearest = *std::min_element(targets.begin(), targets.end(), [caster](WorldObject const* left, WorldObject const* right)
                { return caster->GetExactDist(left) < caster->GetExactDist(right); });
            targets.assign(1, nearest);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_vashjir_shrinkage_beam::Select, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

struct npc_vashjir_wilhai : ScriptedAI
{
    explicit npc_vashjir_wilhai(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _waiting.clear();
        _moving = false;
        _released = false;
        me->SetReactState(REACT_PASSIVE);
        if (me->GetDBTableGUIDLow() == WilhaiSpawn)
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            me->CastSpell(me, Trapped, true);
        }
    }

    void MoveInLineOfSight(Unit* unit) override
    {
        if (auto* player = unit->ToPlayer())
            Queue(*player);
    }

    void SetGUID(ObjectGuid const& guid, int32 action) override
    {
        if (action == ReleaseRequest)
            if (auto* player = ObjectAccessor::GetPlayer(*me, guid))
                Queue(*player);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE || point != ReleaseRequest || !_moving)
            return;
        _moving = false;
        _released = true;
        for (auto const& [guid, receipt] : _waiting)
            if (auto* player = ObjectAccessor::GetPlayer(*me, guid))
                Credit(*player, receipt.lock());
        _waiting.clear();
        me->DespawnOrUnsummon(2000);
    }

private:
    bool NeedsRelease(Player& player) const
    {
        auto const* progress = player.getQuestStatus(QuestId);
        return me->GetDBTableGUIDLow() == WilhaiSpawn && player.IsInWorld() && player.GetMap() == me->GetMap() &&
            InNightmareDepths(player) && player.InSamePhase(me) && progress && progress->Status == QUEST_STATUS_INCOMPLETE &&
            (progress->SavedScriptData & (AllTentacles | Released)) == AllTentacles;
    }

    void Credit(Player& player, std::shared_ptr<QuestCancellationReceipt const> const& receipt)
    {
        if (!NeedsRelease(player) || !receipt || receipt->load(std::memory_order_acquire) ||
            player.GetQuestCancellationReceipt(QuestId) != receipt)
            return;
        auto* progress = player.getQuestStatus(QuestId);
        if (auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId))
        {
            for (auto const& objective : quest->GetObjectives())
                if (objective.ID == Objective)
                    player.SetQuestObjectiveData(quest, &objective, 0);
            progress->SavedScriptData |= Released;
            player.SetQuestStatus(QuestId, QUEST_STATUS_INCOMPLETE);
            player.KilledMonsterCredit(Wilhai, me->GetGUID());
        }
    }

    void Queue(Player& player)
    {
        if (!NeedsRelease(player) || !me->IsWithinDistInMap(&player, ReleaseRange))
            return;
        auto const receipt = player.GetQuestCancellationReceipt(QuestId);
        if (_released)
        {
            Credit(player, receipt);
            return;
        }
        _waiting[player.GetGUID()] = receipt;
        if (!_moving)
        {
            _moving = true;
            me->RemoveAurasDueToSpell(Trapped);
            me->SetDisableGravity(true);
            float const orientation = me->GetOrientation();
            Position const escape{me->GetPositionX() + 65.f * std::cos(orientation),
                me->GetPositionY() + 65.f * std::sin(orientation), me->GetPositionZ() + 18.f, orientation};
            me->GetMotionMaster()->MovePoint(ReleaseRequest, escape, false);
        }
    }

    bool _moving = false;
    bool _released = false;
    std::unordered_map<ObjectGuid, std::weak_ptr<QuestCancellationReceipt const>> _waiting;
};
}

#endif
