#ifndef STORMHEIM_ASSAULT_MURLOCS_H
#define STORMHEIM_ASSAULT_MURLOCS_H

#include "stormheim_assault.h"
#include "ConditionMgr.h"
#include "MotionMaster.h"
#include "PhaseMgr.h"
#include "SpellAuras.h"

namespace StormheimAssault
{
constexpr uint32 SummonMurgulis = 233047;
constexpr uint32 Murgulis = 116991;
constexpr uint32 ZemorathAppears = 233125;
constexpr uint32 TaintedCod = 117003;
constexpr uint32 DroppedCod = 117020;
constexpr uint32 BurningCod = 233120;
constexpr uint32 CentralCauldron = 116972;

inline bool InMorheim(Player const* player)
{
    return player->GetAreaId() == Morheim || player->GetAreaId() == BilgefinShore;
}

inline bool ReadyForZemorath(Player* player)
{
    if (!Active(player, Murlocs) || !InMorheim(player))
        return false;
    Quest const* quest = sQuestDataStore->GetQuestTemplate(Murlocs);
    for (QuestObjective const& objective : quest->GetObjectives())
        if (objective.Type == QUEST_OBJECTIVE_TASK_IN_ZONE)
            return player->HasQuestObjectiveComplete(quest, objective);
    return false;
}

inline void UpdateMurlocQuest(Player* player)
{
    if (!Active(player, Murlocs) || !InMorheim(player))
    {
        if (player->HasAura(SummonMurgulis))
            player->RemoveAurasDueToSpell(SummonMurgulis);
        if (player->HasAura(ZemorathAppears))
            player->RemoveAurasDueToSpell(ZemorathAppears);
        return;
    }

    if (!player->HasSpellCooldown(SummonMurgulis))
    {
        GuidList const& summons = *player->GetSummonList(Murgulis);
        bool const hasGuide = std::any_of(summons.begin(), summons.end(), [player](ObjectGuid guid)
        {
            Creature* creature = player->GetMap()->GetCreature(guid);
            return creature && creature->IsAlive() && creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonMurgulis;
        });
        if (!hasGuide)
        {
            player->RemoveAurasDueToSpell(SummonMurgulis);
            player->CastSpell(player, SummonMurgulis, true);
            player->AddSpellCooldown(SummonMurgulis, 0, getPreciseTime() + 2.0);
        }
    }

    if (ReadyForZemorath(player) && !player->HasAura(ZemorathAppears))
    {
        if (!player->GetPhases().count(ZemorathPhase))
        {
            player->GetPhaseMgr().Recalculate();
            player->GetPhaseMgr().Update();
        }
        if (player->GetPhases().count(ZemorathPhase))
        {
            player->CastSpell(player, ZemorathAppears, true);
            // The native DUMMY effect is the receipt for this presentation.
            if (Aura* shown = player->GetAura(ZemorathAppears))
            {
                shown->SetMaxDuration(-1);
                shown->SetDuration(-1);
            }
        }
    }
}

inline void CreditSupply(Player& player, uint32 entry)
{
    if (entry == CentralCauldron)
    {
        Quest const* quest = sQuestDataStore->GetQuestTemplate(Murlocs);
        for (auto const& objective : quest->GetObjectives())
            if (objective.ObjectID == int32(entry) && objective.TaskStep > 0)
            {
                int32 const before = player.GetQuestObjectiveData(quest, objective.StorageIndex);
                player.KilledMonsterCredit(entry);
                // One use also satisfies the hidden, zero-weight central-cauldron objective.
                // Native entry credit updates the first matching unfinished objective only.
                if (before < objective.Amount && player.GetQuestObjectiveData(quest, objective.StorageIndex) == before)
                    player.KilledMonsterCredit(entry);
                return;
            }
    }
    player.KilledMonsterCredit(entry);
}
}

class condition_stormheim_zemorath : public ConditionScript
{
public:
    condition_stormheim_zemorath() : ConditionScript("condition_stormheim_zemorath") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto* object = source.mConditionTargets[0];
        return object && StormheimAssault::ReadyForZemorath(object->ToPlayer());
    }
};

class player_stormheim_murloc_assault : public PlayerScript
{
public:
    player_stormheim_murloc_assault() : PlayerScript("player_stormheim_murloc_assault") { }

    void OnUpdate(Player* player, uint32) override { StormheimAssault::UpdateMurlocQuest(player); }
};

class npc_stormheim_murgulis : public CreatureScript
{
public:
    npc_stormheim_murgulis() : CreatureScript("npc_stormheim_murgulis") { }

    struct FollowMurgulisAI : ScriptedAI
    {
        explicit FollowMurgulisAI(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit* summoner) override
        {
            me->SetReactState(REACT_PASSIVE);
            me->GetMotionMaster()->MoveFollow(summoner, 2.5f, float(PET_FOLLOW_ANGLE));
        }

        void UpdateAI(uint32) override
        {
            Unit* summoner = me->ToTempSummon()->GetSummoner();
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            if (!StormheimAssault::Active(owner, StormheimAssault::Murlocs) || !StormheimAssault::InMorheim(owner))
                me->DespawnOrUnsummon();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetMapId() == StormheimAssault::MapId && creature->ToTempSummon() &&
            creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == StormheimAssault::SummonMurgulis)
            return new FollowMurgulisAI(creature);
        return nullptr;
    }
};

class spell_stormheim_burn_murloc_supplies : public SpellScript
{
    PrepareSpellScript(spell_stormheim_burn_murloc_supplies);

    bool Allows(Player* player, Creature* actor)
    {
        using namespace StormheimAssault;
        if (!CanInteract(player, actor, Murlocs) || !InMorheim(player))
            return false;
        switch (actor->GetEntry())
        {
            case TaintedCod:
            case CentralCauldron:
            case 117007:
            case 117008:
                return actor->GetDBTableGUIDLow() >= 25301100 && actor->GetDBTableGUIDLow() < 25301200;
            case DroppedCod:
                return actor->ToTempSummon() && actor->ToTempSummon()->GetSummonerGUID() == player->GetGUID() &&
                    actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 233115;
            default:
                return false;
        }
    }

    SpellCastResult Check()
    {
        auto* supply = GetCaster()->GetMap()->GetCreature(GetOriginalTargetGUID());
        return Allows(GetCaster()->ToPlayer(), supply) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Burn(SpellEffIndex)
    {
        using namespace StormheimAssault;
        Player* player = GetCaster()->ToPlayer();
        Creature* actor = GetHitCreature();
        if (!Allows(player, actor) || actor->GetGUID() != GetOriginalTargetGUID())
            return;

        Consume(*actor);
        uint32 const entry = actor->GetEntry();
        if (entry == TaintedCod || entry == DroppedCod)
            actor->CastSpell(actor, BurningCod, true);
        CreditSupply(*player, entry);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormheim_burn_murloc_supplies::Check);
        OnEffectHitTarget += SpellEffectFn(spell_stormheim_burn_murloc_supplies::Burn, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

#endif
