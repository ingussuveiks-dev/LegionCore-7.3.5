#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 MapId = 870, QuestId = 30487, Launcher = 60094, Cart = 60001, FinishNpc = 60175;
constexpr uint32 BoardingCredit = 60094, ArrivalCredit = 60022;
constexpr uint32 Yak = 62105, Bentnail = 59697, Attacker = 60138, Yeti = 59694;
constexpr uint64 LauncherSpawn = 202612185, FinishSpawn = 202612186;
constexpr uint32 CartProperties = 3447, CompanionProperties = 3100;

Position const Trailhead{3046.f, 1252.f, 654.943f, 0.94f};
Position const Camp{3574.f, 1828.f, 877.852f, 0.94f};
std::array<G3D::Vector3, 37> const Trail{{
    {3062.f, 1276.f, 662.737f}, {3054.f, 1300.f, 666.748f}, {3062.f, 1324.f, 673.292f},
    {3054.f, 1348.f, 680.913f}, {3038.f, 1372.f, 685.090f}, {3022.f, 1396.f, 690.931f},
    {3022.f, 1420.f, 700.724f}, {3022.f, 1444.f, 710.110f}, {3030.f, 1468.f, 713.924f},
    {3054.f, 1492.f, 722.996f}, {3062.f, 1516.f, 734.132f}, {3078.f, 1524.f, 749.633f},
    {3086.f, 1548.f, 760.514f}, {3110.f, 1572.f, 773.097f}, {3134.f, 1596.f, 785.289f},
    {3158.f, 1620.f, 797.035f}, {3182.f, 1644.f, 803.972f}, {3206.f, 1652.f, 816.118f},
    {3230.f, 1660.f, 825.320f}, {3254.f, 1660.f, 830.625f}, {3278.f, 1660.f, 830.706f},
    {3302.f, 1660.f, 831.281f}, {3326.f, 1660.f, 833.219f}, {3350.f, 1668.f, 835.355f},
    {3374.f, 1668.f, 839.389f}, {3398.f, 1676.f, 840.172f}, {3422.f, 1676.f, 840.212f},
    {3446.f, 1684.f, 839.849f}, {3470.f, 1692.f, 837.993f}, {3494.f, 1716.f, 844.591f},
    {3518.f, 1716.f, 850.643f}, {3542.f, 1724.f, 857.344f}, {3566.f, 1748.f, 866.900f},
    {3574.f, 1772.f, 869.257f}, {3574.f, 1796.f, 871.531f}, {3574.f, 1820.f, 877.763f},
    {Camp.GetPositionX(), Camp.GetPositionY(), Camp.GetPositionZ()}}};

bool NeedsRide(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        player.IsActiveQuest(QuestId) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

Player* Owner(Creature& actor)
{
    auto* summon = actor.ToTempSummon();
    auto* owner = summon ? summon->GetSummoner() : nullptr;
    return owner ? owner->ToPlayer() : nullptr;
}

TempSummon* MakeActor(Player& player, uint32 entry, uint32 propertiesId, Position const& position, uint32 lifetime)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;

    auto summon = std::make_unique<TempSummon>(properties, &player, false);
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), player.GetMap(), player.GetPhaseMask(),
        entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    player.BindQuestObject(QuestId, summon.get());
    if (!summon->HasQuestObjectScope())
        return nullptr;

    summon->SetHomePosition(position);
    summon->SetPhaseId(player.GetPhases(), false);
    summon->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    summon->SetReactState(REACT_PASSIVE);
    summon->setActive(true);
    summon->InitStats(lifetime);
    summon->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!player.GetMap()->AddToMap(static_cast<Creature*>(summon.get())))
        return nullptr;

    summon->InitSummon();
    return summon.release();
}

struct npc_kun_lai_neverest_cart : ScriptedAI
{
    explicit npc_kun_lai_neverest_cart(Creature* creature) : ScriptedAI(creature) { }

    void Depart(Player& player)
    {
        _departed = true;
        player.KilledMonsterCredit(BoardingCredit);
        if (auto* yak = MakeActor(player, Yak, CompanionProperties, me->GetNearPosition(3.f, 0.f), 180000))
        {
            _yak = yak->GetGUID();
            yak->GetMotionMaster()->MoveFollow(me, 3.f, 0.f);
        }
        if (auto* guide = MakeActor(player, Bentnail, CompanionProperties, *me, 180000))
        {
            _guide = guide->GetGUID();
            guide->EnterVehicle(me, 2);
        }
        Movement::MoveSplineInit motion(*me);
        motion.MovebyPath(Movement::PointsArray(Trail.begin(), Trail.end()));
        motion.SetVelocity(10.3f);
        motion.Launch();
    }

    void UpdateLifecycle(uint32 diff) override
    {
        auto* player = Owner(*me);
        if (!player || !NeedsRide(*player) || !me->HasQuestObjectScope() || me->IsQuestObjectExpired())
        {
            Finish(player);
            return;
        }

        if (!_departed)
        {
            if (player->GetVehicleBase() == me && me->GetVehicleKit()->GetPassenger(0) == player)
                Depart(*player);
            else if (_boardTimeout <= diff)
                Finish(player);
            else
                _boardTimeout -= diff;
            return;
        }
        if (player->GetVehicleBase() != me || me->GetVehicleKit()->GetPassenger(0) != player)
        {
            Finish(player);
            return;
        }

        int32 const point = me->movespline->currentPathIdx();
        if (_wave < 3 && point >= WaveStops[_wave])
        {
            bool const reached = _wave == 2 ? SpawnThreat(*player, Yeti, 8.f, 0.f, _riders[4]) :
                SpawnThreat(*player, Attacker, 7.f, 1.3f, _riders[_wave * 2]) &&
                SpawnThreat(*player, Attacker, 7.f, -1.3f, _riders[_wave * 2 + 1]);
            if (!reached)
            {
                Finish(player);
                return;
            }
            ++_wave;
        }
        if (!me->movespline->Finalized())
            return;

        if (_wave == 3 && me->GetExactDist(&Camp) < 3.f && player->GetQuestObjectiveData(QuestId, BoardingCredit) == 1)
            player->KilledMonsterCredit(ArrivalCredit);
        Finish(player);
    }

private:
    bool SpawnThreat(Player& player, uint32 entry, float radius, float angle, ObjectGuid& guid)
    {
        auto position = me->GetNearPosition(radius, angle);
        me->UpdateGroundPositionZ(position.m_positionX, position.m_positionY, position.m_positionZ);
        if (auto* actor = MakeActor(player, entry, CompanionProperties, position, 23000))
        {
            guid = actor->GetGUID();
            actor->AI()->AttackStart(me);
            return true;
        }
        return false;
    }

    void Finish(Player* player)
    {
        if (_ending)
            return;
        _ending = true;
        if (player && player->GetVehicleBase() == me)
            player->ExitVehicle();
        for (auto const& guid : {_yak, _guide, _riders[0], _riders[1], _riders[2], _riders[3], _riders[4]})
            if (auto* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    static constexpr std::array<int32, 3> WaveStops{8, 15, 25};
    ObjectGuid _yak;
    ObjectGuid _guide;
    std::array<ObjectGuid, 5> _riders{};
    uint32 _boardTimeout = 5000;
    std::size_t _wave = 0;
    bool _departed = false;
    bool _ending = false;
};

class spell_kun_lai_neverest_start_cart : public SpellScript
{
    PrepareSpellScript(spell_kun_lai_neverest_start_cart);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !NeedsRide(*player) || player->GetVehicle() || player->IsMounted() || player->isInCombat() ||
            player->HasPendingTeleport() || player->GetExactDist(&Trailhead) > INTERACTION_DISTANCE || !player->GetSummonList(Cart)->empty())
            return SPELL_FAILED_BAD_TARGETS;
        auto* launcher = player->FindNearestCreature(Launcher, INTERACTION_DISTANCE, true);
        return launcher && launcher->GetDBTableGUIDLow() == LauncherSpawn && player->InSamePhase(launcher) && player->IsWithinLOSInMap(launcher) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void LaunchCart(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (Check() != SPELL_CAST_OK)
            return;
        auto* player = GetCaster()->ToPlayer();
        if (auto* cart = MakeActor(*player, Cart, CartProperties, Trailhead, 180000); cart && cart->GetVehicleKit())
            player->EnterVehicle(cart, 0, true);
    }

    void SuppressUnscopedEffects(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_kun_lai_neverest_start_cart::Check);
        OnEffectHit += SpellEffectFn(spell_kun_lai_neverest_start_cart::LaunchCart, EFFECT_0, SPELL_EFFECT_SUMMON);
        OnEffectHitTarget += SpellEffectFn(spell_kun_lai_neverest_start_cart::SuppressUnscopedEffects, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectHitTarget += SpellEffectFn(spell_kun_lai_neverest_start_cart::SuppressUnscopedEffects, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectHitTarget += SpellEffectFn(spell_kun_lai_neverest_start_cart::SuppressUnscopedEffects, EFFECT_3, SPELL_EFFECT_UPDATE_PLAYER_PHASE);
    }
};

struct npc_kun_lai_neverest_turnin : ScriptedAI
{
    explicit npc_kun_lai_neverest_turnin(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetEntry() != FinishNpc || me->GetDBTableGUIDLow() != FinishSpawn)
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE || player->GetQuestRewardStatus(QuestId));
    }
};
}

void AddSC_kun_lai_neverest_cart()
{
    RegisterCreatureAI(npc_kun_lai_neverest_cart);
    RegisterCreatureAI(npc_kun_lai_neverest_turnin);
    RegisterSpellScript(spell_kun_lai_neverest_start_cart);
}
