#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "GameObjectAI.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "ObjectMgr.h"
#include "QuestData.h"
#include "TanaanPlanningMap.h"
#include "TanaanSignalFlight.h"
#include "GossipDef.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 TanaanJungleMap = 1464;
constexpr uint32 TanaanJungleZone = 6723;

struct TelemetryRoute
{
    uint32 Quest, Object, Spell;
    Team Faction;
    uint64 FirstSpawn, LastSpawn;
};

constexpr TelemetryRoute InfrastructureImprovements{38599, 241443, 183320, HORDE, 910956, 910960};
constexpr TelemetryRoute SettingTheSignal{38603, 241444, 190825, ALLIANCE, 910961, 910968};

bool CanTakeSignalFlight(Player const* player)
{
    using namespace TanaanSignalFlight;
    return player && player->GetMapId() == MapId && player->GetTeam() == ALLIANCE && player->GetQuestRewardStatus(QuestId);
}

struct npc_tanaan_signal_machine : ScriptedAI
{
    explicit npc_tanaan_signal_machine(Creature* machine) : ScriptedAI(machine) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        using namespace TanaanSignalFlight;
        return me->GetEntry() == ParkedMachine && me->GetDBTableGUIDLow() == ParkedSpawn &&
            me->GetMapId() == MapId && CanTakeSignalFlight(viewer ? viewer->ToPlayer() : nullptr);
    }

    void sGossipHello(Player* player) override
    {
        if (!CanStart(player))
            return;
        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->GetGossipMenu().AddMenuItem(-1, GossipOptionNpc::None,
            "Fly to the Throne of Kil'jaeden", GOSSIP_SENDER_MAIN, TanaanSignalFlight::Board, "", 0);
        player->PlayerTalkClass->SendGossipMenu(player->GetGossipTextId(me), me->GetGUID());
    }

    void sGossipSelect(Player* player, uint32 /*menu*/, uint32 option) override
    {
        using namespace TanaanSignalFlight;
        if (option != 0 || !CanStart(player) || player->PlayerTalkClass->GetGossipOptionAction(option) != Board)
            return;
        for (auto const& guid : *player->GetSummonList(Ride))
            if (auto ride = player->GetMap()->GetCreature(guid); ride && !ride->IsDespawn())
                return;
        player->PlayerTalkClass->SendCloseGossip();
        player->CastSpell(me->GetPosition(), Summon, true);
    }

private:
    bool CanStart(Player* player) const
    {
        return player && CanBeVisibleFor(player) && player->IsAlive() && player->CanContact() && !player->IsSpectator() &&
            !player->HasPendingTeleport() && !player->HasUnitState(UNIT_STATE_IN_FLIGHT) && !player->IsFlying() && !player->IsOnVehicle() &&
            !player->isInCombat() && player->InSamePhase(me) && player->IsWithinDistInMap(me, INTERACTION_DISTANCE) &&
            player->IsWithinLOSInMap(me);
    }
};

struct npc_tanaan_signal_flight : ScriptedAI
{
    explicit npc_tanaan_signal_flight(Creature* machine) : ScriptedAI(machine) { }

    void IsSummonedBy(Unit* summoner) override
    {
        using namespace TanaanSignalFlight;
        auto player = summoner ? summoner->ToPlayer() : nullptr;
        if (!CanTakeSignalFlight(player) || me->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != Summon ||
            !me->GetVehicleKit() || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE))
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        me->SetReactState(REACT_PASSIVE);
        me->setActive(true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        player->CastSpell(me, Board, true);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        auto summon = me->ToTempSummon();
        auto owner = summon ? summon->GetSummoner() : nullptr;
        auto player = owner ? owner->ToPlayer() : nullptr;
        auto vehicle = me->GetVehicleKit();
        if (!vehicle || !CanTakeSignalFlight(player) || !player->IsAlive() || !player->CanContact() || player->HasPendingTeleport())
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        if (player->GetVehicleBase() != me || vehicle->GetPassenger(0) != player)
        {
            if (_started || _remaining <= diff)
                me->DespawnOrUnsummon(1);
            else
                _remaining -= diff;
            return;
        }
        if (!_started)
        {
            // Seat zero temporarily installs a different AI on the machine.
            if (!me->NeedChangeAI)
            {
                player->SetClientControl(me, false);
                StartPath();
            }
            return;
        }

        if (me->movespline->GetId() != _spline)
            me->DespawnOrUnsummon(1);
        else if (me->movespline->Finalized())
        {
            if (me->GetExactDist(_arrival.GetPositionX(), _arrival.GetPositionY(), _arrival.GetPositionZ()) <= 3.0f)
                player->ExitVehicle(&_arrival);
            me->DespawnOrUnsummon(1);
        }
        else if (_remaining <= diff)
            me->DespawnOrUnsummon(1);
        else
            _remaining -= diff;
    }

private:
    void StartPath()
    {
        using namespace TanaanSignalFlight;
        if (Path >= sTaxiPathNodesByPath.size() || sTaxiPathNodesByPath[Path].size() != 7)
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        Movement::PointsArray points;
        for (auto point : sTaxiPathNodesByPath[Path])
        {
            if (!point || point->ContinentID != MapId)
            {
                me->DespawnOrUnsummon(1);
                return;
            }
            points.emplace_back(point->Loc.X, point->Loc.Y, point->Loc.Z);
        }
        auto const& last = points.back();
        _arrival.Relocate(last.x, last.y, last.z, me->GetOrientation());

        Movement::MoveSplineInit init(*me);
        init.MovebyPath(points);
        init.SetSmooth();
        init.SetFly();
        init.SetUncompressed();
        init.SetVelocity(32.0f);
        auto duration = init.Launch();
        if (duration <= 0)
        {
            me->DespawnOrUnsummon(1);
            return;
        }
        _remaining = duration + 5000;
        _spline = me->movespline->GetId();
        _started = true;
    }

    Position _arrival;
    uint32 _remaining = 5000;
    uint32 _spline = 0;
    bool _started = false;
};

struct go_tanaan_planning_map : GameObjectAI
{
    explicit go_tanaan_planning_map(GameObject* board) : GameObjectAI(board) { }

    bool GossipHello(Player* player, bool /*isUse*/) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        using namespace TanaanPlanningMap;
        if (!player || !CanOpen(*player))
            return true;

        DailyChoice const& choice = Choices[RotationDay() % Choices.size()];
        auto const* data = sObjectMgr->GetPlayerChoice(choice.Id);
        if (!data || !data->GetResponse(choice.Responses[0]) || !data->GetResponse(choice.Responses[1]))
            return true;

        if (player->CastSpell(player, go->GetGOInfo()->goober.spell, true) != SPELL_CAST_OK)
            return true;

        Offer const offer{player->GetSession(), sWorld->GetNextDailyQuestsResetTime(), GameTime::GetGameTime() + MINUTE};
        _offers[player->GetGUID()] = offer;
        player->SendDisplayPlayerChoice(go->GetGUID(), choice.Id);
        return true;
    }

    void Select(Player& player, uint32 choiceId, uint32 responseId)
    {
        using namespace TanaanPlanningMap;
        auto const found = _offers.find(player.GetGUID());
        if (found == _offers.end())
            return;

        Offer const offer = found->second;
        if (offer.Session != player.GetSession() || offer.Expires < GameTime::GetGameTime() ||
            offer.Reset != sWorld->GetNextDailyQuestsResetTime() || !CanOpen(player))
        {
            _offers.erase(found);
            return;
        }

        DailyChoice const& choice = Choices[RotationDay() % Choices.size()];
        if (choice.Id != choiceId)
            return;
        auto const response = std::find(choice.Responses.begin(), choice.Responses.end(), responseId);
        if (response == choice.Responses.end())
            return;

        auto const faction = Faction(player);
        Assault const& site = Assaults[choice.Sites[response - choice.Responses.begin()]];
        Quest const* oil = sQuestDataStore->GetQuestTemplate(site.Oil[faction]);
        if (!oil || !player.CanTakeQuest(oil, true) || !player.CanAddQuest(oil, true))
            return;

        _offers.erase(found);
        player.AddQuestAndCheckCompletion(oil, go);
        if (player.GetQuestStatus(site.Oil[faction]) == QUEST_STATUS_INCOMPLETE)
        {
            player.CastSpell(&player, site.TrackerSpell[faction], true);
            player.UpdateForQuestWorldObjects();
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto const now = GameTime::GetGameTime();
        for (auto it = _offers.begin(); it != _offers.end();)
            if (it->second.Expires < now)
                it = _offers.erase(it);
            else
                ++it;
    }

    void Close(ObjectGuid const& player) { _offers.erase(player); }

private:
    bool CanOpen(Player& player) const
    {
        using namespace TanaanPlanningMap;
        auto const faction = Faction(player);
        if (go->GetMapId() != MapId || go->GetEntry() != BoardEntry[faction] ||
            go->GetDBTableGUIDLow() != BoardSpawn[faction] || !go->isSpawned() ||
            go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
            !player.IsAlive() || !player.CanContact() || player.IsSpectator() || player.HasPendingTeleport() ||
            player.GetUnitBeingMoved() != &player ||
            player.getLevel() < 100 || !player.IsQuestRewarded(Introduction[faction]) ||
            !player.canSeeOrDetect(go) || !go->IsWithinDistInMap(&player, go->GetInteractionDistance()) || !go->IsWithinLOSInMap(&player))
            return false;

        for (auto const& site : Assaults)
            if (player.GetQuestStatus(site.Oil[faction]) != QUEST_STATUS_NONE)
                return false;
        return true;
    }

    struct Offer
    {
        WorldSession const* Session;
        time_t Reset;
        time_t Expires;
    };

    std::unordered_map<ObjectGuid, Offer> _offers;
};

class tanaan_assault_daily : public PlayerScript
{
public:
    tanaan_assault_daily() : PlayerScript("tanaan_assault_daily") { }

    void OnPlayerChoiceResponse(Player* player, uint32 choiceId, uint32 responseId) override
    {
        using namespace TanaanPlanningMap;
        if (player->GetMapId() == MapId && choiceId == Choices[RotationDay() % Choices.size()].Id)
            if (auto board = player->FindNearestGameObject(BoardEntry[Faction(*player)], 20.0f))
                if (auto ai = dynamic_cast<go_tanaan_planning_map*>(board->AI()))
                    ai->Select(*player, choiceId, responseId);
    }

    void OnBeforeLogout(Player* player) override
    {
        using namespace TanaanPlanningMap;
        if (player->IsInWorld() && player->GetMapId() == MapId)
            if (auto board = player->FindNearestGameObject(BoardEntry[Faction(*player)], 20.0f))
                if (auto ai = dynamic_cast<go_tanaan_planning_map*>(board->AI()))
                    ai->Close(player->GetGUID());
    }

    void OnQuestReward(Player* player, Quest const* task) override
    {
        using namespace TanaanPlanningMap;
        if (task->Type != QUEST_TYPE_TASK || task->QuestSortID != -403 || player->GetMapId() != TanaanJungleMap ||
            !player->SatisfyQuestRace(task, false))
            return;

        uint32 const taskId = task->GetQuestId();
        auto const* site = ForTask(taskId);
        if (!site || !player->IsQuestRewarded(taskId))
            return;

        uint32 zone, area;
        player->GetZoneAndAreaId(zone, area);
        auto const areas = sDB2Manager.GetAreasForGroup(site->AreaGroup);
        if (zone != Zone || std::find(areas.begin(), areas.end(), area) == areas.end())
            return;

        auto const faction = Faction(*player);
        if (taskId == site->Chapter[faction])
        {
            // The chapter's native progress bar is the objective of this exact oil quest.
            if (player->GetQuestStatus(site->Oil[faction]) == QUEST_STATUS_INCOMPLETE)
                player->KilledMonsterCredit(OilCredit, ObjectGuid::Empty, site->TrackerSpell[faction]);
            return;
        }

        auto const* oil = FinishedOil(*player);
        if (!oil || oil == site)
            return;
        if (taskId == site->FirstBonus[faction])
            player->SetDailyQuestStatus(site->Bonus[faction]);

        uint32 const quest = PressingTheAttack[faction];
        auto progress = player->getQuestStatus(quest);
        if (!progress || progress->Status != QUEST_STATUS_INCOMPLETE || !player->IsActiveQuest(quest))
            return;

        uint32 const bit = 1u << (site - Assaults.data());
        if (progress->SavedScriptData & bit)
            return;

        int32 const count = player->GetQuestObjectiveData(quest, BonusCredit);
        progress->SavedScriptData |= bit;
        player->KilledMonsterCredit(BonusCredit);
        if (player->GetQuestObjectiveData(quest, BonusCredit) == count && player->getQuestStatus(quest) == progress)
            progress->SavedScriptData &= ~bit;
    }
};

struct go_tanaan_telemetry_beacon : GameObjectAI
{
    explicit go_tanaan_telemetry_beacon(GameObject* beacon) : GameObjectAI(beacon),
        Route(beacon->GetEntry() == SettingTheSignal.Object ? SettingTheSignal : InfrastructureImprovements) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        auto player = seer ? seer->ToPlayer() : nullptr;
        return PositionBit() && player && player->GetTeam() == Route.Faction &&
            player->GetQuestStatus(Route.Quest) == QUEST_STATUS_INCOMPLETE;
    }

    bool GossipUse(Player* player) override
    {
        uint32 const bit = PositionBit();
        if (!bit || !player || player->GetTeam() != Route.Faction || !player->IsAlive() || player->IsSpectator() ||
            player->HasPendingTeleport() || !go->isSpawned() || !player->canSeeOrDetect(go) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !go->IsWithinLOSInMap(player))
            return true;

        auto progress = player->getQuestStatus(Route.Quest);
        if (!progress || progress->Status != QUEST_STATUS_INCOMPLETE || (progress->SavedScriptData & bit))
            return true;

        // The native goober casts this spell for the placing animation. Site
        // receipts are stored separately in the accepted quest's progress.
        if (go->CastSpell(player, Route.Spell) != SPELL_CAST_OK)
            return true;

        uint32 const previous = progress->SavedScriptData;
        int32 const count = player->GetQuestObjectiveData(Route.Quest, Route.Object);
        progress->SavedScriptData |= bit;
        player->KillCreditGO(Route.Object, go->GetGUID());
        if (player->GetQuestObjectiveData(Route.Quest, Route.Object) == count && player->getQuestStatus(Route.Quest) == progress)
            progress->SavedScriptData = previous;

        return true;
    }

private:
    TelemetryRoute const& Route;

    uint32 PositionBit() const
    {
        uint64 const spawn = go->GetDBTableGUIDLow();
        if (go->GetMapId() != TanaanJungleMap || go->GetEntry() != Route.Object ||
            spawn < Route.FirstSpawn || spawn > Route.LastSpawn)
            return 0;
        return 1u << (spawn - Route.FirstSpawn);
    }
};
}

enum eSpells
{
    // kazzak
    SPELL_MARK_OF_KAZZAR        = 187667, // 10
    SPELL_FEL_BREATH            = 187664, // 23
    SPELL_SUPREME_DOOM          = 187466, // 52 + trigger 187471
    SPELL_SUPREME_DOOM_TRIGGER  = 187471,
    SPELL_TWISTED_REFLECTION    = 187702, // 33% 66%
};

// 94015
class boss_kazzak_legion : public CreatureScript
{
public:
    boss_kazzak_legion() : CreatureScript("boss_kazzak_legion") { }

    struct boss_kazzak_legionAI : public ScriptedAI
    {
        boss_kazzak_legionAI(Creature* creature) : ScriptedAI(creature), summons(me) {}

        EventMap events;
        SummonList summons;
        uint32 healthPct;

        void Reset()
        {
            events.Reset();
            summons.DespawnAll();
            healthPct = 66;
        }

        void EnterCombat(Unit* unit)
        {
            events.RescheduleEvent(EVENT_1, 10000);
            events.RescheduleEvent(EVENT_2, 23000);
            events.RescheduleEvent(EVENT_3, 52000);
        }

        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);
            DoZoneInCombat(summon, 150.0f);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType dmgType)
        {
            if (me->HealthBelowPct(healthPct))
            {
                healthPct -= 33;
                events.RescheduleEvent(EVENT_4, 10);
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
                        DoCast(SPELL_MARK_OF_KAZZAR);
                        events.RescheduleEvent(EVENT_1, 10000);
                        break;
                    case EVENT_2:
                        DoCast(SPELL_FEL_BREATH);
                        events.RescheduleEvent(EVENT_2, 23000);
                        break;
                    case EVENT_3:
                        DoCast(SPELL_SUPREME_DOOM);
                        events.RescheduleEvent(EVENT_3, 52000);
                        break;
                    case EVENT_4:
                        DoCast(SPELL_TWISTED_REFLECTION);
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_kazzak_legionAI(creature);
    }
};

// 94712
class npc_twisted_reflection : public CreatureScript
{
public:
    npc_twisted_reflection() : CreatureScript("npc_twisted_reflection") { }

    struct npc_twisted_reflectionAI : public ScriptedAI
    {
        npc_twisted_reflectionAI(Creature* creature) : ScriptedAI(creature)
        {
            moveComplete = true;
        }

        bool moveComplete;
        uint32 moveTimer;
		ObjectGuid targetMove;


        void EnterCombat(Unit* unit)
        {
        }

        void IsSummonedBy(Unit* targ)
        {
            if (Creature* owner = me->FindNearestCreature(94015, 100.0f, true))
            {
                owner->AI()->JustSummoned(me); // hack
                me->AddAura(187709, me);
                targetMove = owner->GetGUID();
                me->SetReactState(REACT_PASSIVE);
                me->GetMotionMaster()->MoveFollow(owner, 0, 0);
                moveTimer = 2000;
                moveComplete = false;
            }
            else
                me->DespawnOrUnsummon();
        }


        void UpdateAI(uint32 diff)
        {
            if (!moveComplete)
            {
                if (moveTimer <= diff)
                {
                    Unit* target = Unit::GetUnit(*me, targetMove);
                    if (!target)
                    {
                        me->DespawnOrUnsummon();
                        return;
                    }

                    if (me->GetDistance(target) < 1.0f)
                    {
                        moveComplete = true;
                        target->CastSpell(target, 187711);
                        me->DespawnOrUnsummon();
                    }
                    moveTimer = 1000;
                }
                else
                    moveTimer -= diff;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_twisted_reflectionAI(creature);
    }
};

// 187668
class spell_mark_of_kazzak_legion : public SpellScriptLoader
{
    public:
        spell_mark_of_kazzak_legion() : SpellScriptLoader("spell_mark_of_kazzak_legion") { }

        class spell_mark_of_kazzak_legion_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_mark_of_kazzak_legion_AuraScript);

            void OnProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
            {
                Unit* caster = GetCaster();
                if(!caster)
                    return;

                if (Player* _player = caster->ToPlayer())
                {
                    float damage = int32(eventInfo.GetDamageInfo()->GetDamage());

                    if (damage)
                        _player->CastCustomSpell(_player, 187671, &damage, NULL, NULL, false);
                }
            }

            void Register() override
            {
                OnEffectProc += AuraEffectProcFn(spell_mark_of_kazzak_legion_AuraScript::OnProc, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_mark_of_kazzak_legion_AuraScript();
        }
};

// 187471
class spell_mark_of_kazzak_legion_trigger : public SpellScriptLoader
{
    public:
        spell_mark_of_kazzak_legion_trigger() : SpellScriptLoader("spell_mark_of_kazzak_legion_trigger") { }

        class spell_mark_of_kazzak_legion_trigger_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_mark_of_kazzak_legion_trigger_AuraScript);

            void OnTick(AuraEffect const* aurEff)
            {
                PreventDefaultAction();

                if (Unit* target = GetTarget())
                {
                    if (target->GetHealthPct() < 50)
                        target->CastSpell(target, 187632);
                }
            }

            void Register() override
            {
                OnEffectPeriodic += AuraEffectPeriodicFn(spell_mark_of_kazzak_legion_trigger_AuraScript::OnTick, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_mark_of_kazzak_legion_trigger_AuraScript();
        }
};

// 187466
class spell_supreme_doom : public SpellScriptLoader
{
    public:
        spell_supreme_doom() : SpellScriptLoader("spell_supreme_doom") { }

        class spell_supreme_doom_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_supreme_doom_SpellScript);

            void FilterTargets(std::list<WorldObject*>& targets)
            {
                if (!targets.empty())
                {
                    if (targets.size() >= 4)
                        Trinity::Containers::RandomResizeList(targets, targets.size()/ 4);
                    else
                        Trinity::Containers::RandomResizeList(targets, 1);
                }
            }

            void HandleScriptEffect(SpellEffIndex effIndex)
            {
                if (Unit* caster = GetCaster())
                {
                    if (Unit* target = GetHitUnit())
                    {
                        float damage = target->GetHealth() - 1;
                        caster->CastCustomSpell(target, SPELL_SUPREME_DOOM_TRIGGER, &damage, NULL, NULL, false);
                    }
                }
            }

            void Register()
            {
                OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_supreme_doom_SpellScript::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
                OnEffectHitTarget += SpellEffectFn(spell_supreme_doom_SpellScript::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_supreme_doom_SpellScript();
        }
};

void AddSC_wod_tanaan_jungle()
{
    RegisterCreatureAI(npc_tanaan_signal_machine);
    RegisterCreatureAI(npc_tanaan_signal_flight);
    RegisterGameObjectAI(go_tanaan_telemetry_beacon);
    RegisterGameObjectAI(go_tanaan_planning_map);
    new tanaan_assault_daily();
    new boss_kazzak_legion();
    new npc_twisted_reflection();
    new spell_mark_of_kazzak_legion();
    new spell_mark_of_kazzak_legion_trigger();
    new spell_supreme_doom();
}
