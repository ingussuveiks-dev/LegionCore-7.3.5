#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Conversation.h"
#include "InstanceScript.h"
#include "IronApproachQuest.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "Vehicle.h"
#include "GorgorekAwakening.h"
#include "GorgrondSeedbearerTorch.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Garrison.h"
#include "Group.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "DraenorShipwright.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "TemporarySummon.h"
#include "ObjectAccessor.h"
#include "ScriptedGossip.h"
#include "SpellMgr.h"
#include "SpellScript.h"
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

namespace
{
constexpr uint32 CenturionQuest = 36037;
constexpr uint32 TormmokSpawn = 300762;
constexpr uint32 Woodfist = 83871;
constexpr uint32 TormmokOfferAura = 167837;
constexpr uint32 CenturionIntroduction = 16793;
constexpr uint32 CenturionExile = 16792;
constexpr uint32 CenturionRecruitment = 16791;

struct CenturionAttacker
{
    uint32 Entry;
    Position Spawn;
};

// Positions captured on the approach to the centurion during WoD.
CenturionAttacker const CenturionThorncasters[] = {
    {83826, {4850.38f, 1373.62f, 142.348f, 1.58154f}},
    {83826, {4854.15f, 1370.71f, 140.935f, 1.69418f}}
};
CenturionAttacker const CenturionInfested[] = {
    {83824, {4856.25f, 1355.74f, 134.406f, 1.5708f}},
    {83824, {4856.79f, 1353.35f, 133.626f, 2.15834f}}
};
CenturionAttacker const CenturionWoodfist{Woodfist, {4868.02f, 1332.1f, 125.034f, 1.81588f}};

struct npc_gorgrond_tormmok_defense : ScriptedAI
{
    explicit npc_gorgrond_tormmok_defense(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        ClearAttackers();
        _contributors.clear();
        _wave = 0;
        me->RestoreFaction();
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
    }

    void MoveInLineOfSight(Unit* visitor) override
    {
        auto* player = visitor->ToPlayer();
        if (!_wave && me->GetMapId() == 1116 && me->GetDBTableGUIDLow() == TormmokSpawn &&
            player && CanRecruit(*player) && me->IsWithinDistInMap(player, 55.0f) && me->IsWithinLOSInMap(player))
            StartWave();
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        if (!_attackers.erase(summon->GetGUID()))
            return;
        if (Player* winner = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr)
        {
            RememberContributor(*winner, *summon);
            if (auto* party = winner->GetGroup())
                party->BroadcastWorker([&](Player* member)
                {
                    if (member && member != winner)
                        RememberContributor(*member, *summon);
                });
        }
        if (summon->GetEntry() == Woodfist)
            summon->AI()->Talk(4);
        if (_attackers.empty())
            _events.ScheduleEvent(NextWave, 2500);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        if (_attackers.erase(summon->GetGUID()))
            _events.ScheduleEvent(ResetEncounter, 1);
    }

    void JustDied(Unit*) override
    {
        Talk(5);
        ClearAttackers();
    }

    void OpenRecruitment(Player& player)
    {
        if (_wave == Recruited && CanRecruit(player) && me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) &&
            (_contributors.count(player.GetGUID()) || player.HasAura(TormmokOfferAura) || player.IsActiveQuest(CenturionQuest)))
            SendRecruitmentMenu(player, player.HasAura(TormmokOfferAura) || player.IsActiveQuest(CenturionQuest)
                ? CenturionRecruitment : CenturionIntroduction);
    }

    void ContinueRecruitment(Player& player, uint32 menu)
    {
        if (_wave != Recruited || !CanRecruit(player) || !_contributors.count(player.GetGUID()) ||
            !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE))
            return;
        if (menu == CenturionIntroduction)
            SendRecruitmentMenu(player, CenturionExile);
        if (menu == CenturionExile)
        {
            player.CastSpell(&player, TormmokOfferAura, true);
            if (player.HasAura(TormmokOfferAura))
                SendRecruitmentMenu(player, CenturionRecruitment);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case NextWave:
                if (_wave < 3)
                    StartWave();
                else
                {
                    _wave = Recruited;
                    me->CombatStop();
                    me->setFaction(35);
                    me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
                    Talk(4);
                    _events.ScheduleEvent(ResetEncounter, 120000);
                }
                break;
            case ResetEncounter:
                EnterEvadeMode();
                break;
            default:
                break;
        }
        if (me->getVictim())
            DoMeleeAttackIfReady();
    }

private:
    static constexpr uint8 Recruited = 4;
    enum : uint32 { NextWave = 1, ResetEncounter };

    static bool CanRecruit(Player& player)
    {
        auto* garrison = player.GetGarrisonPtr();
        return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.getLevel() >= 92 &&
            !player.GetQuestRewardStatus(CenturionQuest) && garrison && garrison->HasGarrison(GARRISON_TYPE_GARRISON);
    }

    void RememberContributor(Player& player, Creature const& defeated)
    {
        if (CanRecruit(player) && player.InSamePhase(&defeated) && player.IsAtGroupRewardDistance(&defeated))
            _contributors.insert(player.GetGUID());
    }

    void SendRecruitmentMenu(Player& player, uint32 menu)
    {
        player.PrepareGossipMenu(me, menu, menu == CenturionRecruitment);
        player.SendPreparedGossip(me);
    }

    void ClearAttackers()
    {
        auto attackers = std::move(_attackers);
        _attackers.clear();
        for (auto guid : attackers)
            if (auto* attacker = ObjectAccessor::GetCreature(*me, guid))
                attacker->DespawnOrUnsummon();
    }

    void StartWave()
    {
        Talk(_wave);
        ++_wave;
        auto summonAttacker = [&](CenturionAttacker const& source)
        {
            if (auto* attacker = me->SummonCreature(source.Entry, source.Spawn, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 120000))
            {
                _attackers.insert(attacker->GetGUID());
                if (source.Entry == Woodfist)
                    attacker->AI()->Talk(3);
                attacker->AI()->AttackStart(me);
                if (!me->getVictim())
                    AttackStart(attacker);
                return true;
            }
            return false;
        };
        bool published = true;
        for (auto const& infested : CenturionInfested)
            published &= summonAttacker(infested);
        if (_wave == 3)
        {
            Talk(3);
            published &= summonAttacker(CenturionWoodfist);
        }
        else
            for (auto const& thorncaster : CenturionThorncasters)
                published &= summonAttacker(thorncaster);
        if (!published)
            _events.ScheduleEvent(ResetEncounter, 1);
    }

    EventMap _events;
    GuidSet _attackers;
    GuidSet _contributors;
    uint8 _wave = 0;
};

class npc_gorgrond_tormmok : public CreatureScript
{
public:
    npc_gorgrond_tormmok() : CreatureScript("npc_gorgrond_tormmok") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_gorgrond_tormmok_defense(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (auto* defense = CAST_AI(npc_gorgrond_tormmok_defense, creature->AI()))
            defense->OpenRecruitment(*player);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32, uint32) override
    {
        if (auto* defense = CAST_AI(npc_gorgrond_tormmok_defense, creature->AI()))
            defense->ContinueRecruitment(*player, player->PlayerTalkClass->GetGossipMenu().GetMenuId());
        return true;
    }
};
}

void AddSC_gorgrond_tormmok_defense()
{
    new npc_gorgrond_tormmok();
}

void AddSC_gorgrond_dionor_ritual()
{
    RegisterCreatureAI(npc_birchus_ritual_giver);
    RegisterCreatureAI(npc_birchus_ritual_summon);
}

namespace GorgrondBeatface
{
constexpr uint32 MapId = 1116;
constexpr uint32 HordeQuest = 33662;
constexpr uint32 AllianceQuest = 36438;
constexpr uint32 Boulder = 232258;
constexpr uint32 Beatface = 82296;
constexpr uint32 CallBeatface = 169222;
constexpr uint32 BreachCredit = 82368;
Position const Stone{6786.29f, 922.773f, 143.883f, 1.90987f};
Position const Camp{6788.28f, 904.531f, 148.969f, 1.90987f};

uint32 QuestFor(Player const& player)
{
    return player.GetTeam() == HORDE ? HordeQuest : AllianceQuest;
}

bool Owns(Player& owner, WorldObject const& object, uint32 quest)
{
    auto scope = object.GetQuestObjectScope().lock();
    return scope && !scope->Cancelled && scope->Owner == owner.GetGUID() &&
        scope->CancellationReceipt() == owner.GetQuestCancellationReceipt(quest);
}

GameObject* FindBoulder(Player& owner, uint32 quest)
{
    std::list<GameObject*> stones;
    owner.GetGameObjectListWithEntryInGrid(stones, Boulder, 42.0f);
    for (auto* stone : stones)
        if (Owns(owner, *stone, quest))
            return stone;
    return nullptr;
}

Creature* FindBeatface(Player& owner, uint32 quest)
{
    std::list<Creature*> allies;
    owner.GetCreatureListWithEntryInGrid(allies, Beatface, 25.0f);
    for (auto* ally : allies)
        if (ally->IsAlive() && !ally->IsDespawn() && Owns(owner, *ally, quest))
            return ally;
    return nullptr;
}

bool Eligible(Player const& player)
{
    return player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetQuestStatus(QuestFor(player)) == QUEST_STATUS_INCOMPLETE;
}

void PublishBoulder(Player& owner, uint32 quest)
{
    auto stone = std::make_unique<GameObject>();
    Map* map = owner.GetMap();
    if (!stone->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), Boulder, map, owner.GetPhaseMask(),
        Stone, G3D::Quat(0, 0, std::sin(Stone.GetOrientation()/2), std::cos(Stone.GetOrientation()/2)), 255, GO_STATE_READY))
        return;
    stone->SetPhaseId(owner.GetPhases(), false);
    stone->SetSpawnedByDefault(false);
    stone->SetRespawnTime(0);
    owner.BindQuestObject(quest, stone.get());
    if (!stone->EnableQuestScopedCollision() || !map->AddToMap(stone.get()))
    {
        stone->CleanupsBeforeDelete();
        return;
    }
    stone.release();
}

class player_gorgrond_beatface : public PlayerScript
{
public:
    player_gorgrond_beatface() : PlayerScript("player_gorgrond_beatface") { }

    void OnUpdate(Player* player, uint32) override
    {
        if (!player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() || player->GetMapId() != MapId ||
            !player->GetPosition().IsInDist(&Stone, 35.0f))
            return;
        uint32 const quest = QuestFor(*player);
        if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(quest, BreachCredit) &&
            !FindBoulder(*player, quest))
            PublishBoulder(*player, quest);

        if (player->GetQuestStatus(quest) != QUEST_STATUS_COMPLETE && !player->GetQuestRewardStatus(quest))
            return;
        uint32 const entry = player->GetTeam() == HORDE ? 82222 : 85431;
        std::list<Creature*> receivers;
        player->GetCreatureListWithEntryInGrid(receivers, entry, 23.0f);
        for (auto* receiver : receivers)
            if (auto* summon = receiver->ToTempSummon(); summon && summon->GetSummonerGUID() == player->GetGUID() && !summon->IsDespawn())
                return;
        auto* receiver = player->SummonCreature(entry, Camp, TEMPSUMMON_TIMED_DESPAWN, 120000, 0, player->GetGUID());
        if (receiver && player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
            player->BindQuestObject(quest, receiver);
    }
};

struct go_gorgrond_beatface_boulder : GameObjectAI
{
    explicit go_gorgrond_beatface_boulder(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (!go->HasQuestObjectScope())
            return false;
        uint32 const quest = QuestFor(*player);
        if (_pendingSummon || !Eligible(*player) || !Owns(*player, *go, quest) ||
            !player->IsWithinDistInMap(go, 6.0f) || !player->IsWithinLOSInMap(go) || FindBeatface(*player, quest))
            return true;
        // The trigger spell is dispatched by the caster's delayed event queue.
        _pendingSummon = 3000;
        if (player->CastSpell(player, CallBeatface, true) != SPELL_CAST_OK)
            _pendingSummon = 0;
        return true;
    }

    uint32 GetData(uint32 type) override { return type == CallBeatface && _pendingSummon; }

    void SetData(uint32 type, uint32 value) override
    {
        if (type == CallBeatface && !value)
            _pendingSummon = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        _pendingSummon -= std::min(diff, _pendingSummon);
    }

private:
    uint32 _pendingSummon = 0;
};

struct npc_gorgrond_beatface_boulder : ScriptedAI
{
    explicit npc_gorgrond_beatface_boulder(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || !Eligible(*owner) || !Owns(*owner, *me, QuestFor(*owner)))
            return;
        auto* stone = FindBoulder(*owner, QuestFor(*owner));
        if (!stone)
            return;
        _stone = stone->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        Position const hit = stone->GetNearPosition(2.5f, stone->GetAngle(owner) - stone->GetOrientation());
        me->GetMotionMaster()->MovePoint(1, hit);
        me->DespawnOrUnsummon(10000);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != 1 || _swung || !_stone)
            return;
        auto* stone = ObjectAccessor::GetGameObject(*me, _stone);
        if (!stone || !me->IsWithinDistInMap(stone, 6.0f))
            return;
        _swung = true;
        me->SetFacingToObject(stone);
        me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK2HTIGHT);
        _impactTimer = 600;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_impactTimer)
            return;
        if (_impactTimer > diff)
        {
            _impactTimer -= diff;
            return;
        }
        _impactTimer = 0;
        auto* summon = me->ToTempSummon();
        auto* actor = summon ? summon->GetSummoner() : nullptr;
        auto* owner = actor ? actor->ToPlayer() : nullptr;
        auto* stone = ObjectAccessor::GetGameObject(*me, _stone);
        if (!owner || !stone || !Eligible(*owner))
            return;
        uint32 const quest = QuestFor(*owner);
        if (!Owns(*owner, *me, quest) || !Owns(*owner, *stone, quest) || !me->IsWithinDistInMap(stone, 6.0f) ||
            !owner->IsWithinDistInMap(stone, 20.0f) || owner->GetQuestObjectiveData(quest, BreachCredit))
            return;
        // The objective uses the barrier credit entry. A Beatface GUID would
        // make the native kill handler substitute the ally's creature entry.
        owner->KilledMonsterCredit(BreachCredit);
        if (owner->GetQuestObjectiveData(quest, BreachCredit))
            stone->Delete();
        me->DespawnOrUnsummon(1500);
    }

private:
    ObjectGuid _stone;
    uint32 _impactTimer = 0;
    bool _swung = false;
};
}

void AddSC_gorgrond_beatface_boulder()
{
    using namespace GorgrondBeatface;
    RegisterGameObjectAI(go_gorgrond_beatface_boulder);
    RegisterCreatureAI(npc_gorgrond_beatface_boulder);
    new player_gorgrond_beatface();
}

namespace
{
struct npc_gorgrond_erdanii_departure : ScriptedAI
{
    explicit npc_gorgrond_erdanii_departure(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != 172933)
            return;

        static Position const Highpass{6334.36f, 707.63f, 113.864f};
        static Position const SouthPath{6296.18f, 694.139f, 117.13f};
        me->DespawnOrUnsummon(10000);
        Player* owner = summoner ? summoner->ToPlayer() : nullptr;
        if (!owner || owner->GetTeam() != ALLIANCE || me->GetMapId() != 1116 ||
            me->GetExactDist(&Highpass) > 15.0f || !owner->GetQuestRewardStatus(36833))
            return;
        Garrison* garrison = owner->GetGarrison();
        if (!garrison || !garrison->GetFollowerByID(212))
            return;

        _owner = owner->GetGUID();
        _farewellTimer = 2000;
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(1, SouthPath);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_farewellTimer)
            return;
        if (_farewellTimer > diff)
        {
            _farewellTimer -= diff;
            return;
        }

        _farewellTimer = 0;
        sCreatureTextMgr->SendChat(me, 3, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

private:
    ObjectGuid _owner;
    uint32 _farewellTimer = 0;
};
}

void AddSC_gorgrond_erdanii_departure()
{
    RegisterCreatureAI(npc_gorgrond_erdanii_departure);
}

namespace
{
class spell_gorgrond_seedbearer_torch : public SpellScript
{
    PrepareSpellScript(spell_gorgrond_seedbearer_torch);

    SpellCastResult CheckCast()
    {
        return GorgrondSeedbearerTorch::FindCorpse(GetCaster()->ToPlayer(), GetExplTargetUnit()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Burn(SpellEffIndex)
    {
        if (Creature* corpse = GorgrondSeedbearerTorch::FindCorpse(GetCaster()->ToPlayer(), GetHitUnit()))
            GetCaster()->CastSpell(corpse, GorgrondSeedbearerTorch::BurnCorpse, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_gorgrond_seedbearer_torch::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_gorgrond_seedbearer_torch::Burn, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_gorgrond_seedbearer_burn : public SpellScript
{
    PrepareSpellScript(spell_gorgrond_seedbearer_burn);

    SpellCastResult CheckCast()
    {
        return GorgrondSeedbearerTorch::FindCorpse(GetCaster()->ToPlayer(), GetExplTargetUnit()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void ClaimCorpse(SpellEffIndex effect)
    {
        // SmartAI despawns the corpse after the hit. Consume the interaction before the native group credit.
        if (Creature* corpse = GorgrondSeedbearerTorch::FindCorpse(GetCaster()->ToPlayer(), GetExplTargetUnit()))
            corpse->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        else
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_gorgrond_seedbearer_burn::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_gorgrond_seedbearer_burn::ClaimCorpse, EFFECT_1, SPELL_EFFECT_KILL_CREDIT2);
    }
};
}

void AddSC_gorgrond_seedbearer_torch()
{
    RegisterSpellScript(spell_gorgrond_seedbearer_torch);
    RegisterSpellScript(spell_gorgrond_seedbearer_burn);
}

#include "gorgrond_iron_approach.h"
#include "gorgrond_saberon_vines.h"

namespace
{
struct go_iron_docks_blackrock_grapple final : GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        if (player && DraenorShipwright::CanUseGrapple(*player, *go))
            player->CastSpell(go, DraenorShipwright::GrappleLaunch, true);
        return true;
    }
};
}

void AddSC_iron_docks_blackrock_grapple()
{
    RegisterGameObjectAI(go_iron_docks_blackrock_grapple);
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
    AddSC_gorgrond_erdanii_departure();
    AddSC_gorgrond_dionor_ritual();
    AddSC_gorgrond_tormmok_defense();
    AddSC_gorgrond_beatface_boulder();
    AddSC_gorgrond_iron_approach();
    AddSC_gorgrond_saberon_vines();
    AddSC_gorgrond_seedbearer_torch();
    AddSC_iron_docks_blackrock_grapple();
}
