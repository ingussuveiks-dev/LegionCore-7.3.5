#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 MapId = 1116;
constexpr uint32 FacingDemons = 35194;
constexpr uint32 SocretharsFury = 35195;
constexpr uint32 Gate = 88397;
constexpr uint64 GateSpawn = 313066;
constexpr uint32 GateCredit = 88396;
constexpr uint32 Charge = 88399;
constexpr uint32 PlantCharge = 176468;
constexpr uint64 LaandaAtTheStairs = 312999;
constexpr uint64 LaandasScroll = 19616932;

bool IsDemonGate(Creature const* gate)
{
    return gate && gate->GetEntry() == Gate && gate->GetDBTableGUIDLow() == GateSpawn && gate->GetMapId() == MapId;
}

bool HasDestroyedGate(Player const& player)
{
    return player.GetQuestRewardStatus(FacingDemons) || player.GetQuestObjectiveData(FacingDemons, GateCredit);
}

bool StoryUsesScroll(Player const& player)
{
    auto const next = player.GetQuestStatus(SocretharsFury);
    return player.GetQuestStatus(FacingDemons) == QUEST_STATUS_COMPLETE ||
        (player.GetQuestRewardStatus(FacingDemons) && next != QUEST_STATUS_COMPLETE && next != QUEST_STATUS_REWARDED);
}

bool CanPlantCharge(Player& player, Creature const* gate)
{
    return IsDemonGate(gate) && gate->IsAlive() && !gate->IsDespawn() && player.IsAlive() && player.CanContact() &&
        !player.IsSpectator() && !player.HasPendingTeleport() && !player.GetVehicle() &&
        player.GetQuestStatus(FacingDemons) == QUEST_STATUS_INCOMPLETE && !HasDestroyedGate(player) &&
        gate->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && gate->InSamePhase(&player) && gate->IsWithinLOSInMap(&player);
}

struct npc_facing_demons_gate final : ScriptedAI
{
    explicit npc_facing_demons_gate(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        Player const* player = viewer ? viewer->ToPlayer() : nullptr;
        return !IsDemonGate(me) || !player || !HasDestroyedGate(*player);
    }
};

struct npc_facing_demons_charge final : ScriptedAI
{
    explicit npc_facing_demons_charge(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto* summon = me->ToTempSummon();
        return !summon || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != PlantCharge ||
            (viewer && summon->GetSummonerGUID() == viewer->GetGUID());
    }

    void IsSummonedBy(Unit* owner) override
    {
        if (me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == PlantCharge)
        {
            me->SetReactState(REACT_PASSIVE);
            me->AddDelayedEvent(owner->IsPlayer() ? 4000 : 1, [bomb = me] { bomb->DespawnOrUnsummon(); });
        }
    }
};

struct npc_facing_demons_laanda final : ScriptedAI
{
    explicit npc_facing_demons_laanda(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        Player const* player = viewer ? viewer->ToPlayer() : nullptr;
        return !player || me->GetMapId() != MapId || me->GetDBTableGUIDLow() != LaandaAtTheStairs ||
            !StoryUsesScroll(*player);
    }
};

struct go_facing_demons_scroll final : GameObjectAI
{
    explicit go_facing_demons_scroll(GameObject* object) : GameObjectAI(object) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        Player const* player = viewer ? viewer->ToPlayer() : nullptr;
        return go->GetMapId() != MapId || go->GetDBTableGUIDLow() != LaandasScroll ||
            (player && StoryUsesScroll(*player));
    }

    bool GossipUse(Player* player) override
    {
        return !CanBeVisibleFor(player) || !player->IsAlive() || !player->CanContact() || !go->InSamePhase(player) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !go->IsWithinLOSInMap(player);
    }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }
};

class spell_facing_demons_plant_charge final : public SpellScript
{
    PrepareSpellScript(spell_facing_demons_plant_charge);

    Creature* GetGate() const
    {
        return ObjectAccessor::GetCreature(*GetCaster(), GetOriginalTargetGUID());
    }

    SpellCastResult Check()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || !CanPlantCharge(*player, GetGate()))
            return SPELL_FAILED_BAD_TARGETS;
        auto attempt = player->GetQuestCancellationReceipt(FacingDemons);
        if (!attempt || attempt->load() || (_attempt && _attempt != attempt))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        _attempt = std::move(attempt);
        return SPELL_CAST_OK;
    }

    void CheckPlacement(SpellEffIndex index)
    {
        _placing = Check() == SPELL_CAST_OK;
        if (_placing)
            _existingCharges = *GetCaster()->GetSummonList(Charge);
        else
            PreventHitDefaultEffect(index);
    }

    void CheckCredit(SpellEffIndex index)
    {
        Player* player = GetHitPlayer();
        auto* gate = GetGate();
        if (_placing && player && player == GetCaster() && Check() == SPELL_CAST_OK)
            for (auto const& guid : *player->GetSummonList(Charge))
                if (auto* bomb = player->GetMap()->GetCreature(guid); bomb && bomb->IsAlive() && !bomb->IsDespawn() &&
                    std::find(_existingCharges.begin(), _existingCharges.end(), guid) == _existingCharges.end() &&
                    bomb->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == PlantCharge && bomb->GetExactDist(gate) < 1.f)
                    return; // Effect 2 awards the original personal credit after the real charge appears.
        PreventHitDefaultEffect(index);
    }

    void RefreshGate()
    {
        if (auto const* player = GetHitPlayer(); player && HasDestroyedGate(*player))
            if (auto* gate = GetGate())
                gate->UpdateObjectVisibility();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_facing_demons_plant_charge::Check);
        OnEffectHit += SpellEffectFn(spell_facing_demons_plant_charge::CheckPlacement, EFFECT_0, SPELL_EFFECT_SUMMON);
        OnEffectHitTarget += SpellEffectFn(spell_facing_demons_plant_charge::CheckCredit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
        AfterHit += SpellHitFn(spell_facing_demons_plant_charge::RefreshGate);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    GuidList _existingCharges;
    bool _placing = false;
};
}

void AddSC_facing_demons()
{
    RegisterCreatureAI(npc_facing_demons_gate);
    RegisterCreatureAI(npc_facing_demons_charge);
    RegisterCreatureAI(npc_facing_demons_laanda);
    RegisterGameObjectAI(go_facing_demons_scroll);
    RegisterSpellScript(spell_facing_demons_plant_charge);
}
