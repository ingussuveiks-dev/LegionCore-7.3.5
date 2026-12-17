#include "LeaderHozen.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"

namespace
{
using namespace LeaderHozen;

constexpr uint32 Tassle = 60212;
constexpr uint32 Yakshoe = 60213;
constexpr uint32 ExpositionController = 60216;
constexpr uint32 SceneChomp = 60217;
constexpr uint32 Spectator = 60598;
constexpr uint32 SpectatorSpawn = 212487;
constexpr uint32 ChompCredit = 116115;
constexpr uint32 YakIncense = 116093;
constexpr uint32 AttemptTime = 180000;

Position const TassleEntrance{2961.0f, 1964.5f, 643.4f, 6.05f};
Position const LurePosition{2969.0f, 1959.0f, 643.2f, 6.05f};
Position const LureExit{2976.0f, 1985.0f, 642.706f, 1.4f};
Position const BossPosition{2974.73f, 1949.0f, 642.867f, 1.45f};

TempSummon* CreateActor(Player& player, uint32 entry, uint32 spell, Position const& position)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(3054);
    if (!properties)
        return nullptr;

    Map* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    player.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(position);
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->setActive(true);
    if (entry != Boss)
    {
        actor->SetReactState(REACT_PASSIVE);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }
    actor->InitStats(AttemptTime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    auto* result = actor.release();
    result->InitSummon();
    return result;
}

void Speak(Creature& speaker, Player& player, uint8 group)
{
    sCreatureTextMgr->SendChat(&speaker, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
}

struct ArenaAttempt
{
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
    ObjectGuid Controller;
    ObjectGuid Yak;
    ObjectGuid Guide;
    ObjectGuid Yeti;
    ObjectGuid Opponent;
    uint32 Time = AttemptTime;
    bool Lured = false;
};

class ChompArenaAI : public ScriptedAI
{
public:
    explicit ChompArenaAI(Creature* actor) : ScriptedAI(actor) { }

    void MoveInLineOfSight(Unit* unit) override
    {
        auto* player = unit->ToPlayer();
        if (!player || !player->IsAlive() || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            !me->IsWithinDistInMap(player, 20.0f) || !me->IsWithinLOSInMap(player) || _attempts.count(player->GetGUID()))
            return;

        ArenaAttempt attempt;
        attempt.Receipt = player->GetQuestCancellationReceipt(QuestId);
        if (!attempt.Receipt || attempt.Receipt->load(std::memory_order_acquire))
            return;

        if (player->GetQuestObjectiveData(QuestId, Chomp))
        {
            if (!PublishOpponent(*player, attempt))
                return;
        }
        else if (!PrepareLure(*player, attempt))
        {
            ClearActors(attempt);
            return;
        }

        _attempts.emplace(player->GetGUID(), std::move(attempt));
        me->AddToHideList(player->GetGUID());
        player->UpdateVisibilityOf(me);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        for (auto itr = _attempts.begin(); itr != _attempts.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, itr->first);
            if (player && Advance(*player, itr->second, diff))
            {
                ++itr;
                continue;
            }

            ClearActors(itr->second);
            me->RemoveFromHideList(itr->first);
            if (player)
                player->UpdateVisibilityOf(me);
            if (auto* spectator = GetSpectator())
            {
                spectator->RemoveFromHideList(itr->first);
                if (player)
                    player->UpdateVisibilityOf(spectator);
            }
            itr = _attempts.erase(itr);
        }
    }

private:
    Creature* GetSpectator() const
    {
        return me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Spectator, SpectatorSpawn));
    }

    Creature* FindLive(ObjectGuid const& guid) const
    {
        auto* actor = me->GetMap()->GetCreature(guid);
        return actor && actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired() ? actor : nullptr;
    }

    void ClearActors(ArenaAttempt const& attempt) const
    {
        for (auto const& guid : {attempt.Controller, attempt.Guide, attempt.Yak, attempt.Yeti, attempt.Opponent})
            if (auto* actor = FindLive(guid))
                actor->DespawnOrUnsummon();
    }

    bool PrepareLure(Player& player, ArenaAttempt& attempt) const
    {
        if (auto* controller = CreateActor(player, ExpositionController, Exposition, BossPosition))
            attempt.Controller = controller->GetGUID();
        if (auto* yeti = CreateActor(player, SceneChomp, 116112, me->GetPosition()))
            attempt.Yeti = yeti->GetGUID();
        auto* yak = CreateActor(player, Tassle, 116101, TassleEntrance);
        auto* guide = CreateActor(player, Yakshoe, 116102, TassleEntrance);
        if (yak)
            attempt.Yak = yak->GetGUID();
        if (guide)
            attempt.Guide = guide->GetGUID();
        if (!attempt.Controller || !attempt.Yeti || !yak || !guide)
            return false;

        yak->SetWalk(true);
        yak->GetMotionMaster()->MovePoint(1, LurePosition, true);
        guide->GetMotionMaster()->MoveFollow(yak, 1.8f, 2.4f);
        Speak(*guide, player, 1);
        return true;
    }

    bool PublishOpponent(Player& player, ArenaAttempt& attempt) const
    {
        auto* boss = CreateActor(player, Boss, Exposition, BossPosition);
        if (!boss)
            return false;

        attempt.Opponent = boss->GetGUID();
        if (auto* spectator = GetSpectator())
        {
            spectator->AddToHideList(player.GetGUID());
            player.UpdateVisibilityOf(spectator);
        }
        Speak(*boss, player, 2);
        return true;
    }

    bool Advance(Player& player, ArenaAttempt& attempt, uint32 diff) const
    {
        if (attempt.Time <= diff || attempt.Receipt->load(std::memory_order_acquire) ||
            !player.IsAlive() || player.GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE ||
            !me->InSamePhase(&player) || !me->IsWithinDistInMap(&player, 85.0f))
            return false;
        attempt.Time -= diff;

        if (attempt.Opponent)
            return me->GetMap()->GetCreature(attempt.Opponent) != nullptr;

        auto* yak = FindLive(attempt.Yak);
        auto* yeti = FindLive(attempt.Yeti);
        auto* controller = FindLive(attempt.Controller);
        if (!yak || !yeti || !controller)
            return false;

        if (!attempt.Lured)
        {
            if (yak->GetExactDist2d(LurePosition) > 2.0f)
                return true;

            yak->CastSpell(yak, YakIncense, true);
            if (!yak->HasAura(YakIncense))
                return false;

            yak->SetWalk(false);
            yak->GetMotionMaster()->MovePoint(2, LureExit, true);
            yeti->GetMotionMaster()->MovePoint(1, LureExit, true);
            attempt.Lured = true;
            return true;
        }

        if (yeti->GetExactDist2d(me->GetPosition()) < 4.0f || yak->GetExactDist2d(LurePosition) < 4.0f)
            return true;

        // The original credit also dispatches the client event once the lure has moved off.
        if (!player.GetQuestObjectiveData(QuestId, Chomp))
            controller->CastSpell(&player, ChompCredit, true);
        if (!player.GetQuestObjectiveData(QuestId, Chomp) || !PublishOpponent(player, attempt))
            return false;

        for (auto const& guid : {attempt.Guide, attempt.Yak, attempt.Yeti, attempt.Controller})
            if (auto* actor = FindLive(guid))
                actor->DespawnOrUnsummon(3500);
        return true;
    }

    std::unordered_map<ObjectGuid, ArenaAttempt> _attempts;
};

class npc_dooker_dome_chomp : public CreatureScript
{
public:
    npc_dooker_dome_chomp() : CreatureScript("npc_dooker_dome_chomp") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (actor->GetMapId() == MapId && actor->GetDBTableGUIDLow() == ChompSpawn)
            return new ChompArenaAI(actor);
        return new ScriptedAI(actor);
    }
};
}

void AddSC_the_leader_hozen()
{
    new npc_dooker_dome_chomp();
}
