#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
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
constexpr uint32 QuestId = 34450;
constexpr uint32 Nisha = 78678;
constexpr uint32 ReturnNisha = 79106;
constexpr uint32 Host = 78258;
constexpr uint32 Rexxar = 78882;
constexpr uint32 Receiver = 78937;
constexpr uint32 Engineer = 78973;
constexpr uint32 Matriarch = 78899;
constexpr uint32 DarkwingRider = 78523;
constexpr uint32 ReleasePoint = 1;
constexpr uint32 MatriarchPoint = 2;
constexpr uint32 ControlPanel = 229284;
constexpr uint32 OutboundPath = 4127;
constexpr uint64 HostSpawn = 315466;
constexpr uint64 EngineerSpawn = 315439;
constexpr uint64 MatriarchSpawn = 315427;
constexpr uint64 NishaSpawn = 19616929;
constexpr uint64 ReturnNishaSpawn = 19616930;
constexpr uint64 ReceiverSpawn = 19616931;
constexpr int32 NishaVehicle = 3471;
constexpr int8 RexxarSeat = 0;
constexpr int8 PlayerSeat = 1;

Position const Shore{-1532.9f, -1622.37f, 8.53f, 5.37f};
Position const Summit{-1364.87f, -1802.08f, 127.49f, 1.67f};
Position const Island{-1365.f, -2285.f, 22.33f, 1.48f};
Position const ReleaseSite{-1364.5f, -1779.65f, 128.03f, 1.65f};

std::array<Position, 5> const IslandRoute{{
    {-1364.87f, -1802.08f, 127.49f}, {-1377.f, -1852.f, 146.f}, {-1386.f, -1994.f, 133.f},
    {-1363.f, -2173.f, 87.f}, Island
}};

bool Active(Player const& player)
{
    auto const status = player.GetQuestStatus(QuestId);
    return player.GetMapId() == MapId && player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE &&
        (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
}

Creature* PrivateActor(Player& owner, uint32 entry)
{
    for (auto guid : *owner.GetSummonList(entry))
        if (auto* actor = owner.GetMap()->GetCreature(guid); actor && actor->HasQuestObjectScope() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            return actor;
    return nullptr;
}

Creature* OriginalActor(WorldObject const& anchor, uint32 entry, uint64 spawn)
{
    return anchor.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
}

Player* Owner(Creature& actor)
{
    auto* summon = actor.ToTempSummon();
    auto* owner = summon ? summon->GetSummoner() : nullptr;
    return owner ? owner->ToPlayer() : nullptr;
}

TempSummon* PlaceActor(Player& owner, uint32 entry, Position const& point, int32 vehicle = 0)
{
    auto* props = sSummonPropertiesStore.LookupEntry(entry == ReturnNisha ? 64 : 3348);
    if (!props)
        return nullptr;
    auto* map = owner.GetMap();
    map->LoadGrid(point.GetPositionX(), point.GetPositionY());
    auto actor = std::make_unique<TempSummon>(props, &owner, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(),
            entry, vehicle, owner.GetTeam(), point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation()))
        return nullptr;
    owner.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetPhaseId(owner.GetPhases(), false);
    actor->SetCreatorGUID(owner.GetGUID());
    actor->SetHomePosition(point);
    actor->setActive(true);
    actor->SetReactState(REACT_PASSIVE);
    actor->InitStats(5 * MINUTE * IN_MILLISECONDS);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (actor->GetVehicleKit())
    {
        actor->GetVehicleKit()->SetPassengersSpawnedByAI(true);
        actor->SetCanFly(true);
        actor->SetDisableGravity(true);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

bool Launch(Creature& actor, bool island)
{
    Movement::MoveSplineInit flight(actor);
    if (island)
    {
        for (auto const& point : IslandRoute)
            flight.PushPath(point);
    }
    else
    {
        if (OutboundPath >= sTaxiPathNodesByPath.size() || sTaxiPathNodesByPath[OutboundPath].size() != 38)
            return false;
        for (auto* node : sTaxiPathNodesByPath[OutboundPath])
        {
            if (!node || node->ContinentID != MapId)
                return false;
            flight.Path().emplace_back(node->Loc.X, node->Loc.Y, node->Loc.Z);
        }
    }
    flight.SetFly();
    flight.SetSmooth();
    flight.SetUncompressed();
    flight.SetVelocity(island ? 27.f : 23.f);
    return flight.Launch() > 0;
}

void ReturnToGround(Player& player, Position const& point, bool loggingOut)
{
    if (!player.IsAlive() || player.GetMapId() != MapId || player.GetVehicle() || player.HasPendingTeleport())
        return;
    if (!loggingOut)
    {
        player.NearTeleportTo(point);
        return;
    }
    player.GetTeleportDest().WorldRelocate(MapId, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
    player.SetSemaphoreTeleportNear(false);
    player.SetSemaphoreTeleportFar(true);
}

struct NishaFlightAI final : ScriptedAI
{
    NishaFlightAI(Creature* actor, bool island) : ScriptedAI(actor), _island(island) { }

    void PassengerBoarded(Unit* unit, int8 seat, bool apply) override
    {
        auto* player = unit->ToPlayer();
        if (apply || _finished || seat != PlayerSeat || !player || player != Owner(*me))
            return;
        bool const island = _island;
        player->AddDelayedEvent(200, [player, island]
        {
            if (player->IsInWorld())
                ReturnToGround(*player, island ? Summit : Shore, false);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;
        auto* player = Owner(*me);
        bool const ready = player && Active(*player) && player->IsAlive() && !player->HasPendingTeleport();
        auto* passenger = me->GetVehicleKit()->GetPassenger(PlayerSeat);
        if (!ready || passenger != player)
        {
            if (ready && !_launched && _boardTime > diff)
            {
                _boardTime -= diff;
                return;
            }
            Finish(player, false);
            return;
        }
        if (!_launched)
        {
            auto* rexxar = me->GetVehicleKit()->GetPassenger(RexxarSeat);
            if (!_island && (!rexxar || rexxar->GetEntry() != Rexxar))
            {
                if (_boardTime > diff)
                {
                    _boardTime -= diff;
                    return;
                }
                Finish(player, false);
                return;
            }
            _launched = Launch(*me, _island);
            if (!_launched)
            {
                Finish(player, false);
                return;
            }
            if (rexxar)
                rexxar->Talk(81413, CHAT_MSG_MONSTER_SAY, 25.f, player);
            if (!player->GetQuestObjectiveData(QuestId, Nisha))
                player->TalkedToCreature(Nisha, me->GetGUID());
            return;
        }
        if (me->movespline->Finalized())
            Finish(player, me->GetExactDist(_island ? Island : Summit) < 6.f);
    }

    void Finish(Player* player, bool landed, bool loggingOut = false)
    {
        if (_finished)
            return;
        _finished = true;
        if (player)
        {
            if (player->GetVehicleCreatureBase() == me)
            {
                player->ExitVehicle();
                Position const& point = landed ? (_island ? Island : Summit) : (_island ? Summit : Shore);
                ReturnToGround(*player, point, loggingOut);
            }
            if (!_island && !me->IsQuestObjectExpired())
                player->CancelQuestObjects(QuestId);
        }
        me->DespawnOrUnsummon(200);
    }

private:
    bool const _island;
    bool _launched = false;
    bool _finished = false;
    uint32 _boardTime = 5000;
};

struct npc_rylak_rescue_nisha final : ScriptedAI
{
    explicit npc_rylak_rescue_nisha(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const spawn = me->GetDBTableGUIDLow();
        if (me->GetMapId() != MapId || (spawn != NishaSpawn && spawn != ReturnNishaSpawn))
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && Active(*player) && (spawn == NishaSpawn || player->GetQuestObjectiveData(QuestId, Engineer));
    }

    void OnSpellClick(Unit* clicker) override
    {
        auto* player = clicker ? clicker->ToPlayer() : nullptr;
        bool const island = me->GetDBTableGUIDLow() == ReturnNishaSpawn;
        if (!player || !CanBeVisibleFor(player) || me->GetMapId() != MapId ||
            (!island && me->GetDBTableGUIDLow() != NishaSpawn) || !Active(*player) || !player->CanContact() ||
            !player->IsAlive() || !me->IsAlive() || !player->InSamePhase(me) || !player->canSeeSpellClickOn(me) ||
            player->IsSpectator() || player->isInCombat() || player->GetVehicle() ||
            player->HasPendingTeleport() || player->IsFalling() || player->IsFlying() || player->isInFlight() || player->GetTransport() ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me) ||
            PrivateActor(*player, Nisha) || PrivateActor(*player, ReturnNisha))
            return;
        player->Dismount();
        if (!island)
            player->CancelQuestObjects(QuestId);
        auto* bird = PlaceActor(*player, island ? ReturnNisha : Nisha, island ? Summit : Shore, NishaVehicle);
        if (!bird || !bird->GetVehicleKit() || !bird->AIM_Initialize(new NishaFlightAI(bird, island)))
        {
            player->CancelQuestObjects(QuestId);
            return;
        }
        if (!island)
        {
            auto* rexxar = PlaceActor(*player, Rexxar, Shore);
            if (!rexxar)
            {
                player->CancelQuestObjects(QuestId);
                return;
            }
            rexxar->EnterVehicle(bird, RexxarSeat);
        }
        player->EnterVehicle(bird, PlayerSeat);
    }
};

struct RexxarRescueAI final : ScriptedAI
{
    explicit RexxarRescueAI(Creature* actor) : ScriptedAI(actor) { }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType) override
    {
        auto* boss = victim ? victim->ToCreature() : nullptr;
        if (boss && boss->GetEntry() == Engineer && boss->GetDBTableGUIDLow() == EngineerSpawn)
        {
            uint64 const playerShare = boss->CountPctFromMaxHealth(60);
            damage = uint32(std::min<uint64>(damage, boss->GetHealth() > playerShare ? boss->GetHealth() - playerShare : 0));
        }
    }

    void UpdateAI(uint32) override
    {
        auto* player = Owner(*me);
        if (!player || !Active(*player) || !player->IsWithinDistInMap(me, 100.f))
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (_released)
            return;
        if (player->GetQuestObjectiveData(QuestId, Engineer))
        {
            _released = true;
            me->CombatStop();
            me->GetMotionMaster()->MovePoint(ReleasePoint, ReleaseSite);
            return;
        }
        auto* boss = OriginalActor(*me, Engineer, EngineerSpawn);
        if (!boss || !boss->IsAlive() || !player->IsWithinDistInMap(boss, 42.f))
            return;
        if (!me->getVictim())
            AttackStart(boss);
        DoMeleeAttackIfReady();
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        auto* player = Owner(*me);
        if (type != POINT_MOTION_TYPE || !player || !Active(*player) || !player->GetQuestObjectiveData(QuestId, Engineer))
            return;
        auto* matriarch = PrivateActor(*player, Matriarch);
        if (!matriarch || !matriarch->GetVehicleKit())
            return;
        if (point == ReleasePoint)
        {
            auto* machinery = me->FindNearestGameObject(ControlPanel, 4.f);
            if (!machinery)
                return;
            me->SetFacingToObject(machinery);
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
            me->GetMotionMaster()->MovePoint(MatriarchPoint, matriarch->GetPosition());
            return;
        }
        if (point != MatriarchPoint || !me->IsWithinDistInMap(matriarch, 4.f))
            return;
        me->Talk(81421, CHAT_MSG_MONSTER_SAY, 25.f, player);
        me->EnterVehicle(matriarch, 0);
        auto const guid = matriarch->GetGUID();
        me->AddDelayedEvent(1500, [actor = me, guid]
        {
            auto* player = Owner(*actor);
            auto* ride = actor->GetMap()->GetCreature(guid);
            if (!player || !Active(*player) || !ride || actor->GetVehicleBase() != ride)
                return;
            actor->Talk(81423, CHAT_MSG_MONSTER_SAY, 25.f, player);
            actor->Talk(81422, CHAT_MSG_MONSTER_SAY, 25.f, player);
            if (Launch(*ride, true))
                ride->DespawnOrUnsummon(30000);
        });
    }

private:
    bool _released = false;
};

struct npc_rylak_rescue_matriarch final : ScriptedAI
{
    explicit npc_rylak_rescue_matriarch(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetMapId() != MapId || me->GetDBTableGUIDLow() != MatriarchSpawn)
            return true;
        auto* player = viewer ? const_cast<Player*>(viewer->ToPlayer()) : nullptr;
        return !player || !Active(*player) || (!PrivateActor(*player, Matriarch) && !player->GetQuestObjectiveData(QuestId, Engineer));
    }
};

struct npc_rylak_rescue_engineer final : ScriptedAI
{
    explicit npc_rylak_rescue_engineer(Creature* actor) : ScriptedAI(actor), _backup(actor) { }

    void Reset() override { _calledBackup = false; _backup.DespawnAll(); }
    void JustSummoned(Creature* rider) override { _backup.Summon(rider); }
    void JustDied(Unit*) override { _backup.DespawnAll(); }

    void EnterCombat(Unit* attacker) override
    {
        if (me->GetMapId() == MapId && me->GetDBTableGUIDLow() == EngineerSpawn)
            me->Talk(81414, CHAT_MSG_MONSTER_YELL, 40.f, attacker);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (_calledBackup || !player || !Active(*player) || me->GetDBTableGUIDLow() != EngineerSpawn ||
            damage >= me->GetHealth() || !me->HealthBelowPctDamaged(60, damage))
            return;
        _calledBackup = true;
        me->Talk(81417, CHAT_MSG_MONSTER_YELL, 40.f, player);
        for (float dy : {-3.f, 3.f})
            if (auto* rider = me->SummonCreature(DarkwingRider, ReleaseSite.GetPositionWithOffset({0.f, dy, 0.f}),
                    TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 45000))
                rider->AI()->AttackStart(player);
    }

    void UpdateAI(uint32) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    SummonList _backup;
    bool _calledBackup = false;
};

struct npc_rylak_rescue_receiver final : ScriptedAI
{
    explicit npc_rylak_rescue_receiver(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetMapId() != MapId || me->GetDBTableGUIDLow() != ReceiverSpawn)
            return true;
        auto* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && (player->GetQuestRewardStatus(QuestId) ||
            (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !player->GetVehicle()));
    }
};

class npc_rylak_rescue_host final : public CreatureScript
{
public:
    npc_rylak_rescue_host() : CreatureScript("npc_rylak_rescue_host") { }

    bool OnQuestAccept(Player* player, Creature* actor, Quest const* quest) override
    {
        if (actor->GetEntry() == Host && actor->GetMapId() == MapId && actor->GetDBTableGUIDLow() == HostSpawn &&
            quest->GetQuestId() == QuestId)
        {
            actor->Talk(81412, CHAT_MSG_MONSTER_SAY, 35.f, player);
            if (auto* nisha = OriginalActor(*actor, Nisha, NishaSpawn))
                nisha->UpdateObjectVisibility();
        }
        return false;
    }
};

class player_rylak_rescue final : public PlayerScript
{
public:
    player_rylak_rescue() : PlayerScript("player_rylak_rescue") { }

    void OnUpdate(Player* player, uint32) override
    {
        if (!Active(*player) || !player->IsAlive() || player->HasPendingTeleport() || player->GetVehicle() ||
            player->GetExactDist(Summit) > 45.f || player->GetQuestObjectiveData(QuestId, Engineer) || PrivateActor(*player, Rexxar))
            return;
        if (auto* rexxar = PlaceActor(*player, Rexxar, Summit))
        {
            rexxar->AIM_Initialize(new RexxarRescueAI(rexxar));
            if (auto* captive = OriginalActor(*player, Matriarch, MatriarchSpawn); captive &&
                PlaceActor(*player, Matriarch, captive->GetPosition()))
                captive->UpdateObjectVisibility();
        }
    }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* bird = player->GetVehicleCreatureBase(); bird && Owner(*bird) == player && bird->HasQuestObjectScope())
            if (auto* flight = dynamic_cast<NishaFlightAI*>(bird->AI()))
                flight->Finish(player, false, true);
    }
};
}

void AddSC_rylak_rescue()
{
    new npc_rylak_rescue_host();
    new player_rylak_rescue();
    RegisterCreatureAI(npc_rylak_rescue_nisha);
    RegisterCreatureAI(npc_rylak_rescue_engineer);
    RegisterCreatureAI(npc_rylak_rescue_receiver);
    RegisterCreatureAI(npc_rylak_rescue_matriarch);
}
