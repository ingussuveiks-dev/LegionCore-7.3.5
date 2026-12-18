#include "UnleashHell.h"
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "Map.h"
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
using namespace UnleashHell;
constexpr uint32 Rell = 55789;
constexpr uint64 StormwindRell = 369582;
constexpr uint64 PawdonRogers = 19616246;
constexpr uint32 SkyfireTransfer = 133422;
constexpr uint32 TravelMenu = 31732;
constexpr uint32 TravelAction = 317320;
constexpr uint32 Nodd = 54615;
constexpr uint32 Parked = 66297;
constexpr uint64 ParkedSpawn = 19616921;
constexpr uint32 Gyrocopter = 66295;
constexpr uint32 Turret = 66299;
constexpr uint32 Barrel = 66435;
constexpr uint32 LaunchSpell = 130323;
constexpr uint32 Rocket = 130396;
constexpr uint32 Impact = 130721;
constexpr int8 TurretMountSeat = 1;
constexpr int8 OperatorSeat = 0;
constexpr uint32 FlightLifetime = 12 * MINUTE * IN_MILLISECONDS;

Position const Runway{-653.568f, -1482.47f, 130.202f, 5.09636f};
Position const LiftOff{-653.568f, -1482.47f, 153.0f, 5.09636f};
Position const Pawdon{-459.513f, -1901.63f, 53.4028f};

struct TargetSite
{
    uint32 Entry;
    Position Point;
};

// Original 5.4.8 Garrosh'ar Point placements, checked against the Legion quest targets.
std::array<TargetSite, 34> const GroundTargets{{
    {Grunt, {-853.471f, -1666.9f, 5.02679f, 0.880736f}},
    {Grunt, {-765.805f, -1630.1f, 12.4995f, 5.27739f}},
    {Grunt, {-750.759f, -1662.48f, 8.86153f, 3.90334f}},
    {Shredder, {-617.927f, -1697.76f, 13.1778f, 5.92671f}},
    {Grunt, {-836.513f, -1751.51f, 9.15496f, 5.65203f}},
    {Grunt, {-792.242f, -1700.04f, 11.0949f, 0.0380077f}},
    {Grunt, {-862.459f, -1592.65f, 0.564273f, 3.62061f}},
    {Grunt, {-884.437f, -1651.09f, 5.97229f, 2.06158f}},
    {Shredder, {-547.749f, -1646.2f, 12.2289f, 0.709485f}},
    {Grunt, {-798.812f, -1475.04f, 2.99632f, 1.84071f}},
    {Shredder, {-564.436f, -1721.71f, 8.6993f, 0.864035f}},
    {Grunt, {-787.651f, -1478.18f, 9.22481f, 5.08834f}},
    {Shredder, {-573.081f, -1578.81f, 13.6213f, 1.37864f}},
    {Grunt, {-775.504f, -1765.0f, 10.8532f, 2.27482f}},
    {Grunt, {-772.393f, -1453.24f, 2.85f, 1.96559f}},
    {Shredder, {-595.764f, -1728.97f, 8.37397f, 5.4649f}},
    {Shredder, {-615.152f, -1593.42f, 13.078f, 3.97831f}},
    {Grunt, {-793.683f, -1644.25f, 3.77594f, 3.93594f}},
    {Grunt, {-742.243f, -1676.33f, 17.2624f, 2.90079f}},
    {Grunt, {-725.45f, -1600.77f, 26.1466f, 5.09873f}},
    {Grunt, {-699.112f, -1685.93f, 15.5931f, 4.4166f}},
    {Grunt, {-536.667f, -1732.32f, 5.96415f, 2.41069f}},
    {Grunt, {-555.284f, -1578.68f, 11.2858f, 3.74549f}},
    {Grunt, {-665.517f, -1526.82f, 2.13175f, 3.76729f}},
    {Grunt, {-650.912f, -1500.23f, 6.05765f, 2.65753f}},
    {Grunt, {-639.754f, -1629.03f, 15.6095f, 5.47572f}},
    {Grunt, {-650.18f, -1732.28f, 19.599f, 0.604274f}},
    {Grunt, {-645.641f, -1681.91f, 13.6694f, 0.788452f}},
    {Grunt, {-602.588f, -1519.66f, 0.785093f, 0.847184f}},
    {Grunt, {-722.37f, -1687.16f, 16.4952f, 1.53419f}},
    {Grunt, {-720.665f, -1744.37f, 28.1839f, 2.59683f}},
    {Grunt, {-676.292f, -1662.48f, 16.5258f, 3.90334f}},
    {Grunt, {-639.059f, -1536.78f, 4.35705f, 4.03747f}},
    {Grunt, {-685.601f, -1760.25f, 4.99058f, 3.59821f}}
}};

std::array<Position, 8> const GroundRoute{{
    {-630.f, -1540.f, 72.f}, {-560.f, -1640.f, 65.f}, {-570.f, -1748.f, 67.f}, {-712.f, -1775.f, 78.f},
    {-828.f, -1735.f, 68.f}, {-906.f, -1615.f, 56.f}, {-850.f, -1472.f, 58.f}, {-715.f, -1465.f, 67.f}
}};

enum class FlightStage : uint8
{
    Boarding,
    Departing,
    GroundAttack,
    FirstShip,
    SecondShip,
    Returning,
    Landing,
    Finished
};

struct ShipTarget
{
    uint32 Credit, Guidance, Confirmation;
    Position FirstBank, SecondBank;
};

std::array<ShipTarget, 2> const Ships{{
    {66400, 68010, 68011, {-975.f, -1632.f, 6.f}, {-981.f, -1607.f, 10.f}},
    {66401, 68010, 68013, {-934.f, -1445.f, 7.f}, {-940.f, -1421.f, 4.f}}
}};

bool CanTalk(Player& player, Creature const& actor)
{
    return player.IsAlive() && player.GetTeam() == ALLIANCE && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.GetVehicle() && !player.GetTransport() && !player.isInFlight() &&
        !player.isInCombat() && actor.IsAlive() && player.InSamePhase(&actor) &&
        player.IsWithinDistInMap(&actor, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&actor);
}

bool HasActive(Player const& player, uint32 quest)
{
    QuestStatus const state = player.GetQuestStatus(quest);
    return player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE &&
        (state == QUEST_STATUS_INCOMPLETE || state == QUEST_STATUS_COMPLETE);
}

void RecoverAtLanding(Player& player, bool beforeLogout = false)
{
    if (!player.IsAlive() || player.GetMapId() != MapId || player.GetVehicle() || player.HasPendingTeleport())
        return;
    Position const& landing = player.GetQuestRewardStatus(Mission) && !player.GetQuestRewardStatus(TouchingGround) ? Runway : Pawdon;
    if (beforeLogout)
    {
        // The disconnected client cannot acknowledge a teleport. Save the safe landing.
        player.GetTeleportDest().WorldRelocate(MapId, landing.GetPositionX(), landing.GetPositionY(),
            landing.GetPositionZ(), landing.GetOrientation());
        player.SetSemaphoreTeleportFar(true);
        player.SetSemaphoreTeleportNear(false);
    }
    else if (player.GetExactDist(landing) > 5.f)
        player.NearTeleportTo(landing);
}

bool CanTravel(Player& player, Creature const& actor)
{
    bool const stormwind = actor.GetEntry() == Rell && actor.GetMapId() == 0 && actor.GetDBTableGUIDLow() == StormwindRell;
    bool const pawdon = actor.GetEntry() == Rogers && actor.GetMapId() == MapId && actor.GetDBTableGUIDLow() == PawdonRogers;
    return (stormwind || pawdon) && CanTalk(player, actor) && (HasActive(player, Mission) || HasActive(player, QuestId) ||
        (player.GetQuestRewardStatus(Mission) && !player.GetQuestRewardStatus(QuestId)) ||
        (player.GetQuestRewardStatus(QuestId) && !player.GetQuestRewardStatus(TouchingGround)));
}

bool ShowTravel(Player& player, Creature& actor)
{
    if (!CanTravel(player, actor))
        return false;
    player.PrepareGossipMenu(&actor, actor.GetCreatureTemplate()->GossipMenuId, true);
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    menu.AddMenuItem(TravelMenu, 0, uint32(actor.GetDBTableGUIDLow()), TravelAction);
    player.SendPreparedGossip(&actor);
    return true;
}

void ChooseTravel(Player& player, Creature& actor, uint32 menuId, uint32 option)
{
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    auto* choice = menu.GetItem(option);
    if (!choice || menuId != menu.GetMenuId() || menuId != actor.GetCreatureTemplate()->GossipMenuId ||
        choice->Action != TravelAction || choice->Sender != actor.GetDBTableGUIDLow() || !CanTravel(player, actor))
        return;
    player.PlayerTalkClass->ClearMenus();
    player.PlayerTalkClass->SendCloseGossip();
    player.CastSpell(&player, SkyfireTransfer, true);
}

void Speak(Creature& actor, Player const& player, uint32 broadcast)
{
    CreatureTextEntry line{};
    line.BroadcastTextID = broadcast;
    sCreatureTextMgr->SendText(&actor, &line, player.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}

bool SameFlight(WorldObject const& first, WorldObject const& second)
{
    auto scope = first.GetQuestObjectScope().lock();
    return scope && scope == second.GetQuestObjectScope().lock() && !first.IsQuestObjectExpired() && !second.IsQuestObjectExpired();
}

TempSummon* PlaceActor(Player& owner, uint32 entry, uint32 propertiesId, Position const& position, Creature const* aircraft = nullptr);

struct npc_unleash_hell_aircraft final : ScriptedAI
{
    explicit npc_unleash_hell_aircraft(Creature* actor) : ScriptedAI(actor) { }

    bool Setup(Creature& gun)
    {
        if (!SameFlight(*me, gun) || !me->GetVehicleKit() || !gun.GetVehicleKit() || !me->GetVehicleKit()->HasEmptySeat(TurretMountSeat))
            return false;
        _turret = gun.GetGUID();
        gun.EnterVehicle(me, TurretMountSeat);
        return true;
    }

    Player* Operator() const
    {
        auto* gun = me->GetMap()->GetCreature(_turret);
        Unit* unit = gun && gun->GetVehicleBase() == me && gun->GetVehicleKit() ? gun->GetVehicleKit()->GetPassenger(OperatorSeat) : nullptr;
        auto* player = unit ? unit->ToPlayer() : nullptr;
        auto* summon = me->ToTempSummon();
        return player && summon && player->GetGUID() == summon->GetSummonerGUID() && SameFlight(*me, *gun) ? player : nullptr;
    }

    bool CanShoot(Creature const& gun) const
    {
        auto* player = Operator();
        return player && player->IsAlive() && !player->HasPendingTeleport() && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            gun.GetGUID() == _turret && (_stage == FlightStage::GroundAttack || _stage == FlightStage::FirstShip || _stage == FlightStage::SecondShip);
    }

    bool EligibleTarget(Creature const& target) const
    {
        if (!target.IsAlive() || target.GetCreatorGUID() != me->GetGUID() || !SameFlight(*me, target))
            return false;
        if (_stage == FlightStage::GroundAttack)
            return target.GetEntry() == Grunt || target.GetEntry() == Shredder;
        return target.GetEntry() == Barrel && std::find(_barrels.begin(), _barrels.end(), target.GetGUID()) != _barrels.end();
    }

    void BarrelDestroyed(Creature const& barrel)
    {
        if (!SameFlight(*me, barrel) || barrel.GetCreatorGUID() != me->GetGUID())
            return;
        auto found = std::find(_barrels.begin(), _barrels.end(), barrel.GetGUID());
        if (found != _barrels.end())
            _barrelsDestroyed[found - _barrels.begin()] = true;
    }

    void ReceiveShipCredit(size_t index, Creature const& source)
    {
        auto* player = Operator();
        FlightStage const required = index == 0 ? FlightStage::FirstShip : FlightStage::SecondShip;
        if (_stage == required && player && player->IsAlive() && !player->HasPendingTeleport() &&
            player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(QuestId, Ships[index].Credit) &&
            me->InSamePhase(&source) && me->GetExactDist2d(&source) <= 80.f)
            player->KilledMonsterCredit(Ships[index].Credit);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == FlightStage::Finished)
            return;
        auto* player = Operator();
        if (!player || !player->IsAlive() || !HasActive(*player, QuestId) || player->HasPendingTeleport())
        {
            if (_stage == FlightStage::Boarding && _boardTime > diff)
            {
                _boardTime -= diff;
                return;
            }
            Finish(player);
            return;
        }

        if (_stage == FlightStage::GroundAttack)
            RefreshGround(*player, diff);
        if (!me->movespline->Finalized())
            return;

        switch (_stage)
        {
            case FlightStage::Boarding:
                _stage = FlightStage::Departing;
                Speak(*me, *player, 68008);
                FlyTo(LiftOff);
                return;
            case FlightStage::Departing:
                if (player->GetQuestObjectiveData(QuestId, Grunt) >= 60 && player->GetQuestObjectiveData(QuestId, Shredder) >= 8)
                    ApproachShip(*player, player->GetQuestObjectiveData(QuestId, Ships[0].Credit) ? 1 : 0);
                else
                {
                    _stage = FlightStage::GroundAttack;
                    FlyTo(GroundRoute[0]);
                }
                return;
            case FlightStage::GroundAttack:
                if (player->GetQuestObjectiveData(QuestId, Grunt) >= 60 && player->GetQuestObjectiveData(QuestId, Shredder) >= 8)
                    ApproachShip(*player, player->GetQuestObjectiveData(QuestId, Ships[0].Credit) ? 1 : 0);
                else
                    Patrol(GroundRoute);
                return;
            case FlightStage::FirstShip:
            case FlightStage::SecondShip:
                FlyOverShip(*player);
                return;
            case FlightStage::Returning:
                _stage = FlightStage::Landing;
                FlyTo(Runway);
                return;
            case FlightStage::Landing:
                Finish(player);
                return;
            case FlightStage::Finished:
                return;
        }
    }

private:
    void FlyTo(Position const& point)
    {
        Movement::MoveSplineInit flight(*me);
        flight.MoveTo(point, false);
        flight.SetFly();
        flight.SetSmooth();
        flight.SetUncompressed();
        flight.SetVelocity(14.f);
        flight.Launch();
    }

    template<size_t Size> void Patrol(std::array<Position, Size> const& route)
    {
        _point = (_point + 1) % route.size();
        FlyTo(route[_point]);
    }

    void RefreshGround(Player& player, uint32 diff)
    {
        if (_replenish > diff)
        {
            _replenish -= diff;
            return;
        }
        _replenish = 45000;
        for (size_t index = 0; index < GroundTargets.size(); ++index)
        {
            if (auto* actor = me->GetMap()->GetCreature(_ground[index]); actor && actor->IsAlive() && !actor->IsQuestObjectExpired())
                continue;
            auto const& site = GroundTargets[index];
            if (auto* actor = PlaceActor(player, site.Entry, 64, site.Point, me))
                _ground[index] = actor->GetGUID();
        }
    }

    void ApproachShip(Player& player, size_t index)
    {
        if (player.GetQuestObjectiveData(QuestId, Ships[index].Credit))
        {
            Return(player);
            return;
        }
        for (auto guid : _ground)
            if (auto* actor = me->GetMap()->GetCreature(guid); actor && SameFlight(*me, *actor))
                actor->DespawnOrUnsummon();
        _stage = index == 0 ? FlightStage::FirstShip : FlightStage::SecondShip;
        _point = 0;
        _barrels = {};
        _barrelsDestroyed = {};
        auto const& ship = Ships[index];
        size_t slot = 0;
        for (auto const& bank : {ship.FirstBank, ship.SecondBank})
        {
            for (float offset : {-2.0f, 0.0f, 2.0f})
            {
                auto point = bank.GetPositionWithOffset({offset, 0.f, 0.f});
                if (auto* actor = PlaceActor(player, Barrel, 64, point, me))
                    _barrels[slot++] = actor->GetGUID();
                else
                {
                    Finish(&player);
                    return;
                }
            }
        }
        Speak(*me, player, ship.Guidance);
        FlyTo(ship.FirstBank.GetPositionWithOffset({-32.f, -15.f, 37.f}));
    }

    void FlyOverShip(Player& player)
    {
        size_t const index = _stage == FlightStage::FirstShip ? 0 : 1;
        auto const& ship = Ships[index];
        if (std::all_of(_barrelsDestroyed.begin(), _barrelsDestroyed.end(), [](bool destroyed) { return destroyed; }))
        {
            ReceiveShipCredit(index, *me);
            std::list<Creature*> aircraft;
            me->GetCreatureListWithEntryInGrid(aircraft, Gyrocopter, 100.f);
            for (auto* other : aircraft)
                if (other != me)
                    if (auto* flight = dynamic_cast<npc_unleash_hell_aircraft*>(other->AI()))
                        flight->ReceiveShipCredit(index, *me);
            Speak(*me, player, ship.Confirmation);
        }
        if (player.GetQuestObjectiveData(QuestId, ship.Credit))
        {
            for (auto guid : _barrels)
                if (auto* barrel = me->GetMap()->GetCreature(guid); barrel && SameFlight(*me, *barrel))
                    barrel->DespawnOrUnsummon();
            if (index == 0)
                ApproachShip(player, 1);
            else
                Return(player);
            return;
        }
        std::array<Position, 4> const orbit{{ship.FirstBank.GetPositionWithOffset({-32.f, -15.f, 37.f}),
            ship.SecondBank.GetPositionWithOffset({-32.f, 15.f, 36.f}), ship.SecondBank.GetPositionWithOffset({32.f, 15.f, 35.f}),
            ship.FirstBank.GetPositionWithOffset({32.f, -15.f, 37.f})}};
        Patrol(orbit);
    }

    void Return(Player& player)
    {
        _stage = FlightStage::Returning;
        Speak(*me, player, 68015);
        FlyTo(LiftOff);
    }

    void Finish(Player* player)
    {
        bool const landed = _stage == FlightStage::Landing;
        _stage = FlightStage::Finished;
        if (player)
        {
            player->ExitVehicle();
            if (!landed)
                RecoverAtLanding(*player);
        }
        auto* summon = me->ToTempSummon();
        auto* owner = summon && summon->GetSummoner() ? summon->GetSummoner()->ToPlayer() : nullptr;
        if (owner && !me->IsQuestObjectExpired())
            owner->CancelQuestObjects(QuestId);
        me->DespawnOrUnsummon(200);
    }

    ObjectGuid _turret;
    std::array<ObjectGuid, GroundTargets.size()> _ground{};
    std::array<ObjectGuid, 6> _barrels{};
    std::array<bool, 6> _barrelsDestroyed{};
    FlightStage _stage = FlightStage::Boarding;
    size_t _point = 0;
    uint32 _boardTime = 6000;
    uint32 _replenish = 0;
};

npc_unleash_hell_aircraft* FlightOf(Creature* gun)
{
    auto* aircraft = gun && gun->GetEntry() == Turret ? gun->GetVehicleCreatureBase() : nullptr;
    return aircraft && aircraft->GetEntry() == Gyrocopter && SameFlight(*aircraft, *gun) ?
        dynamic_cast<npc_unleash_hell_aircraft*>(aircraft->AI()) : nullptr;
}

bool OwnTurret(Player const& player, Creature const* gun)
{
    auto* summon = gun ? gun->ToTempSummon() : nullptr;
    return summon && gun->GetEntry() == Turret && gun->GetMapId() == MapId && gun->HasQuestObjectScope() &&
        summon->GetSummonerGUID() == player.GetGUID();
}

struct npc_unleash_hell_turret final : ScriptedAI
{
    explicit npc_unleash_hell_turret(Creature* actor) : ScriptedAI(actor) { }

    void OnCharmed(bool) override { }

    void PassengerBoarded(Unit* unit, int8 seat, bool apply) override
    {
        auto* player = unit->ToPlayer();
        if (!player || seat != OperatorSeat || !OwnTurret(*player, me) || apply)
            return;
        player->AddDelayedEvent(200, [player]
        {
            if (player->IsInWorld())
                RecoverAtLanding(*player);
        });
    }
};

class player_unleash_hell final : public PlayerScript
{
public:
    player_unleash_hell() : PlayerScript("player_unleash_hell") { }

    void OnBeforeLogout(Player* player) override
    {
        if (OwnTurret(*player, player->GetVehicleCreatureBase()))
        {
            player->ExitVehicle();
            RecoverAtLanding(*player, true);
            player->CancelQuestObjects(QuestId);
        }
    }
};

struct npc_unleash_hell_target final : ScriptedAI
{
    explicit npc_unleash_hell_target(Creature* actor) : ScriptedAI(actor) { }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (!me->HasQuestObjectScope())
            return;
        auto* gun = attacker ? attacker->ToCreature() : nullptr;
        auto* flight = FlightOf(gun);
        if (!flight || !flight->CanShoot(*gun) || !flight->EligibleTarget(*me))
            damage = 0;
    }

    void JustDied(Unit* killer) override
    {
        if (me->GetEntry() != Barrel)
            return;
        auto* gun = killer ? killer->ToCreature() : nullptr;
        if (auto* flight = FlightOf(gun); flight && flight->CanShoot(*gun))
        {
            gun->CastSpell(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 130813, true);
            flight->BarrelDestroyed(*me);
        }
    }
};

TempSummon* PlaceActor(Player& owner, uint32 entry, uint32 propertiesId, Position const& position, Creature const* aircraft)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;
    auto* map = owner.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    int32 const vehicleId = entry == Gyrocopter ? 2458 : entry == Turret ? 2459 : 0;
    auto actor = std::make_unique<TempSummon>(properties, &owner, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(), entry, vehicleId,
            owner.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;
    owner.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetPhaseId(owner.GetPhases(), false);
    actor->SetCreatorGUID(aircraft ? aircraft->GetGUID() : owner.GetGUID());
    actor->SetHomePosition(position);
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(true);
    bool const ride = entry == Gyrocopter || entry == Turret;
    if (ride)
    {
        actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, entry == Gyrocopter ? LaunchSpell : 130446);
        auto* vehicle = actor->GetVehicleKit();
        if (!vehicle)
            return nullptr;
        vehicle->SetPassengersSpawnedByAI(true);
        if (entry == Turret)
            actor->m_templateSpells[0] = Rocket;
        actor->SetCanFly(true);
        actor->SetDisableGravity(true);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }
    else
    {
        actor->setFaction(14);
        actor->SetMaxHealth(entry == Shredder ? 200 : 100);
        actor->SetFullHealth();
    }
    actor->InitStats(FlightLifetime);
    actor->SetTempSummonType(ride ? TEMPSUMMON_TIMED_DESPAWN : TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    if (entry == Gyrocopter)
        actor->AIM_Initialize(new npc_unleash_hell_aircraft(actor.get()));
    else if (entry == Turret)
        actor->AIM_Initialize(new npc_unleash_hell_turret(actor.get()));
    else
        actor->AIM_Initialize(new npc_unleash_hell_target(actor.get()));
    actor->InitSummon();
    return actor.release();
}

struct npc_unleash_hell_parked final : ScriptedAI
{
    explicit npc_unleash_hell_parked(Creature* actor) : ScriptedAI(actor) { }

    void OnSpellClick(Unit* clicker) override
    {
        auto* player = clicker ? clicker->ToPlayer() : nullptr;
        if (!player || me->GetMapId() != MapId || me->GetDBTableGUIDLow() != ParkedSpawn || !CanTalk(*player, *me) ||
            player->IsFalling() || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || !HasActive(*player, QuestId))
            return;
        for (auto guid : *player->GetSummonList(Gyrocopter))
            if (auto* other = me->GetMap()->GetCreature(guid); other && !other->IsQuestObjectExpired() && !other->IsDespawn())
                return;

        player->CancelQuestObjects(QuestId);
        auto* aircraft = PlaceActor(*player, Gyrocopter, 2976, Runway);
        auto* gun = aircraft ? PlaceActor(*player, Turret, 3231, Runway, aircraft) : nullptr;
        auto* flight = aircraft ? dynamic_cast<npc_unleash_hell_aircraft*>(aircraft->AI()) : nullptr;
        if (!gun || !flight || !flight->Setup(*gun))
        {
            player->CancelQuestObjects(QuestId);
            return;
        }
        auto const receipt = player->GetQuestCancellationReceipt(QuestId);
        auto const guid = gun->GetGUID();
        player->AddDelayedEvent(500, [player, receipt, guid]
        {
            if (!player->IsInWorld() || !player->IsAlive() || player->GetVehicle() || player->HasPendingTeleport() ||
                !receipt || receipt != player->GetQuestCancellationReceipt(QuestId))
                return;
            auto* gun = player->GetMap()->GetCreature(guid);
            if (FlightOf(gun) && gun->IsWithinDistInMap(player, 12.f))
                player->EnterVehicle(gun, OperatorSeat);
        });
    }
};

class spell_unleash_hell_rocket final : public SpellScript
{
    PrepareSpellScript(spell_unleash_hell_rocket);

    SpellCastResult CheckRocket()
    {
        auto* gun = GetCaster()->ToCreature();
        if (!gun || gun->GetEntry() != Turret || gun->GetMapId() != MapId || !gun->HasQuestObjectScope())
            return SPELL_CAST_OK;
        auto* flight = FlightOf(gun);
        auto const* dest = GetExplTargetDest();
        return flight && flight->CanShoot(*gun) && dest && gun->GetExactDist(dest) <= 200.f ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_unleash_hell_rocket::CheckRocket); }
};

class spell_unleash_hell_impact final : public SpellScript
{
    PrepareSpellScript(spell_unleash_hell_impact);

    bool IsQuestTurret() const
    {
        auto* caster = GetCaster();
        return caster->GetEntry() == Turret && caster->GetMapId() == MapId && caster->HasQuestObjectScope();
    }

    void SelectTargets(std::list<WorldObject*>& targets)
    {
        if (!IsQuestTurret())
            return;
        auto* gun = GetCaster()->ToCreature();
        auto* flight = FlightOf(gun);
        if (!flight || !flight->CanShoot(*gun))
        {
            targets.clear();
            return;
        }
        targets.remove_if([flight](WorldObject const* object)
        {
            auto* target = object ? object->ToCreature() : nullptr;
            return !target || !flight->EligibleTarget(*target);
        });
    }

    void Damage(SpellEffIndex)
    {
        if (IsQuestTurret() && GetHitCreature())
            SetHitDamage(std::max<int32>(GetHitDamage(), 120));
    }

    void SkipUnboundCredit(SpellEffIndex effect)
    {
        if (IsQuestTurret())
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_unleash_hell_impact::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_unleash_hell_impact::Damage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        for (auto effect : {EFFECT_1, EFFECT_2, EFFECT_3, EFFECT_4})
            OnEffectHitTarget += SpellEffectFn(spell_unleash_hell_impact::SkipUnboundCredit, effect, SPELL_EFFECT_KILL_CREDIT2);
    }
};

struct SkyfireTravelAI final : ScriptedAI
{
    explicit SkyfireTravelAI(Creature* actor) : ScriptedAI(actor) { }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override { ChooseTravel(*player, *me, menuId, option); }
};

class npc_unleash_hell_rell final : public CreatureScript
{
public:
    npc_unleash_hell_rell() : CreatureScript("npc_unleash_hell_rell") { }

    CreatureAI* GetAI(Creature* actor) const override { return new SkyfireTravelAI(actor); }
    bool OnGossipHello(Player* player, Creature* actor) override { return ShowTravel(*player, *actor); }
};

void OnRogersQuestAccept(Player& player, Creature& rogers, uint32 questId)
{
    if (questId != QuestId || rogers.GetMapId() != MapId || rogers.GetDBTableGUIDLow() != DeckRogers)
        return;
    if (auto* nodd = rogers.FindNearestCreature(Nodd, 28.0f, true))
        Speak(*nodd, player, 68502);
}

void HandleDeckArrival(Player& player, Creature& rogers)
{
    if (rogers.GetMapId() == MapId && rogers.GetDBTableGUIDLow() == DeckRogers && CanTalk(player, rogers) &&
        !player.IsFalling() && player.GetQuestStatus(Mission) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Mission, Rogers))
        player.KilledMonsterCredit(Rogers, rogers.GetGUID());
}

struct PawdonRogersAI final : ScriptedAI
{
    explicit PawdonRogersAI(Creature* npc) : ScriptedAI(npc) { }

    void MoveInLineOfSight(Unit* unit) override
    {
        if (auto player = unit->ToPlayer())
        {
            Arrive(*player);
            HandleDeckArrival(*player, *me);
        }
        ScriptedAI::MoveInLineOfSight(unit);
    }

    void sGossipHello(Player* player) override { Arrive(*player); }
    void sGossipSelect(Player* player, uint32 menu, uint32 option) override { ChooseTravel(*player, *me, menu, option); }
    void sQuestAccept(Player* player, Quest const* quest) override { OnRogersQuestAccept(*player, *me, quest->GetQuestId()); }

private:
    void Arrive(Player& player)
    {
        if (me->GetMapId() == MapId && me->GetDBTableGUIDLow() == PawdonRogers && player.IsAlive() &&
            player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() && !player.GetVehicle() &&
            !player.isInFlight() && !player.IsFlying() && !player.IsFalling() &&
            player.GetQuestStatus(OnwardAndInward) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(OnwardAndInward, PawdonArrival) &&
            me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(me))
            player.KilledMonsterCredit(PawdonArrival);
    }
};

class npc_jade_forest_pawdon_rogers final : public CreatureScript
{
public:
    npc_jade_forest_pawdon_rogers() : CreatureScript("npc_jade_forest_pawdon_rogers") { }

    CreatureAI* GetAI(Creature* actor) const override { return new PawdonRogersAI(actor); }
    bool OnGossipHello(Player* player, Creature* actor) override
    {
        HandleDeckArrival(*player, *actor);
        return ShowTravel(*player, *actor);
    }
};
}

void AddSC_unleash_hell()
{
    new npc_unleash_hell_rell();
    new npc_jade_forest_pawdon_rogers();
    new player_unleash_hell();
    RegisterCreatureAI(npc_unleash_hell_parked);
    RegisterSpellScript(spell_unleash_hell_rocket);
    RegisterSpellScript(spell_unleash_hell_impact);
}
