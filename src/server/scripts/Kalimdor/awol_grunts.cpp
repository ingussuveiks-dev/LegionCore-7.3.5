#include "ConditionMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

namespace
{
constexpr uint32 Kalimdor = 1, BilgewaterHarbor = 4821, Quest = 26374;
constexpr uint32 Grunt = 42646, Disciplined = 42893;
constexpr uint32 FriendlyFaction = 125, HostileFaction = 14;
constexpr float ChewingRange = 10.f, FightRange = 30.f;

bool IsBilgewaterGrunt(Creature const* creature)
{
    if (!creature || creature->GetEntry() != Grunt || creature->GetMapId() != Kalimdor)
        return false;
    auto spawn = sObjectMgr->GetCreatureData(creature->GetDBTableGUIDLow());
    return spawn && spawn->id == Grunt && spawn->mapid == Kalimdor && spawn->areaId == BilgewaterHarbor;
}

bool CanDiscipline(Player* player)
{
    return player && player->GetTeam() == HORDE && player->IsAlive() && player->CanContact() && !player->IsSpectator() &&
        !player->HasPendingTeleport() && player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
}

struct npc_bilgewater_awol_grunt : ScriptedAI
{
    explicit npc_bilgewater_awol_grunt(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        if (!IsBilgewaterGrunt(me))
            return;
        _state = Ready;
        _owner.Clear();
        _attempt.reset();
        me->setFaction(FriendlyFaction);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    bool CanStart(Player* player) const
    {
        return _state == Ready && CanDiscipline(player) && IsBilgewaterGrunt(me) && me->IsAlive() && !me->IsDespawn() &&
            me->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && player->IsWithinDistInMap(me, ChewingRange) &&
            player->canSeeOrDetect(me) && player->IsWithinLOSInMap(me);
    }

    void HearChewingOut(Player& player)
    {
        if (!CanStart(&player))
            return;
        _attempt = player.GetQuestCancellationReceipt(Quest);
        if (!_attempt || _attempt->load(std::memory_order_acquire))
            return;

        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        _owner = player.GetGUID();
        if (!roll_chance_i(20))
        {
            ReportForDuty(player);
            return;
        }

        _state = Fighting;
        me->setFaction(HostileFaction);
        me->SetReactState(REACT_DEFENSIVE);
        AttackStart(&player);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        auto player = Challenger();
        return player && target && target->GetCharmerOrOwnerPlayerOrPlayerItself() == player;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!IsBilgewaterGrunt(me))
            return;
        auto player = Challenger();
        if (_state != Fighting || !damage || !player || !attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != player)
        {
            damage = 0;
            return;
        }

        if (damage >= me->GetHealth(attacker) || int64(me->GetHealth(attacker)) - damage <= int64(me->CountPctFromMaxHealth(30, attacker)))
        {
            damage = 0;
            me->SetHealth(std::max<uint64>(1, me->CountPctFromMaxHealth(30)));
            ReportForDuty(*player);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_state != Fighting)
            return;
        if (!Challenger())
        {
            EnterEvadeMode();
            return;
        }
        ScriptedAI::UpdateAI(diff);
    }

private:
    Player* Challenger() const
    {
        if (_state != Fighting || !_attempt || _attempt->load(std::memory_order_acquire))
            return nullptr;
        auto player = ObjectAccessor::GetPlayer(*me, _owner);
        return CanDiscipline(player) && player->IsWithinDistInMap(me, FightRange) &&
            player->GetQuestCancellationReceipt(Quest) == _attempt ? player : nullptr;
    }

    void ReportForDuty(Player& player)
    {
        _state = Leaving;
        me->CombatStop(true);
        me->getThreatManager().clearReferences();
        me->setFaction(FriendlyFaction);
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MoveIdle();
        me->HandleEmoteCommand(EMOTE_ONESHOT_SALUTE);
        player.KilledMonsterCredit(Disciplined);
        me->DespawnOrUnsummon(2000);
    }

    enum State { Ready, Fighting, Leaving } _state = Ready;
    ObjectGuid _owner;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class condition_bilgewater_awol_grunt : public ConditionScript
{
public:
    condition_bilgewater_awol_grunt() : ConditionScript("condition_bilgewater_awol_grunt") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto player = source.mConditionTargets[0] ? source.mConditionTargets[0]->ToPlayer() : nullptr;
        auto grunt = source.mConditionTargets[1] ? source.mConditionTargets[1]->ToCreature() : nullptr;
        auto ai = grunt && grunt->IsAIEnabled ? CAST_AI(npc_bilgewater_awol_grunt, grunt->AI()) : nullptr;
        return ai && ai->CanStart(player);
    }
};

class spell_bilgewater_chewing_out : public SpellScript
{
    PrepareSpellScript(spell_bilgewater_chewing_out);

    npc_bilgewater_awol_grunt* GetGrunt() const
    {
        auto grunt = ObjectAccessor::GetCreature(*GetCaster(), GetOriginalTargetGUID());
        return grunt && grunt->IsAIEnabled ? CAST_AI(npc_bilgewater_awol_grunt, grunt->AI()) : nullptr;
    }

    SpellCastResult CheckCast()
    {
        auto player = GetCaster()->ToPlayer();
        auto grunt = GetGrunt();
        if (!grunt || !grunt->CanStart(player) || GetSpell()->IsTriggered())
            return SPELL_FAILED_BAD_TARGETS;
        if (!_attempt)
            _attempt = player->GetQuestCancellationReceipt(Quest);
        return _attempt && !_attempt->load(std::memory_order_acquire) && player->GetQuestCancellationReceipt(Quest) == _attempt ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Discipline(SpellEffIndex /*effect*/)
    {
        if (CheckCast() == SPELL_CAST_OK)
            GetGrunt()->HearChewingOut(*GetCaster()->ToPlayer());
    }

    void SelectGrunt(std::list<WorldObject*>& targets)
    {
        auto guid = GetOriginalTargetGUID();
        targets.remove_if([guid](WorldObject const* target) { return target->GetGUID() != guid; });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_bilgewater_chewing_out::CheckCast);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_bilgewater_chewing_out::SelectGrunt, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_bilgewater_chewing_out::Discipline, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};
}

void AddSC_awol_grunts()
{
    RegisterCreatureAI(npc_bilgewater_awol_grunt);
    new condition_bilgewater_awol_grunt();
    RegisterSpellScript(spell_bilgewater_chewing_out);
}
