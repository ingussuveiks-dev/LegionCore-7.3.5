#include "Creature.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 MapId = 1116;
constexpr uint32 QuestId = 34337;
constexpr uint32 Thisalee = 78187;
constexpr uint32 Choluna = 78240;
constexpr uint32 Aren = 78241;
constexpr uint32 FlyingThisalee = 78242;
constexpr uint32 Receiver = 78251;
constexpr uint64 StartThisalee = 301451;
constexpr uint64 StartCholuna = 19616925;
constexpr uint64 LandingThisalee = 19616926;
constexpr uint64 LandingCholuna = 19616927;
constexpr uint64 LandingAren = 19616928;
constexpr uint32 FlightAction = 157942;
constexpr uint32 FlightPath = 4120;
constexpr uint32 CompanionPath = 4520;
constexpr int32 PassengerVehicle = 3011;
constexpr uint32 StormCrow = 21243;
constexpr int8 PassengerSeat = 0;
constexpr uint32 Lifetime = 150 * IN_MILLISECONDS;

Position const Departure{7562.49f, 1804.54f, 79.67f, 3.65f};
Position const Arrival{6544.71f, 631.759f, 242.06f, 0.8f};

bool HasActiveQuest(Player const& player)
{
    QuestStatus const state = player.GetQuestStatus(QuestId);
    return player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE &&
        (state == QUEST_STATUS_INCOMPLETE || state == QUEST_STATUS_COMPLETE);
}

Creature* OwnedFlight(Player& owner)
{
    for (auto guid : *owner.GetSummonList(Choluna))
        if (auto* actor = owner.GetMap()->GetCreature(guid); actor && actor->HasQuestObjectScope() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            return actor;
    return nullptr;
}

bool CanBoard(Player& player, Creature const& guide)
{
    return guide.GetDBTableGUIDLow() == StartCholuna && guide.GetMapId() == MapId && HasActiveQuest(player) &&
        player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.isInCombat() &&
        !player.IsFalling() && !player.IsFlying() && !player.isInFlight() && !player.GetVehicle() &&
        !player.GetTransport() && !player.HasPendingTeleport() && !OwnedFlight(player) &&
        player.GetNPCIfCanInteractWith(guide.GetGUID(), UNIT_NPC_FLAG_GOSSIP) == &guide && player.IsWithinLOSInMap(&guide);
}

void ReturnToGround(Player& player, Position const& point, bool beforeLogout = false)
{
    if (!player.IsAlive() || player.GetMapId() != MapId || player.GetVehicle() || player.HasPendingTeleport())
        return;
    if (beforeLogout)
    {
        player.GetTeleportDest().WorldRelocate(MapId, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
        player.SetSemaphoreTeleportFar(true);
        player.SetSemaphoreTeleportNear(false);
    }
    else
        player.NearTeleportTo(point);
}

struct npc_cragplume_landing final : ScriptedAI
{
    explicit npc_cragplume_landing(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetMapId() != MapId || (me->GetDBTableGUIDLow() != LandingThisalee &&
            me->GetDBTableGUIDLow() != LandingCholuna && me->GetDBTableGUIDLow() != LandingAren))
            return true;
        auto* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && (player->GetQuestRewardStatus(QuestId) ||
            (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !player->GetVehicle()));
    }
};

bool FlyPath(Creature& actor, uint32 route, G3D::Vector3 const& offset)
{
    if (route >= sTaxiPathNodesByPath.size())
        return false;
    auto const& nodes = sTaxiPathNodesByPath[route];
    if (nodes.size() < 2)
        return false;
    Movement::MoveSplineInit flight(actor);
    flight.Path().reserve(nodes.size());
    for (auto const* node : nodes)
    {
        if (!node || node->ContinentID != MapId)
            return false;
        flight.Path().emplace_back(node->Loc.X + offset.x, node->Loc.Y + offset.y, node->Loc.Z + offset.z);
    }
    flight.SetFly();
    flight.SetSmooth();
    flight.SetUncompressed();
    flight.SetVelocity(21.f);
    return flight.Launch() > 0;
}

TempSummon* PlaceActor(Player& owner, uint32 entry, uint32 propertiesId, Position const& point, Creature const* carrier)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;
    auto* map = owner.GetMap();
    map->LoadGrid(point.GetPositionX(), point.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, &owner, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(),
            entry, entry == Choluna ? PassengerVehicle : 0, owner.GetTeam(),
            point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation()))
        return nullptr;
    owner.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetPhaseId(owner.GetPhases(), false);
    actor->SetCreatorGUID(carrier ? carrier->GetGUID() : owner.GetGUID());
    actor->SetHomePosition(point);
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(true);
    actor->SetCanFly(true);
    actor->SetDisableGravity(true);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, entry == Choluna ? FlightAction : entry == FlyingThisalee ? 157955 : 157956);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

struct CauldronFlightAI final : ScriptedAI
{
    explicit CauldronFlightAI(Creature* actor) : ScriptedAI(actor) { }

    void PassengerBoarded(Unit* unit, int8 seat, bool apply) override
    {
        auto* player = unit->ToPlayer();
        if (!player || player != Owner() || seat != PassengerSeat)
            return;
        if (apply || _finished)
            return;
        auto const guid = me->GetGUID();
        player->AddDelayedEvent(200, [player, guid]
        {
            if (!player->IsInWorld())
                return;
            auto* flight = OwnedFlight(*player);
            if (!player->GetVehicle() && !player->HasPendingTeleport() && (!flight || flight->GetGUID() == guid))
                ReturnToGround(*player, Departure);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;
        auto* owner = Owner();
        bool const ready = owner && owner->IsAlive() && !owner->HasPendingTeleport() && HasActiveQuest(*owner);
        bool const aboard = ready && me->GetVehicleKit() && me->GetVehicleKit()->GetPassenger(PassengerSeat) == owner;
        if (!aboard)
        {
            if (ready && !_launched && _boardTime > diff)
            {
                _boardTime -= diff;
                return;
            }
            Finish(owner, false);
            return;
        }

        if (!_launched)
        {
            if (!Launch(*owner))
                Finish(owner, false);
            return;
        }
        int32 const node = me->movespline->currentPathIdx();
        if (!_gronns && node >= 4)
        {
            _gronns = true;
            SpeakThisalee(*owner, 80802);
        }
        if (!_nearCauldron && node >= 8)
        {
            _nearCauldron = true;
            SpeakThisalee(*owner, 80803);
        }
        if (me->movespline->Finalized())
            Finish(owner, me->GetExactDist(Arrival) < 5.f);
    }

    void Finish(Player* player, bool landed, bool beforeLogout = false)
    {
        if (_finished)
            return;
        _finished = true;
        if (player)
        {
            if (player->GetVehicleCreatureBase() == me)
            {
                if (landed)
                    me->Talk(80801, CHAT_MSG_MONSTER_SAY, 25.f, player);
                player->ExitVehicle();
                ReturnToGround(*player, landed ? Arrival : Departure, beforeLogout);
            }
            if (!me->IsQuestObjectExpired())
                player->CancelQuestObjects(QuestId);
        }
        me->DespawnOrUnsummon(200);
    }

private:
    Player* Owner() const
    {
        auto* summon = me->ToTempSummon();
        auto* owner = summon ? summon->GetSummoner() : nullptr;
        return owner ? owner->ToPlayer() : nullptr;
    }

    bool Launch(Player& owner)
    {
        auto* thisalee = PlaceActor(owner, FlyingThisalee, 3323, Departure.GetPositionWithOffset({3.f, -3.f, 0.f}), me);
        auto* aren = PlaceActor(owner, Aren, 3323, Departure.GetPositionWithOffset({-3.f, 3.f, 0.f}), me);
        if (!thisalee || !aren)
            return false;
        for (auto* bird : {me, static_cast<Creature*>(thisalee), static_cast<Creature*>(aren)})
        {
            bird->CastSpell(bird, 157966, true);
            bird->SetDisplayId(StormCrow);
        }
        if (!FlyPath(*thisalee, CompanionPath, {0.f, 0.f, 0.f}) ||
            !FlyPath(*aren, FlightPath, {5.f, 5.f, 1.f}) || !FlyPath(*me, FlightPath, {0.f, 0.f, 0.f}))
            return false;
        _thisalee = thisalee->GetGUID();
        _launched = true;
        me->Talk(80800, CHAT_MSG_MONSTER_SAY, 25.f, &owner);
        if (!owner.GetQuestObjectiveData(QuestId, Choluna))
            owner.KilledMonsterCredit(Choluna, me->GetGUID(), FlightAction);
        return true;
    }

    void SpeakThisalee(Player& player, uint32 text)
    {
        if (auto* thisalee = me->GetMap()->GetCreature(_thisalee))
            thisalee->Talk(text, CHAT_MSG_MONSTER_SAY, 80.f, &player);
    }

    ObjectGuid _thisalee;
    uint32 _boardTime = 5000;
    bool _launched = false;
    bool _finished = false;
    bool _gronns = false;
    bool _nearCauldron = false;
};

struct CholunaGuideAI final : ScriptedAI
{
    explicit CholunaGuideAI(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetMapId() != MapId || me->GetDBTableGUIDLow() != StartCholuna)
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && HasActiveQuest(*player);
    }
};

class npc_cragplume_choluna final : public CreatureScript
{
public:
    npc_cragplume_choluna() : CreatureScript("npc_cragplume_choluna") { }

    CreatureAI* GetAI(Creature* actor) const override { return new CholunaGuideAI(actor); }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        if (!CanBoard(*player, *actor))
            return false;
        auto const* line = sBroadcastTextStore.LookupEntry(80813);
        if (!line)
            return false;
        player->PrepareGossipMenu(actor, player->GetDefaultGossipMenuForSource(actor), true);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(line, player->GetSession()->GetSessionDbcLocale(),
            player->getGender()), GOSSIP_SENDER_MAIN, FlightAction);
        player->SendPreparedGossip(actor);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != FlightAction)
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();
        if (!CanBoard(*player, *actor))
            return true;
        player->Dismount();
        auto* bird = PlaceActor(*player, Choluna, 3285, Departure, nullptr);
        if (!bird || !bird->GetVehicleKit() || !bird->AIM_Initialize(new CauldronFlightAI(bird)))
        {
            player->CancelQuestObjects(QuestId);
            return true;
        }
        player->EnterVehicle(bird, PassengerSeat);
        return true;
    }
};

class npc_cragplume_thisalee final : public CreatureScript
{
public:
    npc_cragplume_thisalee() : CreatureScript("npc_cragplume_thisalee") { }

    bool OnQuestAccept(Player* player, Creature* actor, Quest const* quest) override
    {
        if (actor->GetDBTableGUIDLow() == StartThisalee && actor->GetMapId() == MapId && quest->GetQuestId() == QuestId)
        {
            actor->Talk(80799, CHAT_MSG_MONSTER_SAY, 25.f, player);
            if (auto* guide = actor->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Choluna, StartCholuna)))
                guide->UpdateObjectVisibility();
        }
        return false;
    }
};

class player_cragplume_flight final : public PlayerScript
{
public:
    player_cragplume_flight() : PlayerScript("player_cragplume_flight") { }

    void OnBeforeLogout(Player* player) override
    {
        auto* bird = player->GetVehicleCreatureBase();
        if (bird && bird->GetMapId() == MapId && bird->GetEntry() == Choluna && bird->HasQuestObjectScope() &&
            bird->GetCreatorGUID() == player->GetGUID())
            if (auto* flight = dynamic_cast<CauldronFlightAI*>(bird->AI()))
                flight->Finish(player, false, true);
    }
};
}

void AddSC_cragplume_cauldron()
{
    new npc_cragplume_thisalee();
    new npc_cragplume_choluna();
    new player_cragplume_flight();
    RegisterCreatureAI(npc_cragplume_landing);
}
