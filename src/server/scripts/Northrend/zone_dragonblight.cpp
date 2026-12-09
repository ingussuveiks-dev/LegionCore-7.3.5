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
SDName: Dragonblight
SD%Complete: 100
SDComment:
SDCategory: Dragonblight
EndScriptData */

/* ContentData
npc_alexstrasza_wr_gate
EndContentData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "ScriptedEscortAI.h"
#include "QuestObjectScope.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

enum eEnums
{
    QUEST_RETURN_TO_AG_A    = 12499,
    QUEST_RETURN_TO_AG_H    = 12500,
    MOVIE_ID_GATES          = 14
};

#define GOSSIP_ITEM_WHAT_HAPPENED   "Alexstrasza, can you show me what happened here?"

class npc_alexstrasza_wr_gate : public CreatureScript
{
public:
    npc_alexstrasza_wr_gate() : CreatureScript("npc_alexstrasza_wr_gate") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (player->GetQuestRewardStatus(QUEST_RETURN_TO_AG_A) || player->GetQuestRewardStatus(QUEST_RETURN_TO_AG_H))
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_ITEM_WHAT_HAPPENED, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+1);

        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == GOSSIP_ACTION_INFO_DEF+1)
        {
            player->CLOSE_GOSSIP_MENU();
            player->SendMovieStart(MOVIE_ID_GATES);
        }

        return true;
    }
};

/*######
## Quest Strengthen the Ancients (12096|12092)
######*/

enum StrengthenAncientsMisc
{
    SAY_WALKER_FRIENDLY     = 0,
    SAY_WALKER_ENEMY        = 1,
    SAY_LOTHALOR            = 0,

    SPELL_CREATE_ITEM_BARK  = 47550,
    SPELL_CONFUSED          = 47044,

    NPC_LOTHALOR            = 26321,

    FACTION_WALKER_ENEMY    = 14
};

class spell_q12096_q12092_dummy : public SpellScriptLoader // Strengthen the Ancients: On Interact Dummy to Woodlands Walker
{
public:
    spell_q12096_q12092_dummy() : SpellScriptLoader("spell_q12096_q12092_dummy") { }

    class spell_q12096_q12092_dummy_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_q12096_q12092_dummy_SpellScript);

        void HandleDummy(SpellEffIndex /*effIndex*/)
        {
            uint32 roll = rand() % 2;

            Creature* tree = GetHitCreature();
            Player* player = GetCaster()->ToPlayer();

            if (!tree || !player)
                return;

            tree->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);

            if (roll == 1) // friendly version
            {
                tree->CastSpell(player, SPELL_CREATE_ITEM_BARK);
                tree->AI()->Talk(SAY_WALKER_FRIENDLY, player->GetGUID());
                tree->DespawnOrUnsummon(1000);
            }
            else if (roll == 0) // enemy version
            {
                tree->AI()->Talk(SAY_WALKER_ENEMY, player->GetGUID());
                tree->setFaction(FACTION_WALKER_ENEMY);
                tree->Attack(player, true);
            }
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_q12096_q12092_dummy_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_q12096_q12092_dummy_SpellScript();
    }
};

class spell_q12096_q12092_bark : public SpellScriptLoader // Bark of the Walkers
{
public:
    spell_q12096_q12092_bark() : SpellScriptLoader("spell_q12096_q12092_bark") { }

    class spell_q12096_q12092_bark_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_q12096_q12092_bark_SpellScript);

        void HandleDummy(SpellEffIndex /*effIndex*/)
        {
            Creature* lothalor = GetHitCreature();
            if (!lothalor || lothalor->GetEntry() != NPC_LOTHALOR)
                return;

            lothalor->AI()->Talk(SAY_LOTHALOR);
            lothalor->RemoveAura(SPELL_CONFUSED);
            lothalor->DespawnOrUnsummon(4000);
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_q12096_q12092_bark_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_q12096_q12092_bark_SpellScript();
    }
};

/*######
## wyrmrest_defender
######*/

enum WyrmDefenderEnum
{
    QUEST_DEFENDING_WYRMREST_TEMPLE  = 12372,
    GOSSIP_TEXTID_DEF1               = 12899,
    GOSSIP_TEXTID_DEF2               = 12900,
    SPELL_CHARACTER_SCRIPT           = 49213
};

#define GOSSIP_ITEM_1 "We need to get into the fight. Are you ready?"

class npc_wyrmrest_defender : public CreatureScript
{
public:
    npc_wyrmrest_defender() : CreatureScript("npc_wyrmrest_defender") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    { 
        if (player->GetQuestStatus(QUEST_DEFENDING_WYRMREST_TEMPLE) == QUEST_STATUS_INCOMPLETE)
        {
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, GOSSIP_ITEM_1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+1);
            player->SEND_GOSSIP_MENU(GOSSIP_TEXTID_DEF1, creature->GetGUID());
        }
        else 
            player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());

        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*uiSender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == GOSSIP_ACTION_INFO_DEF+1)
        {
            player->SEND_GOSSIP_MENU(GOSSIP_TEXTID_DEF2, creature->GetGUID());
            // Makes player cast trigger spell for 49207 on self
            player->CastSpell(player, SPELL_CHARACTER_SCRIPT, true);
        }

        return true;
    }
};

namespace
{
constexpr uint32 ThelzanQuest = 12473, Thelzan = 27383, Bolvar = 27858, Phylactery = 27868, SpellDummy = 27851;
constexpr uint32 TerrifyingCountenance = 49735;
constexpr uint32 EncounterLifetime = 900000;
constexpr uint64 YorikSpawn = 75282;
Position const YorikApproach{3681.8413f, -917.6517f, 76.9847f, 1.53589f};
Position const ThelzanApproach{3681.604f, -912.2283f, 77.6402f, 4.71239f};
Position const BolvarEntrance{3678.689f, -951.3461f, 90.7072f, 1.534565f};
Position const BolvarWayPoint{3681.3911f, -930.4858f, 78.6564f, 1.534565f};
Position const BolvarApproach{3679.5557f, -914.4864f, 77.0932f, 1.534565f};

enum ThelzanAction : int32 { ThelzanArrived, ThelzanDefeated, ThelzanEvaded, RemoveThelzanMinions };

struct npc_dragonblight_thelzan : SmartAI
{
    explicit npc_dragonblight_thelzan(Creature* creature) : SmartAI(creature), _minions(creature) { }

    void JustSummoned(Creature* creature) override
    {
        SmartAI::JustSummoned(creature);
        _minions.Summon(creature);
    }

    void DoAction(int32 action) override
    {
        if (action == RemoveThelzanMinions)
            _minions.DespawnAll();
        else
            SmartAI::DoAction(action);
    }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        NotifyYorik(ThelzanDefeated);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        SmartAI::MovementInform(type, point);
        if (type == POINT_MOTION_TYPE && point == 1)
            NotifyYorik(ThelzanArrived);
    }

    void EnterEvadeMode() override
    {
        if (me->isInCombat())
            NotifyYorik(ThelzanEvaded);
        SmartAI::EnterEvadeMode();
    }

private:
    void NotifyYorik(ThelzanAction action)
    {
        TempSummon* boss = me->ToTempSummon();
        Unit* owner = boss ? boss->GetSummoner() : nullptr;
        if (Creature* yorik = owner ? owner->ToCreature() : nullptr; yorik && yorik->GetDBTableGUIDLow() == YorikSpawn && yorik->AI())
            yorik->AI()->DoAction(action, me);
    }

    SummonList _minions;
};

struct npc_dragonblight_yorik : SmartAI
{
    explicit npc_dragonblight_yorik(Creature* creature) : SmartAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        SmartAI::sQuestAccept(player, quest);
        if (quest->GetQuestId() != ThelzanQuest || !_owner.IsEmpty() || me->GetMapId() != 571 ||
            me->GetDBTableGUIDLow() != YorikSpawn || !player->IsAlive() || player->GetQuestStatus(ThelzanQuest) != QUEST_STATUS_INCOMPLETE)
            return;
        _attempt = player->GetQuestCancellationReceipt(ThelzanQuest);
        if (!_attempt)
            return;
        _owner = player->GetGUID();
        _events.ScheduleEvent(Preparation, 2000);
        _events.ScheduleEvent(Cleanup, EncounterLifetime);
    }

    void DoAction(int32 action, Creature* source) override
    {
        if (!source || source->GetGUID() != _boss || _owner.IsEmpty())
            return;
        if (action == ThelzanArrived && !_fighting && !_victory)
        {
            _events.RescheduleEvent(ThelzanFirstLine, 500);
            return;
        }
        if (!_fighting)
            return;
        if (action == ThelzanDefeated)
        {
            _fighting = false;
            _victory = true;
            _events.ScheduleEvent(Victory, 2000);
        }
        else if (action == ThelzanEvaded)
        {
            _fighting = false;
            _events.RescheduleEvent(Cleanup, 100);
        }
    }

    void UpdateLifecycle(uint32) override
    {
        if (!_victory && _attempt && _attempt->load())
            Finish();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_owner.IsEmpty())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _owner);
            if (!_victory && (!player || !player->IsWithinDistInMap(me, 100.0f) ||
                player->GetQuestStatus(ThelzanQuest) != QUEST_STATUS_INCOMPLETE))
                Finish();
            else
            {
                _events.Update(diff);
                while (uint32 event = _events.ExecuteEvent())
                    if (!Advance(event, player))
                    {
                        TC_LOG_WARN("scripts.ai", "Wintergarde Mausoleum: actor or path missing at Thel'zan event %u", event);
                        Finish();
                        break;
                    }
            }
        }
        SmartAI::UpdateAI(diff);
    }

    void JustSummoned(Creature* creature) override
    {
        SmartAI::JustSummoned(creature);
        if (!_owner.IsEmpty())
            _actors.push_back(creature->GetGUID());
    }

private:
    enum Event : uint32 { Preparation = 1, YorikMoves, RaisePhylactery, BringThelzan, ThelzanFirstLine, ThelzanSecondLine,
        ThelzanThirdLine, ThelzanFourthLine, BolvarEnters, ThelzanAddressesBolvar, BolvarFirstLine,
        BolvarSecondLine, BolvarThirdLine, ThelzanThreatens, CallMinions, StartCombat, Victory, Farewell, Cleanup };

    Creature* Actor(ObjectGuid const& guid) const { return ObjectAccessor::GetCreature(*me, guid); }

    Creature* Dummy(uint32 spawn) const
    {
        return Actor(ObjectGuid::Create<HighGuid::Creature>(571, SpellDummy, spawn));
    }

    bool Advance(uint32 event, Player* player)
    {
        Creature* lich = Actor(_boss);
        Creature* highlord = Actor(_bolvar);
        switch (event)
        {
            case Preparation:
                Talk(0, _owner);
                _events.ScheduleEvent(YorikMoves, 1000);
                return true;
            case YorikMoves:
                me->GetMotionMaster()->MovePoint(1, YorikApproach, false);
                _events.ScheduleEvent(RaisePhylactery, 5000);
                return true;
            case RaisePhylactery:
            {
                Creature* focus = Dummy(75275);
                if (!focus || me->GetExactDist(&YorikApproach) > 3.0f ||
                    !me->SummonCreature(Phylactery, focus->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 60000))
                    return false;
                focus->CastSpell(focus, 45849, true);
                Talk(1);
                if (Creature* center = Dummy(75273))
                    for (uint32 spawn : {75272, 75274, 75276, 75277, 75278, 75279, 75280, 75281})
                        if (Creature* beam = Dummy(spawn))
                            beam->CastSpell(center, 49734, true);
                _events.ScheduleEvent(BringThelzan, 5000);
                return true;
            }
            case BringThelzan:
            {
                Creature* focus = Dummy(75273);
                if (!focus)
                    return false;
                Creature* summoned = me->SummonCreature(Thelzan, focus->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, EncounterLifetime);
                if (!summoned || !summoned->AI())
                    return false;
                _boss = summoned->GetGUID();
                summoned->SetReactState(REACT_PASSIVE);
                summoned->CastSpell(summoned, 31256, true);
                summoned->AI()->Talk(0);
                summoned->GetMotionMaster()->MovePoint(1, ThelzanApproach, false);
                _events.ScheduleEvent(ThelzanFirstLine, 22000);
                return true;
            }
            case ThelzanFirstLine:
                if (!lich || lich->GetExactDist(&ThelzanApproach) > 3.0f)
                    return false;
                lich->SetHomePosition(lich->GetPosition());
                lich->CastSpell(lich, TerrifyingCountenance, true);
                Talk(2);
                lich->AI()->Talk(1);
                _events.ScheduleEvent(ThelzanSecondLine, 7000);
                return true;
            case ThelzanSecondLine:
            case ThelzanThirdLine:
            case ThelzanFourthLine:
                if (!lich)
                    return false;
                lich->AI()->Talk(uint8(event - ThelzanFirstLine + 1));
                _events.ScheduleEvent(event + 1, event == ThelzanFourthLine ? 100 : 7000);
                return true;
            case BolvarEnters:
                if (Creature* ally = me->SummonCreature(Bolvar, BolvarEntrance, TEMPSUMMON_TIMED_DESPAWN, EncounterLifetime))
                {
                    _bolvar = ally->GetGUID();
                    ally->SetReactState(REACT_PASSIVE);
                    ally->GetMotionMaster()->MovePoint(1, BolvarWayPoint, false);
                    _events.ScheduleEvent(ThelzanAddressesBolvar, 10000);
                    return true;
                }
                return false;
            case ThelzanAddressesBolvar:
                if (!lich || !highlord || highlord->GetExactDist(&BolvarWayPoint) > 4.0f)
                    return false;
                lich->AI()->Talk(5);
                highlord->GetMotionMaster()->MovePoint(2, BolvarApproach, false);
                _events.ScheduleEvent(BolvarFirstLine, 2000);
                return true;
            case BolvarFirstLine:
            case BolvarSecondLine:
            case BolvarThirdLine:
                if (!highlord || !highlord->AI())
                    return false;
                highlord->AI()->Talk(uint8(event - BolvarFirstLine));
                _events.ScheduleEvent(event + 1, event == BolvarSecondLine ? 10000 : 7000);
                return true;
            case ThelzanThreatens:
                if (!lich)
                    return false;
                lich->AI()->Talk(6);
                _events.ScheduleEvent(CallMinions, 7000);
                return true;
            case CallMinions:
                if (!lich || !highlord || highlord->GetExactDist(&BolvarApproach) > 4.0f)
                    return false;
                lich->AI()->Talk(7);
                if (lich->CastSpell(lich, 49808, false) != SPELL_CAST_OK)
                    return false;
                _events.ScheduleEvent(StartCombat, 1200);
                return true;
            case StartCombat:
                if (!lich || !highlord || !player || !player->IsAlive())
                    return false;
                if (!lich->HasAura(49808))
                {
                    if (++_minionCastChecks >= 20)
                        return false;
                    _events.ScheduleEvent(StartCombat, 200);
                    return true;
                }
                RemoveFear(lich);
                lich->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                lich->SetReactState(REACT_AGGRESSIVE);
                highlord->AI()->Talk(3);
                highlord->CastSpell(highlord, 49765, true);
                highlord->SetReactState(REACT_AGGRESSIVE);
                _fighting = true;
                lich->AI()->AttackStart(player);
                highlord->AI()->AttackStart(lich);
                AttackStart(lich);
                return true;
            case Victory:
                if (!highlord || !highlord->AI())
                    return false;
                highlord->AI()->Talk(4);
                _events.ScheduleEvent(Farewell, 7000);
                return true;
            case Farewell:
                if (!highlord || !highlord->AI())
                    return false;
                highlord->AI()->Talk(5);
                _events.RescheduleEvent(Cleanup, 7000);
                return true;
            case Cleanup:
                Finish();
                return true;
        }
        return false;
    }

    void RemoveFear(Creature* lich)
    {
        std::list<Player*> nearby;
        me->GetPlayerListInGrid(nearby, 100.0f);
        for (Player* player : nearby)
            player->RemoveAurasDueToSpell(TerrifyingCountenance, lich->GetGUID());
        me->RemoveAurasDueToSpell(TerrifyingCountenance, lich->GetGUID());
        for (uint32 entry : {26780, 27713})
        {
            std::list<Creature*> legion;
            me->GetCreatureListWithEntryInGrid(legion, entry, 30.0f);
            for (Creature* soldier : legion)
                soldier->RemoveAurasDueToSpell(TerrifyingCountenance, lich->GetGUID());
        }
    }

    void Finish()
    {
        _events.Reset();
        _owner.Clear();
        _attempt.reset();
        _fighting = _victory = false;
        _minionCastChecks = 0;
        if (Creature* lich = Actor(_boss))
        {
            RemoveFear(lich);
            if (lich->AI())
                lich->AI()->DoAction(RemoveThelzanMinions);
        }
        for (ObjectGuid const& guid : _actors)
            if (Creature* creature = Actor(guid))
                creature->DespawnOrUnsummon();
        _actors.clear();
        _boss.Clear();
        _bolvar.Clear();
        me->CombatStop(true);
        me->GetMotionMaster()->MoveTargetedHome();
    }

    EventMap _events;
    ObjectGuid _owner, _boss, _bolvar;
    std::vector<ObjectGuid> _actors;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    uint8 _minionCastChecks = 0;
    bool _fighting = false, _victory = false;
};
}

namespace
{
struct npc_brothers_trail_jotun : SmartAI
{
    explicit npc_brothers_trail_jotun(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        SmartAI::IsSummonedBy(summoner);
        Player* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || me->GetMapId() != 571 || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE ||
            !player->GetQuestObjectiveData(Quest, FoundGalford) || player->GetQuestObjectiveData(Quest, JotunDefeated))
            return;

        _owner = player->GetGUID();
        _attempt = player->GetQuestCancellationReceipt(Quest);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!_attempt)
            return;

        Player* owner = FindOwner();
        if (!owner || !attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != owner)
        {
            damage = 0;
            return;
        }

        // The native SmartAI sequence surrenders in combat at 40%. Keep the
        // actor alive until that event can run, using the same units as DealDamage.
        uint64 const health = me->GetHealth(attacker);
        uint64 const surrender = std::max<uint64>(1, CalculatePct(me->GetMaxHealth(attacker), 40));
        damage = health > surrender ? uint32(std::min<uint64>(damage, health - surrender)) : 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_attempt && !FindOwner())
        {
            me->DespawnOrUnsummon();
            return;
        }
        SmartAI::UpdateAI(diff);
    }

private:
    static constexpr uint32 Quest = 42377;
    static constexpr uint32 FoundGalford = 107357;
    static constexpr uint32 JotunDefeated = 107360;

    Player* FindOwner() const
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE ||
            _attempt->load(std::memory_order_acquire) || player->GetQuestCancellationReceipt(Quest) != _attempt ||
            !me->IsWithinDistInMap(player, 100.0f))
            return nullptr;
        return player;
    }

    ObjectGuid _owner;
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

struct npc_brothers_trail_travard : SmartAI
{
    explicit npc_brothers_trail_travard(Creature* creature) : SmartAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        SmartAI::MoveInLineOfSight(who);

        constexpr uint32 QuestId = 42377;
        constexpr uint32 SparkClaimed = 107378;
        constexpr uint32 ReturnedToDalaran = 108801;
        constexpr uint32 KrasusLandingTravard = 366102;

        Player* player = who ? who->ToPlayer() : nullptr;
        if (!player || !player->IsAlive() || player->IsBeingTeleported() || player->isInFlight() ||
            me->GetMapId() != 1220 || me->GetDBTableGUIDLow() != KrasusLandingTravard ||
            player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            !player->GetQuestObjectiveData(QuestId, SparkClaimed) ||
            player->GetQuestObjectiveData(QuestId, ReturnedToDalaran) ||
            !me->IsWithinDistInMap(player, 20.0f) ||
            !player->canSeeOrDetect(me) || !me->IsWithinLOSInMap(player))
            return;

        player->KilledMonsterCredit(ReturnedToDalaran);
    }
};
}

void AddSC_dragonblight()
{
    RegisterCreatureAI(npc_brothers_trail_jotun);
    RegisterCreatureAI(npc_brothers_trail_travard);
    RegisterCreatureAI(npc_dragonblight_thelzan);
    RegisterCreatureAI(npc_dragonblight_yorik);
    new npc_alexstrasza_wr_gate;
    new spell_q12096_q12092_dummy;
    new spell_q12096_q12092_bark;
    new npc_wyrmrest_defender;
}
