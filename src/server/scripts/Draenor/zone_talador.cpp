#include "ConditionMgr.h"
#include "Garrison.h"
#include "GossipDef.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"

namespace
{
constexpr uint32 VindicatorDalu = 79970;
constexpr uint32 GatekeepersAlliance = 34777;
constexpr uint32 GatekeepersHorde = 34776;
constexpr uint32 TaladorMap = 1116;
constexpr uint32 AuchenaiPrecipice = 7114;
constexpr uint32 FactionHostile = 14;

struct npc_talador_auchindoun_gatekeeper : ScriptedAI
{
    explicit npc_talador_auchindoun_gatekeeper(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _challenger.Clear();
        _warned = false;
        _events.Reset();
        me->RestoreFaction();
        me->SetReactState(REACT_DEFENSIVE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (option != 0 || menu != me->GetCreatureTemplate()->GossipMenuId ||
            me->GetMapId() != TaladorMap || me->GetAreaId() != AuchenaiPrecipice)
            return;

        player->PlayerTalkClass->SendCloseGossip();
        if (!_challenger.IsEmpty() || !player->IsAlive() || player->IsSpectator() ||
            player->HasPendingTeleport() || !player->InSamePhase(me) ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;

        uint32 const quest = ChallengeQuest(*player);
        if (player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || player->GetQuestObjectiveData(quest, me->GetEntry()))
            return;

        _challenger = player->GetGUID();
        me->SetFullHealth();
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->setFaction(FactionHostile);
        AttackStart(player);
        Talk(0, player->GetGUID());
        _events.ScheduleEvent(Strike, 2500);
        _events.ScheduleEvent(Control, 6500);
        _events.ScheduleEvent(Signature, 12500);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* challenger = ActiveChallenger();
        auto* participant = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!challenger || !participant || (participant != challenger &&
            (!challenger->IsInSameGroupWith(participant) || !participant->IsAtGroupRewardDistance(me))))
        {
            damage = 0;
            return;
        }

        if (damage >= me->GetHealth(attacker) || me->HealthBelowPctDamaged(5, damage))
        {
            damage = 0;
            _challenger.Clear();
            Talk(2, challenger->GetGUID());
            CreditVictory(*challenger);
            EnterEvadeMode();
        }
        else if (!_warned && me->HealthBelowPctDamaged(35, damage))
        {
            _warned = true;
            Talk(1, challenger->GetGUID());
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_challenger.IsEmpty())
            return;
        if (!ActiveChallenger() || !UpdateVictim())
        {
            EnterEvadeMode();
            return;
        }

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        bool const dalu = me->GetEntry() == VindicatorDalu;
        switch (_events.ExecuteEvent())
        {
            case Strike:
                DoCastVictim(dalu ? 162221 : 175812);
                _events.ScheduleEvent(Strike, dalu ? 8000 : 5500);
                break;
            case Control:
                DoCastVictim(dalu ? 13005 : 154477);
                _events.ScheduleEvent(Control, dalu ? 14000 : 10000);
                break;
            case Signature:
                if (dalu || me->HealthBelowPct(55))
                    DoCast(me, dalu ? 161919 : 175809);
                _events.ScheduleEvent(Signature, 12000);
                break;
            default:
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    enum ChallengeEvent : uint32 { Strike = 1, Control, Signature };

    static uint32 ChallengeQuest(Player const& player)
    {
        return player.GetTeam() == ALLIANCE ? GatekeepersAlliance : GatekeepersHorde;
    }

    void CreditVictory(Player& challenger)
    {
        uint32 const quest = ChallengeQuest(challenger);
        auto giveCredit = [&](Player& member)
        {
            if (member.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                member.TalkedToCreature(me->GetEntry(), me->GetGUID());
        };

        // A successful creature interaction returns before group iteration in RewardPlayerAndGroupAtEvent.
        giveCredit(challenger);
        if (auto* party = challenger.GetGroup())
            party->BroadcastWorker([&](Player* member)
            {
                if (member && member != &challenger && member->IsInWorld() && member->InSamePhase(me) &&
                    member->IsAtGroupRewardDistance(me) && (member->IsAlive() || !member->GetCorpse()))
                    giveCredit(*member);
            });
    }

    Player* ActiveChallenger() const
    {
        auto* player = ObjectAccessor::GetPlayer(*me, _challenger);
        if (!player || !player->IsAlive() || player->HasPendingTeleport() ||
            player->GetQuestStatus(ChallengeQuest(*player)) != QUEST_STATUS_INCOMPLETE ||
            !player->InSamePhase(me) || !me->IsWithinDistInMap(player, 65.0f))
            return nullptr;
        return player;
    }

    ObjectGuid _challenger;
    EventMap _events;
    bool _warned = false;
};

class condition_talador_has_garrison : public ConditionScript
{
public:
    condition_talador_has_garrison() : ConditionScript("condition_talador_has_garrison") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto* target = source.mConditionTargets[0];
        auto* player = target ? target->ToPlayer() : nullptr;
        auto* garrison = player ? player->GetGarrisonPtr() : nullptr;
        return garrison && garrison->HasGarrison(GARRISON_TYPE_GARRISON);
    }
};
}

void AddSC_wod_talador()
{
    RegisterCreatureAI(npc_talador_auchindoun_gatekeeper);
    new condition_talador_has_garrison();
}
