#include "BadYak.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
using namespace BadYak;

constexpr uint32 BagOfRocks = 61617;
constexpr uint32 Kyana = 61585;
constexpr uint32 Interact = 119919;
constexpr uint32 Knockback = 119950;
constexpr uint32 Bite = 119951;
constexpr uint32 Lifetime = 180000;
constexpr uint32 NoStage = 4;
constexpr uint32 StageSpells[] = {119912, 119916, 119917, Approach};
constexpr uint32 Credits[] = {61606, 61607, 61608, 61609};
Position const YakPosition{2184.8f, 4827.8f, 181.951f, 3.65f};
Position const BagPosition{2180.7f, 4828.3f, 181.951f, 6.05f};

uint32 CurrentStage(Player const& player)
{
    for (uint32 stage = 0; stage < NoStage; ++stage)
        if (!player.GetQuestObjectiveData(QuestId, Credits[stage]))
            return stage;
    return NoStage;
}

Creature* FindActor(Player& player, uint32 entry)
{
    for (ObjectGuid const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() &&
            !creature->IsQuestObjectExpired() && creature->InSamePhase(&player))
            return creature;
    return nullptr;
}

void Speak(Creature* speaker, Player& player, uint8 group)
{
    if (speaker)
        sCreatureTextMgr->SendChat(speaker, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
}

TempSummon* Publish(Player& player, uint32 entry, Position const& position)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(3053);
    if (!properties)
        return nullptr;

    Map* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    player.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(position);
    actor->SetCreatorGUID(player.GetGUID());
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    auto* summon = actor.release();
    summon->InitSummon();
    return summon;
}

bool CanApproach(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId &&
        player.GetExactDist(YakPosition) < 30.0f && !player.isInFlight() && !player.IsBeingTeleported() &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

class RuthersAI : public ScriptedAI
{
public:
    explicit RuthersAI(Creature* creature) : ScriptedAI(creature) { }

    bool CanChannel(Player& player, uint32 spell) const
    {
        return _stage < NoStage && StageSpells[_stage] == spell && CurrentStage(player) == _stage && CanInteract(player);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        auto* player = caster->ToPlayer();
        if (spell->Id != Interact || !player || !CanInteract(*player) ||
            player->HasAura(Board) || _reactionPending)
            return;

        auto const* channel = player->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (channel && channel->GetSpellInfo()->Id != Interact)
            return;

        _stage = CurrentStage(*player);
        if (_stage == NoStage)
            return;

        auto const flags = TriggerCastFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        if (player->CastSpell(me, StageSpells[_stage], flags) != SPELL_CAST_OK)
            _stage = NoStage;
        else if (_stage == 1 || _stage == 2)
            Speak(me->FindNearestCreature(Kyana, 15.0f, true), *player, _stage == 1 ? 10 : 11);
        else if (_stage == 3)
            Speak(FindActor(*player, BagOfRocks), *player, 10);
    }

    void ReachReaction(Player& player, uint32 spell)
    {
        if (_reactionPending || !CanChannel(player, spell) || player.GetChannelSpellId() != spell)
            return;

        _reactionPending = true;
        // A reaction can cancel its own channel. Run it outside the aura tick.
        me->AddDelayedEvent(1, [this, guid = player.GetGUID(), stage = _stage, spell]
        {
            _reactionPending = false;
            auto* owner = ObjectAccessor::GetPlayer(*me, guid);
            if (!owner || !CanChannel(*owner, spell) || !me->HasAura(spell, guid) ||
                owner->GetChannelSpellId() != spell)
                return;

            if (stage == 3)
            {
                _attemptingBoard = true;
                if (owner->CastSpell(me, Board, true) != SPELL_CAST_OK)
                    _attemptingBoard = false;
                else
                    me->AddDelayedEvent(1500, [this] { _attemptingBoard = false; });
                return;
            }

            _stage = NoStage;
            owner->InterruptSpell(CURRENT_CHANNELED_SPELL, true, true, spell);
            owner->KilledMonsterCredit(Credits[stage]);
            me->CastSpell(owner, stage == 1 ? Bite : Knockback, true);
            Speak(BluesaddleAtTemple(), *owner, 11 + stage);
        });
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (!apply)
            return;

        auto* owner = passenger->ToPlayer();
        auto* vehicle = me->GetVehicleKit();
        bool const eligible = _attemptingBoard && _stage == 3 && owner && IsOwner(*owner) &&
            CurrentStage(*owner) == 3 && owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            vehicle && seat == 0 && vehicle->GetPassenger(0) == owner && owner->GetVehicleBase() == me;
        if (eligible)
        {
            _attemptingBoard = false;
            _stage = NoStage;
            owner->KilledMonsterCredit(Credits[3]);
            // The final mount acknowledgement is also the quest's legacy event.
            if (CurrentStage(*owner) == NoStage && owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE)
                owner->CompleteQuest(QuestId);
            Speak(BluesaddleAtTemple(), *owner, 14);
        }

        passenger->AddDelayedEvent(200, [rider = passenger, yakGuid = me->GetGUID(), eligible]
        {
            auto* yak = rider->GetVehicleBase();
            if (!yak || yak->GetGUID() != yakGuid)
                return;

            rider->ExitVehicle();
            rider->RemoveAurasDueToSpell(Board);
            if (eligible)
                yak->CastSpell(rider, Knockback, true);
        });
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto* owner = ObjectAccessor::GetPlayer(*me, me->GetCreatorGUID());
        if (me->IsQuestObjectExpired() || !owner || !owner->IsAlive() || !owner->InSamePhase(me) ||
            !owner->IsActiveQuest(QuestId))
            me->DespawnOrUnsummon();
    }

private:
    Creature* BluesaddleAtTemple() const
    {
        auto* actor = me->FindNearestCreature(Bluesaddle, 16.0f, true);
        return actor && actor->GetDBTableGUIDLow() == TempleSpawn ? actor : nullptr;
    }

    bool IsOwner(Player const& player) const
    {
        return me->GetCreatorGUID() == player.GetGUID() && me->HasQuestObjectScope() &&
            !me->IsQuestObjectExpired() && me->InSamePhase(&player) && me->CanTargetQuestObject(&player);
    }

    bool CanInteract(Player const& player) const
    {
        return IsOwner(player) && CanApproach(player) && !player.GetVehicle() && !player.GetVehicleKit() &&
            player.IsWithinDistInMap(me, 10.0f) && player.IsWithinLOSInMap(me);
    }

    uint32 _stage = NoStage;
    bool _reactionPending = false;
    bool _attemptingBoard = false;
};

RuthersAI* YakAI(Unit* unit)
{
    auto* actor = unit ? unit->ToCreature() : nullptr;
    return actor && actor->GetEntry() == Ruthers && actor->GetMapId() == MapId ?
        dynamic_cast<RuthersAI*>(actor->AI()) : nullptr;
}

class npc_bad_yak_ruthers : public CreatureScript
{
public:
    npc_bad_yak_ruthers() : CreatureScript("npc_bad_yak_ruthers") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        return actor->GetMapId() == MapId && actor->HasQuestObjectScope() ? new RuthersAI(actor) : new ScriptedAI(actor);
    }
};

class npc_bad_yak_bluesaddle : public CreatureScript
{
public:
    npc_bad_yak_bluesaddle() : CreatureScript("npc_bad_yak_bluesaddle") { }

    bool OnQuestAccept(Player* player, Creature* actor, Quest const* quest) override
    {
        if (quest->GetQuestId() == QuestId && actor->GetDBTableGUIDLow() == TempleSpawn)
            Speak(actor, *player, 10);
        return false;
    }
};

class player_bad_yak : public PlayerScript
{
public:
    player_bad_yak() : PlayerScript("player_bad_yak") { }

    void OnUpdate(Player* player, uint32) override
    {
        if (!CanApproach(*player) || player->GetVehicle() || FindActor(*player, Ruthers))
            return;

        if (Publish(*player, Ruthers, YakPosition) && !FindActor(*player, BagOfRocks))
            Publish(*player, BagOfRocks, BagPosition);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (!player->IsInWorld() || player->GetMapId() != MapId)
            return;

        if (auto* actor = FindActor(*player, Ruthers))
            actor->DespawnOrUnsummon();
        if (auto* actor = FindActor(*player, BagOfRocks))
            actor->DespawnOrUnsummon();
    }
};

class spell_bad_yak_stage : public SpellScript
{
    PrepareSpellScript(spell_bad_yak_stage);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* yak = YakAI(GetExplTargetUnit());
        return player && yak && yak->CanChannel(*player, GetSpellInfo()->Id) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_bad_yak_stage::Check);
    }
};

class spell_bad_yak_reaction : public AuraScript
{
    PrepareAuraScript(spell_bad_yak_reaction);

    void Tick(AuraEffect const*)
    {
        auto* caster = GetCaster();
        auto* player = caster ? caster->ToPlayer() : nullptr;
        if (auto* yak = YakAI(GetTarget()); yak && player)
            yak->ReachReaction(*player, GetId());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_bad_yak_reaction::Tick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class spell_bad_yak_attempt_board : public AuraScript
{
    PrepareAuraScript(spell_bad_yak_attempt_board);

    void Tick(AuraEffect const*)
    {
        PreventDefaultAction();
        auto* caster = GetCaster();
        auto* player = caster ? caster->ToPlayer() : nullptr;
        if (auto* yak = YakAI(GetTarget()); yak && player)
            yak->ReachReaction(*player, GetId());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_bad_yak_attempt_board::Tick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};
}

void AddSC_bad_yak()
{
    new npc_bad_yak_bluesaddle();
    new npc_bad_yak_ruthers();
    new player_bad_yak();
    RegisterSpellScript(spell_bad_yak_stage);
    RegisterAuraScript(spell_bad_yak_reaction);
    RegisterAuraScript(spell_bad_yak_attempt_board);
}
