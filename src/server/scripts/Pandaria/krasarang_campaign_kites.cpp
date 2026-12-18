#include "DB2Stores.h"
#include "GossipDef.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <array>
#include <optional>

namespace
{
constexpr uint32 Pandaria = 870, TakTak = 68681, Fennie = 68741;
constexpr uint64 TakTakSpawn = 204114, FennieSpawn = 202363;
constexpr uint32 FlightSeat = 2311, FirstAction = 9320;
constexpr int32 EndFlight = 1;

struct Route
{
    uint32 Quest;
    uint32 Followup;
    uint32 Spell;
    uint32 Kite;
    uint32 Path;
    uint32 Nodes;
    uint32 Receiver;
    uint64 ReceiverSpawn;
    Team Faction;
    char const* Option;
};

constexpr std::array<Route, 6> Routes{{
    {32256, 32242, 135336, 68719, 3635, 16, 67840, 202612198, HORDE, "Take me to Garrosh at the Shrine of Two Moons."},
    {32190, 0, 135365, 68721, 3637, 19, 67581, 202612199, HORDE, "Take me to Mogujia."},
    {32351, 32352, 135367, 68723, 3639, 15, 68287, 202612200, HORDE, "Take me to Baine at the Shrine of Two Moons."},
    {32193, 0, 135390, 68743, 3648, 19, 67682, 202612201, ALLIANCE, "Take me to Mogujia."},
    {32315, 32316, 135391, 68744, 3649, 15, 67948, 202612202, ALLIANCE, "Take me to the Shrine of Seven Stars."},
    {32355, 32321, 135394, 68747, 3651, 35, 68004, 202612203, ALLIANCE, "Take me to the Tomb of Conquerors."},
}};

Route const* BySpell(uint32 spell)
{
    auto const found = std::find_if(Routes.begin(), Routes.end(), [spell](Route const& route) { return route.Spell == spell; });
    return found == Routes.end() ? nullptr : &*found;
}

Route const* ByKite(Creature const& kite)
{
    auto const* route = BySpell(kite.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL));
    return route && route->Kite == kite.GetEntry() ? route : nullptr;
}

bool NeedsArrival(Player const& player, Route const& route)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == Pandaria &&
        player.GetTeam() == route.Faction && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(route.Quest, route.Kite);
}

bool IsGuide(Creature const& guide, Route const& route)
{
    return guide.GetMapId() == Pandaria && (route.Faction == HORDE ?
        guide.GetEntry() == TakTak && guide.GetDBTableGUIDLow() == TakTakSpawn :
        guide.GetEntry() == Fennie && guide.GetDBTableGUIDLow() == FennieSpawn);
}

bool CanDepart(Player const& player, Creature const& guide, Route const& route)
{
    return NeedsArrival(player, route) && IsGuide(guide, route) && !player.isInCombat() && !player.GetVehicle() &&
        !player.IsMounted() && !player.IsFlying() && !player.HasPendingTeleport() && guide.IsAlive() &&
        player.IsWithinDistInMap(&guide, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&guide) && player.canSeeOrDetect(&guide);
}

Creature* FindGuide(Player& player, Route const& route)
{
    return player.FindNearestCreature(route.Faction == HORDE ? TakTak : Fennie, INTERACTION_DISTANCE, true);
}

bool PendingFlight(Player& player)
{
    for (auto const& route : Routes)
        for (auto const& guid : *player.GetSummonList(route.Kite))
            if (auto* kite = ObjectAccessor::GetCreature(player, guid); kite && kite->IsAlive() && !kite->IsDespawn() &&
                kite->HasQuestObjectScope() && !kite->IsQuestObjectExpired())
                return true;
    return false;
}
}

class npc_krasarang_campaign_kite_guide : public CreatureScript
{
public:
    npc_krasarang_campaign_kite_guide() : CreatureScript("npc_krasarang_campaign_kite_guide") { }

    CreatureAI* GetAI(Creature* creature) const override { return new SmartAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->GetMapId() != Pandaria || (creature->GetDBTableGUIDLow() != TakTakSpawn &&
            creature->GetDBTableGUIDLow() != FennieSpawn))
            return false;

        player->PrepareGossipMenu(creature, creature->GetCreatureTemplate()->GossipMenuId, true);
        for (uint32 index = 0; index < Routes.size(); ++index)
        {
            auto const& route = Routes[index];
            if (CanDepart(*player, *creature, route))
                player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, route.Option, GOSSIP_SENDER_MAIN, FirstAction + index);
        }
        player->SendPreparedGossip(creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action < FirstAction || action - FirstAction >= Routes.size())
            return false;
        auto const& route = Routes[action - FirstAction];
        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();
        if (CanDepart(*player, *creature, route) && !PendingFlight(*player))
            player->CastSpell(player, route.Spell, false);
        return true;
    }
};

struct npc_krasarang_campaign_kite : ScriptedAI
{
    explicit npc_krasarang_campaign_kite(Creature* kite) : ScriptedAI(kite) { }

    void Configure(Route const& route, Player& player)
    {
        _route = &route;
        _owner = player.GetGUID();
        _departure = player.GetPosition();
    }

    void DoAction(int32 action) override
    {
        if (action == EndFlight)
            Finish(Owner(), false, true);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_ending)
            return;
        auto* player = Owner();
        if (!_route || !player || !NeedsArrival(*player, *_route) || player->HasPendingTeleport() || me->IsQuestObjectExpired() || _remaining <= diff)
        {
            Finish(player, false);
            return;
        }
        _remaining -= diff;
        if (!me->GetVehicleKit() || me->GetVehicleKit()->GetPassenger(0) != player || player->GetVehicleBase() != me)
        {
            if (_spline)
                Finish(player, false);
            return;
        }
        if (!_spline)
        {
            if (!me->NeedChangeAI && !Launch(*player))
                Finish(player, false);
            return;
        }
        if (me->movespline->GetId() != *_spline)
            Finish(player, false);
        else if (me->movespline->Finalized())
            Finish(player, me->GetExactDist(&_landing) < 1.f);
    }

private:
    Player* Owner() const { return ObjectAccessor::GetPlayer(*me, _owner); }

    bool Launch(Player& player)
    {
        if (_route->Path >= sTaxiPathNodesByPath.size())
            return false;
        auto const& nodes = sTaxiPathNodesByPath[_route->Path];
        if (nodes.size() != _route->Nodes)
            return false;

        Movement::PointsArray points;
        for (auto const* node : nodes)
        {
            if (!node || node->ContinentID != Pandaria)
                return false;
            points.emplace_back(node->Loc.X, node->Loc.Y, node->Loc.Z);
        }
        auto const last = points.back();
        me->GetMap()->LoadGrid(last.x, last.y);
        float const ground = me->GetMap()->GetHeight(player.GetPhases(), last.x, last.y, last.z + .5f, true, 12.f, nullptr, &player);
        if (!std::isfinite(ground) || ground > last.z + .5f || last.z - ground > 10.f)
            return false;
        _landing.Relocate(last.x, last.y, ground + .08f, me->GetOrientation());
        points.emplace_back(last.x, last.y, _landing.GetPositionZ());

        player.SetClientControl(me, false);
        Movement::MoveSplineInit flight(*me);
        flight.MovebyPath(points);
        flight.SetSmooth();
        flight.SetUncompressed();
        flight.SetFly();
        flight.SetVelocity(32.f);
        auto const duration = flight.Launch();
        if (duration <= 0)
            return false;
        _spline = me->movespline->GetId();
        _remaining = duration + 5000;
        return true;
    }

    void Finish(Player* player, bool landed, bool loggingOut = false)
    {
        if (_ending)
            return;
        _ending = true;
        if (player)
        {
            bool const seated = player->GetVehicleBase() == me;
            if (seated)
                player->ExitVehicle(landed ? &_landing : &_departure);
            if (player->GetViewpoint() == me)
                player->SetClientControl(player, true);
            if ((seated || _spline) && player->IsAlive() && player->GetMap() == me->GetMap() &&
                !player->GetVehicle() && !player->HasPendingTeleport())
            {
                Position const& destination = landed ? _landing : _departure;
                player->SetFallInformation(0, destination.GetPositionZ());
                if (loggingOut)
                {
                    player->StopMoving();
                    player->UpdatePosition(destination, true);
                }
                else if (player->GetExactDist(destination) > .5f)
                    player->NearTeleportTo(destination);
                if (landed && NeedsArrival(*player, *_route))
                    player->KilledMonsterCredit(_route->Kite);
            }
        }
        me->DespawnOrUnsummon(200);
    }

    Route const* _route = nullptr;
    ObjectGuid _owner;
    Position _departure;
    Position _landing;
    uint32 _remaining = 5000;
    std::optional<uint32> _spline;
    bool _ending = false;
};

class spell_krasarang_campaign_kite : public SpellScript
{
    PrepareSpellScript(spell_krasarang_campaign_kite);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* route = BySpell(GetSpellInfo()->Id);
        auto const* guide = player && route ? FindGuide(*player, *route) : nullptr;
        return guide && CanDepart(*player, *guide, *route) && !PendingFlight(*player) ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void SummonKite(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (Check() != SPELL_CAST_OK)
            return;
        auto& player = *GetCaster()->ToPlayer();
        auto const& route = *BySpell(GetSpellInfo()->Id);
        auto const* effect = GetSpellInfo()->GetEffect(index);
        auto const* properties = effect ? sSummonPropertiesStore.LookupEntry(effect->MiscValueB) : nullptr;
        if (!properties || uint32(effect->MiscValue) != route.Kite || route.Path >= sTaxiPathNodesByPath.size())
            return;
        auto const& nodes = sTaxiPathNodesByPath[route.Path];
        if (nodes.size() != route.Nodes || !nodes.front() || nodes.front()->ContinentID != Pandaria)
            return;

        auto const* first = nodes.front();
        Position const departure{first->Loc.X, first->Loc.Y, first->Loc.Z, player.GetOrientation()};
        auto kite = std::make_unique<TempSummon>(properties, &player, false);
        if (!kite->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), player.GetMap(), player.GetPhaseMask(), route.Kite,
            FlightSeat, player.GetTeam(), departure.GetPositionX(), departure.GetPositionY(), departure.GetPositionZ(), departure.GetOrientation()))
            return;
        player.BindQuestObject(route.Quest, kite.get());
        if (!kite->HasQuestObjectScope() || !kite->GetVehicleKit())
            return;
        kite->SetHomePosition(departure);
        kite->SetPhaseId(player.GetPhases(), false);
        kite->AddPlayerInPersonnalVisibilityList(player.GetGUID());
        kite->SetReactState(REACT_PASSIVE);
        kite->SetCanFly(true);
        kite->SetDisableGravity(true);
        kite->setActive(true);
        kite->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, route.Spell);
        kite->InitStats(300000);
        kite->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        if (!player.GetMap()->AddToMap(static_cast<Creature*>(kite.get())))
            return;
        kite->InitSummon();
        auto* vehicle = kite.release();
        if (auto* ai = CAST_AI(npc_krasarang_campaign_kite, vehicle->AI()))
        {
            ai->Configure(route, player);
            player.EnterVehicle(vehicle, 0, true);
        }
        else
            vehicle->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krasarang_campaign_kite::Check);
        OnEffectHit += SpellEffectFn(spell_krasarang_campaign_kite::SummonKite, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

struct npc_krasarang_campaign_kite_receiver : ScriptedAI
{
    explicit npc_krasarang_campaign_kite_receiver(Creature* actor) : ScriptedAI(actor)
    {
        for (auto const& route : Routes)
            if (actor->GetEntry() == route.Receiver && actor->GetDBTableGUIDLow() == route.ReceiverSpawn && actor->GetMapId() == Pandaria)
                _route = &route;
    }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (!_route)
            return true;
        auto const* player = viewer->ToPlayer();
        return player && player->GetTeam() == _route->Faction && (player->IsActiveQuest(_route->Quest) ||
            (_route->Followup && player->GetQuestRewardStatus(_route->Quest) && !player->GetQuestRewardStatus(_route->Followup)));
    }

    void MoveInLineOfSight(Unit* visitor) override
    {
        auto* player = visitor->ToPlayer();
        if (_route && player && NeedsArrival(*player, *_route) && !player->GetVehicle() && !player->IsFlying() &&
            !player->HasPendingTeleport() && player->IsWithinDistInMap(me, INTERACTION_DISTANCE) && player->IsWithinLOSInMap(me))
            player->KilledMonsterCredit(_route->Kite);
    }

private:
    Route const* _route = nullptr;
};

class player_krasarang_campaign_kite_logout : public PlayerScript
{
public:
    player_krasarang_campaign_kite_logout() : PlayerScript("player_krasarang_campaign_kite_logout") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* kite = player->GetVehicleCreatureBase(); kite && ByKite(*kite) && kite->HasQuestObjectScope() && kite->CanTargetQuestObject(player))
            if (auto* ai = CAST_AI(npc_krasarang_campaign_kite, kite->GetDisabledAI() ? kite->GetDisabledAI() : kite->GetAI()))
                ai->DoAction(EndFlight);
    }
};

void AddSC_krasarang_campaign_kites()
{
    new npc_krasarang_campaign_kite_guide();
    RegisterCreatureAI(npc_krasarang_campaign_kite);
    RegisterCreatureAI(npc_krasarang_campaign_kite_receiver);
    RegisterSpellScript(spell_krasarang_campaign_kite);
    new player_krasarang_campaign_kite_logout();
}
