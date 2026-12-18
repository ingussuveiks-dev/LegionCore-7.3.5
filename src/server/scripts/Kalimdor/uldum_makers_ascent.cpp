#include "DB2Stores.h"
#include "MakersAscent.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

namespace
{
using namespace MakersAscent;
constexpr uint64 StartSpawn = 165913, SummitSpawn = 202612183;
constexpr uint32 MapId = 1, Precipice = 5685, Fade = 93949;
constexpr uint32 CameraProperties = 3093, Lifetime = 40000;

Position const Trailhead{-8259.3f, -113.909f, 320.016f};
Position const FirstView{-8265.f, -107.f, 333.f, 2.98f};
Position const SummitArrival{-8693.f, 221.f, 332.938f, 5.65f};

bool HasActiveJourney(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        player.IsActiveQuest(QuestId) && !player.GetQuestRewardStatus(QuestId);
}

bool AtTrailhead(Player const& player)
{
    return player.GetAreaId() == Precipice && player.GetExactDist(&Trailhead) < 14.f && !player.HasPendingTeleport() &&
        !player.GetVehicle() && !player.isInCombat();
}

void StartCamera(Player& player)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(CameraProperties);
    if (!properties)
        return;
    auto camera = std::make_unique<TempSummon>(properties, &player, false);
    if (!camera->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), player.GetMap(), player.GetPhaseMask(),
        Camera, 0, player.GetTeam(), FirstView.GetPositionX(), FirstView.GetPositionY(),
        FirstView.GetPositionZ(), FirstView.GetOrientation()))
        return;

    player.BindQuestObject(QuestId, camera.get());
    if (!camera->HasQuestObjectScope())
        return;

    camera->SetHomePosition(FirstView);
    camera->SetPhaseId(player.GetPhases(), false);
    camera->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    camera->SetReactState(REACT_PASSIVE);
    camera->SetCanFly(true);
    camera->SetDisableGravity(true);
    camera->setActive(true);
    camera->InitStats(Lifetime);
    camera->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!player.GetMap()->AddToMap(static_cast<Creature*>(camera.get())))
        return;
    camera->InitSummon();
    if (camera->AI())
        camera->AI()->DoAction(1);
    camera.release();
}

class npc_uldum_makers_ascent_start : public CreatureScript
{
public:
    npc_uldum_makers_ascent_start() : CreatureScript("npc_uldum_makers_ascent_start") { }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() != QuestId || creature->GetDBTableGUIDLow() != StartSpawn ||
            !HasActiveJourney(*player) || !AtTrailhead(*player) || player->GetViewpoint() || !player->GetSummonList(Camera)->empty())
            return false;

        StartCamera(*player);
        return false;
    }
};

struct npc_uldum_makers_ascent_camera : ScriptedAI
{
    explicit npc_uldum_makers_ascent_camera(Creature* creature) : ScriptedAI(creature) { }

    void DoAction(int32) override
    {
        auto* player = Owner();
        if (!player || player->GetViewpoint() || !AtTrailhead(*player) || me->IsQuestObjectExpired() || !me->HasQuestObjectScope())
            return;

        player->SetViewpoint(me, true);
        Movement::PointsArray const ascent{
            {-8315.f, -89.f, 289.f}, {-8425.f, -15.f, 273.f}, {-8544.f, 75.f, 312.f},
            {-8622.f, 130.f, 349.f}, {-8678.f, 204.f, 388.f}, {-8693.f, 221.f, 355.f}};
        Movement::MoveSplineInit motion(*me);
        motion.MovebyPath(ascent);
        motion.SetFly();
        motion.SetSmooth();
        motion.SetVelocity(42.f);
        motion.Launch();
        _running = true;
    }

    void UpdateAI(uint32 diff) override
    {
        auto* player = Owner();
        if (!_running || !player || !HasActiveJourney(*player) || !AtTrailhead(*player) ||
            player->GetViewpoint() != me || me->IsQuestObjectExpired())
        {
            Stop(player);
            return;
        }
        if (!me->movespline->Finalized())
            return;
        if (!_fading)
        {
            if (me->GetExactDist2d(&SummitArrival) > 4.f)
            {
                Stop(player);
                return;
            }
            me->CastSpell(player, Fade, true);
            _fading = true;
        }
        if (_remaining > diff)
        {
            _remaining -= diff;
            return;
        }

        Stop(player);
        player->TeleportTo(MapId, SummitArrival.GetPositionX(), SummitArrival.GetPositionY(),
            SummitArrival.GetPositionZ(), SummitArrival.GetOrientation());
    }

private:
    Player* Owner() const
    {
        auto* summon = me->ToTempSummon();
        auto* owner = summon ? summon->GetSummoner() : nullptr;
        return owner ? owner->ToPlayer() : nullptr;
    }

    void Stop(Player* player)
    {
        if (player && player->GetViewpoint() == me)
            player->SetViewpoint(me, false);
        me->DespawnOrUnsummon();
    }

    uint32 _remaining = 1300;
    bool _running = false;
    bool _fading = false;
};

struct npc_uldum_makers_ascent_receiver : ScriptedAI
{
    explicit npc_uldum_makers_ascent_receiver(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetDBTableGUIDLow() != SummitSpawn)
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && (player->IsActiveQuest(QuestId) || player->GetQuestRewardStatus(QuestId));
    }
};
}

void AddSC_uldum_makers_ascent()
{
    new npc_uldum_makers_ascent_start();
    RegisterCreatureAI(npc_uldum_makers_ascent_camera);
    RegisterCreatureAI(npc_uldum_makers_ascent_receiver);
}
