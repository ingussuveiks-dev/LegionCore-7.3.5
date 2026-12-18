#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 MapId = 870, QuestId = 30592, Guide = 59556, Packer = 59527;
constexpr uint32 Blessing = 114516, ConfirmedArrival = 1;
constexpr uint64 GuideSpawn = 213848;
constexpr uint32 ConvoyLifetime = 260000;

Position const TrailStart{3034.96f, 1184.18f, 647.589f, 0.79f};
Position const Waystation{2788.24f, 1606.6f, 655.38f};

std::array<G3D::Vector3, 32> const Trail{{
    {3054.f, 1204.f, 651.883f}, {3054.f, 1228.f, 654.270f}, {3046.f, 1252.f, 654.943f},
    {3030.f, 1276.f, 649.751f}, {3006.f, 1300.f, 647.869f}, {2982.f, 1324.f, 643.034f},
    {2958.f, 1348.f, 647.067f}, {2934.f, 1372.f, 649.468f}, {2926.f, 1396.f, 647.854f},
    {2918.f, 1420.f, 645.595f}, {2910.f, 1444.f, 644.894f}, {2902.f, 1468.f, 646.058f},
    {2886.f, 1492.f, 645.401f}, {2886.f, 1516.f, 646.053f}, {2886.f, 1540.f, 647.881f},
    {2886.f, 1564.f, 645.402f}, {2862.f, 1588.f, 641.034f}, {2846.f, 1612.f, 641.122f},
    {2838.f, 1636.f, 643.551f}, {2822.f, 1660.f, 645.208f}, {2804.03f, 1682.63f, 643.905f},
    {2800.27f, 1681.26f, 643.005f}, {2796.51f, 1679.90f, 643.462f}, {2794.22f, 1672.23f, 642.052f},
    {2791.93f, 1664.56f, 641.756f}, {2789.65f, 1656.9f, 642.049f}, {2787.36f, 1649.23f, 641.632f},
    {2785.07f, 1641.57f, 641.969f}, {2782.78f, 1633.9f, 642.714f}, {2782.72f, 1626.22f, 641.05f},
    {2785.97f, 1614.67f, 645.677f}, {2788.24f, 1606.6f, 655.298f}}};

bool NeedsConvoy(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == MapId &&
        player.IsActiveQuest(QuestId) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

bool IsMovingGuide(Creature const& creature)
{
    auto const* summon = creature.ToTempSummon();
    return summon && summon->GetSummonerGUID() == ObjectGuid::Create<HighGuid::Creature>(MapId, Guide, GuideSpawn);
}

void FollowTrail(Creature& actor, G3D::Vector3 offset = {0.f, 0.f, 0.f})
{
    Movement::PointsArray path;
    path.reserve(Trail.size());
    for (auto const& point : Trail)
        path.push_back(point + offset);
    Movement::MoveSplineInit motion(actor);
    motion.MovebyPath(path);
    motion.SetVelocity(4.2f);
    motion.Launch();
}

struct npc_kun_lai_burlap_guide : ScriptedAI
{
    explicit npc_kun_lai_burlap_guide(Creature* creature) : ScriptedAI(creature) { }

    void DoAction(int32) override
    {
        if (!IsMovingGuide(*me) || _dispatched)
            return;
        _dispatched = true;
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        for (std::size_t slot = 0; slot < _packers.size(); ++slot)
        {
            float const spacing = float(slot + 1);
            G3D::Vector3 const offset{-2.4f * spacing, -1.3f * spacing, 0.f};
            Position const position = TrailStart.GetPositionWithOffset(Position(offset.x, offset.y, 0.f));
            if (auto* packer = me->SummonCreature(Packer, position, TEMPSUMMON_TIMED_DESPAWN, ConvoyLifetime))
            {
                packer->setActive(true);
                packer->SetReactState(REACT_PASSIVE);
                _packers[slot] = packer->GetGUID();
                FollowTrail(*packer, offset);
            }
        }
        FollowTrail(*me);
    }

    void MoveInLineOfSight(Unit* actor) override
    {
        if (me->GetDBTableGUIDLow() != GuideSpawn || _restart > 0)
            return;
        auto* player = actor->ToPlayer();
        if (!player || !NeedsConvoy(*player) || !me->IsWithinDistInMap(player, 55.f))
            return;
        if (auto* existing = ObjectAccessor::GetCreature(*me, _activeConvoy); existing && existing->IsAlive() && !existing->IsDespawn())
            return;
        if (auto* guide = me->SummonCreature(Guide, TrailStart, TEMPSUMMON_TIMED_DESPAWN, ConvoyLifetime))
        {
            _activeConvoy = guide->GetGUID();
            _restart = ConvoyLifetime;
            if (guide->AI())
                guide->AI()->DoAction(1);
        }
    }

    uint32 GetData(uint32 id) const override { return id == ConfirmedArrival && _arrived; }

    bool CanBeVisibleFor(WorldObject const*) const override
    {
        if (me->GetDBTableGUIDLow() == GuideSpawn)
            if (auto* convoy = ObjectAccessor::GetCreature(*me, _activeConvoy); convoy && !convoy->IsDespawn() && convoy->IsAlive())
                return !me->IsWithinDistInMap(convoy, 8.f);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->GetDBTableGUIDLow() == GuideSpawn)
        {
            if (auto* guide = ObjectAccessor::GetCreature(*me, _activeConvoy); _activeConvoy && (!guide || guide->IsDespawn() || !guide->IsAlive()))
            {
                _restart = 30000;
                _activeConvoy.Clear();
            }
            else if (_restart > diff)
                _restart -= diff;
            else
                _restart = 0;
            return;
        }
        if (!_dispatched || _ending)
            return;

        Creature* survivor = nullptr;
        for (auto const& guid : _packers)
            if (auto* packer = ObjectAccessor::GetCreature(*me, guid); packer && packer->IsAlive() && !packer->IsDespawn())
            {
                survivor = packer;
                break;
            }
        if (!survivor)
        {
            Finish();
            return;
        }
        static constexpr std::array<int32, 3> AmbushStops{5, 11, 16};
        if (_wave < AmbushStops.size() && me->movespline->currentPathIdx() >= AmbushStops[_wave])
        {
            SpawnAmbusher(59414, *survivor, 9.f, 1.5f);
            SpawnAmbusher(59416, *survivor, 9.f, -1.5f);
            ++_wave;
        }
        if (!me->movespline->Finalized() || me->GetExactDist(&Waystation) > 4.f)
            return;

        for (auto const& guid : _packers)
            if (auto* packer = ObjectAccessor::GetCreature(*me, guid); packer && packer->IsAlive() && !packer->IsDespawn() &&
                packer->GetExactDist(&Waystation) < 14.f)
            {
                _arrived = true;
                me->CastSpell(me, Blessing, true);
                Finish();
                break;
            }
    }

private:
    void SpawnAmbusher(uint32 entry, Creature& target, float radius, float angle)
    {
        auto position = me->GetNearPosition(radius, angle);
        me->UpdateGroundPositionZ(position.m_positionX, position.m_positionY, position.m_positionZ);
        if (auto* attacker = me->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, 28000))
        {
            _ambushers.push_back(attacker->GetGUID());
            attacker->AI()->AttackStart(&target);
        }
    }

    void Finish()
    {
        _ending = true;
        for (auto const& guid : _ambushers)
            if (auto* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
        for (auto const& guid : _packers)
            if (auto* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon(2500);
        me->DespawnOrUnsummon(2500);
    }

    std::array<ObjectGuid, 3> _packers{};
    std::vector<ObjectGuid> _ambushers;
    ObjectGuid _activeConvoy;
    uint32 _restart = 0;
    std::size_t _wave = 0;
    bool _dispatched = false;
    bool _arrived = false;
    bool _ending = false;
};

class spell_kun_lai_burlap_waystation_blessing : public SpellScript
{
    PrepareSpellScript(spell_kun_lai_burlap_waystation_blessing);

    void Filter(std::list<WorldObject*>& targets)
    {
        auto const* guide = GetCaster()->ToCreature();
        if (!guide || guide->GetEntry() != Guide || (guide->GetDBTableGUIDLow() != GuideSpawn && !IsMovingGuide(*guide)))
            return;
        if (!IsMovingGuide(*guide) || !guide->AI() || !guide->AI()->GetData(ConfirmedArrival))
        {
            targets.clear();
            return;
        }
        targets.remove_if([guide](WorldObject const* object)
        {
            auto const* player = object->ToPlayer();
            return !player || !NeedsConvoy(*player) || !guide->IsWithinDistInMap(player, 35.f);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kun_lai_burlap_waystation_blessing::Filter, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kun_lai_burlap_waystation_blessing::Filter, EFFECT_1, TARGET_UNIT_SRC_AREA_ALLY);
    }
};
}

void AddSC_kun_lai_burlap_waystation()
{
    RegisterCreatureAI(npc_kun_lai_burlap_guide);
    RegisterSpellScript(spell_kun_lai_burlap_waystation_blessing);
}
