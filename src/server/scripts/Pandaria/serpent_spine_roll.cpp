#include "AchievementMgr.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Map.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SerpentSpineRoll.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
using namespace SerpentSpineRoll;
constexpr uint32 StartOption = GOSSIP_ACTION_INFO_DEF + QuestId;
constexpr uint32 RollTime = 180000, Countdown = 3000, RecordTime = 70000;
constexpr uint32 FinishLine = 210363, Ramp = 214348, Blocker = 214342;
constexpr int32 EndRoll = 1;

bool NeedsCourse(Player const& player)
{
    return player.IsAlive() && player.GetMapId() == MapId && !player.IsSpectator() &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

bool IsCourseVehicle(Unit const& creature)
{
    return creature.GetEntry() == Roller && creature.GetMapId() == MapId &&
        creature.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon;
}

Creature* RaceVehicle(Player& player)
{
    if (auto* seat = player.GetVehicle())
        if (auto* base = seat->GetBase()->ToTempSummon(); base && IsCourseVehicle(*base) &&
            base->GetSummonerGUID() == player.GetGUID() && seat->GetPassenger(0) == &player)
            return base;
    return nullptr;
}

bool IsKelari(Creature const& guide)
{
    return guide.GetEntry() == Kelari && guide.GetDBTableGUIDLow() == KelariSpawn && guide.GetMapId() == MapId;
}

bool InsideTrigger(Creature const& roller, uint32 id)
{
    auto const* trigger = sAreaTriggerStore.LookupEntry(id);
    if (!trigger || trigger->ContinentID != roller.GetMapId())
        return false;
    Position const center{trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z, trigger->BoxYaw};
    return roller.IsWithinBox(center, trigger->BoxLength / 2.0f, trigger->BoxWidth / 2.0f, trigger->BoxHeight / 2.0f);
}

void Blackout(Player& player, uint32 spell)
{
    // Both blackout spells have native screen effects. Their original transfer
    // triggers are missing in the client spell catalog used by this server.
    if (auto const* info = sSpellMgr->GetSpellInfo(spell))
        player.AddAura(info, 1 << EFFECT_0, &player);
}

class npc_serpent_spine_kelari : public CreatureScript
{
public:
    npc_serpent_spine_kelari() : CreatureScript("npc_serpent_spine_kelari") { }

    bool OnGossipHello(Player* player, Creature* guide) override
    {
        if (!IsKelari(*guide) || !NeedsCourse(*player) || player->GetVehicle() || player->GetTransport() || player->HasPendingTeleport())
            return false;
        player->PrepareGossipMenu(guide, guide->GetCreatureTemplate()->GossipMenuId, true);
        player->ADD_GOSSIP_ITEM_DB(StartMenu, 0, GOSSIP_SENDER_MAIN, StartOption);
        player->SendPreparedGossip(guide);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* guide, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != StartOption)
            return false;
        player->PlayerTalkClass->SendCloseGossip();
        if (!IsKelari(*guide) || !NeedsCourse(*player) || player->GetVehicle() || player->GetTransport() || player->HasPendingTeleport())
            return true;

        auto const* properties = sSummonPropertiesStore.LookupEntry(SummonProperties);
        if (!properties || !sVehicleStore.LookupEntry(VehicleKit))
            return true;
        player->Dismount();
        Blackout(*player, StartBlackout);
        auto* map = player->GetMap();
        auto const& launch = Checkpoints.front();
        map->LoadGrid(launch.GetPositionX(), launch.GetPositionY());
        if (auto* roller = map->SummonCreature(Roller, launch, properties, RollTime, player,
                guide->GetGUID(), Summon, VehicleKit, player->GetGUID()))
        {
            roller->SetReactState(REACT_PASSIVE);
            player->KilledMonsterCredit(Kelari, guide->GetGUID());
            player->NearTeleportTo(launch);
        }
        else
            player->RemoveAurasDueToSpell(StartBlackout);
        return true;
    }
};

struct npc_serpent_spine_roller : ScriptedAI
{
    explicit npc_serpent_spine_roller(Creature* actor) : ScriptedAI(actor) { }

    void IsSummonedBy(Unit* owner) override
    {
        if (auto* rider = owner->ToPlayer())
            _attempt = rider->GetQuestCancellationReceipt(QuestId);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_ended)
            return;
        _elapsed += diff;
        auto* player = Rider();
        if (!player || !NeedsCourse(*player) || !_attempt || _attempt->load(std::memory_order_acquire) ||
            _elapsed >= RollTime - 3000)
        {
            End(player);
            return;
        }
        if (RaceVehicle(*player) != me)
        {
            if (_boarded || _elapsed >= 7000)
                End(player);
            else if (!player->HasPendingTeleport() && !player->GetVehicle() && me->GetExactDist(player) < 10.0f &&
                _elapsed >= _nextBoardRequest)
            {
                _nextBoardRequest = _elapsed + 700;
                player->CastSpell(me, Board, true);
            }
            return;
        }
        if (!_boarded)
        {
            _boarded = true;
            _joinedAt = _elapsed;
            me->SetPhaseId(player->GetPhases(), true);
            PublishMarkers(*player);
            player->GetAchievementMgr()->StartTimedAchievement(CRITERIA_TIMED_TYPE_SPELL_CASTER2, Summon);
        }
        if (_elapsed < _joinedAt + Countdown)
            return;
        if (!_moving)
        {
            _moving = true;
            player->RemoveAurasDueToSpell(StartBlackout);
            me->SetControlled(false, UNIT_STATE_ROOT);
            me->SetSpeed(MOVE_RUN, 1.65f, true);
            me->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FORCE_MOVEMENT);
        }
        if (_jumping)
        {
            if (!me->movespline->Finalized())
                return;
            _jumping = false;
        }

        auto const& goal = Checkpoints[_next];
        if (me->GetExactDist2d(goal) <= 23.0f && std::abs(me->GetPositionZ() - goal.GetPositionZ()) <= 12.0f)
        {
            if (_next == LaunchPoint)
            {
                // Trigger 8343 spans the gap. Start the genuine movement from
                // its near edge and require arrival on the far-side deck.
                if (me->GetExactDist2d(goal) > 8.0f || !InsideTrigger(*me, Gap))
                    return;
                auto const& landing = Checkpoints[_next + 1];
                me->GetMotionMaster()->MoveJump(landing, 25.0f, 15.0f, Gap, true);
                _jumping = true;
            }
            if (_next == Checkpoints.size() - 1)
            {
                if (!InsideTrigger(*me, Finish))
                    return;
                End(player, true);
                return;
            }
            ++_next;
        }
        else if (me->GetPositionZ() + 30.0f < std::min(Checkpoints[_next - 1].GetPositionZ(), goal.GetPositionZ()) ||
            me->GetExactDist2d(goal) > 175.0f)
        {
            End(player);
            return;
        }
        CollectBoost();
    }

    void JustDied(Unit*) override { End(Rider()); }
    void DoAction(int32 action) override
    {
        if (action == EndRoll)
            End(Rider());
    }

private:
    Player* Rider() const
    {
        auto* summon = me->ToTempSummon();
        return summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
    }

    void PublishScenery(Player& player, uint32 entry, Position const& position)
    {
        auto object = std::make_unique<GameObject>();
        auto* map = me->GetMap();
        float const halfTurn = position.GetOrientation() * 0.5f;
        if (!object->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), entry, map,
                player.GetPhaseMask(), position, G3D::Quat(0, 0, std::sin(halfTurn), std::cos(halfTurn)), 255, GO_STATE_READY))
            return;
        object->SetPhaseId(player.GetPhases(), false);
        object->SetRespawnTime(0);
        player.BindQuestObject(QuestId, object.get());
        if (!object->EnableQuestScopedCollision() || !map->AddToMap(object.get()))
        {
            object->CleanupsBeforeDelete();
            return;
        }
        _objects.push_back(object->GetGUID());
        object.release();
    }

    void PublishMarkers(Player& player)
    {
        auto* map = me->GetMap();
        auto const* properties = sSummonPropertiesStore.LookupEntry(719);
        if (!properties)
            return;
        for (std::size_t i : {1, 2, 4, 5, 7, 9, 10, 12, 14, 16, 18, 19, 21, 22})
        {
            Position pos = Checkpoints[i];
            auto const& previous = Checkpoints[i - 1];
            float const radius = pos.GetAngle(&previous) + (i % 2 ? float(M_PI_2) : -float(M_PI_2));
            pos.m_positionX += 3.0f * std::cos(radius);
            pos.m_positionY += 3.0f * std::sin(radius);
            map->LoadGrid(pos.GetPositionX(), pos.GetPositionY());
            if (auto* rune = map->SummonCreature(BoostRune, pos, properties, RollTime, &player,
                    ObjectGuid::Empty, Boost, 0, player.GetGUID()))
                _runes.push_back(rune->GetGUID());
        }
        for (std::size_t i : {5, 6, 8, 11, 16, 17, 18, 20, 22})
        {
            Position pos = Checkpoints[i];
            auto const& previous = Checkpoints[i - 1];
            float const angle = pos.GetAngle(&previous) + (i % 2 ? -float(M_PI_2) : float(M_PI_2));
            pos.m_positionX += 6.0f * std::cos(angle);
            pos.m_positionY += 6.0f * std::sin(angle);
            map->LoadGrid(pos.GetPositionX(), pos.GetPositionY());
            if (auto* oil = map->SummonCreature(OilMarker, pos, properties, RollTime, &player,
                    ObjectGuid::Empty, OilPool, 0, player.GetGUID()))
            {
                oil->CastSpell(oil, OilPool, true);
                _oil.push_back(oil->GetGUID());
            }
        }
        PublishScenery(player, Ramp, Checkpoints[LaunchPoint]);
        PublishScenery(player, FinishLine, Checkpoints.back());
        for (std::size_t i : {2, 7, 15, 17, 21})
        {
            Position pos = Checkpoints[i];
            auto const& previous = Checkpoints[i - 1];
            float const angle = pos.GetAngle(&previous);
            pos.m_positionX += 9.0f * std::cos(angle + float(M_PI_2));
            pos.m_positionY += 9.0f * std::sin(angle + float(M_PI_2));
            pos.SetOrientation(angle);
            PublishScenery(player, Blocker, pos);
        }
    }

    void CollectBoost()
    {
        for (auto iter = _runes.begin(); iter != _runes.end(); ++iter)
            if (auto* rune = me->GetMap()->GetCreature(*iter); rune && rune->GetExactDist(me) <= 5.0f)
            {
                rune->DespawnOrUnsummon();
                _runes.erase(iter);
                me->CastSpell(me, Boost, true);
                break;
            }
    }

    void End(Player* player, bool completed = false)
    {
        if (_ended)
            return;
        _ended = true;
        me->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FORCE_MOVEMENT);
        for (auto const& guid : _runes)
            if (auto* rune = me->GetMap()->GetCreature(guid))
                rune->DespawnOrUnsummon();
        for (auto const& guid : _oil)
            if (auto* oil = me->GetMap()->GetCreature(guid))
                oil->DespawnOrUnsummon();
        for (auto const& guid : _objects)
            if (auto* object = me->GetMap()->GetGameObject(guid))
                object->Delete();
        if (player)
        {
            if (completed)
            {
                player->KilledMonsterCredit(FinishedCredit, ObjectGuid::Empty);
                if (_elapsed - _joinedAt <= RecordTime)
                    player->UpdateAchievementCriteria(CRITERIA_TYPE_CAST_SPELL, FinishAchievement);
                Blackout(*player, EndBlackout);
            }
            player->GetAchievementMgr()->RemoveTimedAchievement(CRITERIA_TIMED_TYPE_SPELL_CASTER2, Summon);
            player->RemoveAurasDueToSpell(StartBlackout);
            if (player->GetVehicleBase() == me)
                player->ExitVehicle(&Home);
            player->RemoveAurasDueToSpell(Board);
            if ((_boarded || player->GetExactDist2d(Home) > 50.0f) && player->IsAlive() && !player->HasPendingTeleport() &&
                player->GetMap() == me->GetMap())
            {
                player->SetFallInformation(0, Home.GetPositionZ());
                if (player->GetExactDist(Home) > 3.0f)
                    player->NearTeleportTo(Home);
            }
        }
        me->DespawnOrUnsummon();
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
    GuidVector _objects;
    GuidVector _runes;
    GuidVector _oil;
    std::size_t _next = 1;
    uint32 _elapsed = 0;
    uint32 _joinedAt = 0;
    uint32 _nextBoardRequest = 0;
    bool _boarded = false;
    bool _moving = false;
    bool _jumping = false;
    bool _ended = false;
};

class spell_serpent_spine_oil : public AuraScript
{
    PrepareAuraScript(spell_serpent_spine_oil);

    void SlowOwnerVehicle(AuraEffect const*)
    {
        auto* marker = GetTarget()->ToTempSummon();
        if (!marker || marker->GetMapId() != MapId || marker->GetEntry() != OilMarker ||
            marker->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != OilPool)
            return;
        PreventDefaultAction();
        auto* rider = ObjectAccessor::GetPlayer(*marker, marker->GetSummonerGUID());
        auto* roller = rider && NeedsCourse(*rider) ? RaceVehicle(*rider) : nullptr;
        if (roller && marker->GetExactDist(roller) < 4.5f)
            roller->AddAura(OilSlow, roller);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_serpent_spine_oil::SlowOwnerVehicle, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class player_serpent_spine_roll : public PlayerScript
{
public:
    player_serpent_spine_roll() : PlayerScript("player_serpent_spine_roll") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* vehicle = RaceVehicle(*player))
            if (auto* pilot = vehicle->GetDisabledAI() ? vehicle->GetDisabledAI() : vehicle->GetAI())
                pilot->DoAction(EndRoll);
    }
};
}

void AddSC_serpent_spine_roll()
{
    new npc_serpent_spine_kelari();
    RegisterCreatureAI(npc_serpent_spine_roller);
    RegisterAuraScript(spell_serpent_spine_oil);
    new player_serpent_spine_roll();
}
