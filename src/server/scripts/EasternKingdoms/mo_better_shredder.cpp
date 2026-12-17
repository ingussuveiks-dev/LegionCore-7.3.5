#include "Creature.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>
#include <vector>

namespace
{
constexpr uint32 Quest = 27622;
constexpr uint32 Wreck = 46100;
constexpr uint32 Expert = 46112;
constexpr uint32 Skirmisher = 45189;
constexpr uint32 Deathblade = 46098;
constexpr uint32 Located = 46108;
constexpr uint32 Defended = 46109;
constexpr uint32 Signal = 85897;
constexpr uint32 SummonSkirmisher = 85899;
constexpr uint32 Repair = 85910;
constexpr uint32 SummonDeathblade = 85914;
constexpr uint32 Parachute = 44795;
constexpr uint32 EncounterLimit = 80000;
constexpr uint32 RepairDuration = 44000;
constexpr float DefenseRadius = 55.0f;
constexpr std::array<uint32, 3> AmbushTimes{4000, 13000, 24000};

bool NeedsDefense(Player& player, Creature const& wreck)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetTeam() == HORDE && player.InSamePhase(&wreck) && player.IsWithinDistInMap(&wreck, DefenseRadius) &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Quest, Defended);
}

struct Participant
{
    ObjectGuid Guid;
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
};

struct npc_mo_better_shredder : ScriptedAI
{
    explicit npc_mo_better_shredder(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetStandState(UNIT_STAND_STATE_DEAD);
    }

    void JustRespawned() override
    {
        _completed = false;
        _cooldown = 0;
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        Reset();
    }

    bool CanSignal(Player& player) const
    {
        if (_owner || _completed || _cooldown || !me->GetDBTableGUIDLow() || me->GetMapId() != 0 || !me->IsAlive() ||
            me->IsDespawn() || !NeedsDefense(player, *me) || player.GetVehicle() ||
            !player.IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(me))
            return false;

        for (auto const& guid : *player.GetSummonList(Expert))
            if (auto* creature = me->GetMap()->GetCreature(guid); creature && creature->IsAlive() && !creature->IsDespawn() &&
                creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Signal)
                return false;
        return true;
    }

    void Begin(Player& player, Creature& expert)
    {
        _owner = player.GetGUID();
        _expert = expert.GetGUID();
        _participants.push_back({player.GetGUID(), player.GetQuestCancellationReceipt(Quest)});
        if (auto* party = player.GetGroup(); party && !party->isRaidGroup())
        {
            _party = party->GetGUID();
            for (auto* ref = party->GetFirstMember(); ref; ref = ref->next())
                if (auto* member = ref->getSource(); member && member != &player && NeedsDefense(*member, *me))
                    if (auto receipt = member->GetQuestCancellationReceipt(Quest))
                        _participants.push_back({member->GetGUID(), std::move(receipt)});
        }

        expert.SetReactState(REACT_PASSIVE);
        expert.SetCanFly(true);
        expert.SetDisableGravity(true);
        expert.CastSpell(&expert, Parachute, true);
        Position landing = me->GetPosition();
        me->MovePositionToFirstCollision(landing, 2.5f, 1.6f);
        expert.NearTeleportTo(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ() + 22.0f, landing.GetOrientation());
        expert.GetMotionMaster()->MovePoint(1, landing, false, 5.0f);

        Speak(*me, 46178, CHAT_MSG_MONSTER_EMOTE);
        player.RewardPlayerAndGroupAtEvent(Located, &player);
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void SummonedCreatureDies(Creature* actor, Unit*) override
    {
        for (auto& guid : _attackers)
            if (guid == actor->GetGUID())
            {
                guid.Clear();
                ++_defeated;
                return;
            }
    }

    void JustDied(Unit*) override
    {
        if (_owner)
            End(ObjectAccessor::GetCreature(*me, _expert));
    }

    void UpdateAI(uint32 diff) override
    {
        if (_cooldown)
        {
            if (diff >= _cooldown)
            {
                _cooldown = 0;
                me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            }
            else
                _cooldown -= diff;
        }
        if (!_owner)
            return;

        _elapsed += diff;
        auto* expert = ObjectAccessor::GetCreature(*me, _expert);
        if (!expert || !expert->IsAlive() || expert->IsDespawn() || !GetParticipant(_participants.front()) || _elapsed >= EncounterLimit)
        {
            End(expert);
            return;
        }

        if (!_landed)
        {
            if (!expert->IsWithinDistInMap(me, 4.0f))
                return;
            _landed = true;
            expert->SetCanFly(false);
            expert->SetDisableGravity(false);
            expert->RemoveAurasDueToSpell(Parachute);
            expert->SetHomePosition(expert->GetPosition());
            expert->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_WORK);
            Speak(*expert, 46176);
            Speak(*expert, 46177);
        }

        if (!me->HasAura(Repair, _expert))
        {
            expert->CastSpell(me, Repair, true);
            return;
        }
        _work += diff;
        if (_sent < AmbushTimes.size() && _work >= AmbushTimes[_sent])
        {
            if (auto* attacker = SendSkirmisher(*expert))
                _attackers[_sent++] = attacker->GetGUID();
            else
            {
                TC_LOG_ERROR("scripts.ai", "Mo' Better Shredder: skirmisher publication failed at spawn %u", uint32(me->GetDBTableGUIDLow()));
                End(expert);
                return;
            }
        }
        if (_work < RepairDuration || _defeated != AmbushTimes.size())
            return;

        auto* repaired = me->GetMap()->SummonCreature(Deathblade, me->GetPosition(), sSummonPropertiesStore.LookupEntry(64),
            25000, me, ObjectGuid::Empty, SummonDeathblade);
        if (!repaired)
            TC_LOG_ERROR("scripts.ai", "Mo' Better Shredder: Deathblade publication failed at spawn %u", uint32(me->GetDBTableGUIDLow()));
        End(expert, repaired);
    }

private:
    Player* GetParticipant(Participant const& participant) const
    {
        if (!participant.Receipt || participant.Receipt->load(std::memory_order_acquire))
            return nullptr;
        auto* player = ObjectAccessor::GetPlayer(*me, participant.Guid);
        if (!player || !NeedsDefense(*player, *me) || player->GetQuestCancellationReceipt(Quest) != participant.Receipt ||
            (participant.Guid != _owner && (!player->GetGroup() || player->GetGroup()->GetGUID() != _party)))
            return nullptr;
        return player;
    }

    void Speak(Creature& speaker, uint32 broadcast, ChatMsg type = CHAT_MSG_MONSTER_SAY) const
    {
        CreatureTextEntry line{};
        line.BroadcastTextID = broadcast;
        for (auto const& participant : _participants)
            if (auto* player = GetParticipant(participant))
                sCreatureTextMgr->SendText(&speaker, &line, player->GetGUID(), type, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
    }

    Creature* SendSkirmisher(Creature& expert)
    {
        Position pos = me->GetPosition();
        float heading = me->GetRelativeAngle(-4380.65f, -6265.33f);
        me->MovePositionToFirstCollision(pos, 14.0f, heading + (int(_sent) - 1) * 0.45f);
        auto* attacker = me->GetMap()->SummonCreature(Skirmisher, pos, sSummonPropertiesStore.LookupEntry(2905),
            EncounterLimit, me, expert.GetGUID(), SummonSkirmisher);
        if (attacker && attacker->AI())
            attacker->AI()->AttackStart(&expert);
        return attacker;
    }

    void End(Creature* expert, Creature* repaired = nullptr)
    {
        if (repaired)
        {
            if (expert)
                Speak(*expert, 46181);
            repaired->SetReactState(REACT_PASSIVE);
            Speak(*repaired, 46183);
            Speak(*repaired, 46184);
            for (auto const& participant : _participants)
                if (auto* player = GetParticipant(participant); player && player->GetQuestObjectiveData(Quest, Located))
                    player->KilledMonsterCredit(Defended);

            _completed = true;
            me->DespawnOrUnsummon(1000);
        }
        else
        {
            if (expert && expert->IsAlive())
                Speak(*expert, 46180);
            _cooldown = 8000;
        }

        if (expert)
            expert->DespawnOrUnsummon();
        me->RemoveAurasDueToSpell(Repair, _expert);
        for (auto& guid : _attackers)
        {
            if (auto* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
            guid.Clear();
        }

        _owner.Clear();
        _expert.Clear();
        _party.Clear();
        _participants.clear();
        _elapsed = 0;
        _work = 0;
        _sent = 0;
        _defeated = 0;
        _landed = false;
    }

    ObjectGuid _owner;
    ObjectGuid _expert;
    ObjectGuid _party;
    std::vector<Participant> _participants;
    std::array<ObjectGuid, AmbushTimes.size()> _attackers;
    uint32 _elapsed = 0;
    uint32 _work = 0;
    uint32 _cooldown = 0;
    size_t _sent = 0;
    size_t _defeated = 0;
    bool _landed = false;
    bool _completed = false;
};

class spell_mo_better_shredder_signal : public SpellScript
{
    PrepareSpellScript(spell_mo_better_shredder_signal);

    npc_mo_better_shredder* GetWreckAI() const
    {
        auto* wreck = GetCaster()->GetMap()->GetCreature(GetOriginalTargetGUID());
        return wreck && wreck->GetEntry() == Wreck ? dynamic_cast<npc_mo_better_shredder*>(wreck->AI()) : nullptr;
    }

    SpellCastResult CheckSignal()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* wreck = GetWreckAI();
        if (!player || !wreck || !wreck->CanSignal(*player))
            return SPELL_FAILED_BAD_TARGETS;
        auto current = player->GetQuestCancellationReceipt(Quest);
        if (!current || (_receipt && _receipt != current))
            return SPELL_FAILED_BAD_TARGETS;
        _receipt = std::move(current);
        return SPELL_CAST_OK;
    }

    void CheckSummon(SpellEffIndex effect)
    {
        _summoning = CheckSignal() == SPELL_CAST_OK;
        if (!_summoning)
            PreventHitDefaultEffect(effect);
    }

    void CompleteSignal(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        auto* wreck = GetWreckAI();
        if (!_summoning || !player || !wreck || player->GetQuestCancellationReceipt(Quest) != _receipt)
            return;
        _summoning = false;
        for (auto const& guid : *player->GetSummonList(Expert))
            if (auto* actor = ObjectAccessor::GetCreature(*player, guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
                actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Signal && player->IsWithinDistInMap(actor, 10.0f))
            {
                wreck->Begin(*player, *actor);
                return;
            }
        TC_LOG_ERROR("scripts.ai", "Mo' Better Shredder: native salvage expert publication failed");
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_mo_better_shredder_signal::CheckSignal);
        OnEffectHit += SpellEffectFn(spell_mo_better_shredder_signal::CheckSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
        OnEffectHitTarget += SpellEffectFn(spell_mo_better_shredder_signal::CompleteSignal, EFFECT_1, SPELL_EFFECT_KILL_CREDIT2);
    }

    std::shared_ptr<QuestCancellationReceipt const> _receipt;
    bool _summoning = false;
};
}

void AddSC_mo_better_shredder()
{
    RegisterCreatureAI(npc_mo_better_shredder);
    RegisterSpellScript(spell_mo_better_shredder_signal);
}
