#include "ConditionMgr.h"
#include "Garrison.h"
#include "GossipDef.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellInfo.h"

namespace
{
constexpr uint32 VindicatorDalu = 79970;
constexpr uint32 GatekeepersAlliance = 34777;
constexpr uint32 GatekeepersHorde = 34776;
constexpr uint32 TaladorMap = 1116;
constexpr uint32 AuchenaiPrecipice = 7114;
constexpr uint32 FactionHostile = 14;
constexpr uint32 MonsterHostileToMineWorkers = 2634;

constexpr uint32 KaelynaraAlliance = 34448;
constexpr uint32 KaelynaraHorde = 34447;
constexpr uint32 KaelynaraAudience = 78703;
constexpr uint32 KaelynaraVictory = 78501;
constexpr uint32 JoruneDeparture = 158496;
constexpr uint32 JoruneReturn = 158500;
constexpr uint32 JoruneReturnMenu = 16367;
Position const JoruneGardenArrival{2531.7f, 2719.86f, 234.954f, 0.767945f};

struct JoruneMage
{
    uint32 Quest;
    uint32 MineSpawn;
    uint32 GardenSpawn;
    uint32 MineMenu;
};

JoruneMage const Elandra{KaelynaraAlliance, 146980514, 146980558, 16357};
JoruneMage const Manduil{KaelynaraHorde, 330546, 146980559, 16356};

void ConfirmJoruneArrival(Player& player, uint32 quest,
    std::shared_ptr<QuestCancellationReceipt const> const& receipt, uint8 checks)
{
    if (!player.IsAlive() || player.GetQuestCancellationReceipt(quest) != receipt ||
        player.GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || player.GetQuestObjectiveData(quest, KaelynaraAudience))
        return;
    if (!player.HasPendingTeleport() && player.GetMapId() == TaladorMap && player.GetExactDist(JoruneGardenArrival) <= 25.0f)
    {
        player.KilledMonsterCredit(KaelynaraAudience);
        return;
    }
    if (checks)
        player.AddDelayedEvent(500, [&player, quest, receipt, checks] { ConfirmJoruneArrival(player, quest, receipt, checks - 1); });
}

struct npc_talador_jorune_mage : SmartAI
{
    explicit npc_talador_jorune_mage(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        JoruneMage const& mage = player->GetTeam() == ALLIANCE ? Elandra : Manduil;
        if (option != 0 || (menu != mage.MineMenu && menu != JoruneReturnMenu))
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }
        if (!player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() || player->isInCombat() ||
            me->GetMapId() != TaladorMap || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;

        if (menu == mage.MineMenu && me->GetDBTableGUIDLow() == mage.MineSpawn &&
            player->GetQuestStatus(mage.Quest) == QUEST_STATUS_INCOMPLETE)
        {
            auto receipt = player->GetQuestCancellationReceipt(mage.Quest);
            if (!receipt)
                return;
            player->PlayerTalkClass->SendCloseGossip();
            if (player->CastSpell(player, JoruneDeparture, true) == SPELL_CAST_OK)
                ConfirmJoruneArrival(*player, mage.Quest, receipt, 20);
        }
        else if (menu == JoruneReturnMenu && me->GetDBTableGUIDLow() == mage.GardenSpawn &&
            player->GetQuestStatus(mage.Quest) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(mage.Quest, KaelynaraVictory))
        {
            player->PlayerTalkClass->SendCloseGossip();
            player->CastSpell(player, JoruneReturn, true);
        }
    }
};

struct MineRescuePair
{
    uint32 Attacker;
    uint32 Miner;
    uint32 MinerEntry;
};

// Match the adjacent original spawns. The other wraiths and ragers in the mine
// still provide their ordinary combat and Arcane Essence loot.
constexpr MineRescuePair MineRescuePairs[] = {
    {327558, 327560, 78353}, {327571, 327573, 78353}, {327576, 327580, 78354},
    {327577, 327578, 78354}, {327582, 327583, 78354}, {327586, 327585, 78353},
    {327591, 327592, 78354}, {327594, 327595, 78353}, {327596, 327599, 78354},
    {327597, 327598, 78353}, {327600, 327604, 78354}, {327601, 327602, 78353},
    {327610, 327613, 78354}, {327615, 327618, 78353}, {327620, 327622, 78353}
};

struct npc_talador_mine_attacker : ScriptedAI
{
    explicit npc_talador_mine_attacker(Creature* creature) : ScriptedAI(creature)
    {
        if (me->GetMapId() == TaladorMap)
            for (auto const& pair : MineRescuePairs)
                if (pair.Attacker == me->GetDBTableGUIDLow())
                    _minerGuid = ObjectGuid::Create<HighGuid::Creature>(TaladorMap, pair.MinerEntry, pair.Miner);
    }

    void Reset() override
    {
        _threatened = false;
        if (!_minerGuid.IsEmpty())
            me->setFaction(MonsterHostileToMineWorkers);
        if (auto* miner = FindMiner())
            miner->SetStandState(UNIT_STAND_STATE_KNEEL);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        ThreatenMiner();
        if (_minerGuid.IsEmpty() || who->GetCharmerOrOwnerPlayerOrPlayerItself())
            ScriptedAI::MoveInLineOfSight(who);
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType) override
    {
        if (!_minerGuid.IsEmpty() && victim->GetGUID() == _minerGuid)
            damage = uint32(std::min<uint64>(damage, victim->GetHealth() - 1));
    }

    void DamageTaken(Unit* attacker, uint32&, DamageEffectType) override
    {
        if (!_threatened || !attacker || !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            return;
        if (Unit* victim = me->getVictim(); victim && victim->GetGUID() == _minerGuid)
            AttackStart(attacker);
    }

    void JustDied(Unit* killer) override
    {
        if (!_threatened || !killer || !killer->GetCharmerOrOwnerPlayerOrPlayerItself())
            return;
        Creature* miner = FindMiner();
        if (!miner)
            return;

        // The attacking templates' original KillCredit1 delivers 78442 through the native death handler.
        miner->SetStandState(UNIT_STAND_STATE_STAND);
        if (Player* recipient = me->GetLootRecipient())
            miner->AI()->Talk(3, recipient->GetGUID());
        miner->SetWalk(false);
        float x, y, z;
        miner->GetClosePoint(x, y, z, 0.0f, 8.0f);
        miner->GetMotionMaster()->MovePoint(1, x, y, z);
        miner->DespawnOrUnsummon(6000);
    }

    void UpdateAI(uint32 diff) override
    {
        ThreatenMiner();
        if (Unit* victim = me->getVictim(); victim && victim->GetGUID() == _minerGuid)
            DoMeleeAttackIfReady();
        else
            ScriptedAI::UpdateAI(diff);
    }

private:
    Creature* FindMiner() const
    {
        if (_minerGuid.IsEmpty())
            return nullptr;
        auto* miner = me->GetMap()->GetCreature(_minerGuid);
        return miner && miner->IsAlive() ? miner : nullptr;
    }

    void ThreatenMiner()
    {
        if (me->getVictim() || !me->IsAlive())
            return;
        if (Creature* miner = FindMiner(); miner && me->IsWithinDistInMap(miner, 15.0f) && me->IsWithinLOSInMap(miner))
        {
            miner->SetStandState(UNIT_STAND_STATE_KNEEL);
            AttackStart(miner);
            _threatened = me->getVictim() == miner;
        }
    }

    ObjectGuid _minerGuid;
    bool _threatened = false;
};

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
    RegisterCreatureAI(npc_talador_mine_attacker);
    RegisterCreatureAI(npc_talador_jorune_mage);
    new condition_talador_has_garrison();
}
