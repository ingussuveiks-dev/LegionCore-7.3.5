#include "ConditionMgr.h"
#include "Conversation.h"
#include "DB2Stores.h"
#include "GridNotifiersImpl.h"
#include "PrimalFury.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "WorldSession.h"

namespace
{
using namespace PrimalFury;

constexpr uint32 ReportOption = 86639;
constexpr uint32 FinaleOption = 86744;
constexpr uint32 BlazingCoil = 162078;
constexpr uint32 AncientRune = 176229;
constexpr uint32 Aftershocks = 176237;
constexpr uint32 CallInitiate = 1;
constexpr uint32 ChallengeFinishTime = 92000;
constexpr uint32 EscortRetryTime = 100000;

// Road towards the gates. The final point is the original witness POI.
std::array<Position, 4> const FinaleRoad{{
    {4110.f, 1775.f, 121.58f}, {4088.8f, 1720.62f, 128.922f}, {4058.4f, 1709.5f, 130.641f}, WitnessPoint
}};

Player const* GetViewer(WorldObject const* viewer)
{
    Unit const* unit = viewer ? viewer->ToUnit() : nullptr;
    return unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
}

bool IsStorySpawn(Creature const& creature, uint32 entry, uint32 spawn)
{
    return creature.GetMapId() == MapId && creature.GetEntry() == entry && creature.GetDBTableGUIDLow() == spawn;
}

class condition_primal_fury_sanketsu : public ConditionScript
{
public:
    condition_primal_fury_sanketsu() : ConditionScript("condition_primal_fury_sanketsu") { }

    bool OnConditionCheck(Condition* condition, ConditionSourceInfo& source) override
    {
        auto* viewer = source.mConditionTargets[condition->ConditionTarget];
        auto* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && player->GetMapId() == MapId && condition->SourceEntry == int32(For(*player).SideQuest) && DefeatedAzuka(*player);
    }
};

struct npc_primal_fury_storyAI : ScriptedAI
{
    explicit npc_primal_fury_storyAI(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->HasQuestObjectScope())
            return true;
        auto const* player = GetViewer(viewer);
        if (!player || player->GetMapId() != MapId)
            return false;

        auto const& route = For(*player);
        if (IsStorySpawn(*me, route.Officer, route.OfficerSpawn))
            return BattleActive(*player);
        if (IsStorySpawn(*me, route.Guide, route.GuideSpawn))
            return CanStartFinale(*player) && !player->HasAura(route.SceneAura);
        return IsStorySpawn(*me, Sanketsu, SanketsuSpawn) && DefeatedAzuka(*player) && player->GetQuestStatus(route.SideQuest) == QUEST_STATUS_NONE;
    }

    void IsSummonedBy(Unit* summoner) override
    {
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || !me->HasQuestObjectScope() || me->GetEntry() != For(*player).Guide)
            return;

        _owner = player->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(false);
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->GetMotionMaster()->MovePoint(1, FinaleRoad[0]);
    }

    void MovementInform(uint32 motion, uint32 point) override
    {
        if (_owner.IsEmpty() || motion != POINT_MOTION_TYPE || _waypoint == FinaleRoad.size() || point != _waypoint + 1 ||
            me->GetExactDist(&FinaleRoad[_waypoint]) > 2.f)
            return;

        if (++_waypoint < FinaleRoad.size())
            me->GetMotionMaster()->MovePoint(_waypoint + 1, FinaleRoad[_waypoint]);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == WitnessReady && !_dialogue.IsEmpty() && _witnessTime >= ChallengeFinishTime;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_owner.IsEmpty())
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || me->IsQuestObjectExpired() || !CanStartFinale(*player))
        {
            if (player)
                CleanUp(*player);
            else
                me->DespawnOrUnsummon();
            return;
        }

        _elapsed += diff;
        auto const& route = For(*player);
        bool const atGates = _waypoint == FinaleRoad.size() && player->GetExactDist(&WitnessPoint) <= 24.f && player->IsWithinLOSInMap(me);
        if (player->GetExactDist(me) > 160.f || (_dialogue.IsEmpty() && _elapsed >= EscortRetryTime) ||
            (!_dialogue.IsEmpty() && (!atGates || !player->HasAura(route.SceneAura))))
        {
            CleanUp(*player);
            return;
        }

        if (!atGates)
            return;

        if (_dialogue.IsEmpty())
        {
            auto ownedDialogue = [this, &route](WorldObject const* object)
            {
                return object->GetTypeId() == TYPEID_CONVERSATION && object->GetEntry() == FinaleConversation(route) && object->IsInWorld() &&
                    static_cast<Conversation const*>(object)->GetCasterGUID() == me->GetGUID();
            };
            WorldObject* dialogue = nullptr;
            Trinity::WorldObjectSearcher<decltype(ownedDialogue)> searcher(me, dialogue, ownedDialogue);
            me->CastSpell(me, FinaleConversationSpell(route), true);
            me->VisitNearbyObject(12.f, searcher);
            if (!dialogue)
            {
                CleanUp(*player);
                return;
            }

            _dialogue = dialogue->GetGUID();
            player->CastSpell(player, route.SceneAura, true);
            if (!player->HasAura(route.SceneAura))
                CleanUp(*player);
            return;
        }

        _witnessTime += diff;

        if (GetData(WitnessReady))
        {
            player->CastSpell(player, WitnessSpell, true);
            if (player->GetQuestObjectiveData(route.Quest, Witness))
                CleanUp(*player);
        }
    }

private:
    void CleanUp(Player& player)
    {
        auto const& route = For(player);
        if (auto* dialogue = ObjectAccessor::GetConversation(*me, _dialogue))
            dialogue->Remove();
        player.RemoveAurasDueToSpell(route.SceneAura);
        player.RemoveAurasDueToSpell(route.SummonGuide);
        me->DespawnOrUnsummon();
    }

    ObjectGuid _owner;
    ObjectGuid _dialogue;
    std::size_t _waypoint = 0;
    uint32 _elapsed = 0;
    uint32 _witnessTime = 0;
};

class npc_primal_fury_story : public CreatureScript
{
public:
    npc_primal_fury_story() : CreatureScript("npc_primal_fury_story") { }

    CreatureAI* GetAI(Creature* creature) const override { return new npc_primal_fury_storyAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        uint32 const option = GetOption(*player, *creature);
        if (!option)
            return false;

        auto const* text = sBroadcastTextStore.LookupEntry(option);
        if (!text)
            return false;

        player->PrepareGossipMenu(creature, player->GetDefaultGossipMenuForSource(creature), true);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None,
            sDB2Manager.GetBroadcastTextValue(text, player->GetSession()->GetSessionDbcLocale(), player->getGender()), GOSSIP_SENDER_MAIN, option);
        player->SendPreparedGossip(creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 option) override
    {
        if (sender != GOSSIP_SENDER_MAIN || (option != ReportOption && option != FinaleOption))
            return false;

        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();
        if (GetOption(*player, *creature) != option)
            return true;

        auto const& route = For(*player);
        if (option == ReportOption)
            player->KilledMonsterCredit(route.Officer, creature->GetGUID());
        else if (auto const* scene = sSpellMgr->GetSpellScene(Scene); scene && scene->SceneScriptPackageID == ScenePackage)
            player->CastSpell(creature->GetPosition(), route.SummonGuide, true);
        return true;
    }

private:
    static uint32 GetOption(Player& player, Creature const& creature)
    {
        if (!BattleActive(player) || !player.IsAlive() || player.IsSpectator() || player.isInCombat() ||
            player.GetNPCIfCanInteractWith(creature.GetGUID(), UNIT_NPC_FLAG_GOSSIP) != &creature || !player.IsWithinLOSInMap(&creature))
            return 0;

        auto const& route = For(player);
        if (IsStorySpawn(creature, route.Officer, route.OfficerSpawn) && !player.GetQuestObjectiveData(route.Quest, route.Officer))
            return ReportOption;
        if (IsStorySpawn(creature, route.Guide, route.GuideSpawn) && CanStartFinale(player) &&
            !player.HasAura(route.SceneAura) && !FindEscort(player))
            return FinaleOption;
        return 0;
    }
};

struct npc_primal_fury_boss : ScriptedAI
{
    explicit npc_primal_fury_boss(Creature* creature) : ScriptedAI(creature), _summons(creature), _gorgorek(creature->GetEntry() == Gorgorek) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        if (_gorgorek && me->IsAlive())
            me->SetHealth(me->CountPctFromMaxHealth(25));
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        // Creature combat checks its own global visibility without a seer.
        if (!viewer)
            return true;
        if (auto const* creature = viewer->ToCreature(); creature && !_gorgorek && creature->GetEntry() == Initiate)
            if (auto const* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == me->GetGUID())
                return true;

        auto const* player = GetViewer(viewer);
        return player && (CanFight(*player, me->GetEntry()) || (!me->IsAlive() &&
            player->IsActiveQuest(For(*player).Quest) && player->GetQuestObjectiveData(For(*player).Quest, me->GetEntry())));
    }

    bool CanAIAttack(Unit const* attacker) const override
    {
        auto const* player = GetViewer(attacker);
        return player && player->IsAlive() && !player->IsSpectator() && player->GetMap() == me->GetMap() && CanFight(*player, me->GetEntry());
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!CanAIAttack(attacker))
            damage = 0;
    }

    void EnterCombat(Unit*) override
    {
        if (_gorgorek)
        {
            _events.ScheduleEvent(AncientRune, 6000);
            _events.ScheduleEvent(Aftershocks, 11000);
        }
        else
        {
            me->Talk(86303, CHAT_MSG_MONSTER_YELL, 45.f, nullptr);
            _events.ScheduleEvent(BlazingCoil, 4500);
            _events.ScheduleEvent(CallInitiate, 8000);
        }
    }

    void JustDied(Unit*) override
    {
        _summons.DespawnAll();
    }

    void JustSummoned(Creature* summon) override { _summons.Summon(summon); }
    void SummonedCreatureDespawn(Creature* summon) override { _summons.Despawn(summon); }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        if (!CanAIAttack(me->getVictim()))
        {
            EnterEvadeMode();
            return;
        }

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case AncientRune:
                DoCast(me, AncientRune);
                _events.ScheduleEvent(AncientRune, 12000);
                break;
            case Aftershocks:
                DoCast(me, Aftershocks);
                _events.ScheduleEvent(Aftershocks, 18000);
                break;
            case BlazingCoil:
                DoCast(me, BlazingCoil);
                _events.ScheduleEvent(BlazingCoil, 9500);
                break;
            case CallInitiate:
                if (!_summons.HasEntry(Initiate))
                {
                    Position const entry(4184.6f, 1666.4f, 150.979f, 1.65f);
                    if (Creature* initiate = me->SummonCreature(Initiate, entry, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 18000))
                    {
                        me->Talk(89243, CHAT_MSG_MONSTER_YELL, 45.f, nullptr);
                        initiate->Talk(89230, CHAT_MSG_MONSTER_YELL, 45.f, nullptr);
                    }
                }
                _events.ScheduleEvent(CallInitiate, 16000);
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    SummonList _summons;
    bool const _gorgorek;
};

struct npc_primal_fury_initiate : ScriptedAI
{
    explicit npc_primal_fury_initiate(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* source) override
    {
        Creature* boss = source ? source->ToCreature() : nullptr;
        if (!boss || !IsBoss(*boss, Azuka))
            return;

        _boss = boss->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(false);
        me->GetMotionMaster()->MoveFollow(boss, 1.5f, 0.f);
    }

    void UpdateAI(uint32) override
    {
        if (_boss.IsEmpty())
            return;
        Creature* boss = ObjectAccessor::GetCreature(*me, _boss);
        if (!boss || !boss->IsAlive() || !boss->isInCombat())
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!_sacrificing && me->IsWithinDistInMap(boss, 3.f) && me->IsWithinLOSInMap(boss))
        {
            _sacrificing = true;
            if (me->CastSpell(boss, Sacrifice, true) != SPELL_CAST_OK)
                _sacrificing = false;
        }
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (!_sacrificing || target->GetGUID() != _boss || spell->Id != Sacrifice)
            return;

        _boss.Clear();
    }

private:
    ObjectGuid _boss;
    bool _sacrificing = false;
};
}

void AddSC_garrison_primal_fury()
{
    new npc_primal_fury_story();
    new condition_primal_fury_sanketsu();
    RegisterCreatureAI(npc_primal_fury_boss);
    RegisterCreatureAI(npc_primal_fury_initiate);
}
