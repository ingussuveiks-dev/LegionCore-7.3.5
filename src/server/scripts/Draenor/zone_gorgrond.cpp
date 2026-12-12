#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "GorgorekAwakening.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "ScriptedGossip.h"
#include "SpellMgr.h"
#include "WorldSession.h"
#include "Player.h"

enum eSpells
{
    // drov
    SPELL_COLOSSAL_SLAM         = 175791, // 18
    SPELL_GROUND_PUNCH          = 155294, // 10
    SPELL_CALL_OF_EARTH         = 175827, // 90 + script adds
    SPELL_SUMMON_GORENS         = 175911, // 45 + script adds

    // tarlna
    SPELL_COLOSSAL_SLAM_TARLNA  = 175973, // 16
    SPELL_SUMMON_MANDRAGORA     = 176013, // 46 + script adds
    SPELL_SAVAGE_VINES          = 176001, // 16
    SPELL_SUMMON_MAIN_ADDS      = 175975, // ticks ? + script adds
    SPELL_GENESIS               = 175979, // 49
    SPELL_WAITED_FINISH         = 175123
};

// 81252
class boss_drov : public CreatureScript
{
public:
    boss_drov() : CreatureScript("boss_drov") { }

    struct boss_drovAI : public ScriptedAI
    {
        boss_drovAI(Creature* creature) : ScriptedAI(creature), summons(me) {}

        EventMap events;
        SummonList summons;

        void Reset()
        {
            events.Reset();
            summons.DespawnAll();
        }

        void EnterCombat(Unit* unit)
        {
            events.RescheduleEvent(EVENT_1, 18000);
            events.RescheduleEvent(EVENT_2, 10000);
            events.RescheduleEvent(EVENT_3, 90000);
            events.RescheduleEvent(EVENT_4, 45000);
        }

        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);
            if (Player* pl = summon->FindNearestPlayer(70.0f, true))
                summon->AI()->AttackStart(pl);
        }

        void OnApplyOrRemoveAura(uint32 spellId, AuraRemoveMode mode, bool apply)
        {
            if (spellId == SPELL_CALL_OF_EARTH && !apply)
				summons.DespawnEntry(88106);
        }

        void UpdateAI(uint32 diff)
        {
            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(SPELL_COLOSSAL_SLAM);
                        events.RescheduleEvent(EVENT_1, 18000);
                        break;
                    case EVENT_2:
                        DoCast(SPELL_GROUND_PUNCH);
                        events.RescheduleEvent(EVENT_2, 10000);
                        break;
                    case EVENT_3:
                        DoCast(SPELL_CALL_OF_EARTH);
                        events.RescheduleEvent(EVENT_3, 90000);
                        break;
                    case EVENT_4:
                        DoCast(SPELL_SUMMON_GORENS);
                        events.RescheduleEvent(EVENT_4, 45000);
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_drovAI(creature);
    }
};

// 81535
class boss_tarlna : public CreatureScript
{
public:
    boss_tarlna() : CreatureScript("boss_tarlna") { }

    struct boss_tarlnaAI : public ScriptedAI
    {
        boss_tarlnaAI(Creature* creature) : ScriptedAI(creature), summons(me) {}

        EventMap events;
        SummonList summons;

        void Reset()
        {
            events.Reset();
            summons.DespawnAll();
        }

        void EnterCombat(Unit* unit)
        {
            events.RescheduleEvent(EVENT_1, 16000);
            events.RescheduleEvent(EVENT_2, 36000);
            events.RescheduleEvent(EVENT_3, 26000); // 16
            events.RescheduleEvent(EVENT_4, 49000);
        }

        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);
            DoZoneInCombat(summon, 150.0f);
            if (summon->GetEntry() == 88142)
                summon->CastSpell(summon, SPELL_WAITED_FINISH);
        }

        void OnApplyOrRemoveAura(uint32 spellId, AuraRemoveMode mode, bool apply)
        {
            if (!apply)
                return;

            if (spellId == SPELL_GENESIS)
            {
                for (uint8 i = urand(2,4); i > 0; --i)
                    me->CastSpell(me->GetPositionX() + irand(-16, 16), me->GetPositionY() + irand(-16, 16), me->GetPositionZ(), SPELL_SUMMON_MAIN_ADDS);

                std::list<HostileReference*> threat_list = me->getThreatManager().getThreatList();

                if (!threat_list.empty())
                    for (std::list<HostileReference*>::const_iterator itr = threat_list.begin(); itr!= threat_list.end(); ++itr)
                    {
                        if(Unit* target = Unit::GetUnit(*me, (*itr)->getUnitGuid()))
                            for (uint8 i = urand(2,4); i > 0; --i)
                                me->CastSpell(target->GetPositionX() + irand(-6, 6), target->GetPositionY() + irand(-6, 6), target->GetPositionZ(), SPELL_SUMMON_MAIN_ADDS);
                    }
            }
        }

        void UpdateAI(uint32 diff)
        {
            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(SPELL_COLOSSAL_SLAM_TARLNA);
                        events.RescheduleEvent(EVENT_1, 16000);
                        break;
                    case EVENT_2:
                        DoCast(SPELL_SUMMON_MANDRAGORA);
                        events.RescheduleEvent(EVENT_2, 46000);
                        break;
                    case EVENT_3:
                        DoCast(SPELL_SAVAGE_VINES);
                        events.RescheduleEvent(EVENT_3, 16000); // 16
                        break;
                    case EVENT_4:
                        DoCast(SPELL_GENESIS);
                        events.RescheduleEvent(EVENT_4, 49000);
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_tarlnaAI(creature);
    }
};

// 88142
class npc_giant_lasher : public CreatureScript
{
public:
    npc_giant_lasher() : CreatureScript("npc_giant_lasher") { }

    struct npc_giant_lasherAI : public ScriptedAI
    {
        npc_giant_lasherAI(Creature* creature) : ScriptedAI(creature)
        {
            justCasted = false;
        }

        EventMap events;
        bool justCasted;

        void Reset()
        {
            events.Reset();
        }

        void EnterCombat(Unit* unit)
        {
            events.RescheduleEvent(EVENT_1, 4000);
        }

        void IsSummonedBy(Unit* summoner)
        {
            me->AddDelayedEvent(13000, [actor = me] () -> void
            {
                actor->RemoveAurasDueToSpell(SPELL_WAITED_FINISH);
                if (Player* pl = actor->FindNearestPlayer(70.0f, true))
                    { if (auto ai = actor->AI()) ai->AttackStart(pl); }
            });
        }

        void MoveInLineOfSight(Unit* who)
        {
            if (who->GetTypeId() == TYPEID_PLAYER && !justCasted && me->IsWithinDistInMap(who, 2.0f) && me->HasAura(SPELL_WAITED_FINISH))
            {
                justCasted = true;
                who->CastSpell(me, 175986);
                who->Kill(me);
                me->DespawnOrUnsummon(2000);
            }
        }


        void UpdateAI(uint32 diff)
        {
            if (me->HasAura(SPELL_WAITED_FINISH))
                return;

            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(176000);
                        events.RescheduleEvent(EVENT_1, 4000);
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_giant_lasherAI(creature);
    }
};

namespace
{
using namespace GorgorekAwakening;

class npc_gorgorek_awakening_guide : public CreatureScript
{
public:
    npc_gorgorek_awakening_guide() : CreatureScript("npc_gorgorek_awakening_guide") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanStartScene(*player, *creature))
            return false;

        player->PrepareGossipMenu(creature, player->GetDefaultGossipMenuForSource(creature), true);
        auto const* text = sBroadcastTextStore.LookupEntry(85723);
        auto const* option = text ? sDB2Manager.GetBroadcastTextValue(text, player->GetSession()->GetSessionDbcLocale(), player->getGender()) :
            "What's the situation?";
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, option, GOSSIP_SENDER_MAIN, SceneSpell);
        player->SendPreparedGossip(creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != SceneSpell)
            return false;

        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();
        SpellScene const* scene = sSpellMgr->GetSpellScene(Scene);
        if (scene && scene->SceneScriptPackageID == ScenePackage && CanStartScene(*player, *creature))
            player->CastSpell(player, SceneSpell, true);
        return true;
    }

private:
    static bool CanStartScene(Player& player, Creature const& creature)
    {
        uint32 const quest = QuestFor(player);
        uint32 const guide = quest == AllianceQuest ? Thisalee : Choluna;
        uint32 const spawn = quest == AllianceQuest ? ThisaleeSpawn : CholunaSpawn;
        return creature.GetEntry() == guide && creature.GetDBTableGUIDLow() == spawn && player.GetMapId() == MapId &&
            player.IsAlive() && !player.IsSpectator() && !player.isInCombat() && !player.HasAura(SceneSpell) &&
            player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(quest, Thisalee) &&
            player.GetNPCIfCanInteractWith(creature.GetGUID(), UNIT_NPC_FLAG_GOSSIP) == &creature &&
            player.IsWithinLOSInMap(&creature);
    }
};

struct npc_gorgorek_awakening_duurg : ScriptedAI
{
    explicit npc_gorgorek_awakening_duurg(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        // Creature combat queries global visibility without a seer.
        if (!viewer || !IsDuurg(*me))
            return true;

        auto const* unit = viewer->ToUnit();
        auto const* player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player)
            return false;

        uint32 const quest = QuestFor(*player);
        return CanFightDuurg(*player) || (!me->IsAlive() && player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
            player->GetQuestObjectiveData(quest, Duurg));
    }

    bool CanAIAttack(Unit const* attacker) const override
    {
        auto const* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return !IsDuurg(*me) || (player && player->IsAlive() && !player->IsSpectator() &&
            player->GetMap() == me->GetMap() && CanFightDuurg(*player));
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!CanAIAttack(attacker))
            damage = 0;
    }

    void Reset() override
    {
        _events.Reset();
    }

    void EnterCombat(Unit*) override
    {
        _events.ScheduleEvent(172774, 5000);
        _events.ScheduleEvent(174954, 12000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        Unit* victim = me->getVictim();
        if (!CanAIAttack(victim))
        {
            EnterEvadeMode();
            return;
        }

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (uint32 spell = _events.ExecuteEvent())
        {
            DoCast(me, spell);
            _events.ScheduleEvent(spell, spell == 172774 ? 9000 : 16000);
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

struct npc_gorgorek_awakening_sleeper : ScriptedAI
{
    explicit npc_gorgorek_awakening_sleeper(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!player || me->GetDBTableGUIDLow() != SleepingGorgorekSpawn || me->GetMapId() != MapId)
            return true;

        uint32 const quest = QuestFor(*player);
        return !player->GetQuestRewardStatus(quest) &&
            (!player->GetQuestObjectiveData(quest, Thisalee) || player->HasAura(SceneSpell));
    }
};

class scene_gorgorek_awakening : public SceneTriggerScript
{
public:
    scene_gorgorek_awakening() : SceneTriggerScript("scene_gorgorek_awakening") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string trigger) override
    {
        uint32 const quest = QuestFor(*player);
        if (scene->MiscValue != Scene || trigger != "complete" || !player->HasSceneStatus(Scene, SCENE_COMPLETE) ||
            player->GetMapId() != MapId || player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE ||
            !player->GetQuestObjectiveData(quest, Thisalee))
            return false;

        uint32 const entry = quest == AllianceQuest ? Thisalee : Choluna;
        uint32 const spawn = quest == AllianceQuest ? ThisaleeSpawn : CholunaSpawn;
        if (Creature* guide = player->FindNearestCreature(entry, 20.f); guide && guide->GetDBTableGUIDLow() == spawn)
            guide->Talk(85734, CHAT_MSG_MONSTER_SAY, 20.f, player);
        return true;
    }
};
}

struct npc_birchus_ambassador : ScriptedAI
{
    explicit npc_birchus_ambassador(Creature* creature) : ScriptedAI(creature) { }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        constexpr uint32 finalMenu = 16665;
        if (menuId != finalMenu || option != 0)
            return;

        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        if (menu.GetMenuId() != finalMenu || !menu.GetItem(option))
            return;

        if (player->GetQuestStatus(33685) == QUEST_STATUS_INCOMPLETE ||
            player->GetQuestStatus(36437) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(me->GetEntry(), me->GetGUID());

        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->SendCloseGossip();
    }
};

namespace
{
constexpr uint32 DionorAllianceQuest = 36443;
constexpr uint32 DionorHordeQuest = 33706;
constexpr uint32 DionorRitualCredit = 82384;
constexpr uint32 BirchusRitualAura = 177446;
constexpr uint32 SummonDionor = 165863;
constexpr uint32 DionorSpirit = 82383;
constexpr uint32 DionorBody = 81724;
constexpr uint64 DionorBodySpawn = 305402;
constexpr uint32 BirchusRitualGiver = 82302;
constexpr uint64 BirchusRitualSpawn = 1000020;
constexpr uint32 RaiseDionor = 1;
constexpr uint32 LayDionorToRest = 2;
constexpr uint32 EndDionorRitual = 3;

class npc_birchus_ritual_giver : public ScriptedAI
{
public:
    explicit npc_birchus_ritual_giver(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        uint32 const questId = quest->GetQuestId();
        if (me->GetMapId() == 1116 && me->GetDBTableGUIDLow() == BirchusRitualSpawn &&
            (questId == DionorAllianceQuest || questId == DionorHordeQuest) &&
            player->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        {
            player->RemoveAurasDueToSpell(BirchusRitualAura);
            player->CastSpell(player, BirchusRitualAura, true);
        }
    }
};

class npc_birchus_ritual_summon : public ScriptedAI
{
public:
    explicit npc_birchus_ritual_summon(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || owner->GetMapId() != 1116 || !owner->HasAura(BirchusRitualAura))
            return;

        _quest = owner->GetQuestStatus(DionorAllianceQuest) == QUEST_STATUS_INCOMPLETE ? DionorAllianceQuest : DionorHordeQuest;
        if (owner->GetQuestStatus(_quest) != QUEST_STATUS_INCOMPLETE)
            return;

        Creature const* giver = me->FindNearestCreature(BirchusRitualGiver, 15.0f);
        Creature const* body = me->FindNearestCreature(DionorBody, 55.0f, false);
        if (!body)
            body = me->FindNearestCreature(DionorBody, 55.0f);
        if (!giver || giver->GetDBTableGUIDLow() != BirchusRitualSpawn || !body || body->GetDBTableGUIDLow() != DionorBodySpawn)
            return;

        _owner = owner->GetGUID();
        _giver = giver->GetGUID();
        _bodyPosition = body->GetPosition();
        _receipt = owner->GetQuestCancellationReceipt(_quest);
        sCreatureTextMgr->SendChat(me, 0, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        _ritual.ScheduleEvent(RaiseDionor, 500);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_receipt)
            return;

        Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || !owner->IsAlive() || me->GetDistance(owner) > 55.0f ||
            (_receipt->load(std::memory_order_acquire) && !owner->GetQuestRewardStatus(_quest)))
        {
            Finish(owner);
            return;
        }

        _ritual.Update(diff);
        switch (_ritual.ExecuteEvent())
        {
            case RaiseDionor:
                if (owner->GetQuestStatus(_quest) != QUEST_STATUS_INCOMPLETE)
                {
                    Finish(owner);
                    return;
                }
                owner->CastSpell(_bodyPosition, SummonDionor, true);
                for (ObjectGuid const& guid : *owner->GetSummonList(DionorSpirit))
                    if (Creature* spirit = ObjectAccessor::GetCreature(*me, guid); spirit && spirit->IsAlive() &&
                        spirit->GetExactDist(_bodyPosition) < 3.0f)
                    {
                        _spirit = guid;
                        owner->KilledMonsterCredit(DionorRitualCredit, ObjectGuid::Empty);
                        _ritual.ScheduleEvent(LayDionorToRest, 13500);
                        return;
                    }
                Finish(owner);
                break;
            case LayDionorToRest:
                if (Creature* giver = ObjectAccessor::GetCreature(*me, _giver))
                    sCreatureTextMgr->SendChat(giver, 3, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
                _ritual.ScheduleEvent(EndDionorRitual, 17000);
                break;
            case EndDionorRitual:
                if (Creature* spirit = ObjectAccessor::GetCreature(*me, _spirit))
                    spirit->Kill(spirit);
                _spirit.Clear();
                Finish(owner);
                break;
        }
    }

private:
    void Finish(Player* owner)
    {
        if (Creature* spirit = ObjectAccessor::GetCreature(*me, _spirit))
            spirit->DespawnOrUnsummon();
        if (owner && owner->HasAura(BirchusRitualAura))
            owner->RemoveAurasDueToSpell(BirchusRitualAura);
        else
            me->DespawnOrUnsummon();
    }

    uint32 _quest = 0;
    ObjectGuid _owner;
    ObjectGuid _giver;
    ObjectGuid _spirit;
    Position _bodyPosition;
    EventMap _ritual;
    std::shared_ptr<QuestCancellationReceipt const> _receipt;
};
}

void AddSC_gorgrond_dionor_ritual()
{
    RegisterCreatureAI(npc_birchus_ritual_giver);
    RegisterCreatureAI(npc_birchus_ritual_summon);
}

void AddSC_wod_gorgrond()
{
    new boss_drov();
    new boss_tarlna();
    new npc_giant_lasher();
    new npc_gorgorek_awakening_guide();
    new scene_gorgorek_awakening();
    RegisterCreatureAI(npc_gorgorek_awakening_duurg);
    RegisterCreatureAI(npc_gorgorek_awakening_sleeper);
    RegisterCreatureAI(npc_birchus_ambassador);
    AddSC_gorgrond_dionor_ritual();
}
