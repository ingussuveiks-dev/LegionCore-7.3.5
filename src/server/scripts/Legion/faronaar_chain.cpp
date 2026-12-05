#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Player.h"
#include "ObjectAccessor.h"
#include "TemporarySummon.h"
#include "GameObject.h"
#include "IllidariStand.h"
#include "DatabaseEnv.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "Vehicle.h"
#include <cmath>
#include <map>
#include <mutex>
#include <optional>

namespace Faronaar
{
constexpr uint32 Rescue = 37656, Saving = 37450, Revelations = 37449;
constexpr uint32 Companion = 90474;
Position const BoundDragon = {-736.529f, 7336.21f, 26.2122f, 5.56755f};
Position const Traitor = {-521.031f, 7494.2f, 75.0567f, 0.645079f};
Position const RideEnd = {-105.58f, 6968.57f, 15.01f, 1.28f}; // Route 90982, point 7.
struct Chain { uint64 spawn; Position beam; };
Chain const Chains[] = {
    {109169, {-725.292f, 7310.92f, 20.2072f, 2.00997f}},
    {109175, {-723.945f, 7348.98f, 21.1371f, 3.92747f}},
    {109181, {-758.127f, 7326.33f, 20.1855f, 0.4367f}}
};

bool Active(Player* player, uint32 quest)
{
    return player && player->IsAlive() && player->GetMapId() == 1220 && player->GetZoneId() == 7334 &&
        player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
}
bool Done(Player* player, uint32 quest, uint32 object)
{
    return player->GetQuestObjectiveData(quest, object) != 0;
}
uint32 Count(Player* player, uint32 quest)
{
    return player->GetQuestObjectiveData(quest, quest == Saving ? 239455 : 90487);
}

struct State
{
    uint32 timer = 0;
    uint32 companionLost = 0;
    uint32 rideRetry = 0;
    bool loaded = false, released = false;
    std::map<uint32, std::map<uint64, uint32>> uses;
    ObjectGuid dragon, beams[3];
    std::optional<Position> rideRecovery;
};
std::map<ObjectGuid, State> states;
std::mutex mutex;

void Remove(Player* player, ObjectGuid& guid)
{
    if (Creature* creature = ObjectAccessor::GetCreature(*player, guid))
        creature->DespawnOrUnsummon();
    guid.Clear();
}
void ClearDragon(Player* player, State& state)
{
    Remove(player, state.dragon);
    for (ObjectGuid& guid : state.beams)
        Remove(player, guid);
    state.released = false;
}
Creature* Owned(Player* player, uint32 entry)
{
    for (ObjectGuid const& guid : *player->GetSummonList(entry))
        if (Creature* creature = ObjectAccessor::GetCreature(*player, guid))
            if (creature->IsAlive() && !creature->IsPreDelete() && !creature->IsDelete() && creature->ToTempSummon() &&
                creature->ToTempSummon()->GetSummonerGUID() == player->GetGUID())
                return creature;
    return nullptr;
}
void ClearOwned(Player* player, uint32 entry)
{
    GuidList copies = *player->GetSummonList(entry);
    for (ObjectGuid const& guid : copies)
        if (Creature* creature = ObjectAccessor::GetCreature(*player, guid))
            creature->DespawnOrUnsummon();
}

void ClearCompanion(Player* player)
{
    GuidList copies = *player->GetSummonList(Companion);
    for (ObjectGuid const& guid : copies)
        if (Creature* creature = ObjectAccessor::GetCreature(*player, guid))
            if (TempSummon* summon = creature->ToTempSummon())
                if (summon->GetSummonerGUID() == player->GetGUID())
                    summon->UnSummon();
}

void Load(Player* player, State& state)
{
    if (state.loaded)
        return;
    state.loaded = true;
    // A map-change callback cannot resolve old-map actors. Remove surviving
    // personal copies when that player returns before their finite expiry.
    ClearOwned(player, 90546);
    ClearOwned(player, 90578);
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT quest,spawn,ordinal FROM character_faronaar_interactions WHERE guid=%u", player->GetGUIDLow()))
        do
        {
            Field* fields = result->Fetch();
            state.uses[fields[0].GetUInt32()][fields[1].GetUInt64()] = fields[2].GetUInt32();
        } while (result->NextRow());
}

// An ordinal beyond saved progress belongs to a rolled-back or abandoned run.
// Keep earlier uses on relog; remove all uses when the quest is removed/rewarded.
void Reconcile(Player* player, State& state, uint32 quest)
{
    auto status = player->GetQuestStatus(quest);
    uint32 progress = status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE ? Count(player, quest) : 0;
    auto& uses = state.uses[quest];
    for (auto it = uses.begin(); it != uses.end();)
        if (it->second > progress)
        {
            CharacterDatabase.DirectPExecute("DELETE FROM character_faronaar_interactions WHERE guid=%u AND quest=%u AND spawn=%llu",
                player->GetGUIDLow(), quest, static_cast<unsigned long long>(it->first));
            it = uses.erase(it);
        }
        else
            ++it;
}

bool RecordUse(Player* player, State& state, uint32 quest, uint64 spawn)
{
    Load(player, state);
    Reconcile(player, state, quest);
    if (!spawn || state.uses[quest].count(spawn) || Count(player, quest) >= (quest == Saving ? 3u : 6u))
        return false;
    uint32 ordinal = Count(player, quest) + 1;
    CharacterDatabase.DirectPExecute(
        "INSERT INTO character_faronaar_interactions (guid,quest,spawn,ordinal) VALUES (%u,%u,%llu,%u)",
        player->GetGUIDLow(), quest, static_cast<unsigned long long>(spawn), ordinal);
    state.uses[quest][spawn] = ordinal;
    return true;
}

void UpdateDragon(Player* player, State& state)
{
    auto status = player->GetQuestStatus(Saving);
    if (!player->IsAlive() || player->GetMapId() != 1220 ||
        (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE) || player->GetDistance(BoundDragon) > 100.0f)
    {
        ClearDragon(player, state);
        return;
    }
    Creature* dragon = ObjectAccessor::GetCreature(*player, state.dragon);
    if (Count(player, Saving) >= 3)
    {
        for (ObjectGuid& guid : state.beams)
            Remove(player, guid);
        if (dragon && !state.released)
        {
            state.released = true;
            dragon->RemoveAurasDueToSpell(65612);
            dragon->SetDisableGravity(true);
            dragon->GetMotionMaster()->MovePoint(1, BoundDragon.GetPositionX(), BoundDragon.GetPositionY(), BoundDragon.GetPositionZ() + 35.0f);
            dragon->DespawnOrUnsummon(15000);
        }
        return;
    }
    if (!dragon)
    {
        dragon = player->SummonCreature(90546, BoundDragon, TEMPSUMMON_TIMED_DESPAWN, 300000, 0, player->GetGUID());
        if (!dragon)
            return;
        state.dragon = dragon->GetGUID();
        state.released = false;
        dragon->SetDisableGravity(true);
    }
    if (!Done(player, Saving, 90546) && player->IsWithinDistInMap(dragon, 25.0f) && player->IsWithinLOSInMap(dragon))
        player->KilledMonsterCredit(90546);
    for (uint32 i = 0; i < 3; ++i)
    {
        if (state.uses[Saving].count(Chains[i].spawn))
        {
            Remove(player, state.beams[i]);
            continue;
        }
        if (!ObjectAccessor::GetCreature(*player, state.beams[i]))
            if (Creature* beam = player->SummonCreature(90578, Chains[i].beam, TEMPSUMMON_TIMED_DESPAWN, 300000, 0, player->GetGUID()))
            {
                state.beams[i] = beam->GetGUID();
                beam->CastSpell(dragon, 65612, true);
            }
    }
}

bool NeedsCompanion(Player* player)
{
    return player->IsAlive() && player->GetMapId() == 1220 && player->GetZoneId() == 7334 &&
        (player->GetQuestRewardStatus(36920) || player->GetQuestRewardStatus(40815) || player->GetQuestRewardStatus(44140)) &&
        player->GetQuestStatus(Revelations) != QUEST_STATUS_COMPLETE && !player->GetQuestRewardStatus(Revelations);
}

void RecoverCompanion(Player* player, State& state, uint32 elapsed)
{
    Creature* follower = Owned(player, Companion);
    // A failed cave path keeps FOLLOW_MOTION_TYPE and the live summon GUID.
    // Wait for a sustained separation; do not disturb combat, a vehicle/flight,
    // an ordinary nearby follower or any other player's/pet's actors.
    bool safe = !player->GetVehicle() && !player->isInFlight() && !player->IsFlying();
    bool lost = follower && !follower->isInCombat() && safe &&
        (!player->canSeeOrDetect(follower) || !player->IsWithinDistInMap(follower, 30.0f) ||
            (!player->IsWithinDistInMap(follower, 10.0f) && !player->IsWithinLOSInMap(follower)));
    state.companionLost = lost ? state.companionLost + elapsed : 0;
    if (state.companionLost >= 6000)
    {
        // The scheduled lifetime already set the creature's despawn flag.
        // UnSummon removes that summon now, before attempting a replacement.
        ClearCompanion(player);
        follower = nullptr;
        state.companionLost = 0;
    }
    if (!follower && safe)
    {
        // Preserve the real spell, destination, entry, properties and quest menu.
        player->CastSpell(player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), 178860, true);
        follower = Owned(player, Companion);
        if (follower)
        {
            follower->AddPlayerInPersonnalVisibilityList(player->GetGUID());
            follower->DespawnOrUnsummon(300000);
        }
    }
    if (follower && !follower->isInCombat() && follower->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
        follower->GetMotionMaster()->MoveFollow(player, 3.0f, 3.14f);
}

bool RideOwner(Player* player, Creature* ride)
{
    return player && ride && ride->GetEntry() == 90982 && ride->ToTempSummon() &&
        ride->ToTempSummon()->GetSummonerGUID() == player->GetGUID();
}

bool RideEligible(Player* player)
{
    return Active(player, Revelations) && Done(player, Revelations, 90621) &&
        !Done(player, Revelations, 112175);
}

std::optional<Position> RideGround(Player* player, Position const& point)
{
    float z = player->GetHeight(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ() + 2.0f, true, 8.0f);
    if (!std::isfinite(z) || std::abs(z - point.GetPositionZ()) > 6.0f)
        return std::nullopt;
    return Position{point.GetPositionX(), point.GetPositionY(), z, point.GetOrientation()};
}

void UpdateRide(Player* player, State& state, uint32 elapsed)
{
    if (state.rideRecovery && !player->GetVehicle())
    {
        if (player->HasPendingTeleport() || !player->IsAlive())
            state.rideRecovery.reset();
        else if (!player->IsFalling())
            if (auto ground = RideGround(player, player->GetPosition()))
                if (std::abs(player->GetPositionZ() - ground->GetPositionZ()) < 1.0f)
                    state.rideRecovery.reset();
    }

    state.rideRetry = state.rideRetry > elapsed ? state.rideRetry - elapsed : 0;
    if (!RideEligible(player))
    {
        ClearOwned(player, 90982);
        state.rideRetry = 0;
        return;
    }
    // An interrupted optional flight can be finished on foot. Do not repeatedly
    // board a player who deliberately dismounted or already took this flight.
    if (Done(player, Revelations, 90982) || player->GetVehicle() || player->waitOnSeat ||
        player->isInFlight() || player->IsFlying() || player->GetDistance(Traitor) >= 25.0f || state.rideRetry)
        return;
    state.rideRetry = 5000;
    Creature* ride = Owned(player, 90982);
    if (!ride)
    {
        // Native vehicle properties3635 register the summon to its owner and
        //178923 automatically casts180768 to board. A raw properties-null
        //SummonCreature is absent from GetSummonList and caused a new copy/sec.
        player->CastSpell(player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), 178923, true);
        ride = Owned(player, 90982);
        if (ride)
        {
            ride->SetCanFly(true);
            ride->SetDisableGravity(true);
        }
    }
    else if (ride->IsAlive() && player->canSeeOrDetect(ride) &&
        player->IsWithinDistInMap(ride, 15.0f) && player->IsWithinLOSInMap(ride))
        player->CastSpell(ride, 180768, true); // Failed boarding retries the same actor.
}
} // namespace Faronaar

struct npc_illidari_stand_leader : ScriptedAI
{
    explicit npc_illidari_stand_leader(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!player || !IllidariStand::IsLeader(*me))
            return true;

        QuestStatus const status = player->GetQuestStatus(IllidariStand::AltruisIntro);
        bool const altruis = status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
        return altruis == (me->GetEntry() == IllidariStand::Altruis);
    }
};

// Accessory passengers must not start the path, receive player credit or cause
// the owner's ride to despawn. Retain the complete native SmartAI otherwise.
struct npc_faronaar_stellagosa_ride : SmartAI
{
    npc_faronaar_stellagosa_ride(Creature* creature) : SmartAI(creature) {}
    void PassengerBoarded(Unit* who, int8 seat, bool apply) override
    {
        Player* player = who ? who->ToPlayer() : nullptr;
        if (!player)
            return;
        if (!Faronaar::RideOwner(player, me) || seat != 1 || (apply && !Faronaar::RideEligible(player)))
        {
            if (apply)
                player->ExitVehicle();
            return;
        }
        if (apply)
        {
            std::lock_guard<std::mutex> lock(Faronaar::mutex);
            Faronaar::states[player->GetGUID()].rideRecovery = Faronaar::RideGround(player, Faronaar::Traitor);
        }
        SmartAI::PassengerBoarded(who, seat, apply);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == 7 && HasEscortState(SMART_ESCORT_ESCORTING))
            finishRide = true;
        SmartAI::MovementInform(type, id);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        // A delayed Creature despawn sets its despawn flag immediately, which
        // blocks the SmartAI final-waypoint and passenger-removal despawns.
        if (diff >= lifetime)
        {
            me->DespawnOrUnsummon();
            return;
        }
        lifetime -= diff;

        if (!finishRide)
            return;
        finishRide = false;

        Vehicle* vehicle = me->GetVehicleKit();
        Unit* passenger = vehicle ? vehicle->GetPassenger(1) : nullptr;
        Player* player = passenger ? passenger->ToPlayer() : nullptr;
        if (!Faronaar::RideOwner(player, me) || me->GetExactDist(&Faronaar::RideEnd) > 2.0f)
            return;
        exitGround = Faronaar::RideGround(player, Faronaar::RideEnd);
        if (!exitGround)
        {
            TC_LOG_WARN("scripts", "Faronaar Stellagosa could not resolve a walkable exit at route 90982 point 7");
            return;
        }
        {
            std::lock_guard<std::mutex> lock(Faronaar::mutex);
            Faronaar::states[player->GetGUID()].rideRecovery = exitGround;
        }
        player->ExitVehicle();
    }

    void CalcExitVehiclePos(Position& pos) override
    {
        if (exitGround)
            pos = *exitGround;
    }

private:
    uint32 lifetime = 300000;
    bool finishRide = false;
    std::optional<Position> exitGround;
};

class spell_faronaar_stellagosa_ride : public SpellScript
{
    PrepareSpellScript(spell_faronaar_stellagosa_ride);
    void Credit(SpellEffIndex effect)
    {
        Creature* ride = GetExplTargetUnit() ? GetExplTargetUnit()->ToCreature() : nullptr;
        if (ride && ride->GetEntry() == 90982)
            //180768 effect2 fires before the asynchronous seat join succeeds.
            //Only the real owner's PassengerBoarded SmartAI event awards90982.
            PreventHitDefaultEffect(effect);
    }
    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_faronaar_stellagosa_ride::Credit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
    }
};

struct npc_faronaar_personal_actor : public ScriptedAI
{
    npc_faronaar_personal_actor(Creature* creature) : ScriptedAI(creature) { me->SetReactState(REACT_PASSIVE); }
};

class go_faronaar_objective : public GameObjectScript
{
public:
    go_faronaar_objective() : GameObjectScript("go_faronaar_objective") {}
    bool OnGossipHello(Player* player, GameObject* go) override
    {
        using namespace Faronaar;
        uint32 quest = go->GetEntry() == 239455 ? Saving : Rescue;
        if (!Active(player, quest) || !player->IsWithinDistInMap(go, 6.0f) || !player->IsWithinLOSInMap(go))
            return true;
        std::lock_guard<std::mutex> lock(mutex);
        State& state = states[player->GetGUID()];
        if (quest == Saving)
        {
            bool nativeLock = false;
            for (Chain const& chain : Chains)
                nativeLock |= chain.spawn == go->GetDBTableGUIDLow();
            if (!nativeLock || !Done(player, Saving, 90546) || !player->HasItemCount(120359, 1) ||
                !RecordUse(player, state, quest, go->GetDBTableGUIDLow()))
                return true;
            player->QuestObjectiveSatisfy(239455, 1, QUEST_OBJECTIVE_GAMEOBJECT, go->GetGUID());
            if (!Done(player, Saving, 105635))
                player->KilledMonsterCredit(105635);
            UpdateDragon(player, state);
        }
        else
        {
            if (go->GetEntry() != 240075 && go->GetEntry() != 240121 && go->GetEntry() != 240122 && go->GetEntry() != 240123)
                return true;
            Creature* captive = go->FindNearestCreature(90487, 10.0f, true);
            if (!captive || !RecordUse(player, state, quest, go->GetDBTableGUIDLow()))
                return true;
            player->KilledMonsterCredit(90487, captive->GetGUID());
            captive->AI()->SetData(0, 1); // Original release dialogue and departure.
        }
        return true; // Suppress shared SmartGO/generic credit paths.
    }
};

class player_faronaar_chain : public PlayerScript
{
public:
    player_faronaar_chain() : PlayerScript("player_faronaar_chain") {}
    void OnBeforeLogout(Player* player) override
    {
        using namespace Faronaar;
        if (!player->IsAlive() || player->GetMapId() != 1220 || player->HasPendingTeleport())
            return;
        std::lock_guard<std::mutex> lock(mutex);
        auto it = states.find(player->GetGUID());
        if (it == states.end() || !it->second.rideRecovery)
            return;
        if (Unit* vehicle = player->GetVehicleBase())
            if (!RideOwner(player, vehicle->ToCreature()))
                return;

        // Map removal may already have detached the passenger. Persist the
        // grounded checkpoint before the ordinary logout save.
        Position const& ground = *it->second.rideRecovery;
        player->GetTeleportDest().WorldRelocate(1220, ground.GetPositionX(), ground.GetPositionY(),
            ground.GetPositionZ(), ground.GetOrientation());
        player->SetSemaphoreTeleportFar(true);
    }
    void OnLogout(Player* player) override
    {
        using namespace Faronaar;
        std::lock_guard<std::mutex> lock(mutex);
        auto it = states.find(player->GetGUID());
        if (it != states.end())
        {
            Reconcile(player, it->second, Saving);
            Reconcile(player, it->second, Rescue);
            ClearDragon(player, it->second);
            states.erase(it);
        }
        ClearCompanion(player);
        ClearOwned(player, 90982);
    }
    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() != 1220)
            OnLogout(player); // Old-map summons also have finite lifetimes.
    }
    void OnUpdate(Player* player, uint32 diff) override
    {
        using namespace Faronaar;
        bool companion = NeedsCompanion(player);
        bool relevant = companion || Active(player, Saving) || Active(player, Rescue) || Active(player, Revelations);
        std::lock_guard<std::mutex> lock(mutex);
        auto it = states.find(player->GetGUID());
        if (!relevant && it == states.end())
            return;
        State& state = states[player->GetGUID()];
        state.timer += diff;
        if (state.timer < 1000)
            return;
        uint32 elapsed = state.timer;
        state.timer = 0;
        Load(player, state);
        Reconcile(player, state, Saving);
        Reconcile(player, state, Rescue);
        UpdateDragon(player, state);
        if (companion)
            RecoverCompanion(player, state, elapsed);
        else
        {
            state.companionLost = 0;
            ClearCompanion(player);
        }

        if (Active(player, Revelations) && Done(player, Revelations, 90621))
        {
            if (!Done(player, Revelations, 112175) && !player->GetVehicle() && !player->isInFlight() && !player->IsFlying())
            {
                Creature* leader = player->FindNearestCreature(89362, 15.0f);
                if (!leader)
                    leader = player->FindNearestCreature(101927, 15.0f);
                if (leader && player->IsWithinLOSInMap(leader))
                    player->KilledMonsterCredit(112175);
            }
        }
        UpdateRide(player, state, elapsed);
        if (!relevant)
            states.erase(player->GetGUID());
    }
};

void AddSC_faronaar_chain()
{
    RegisterCreatureAI(npc_illidari_stand_leader);
    RegisterCreatureAI(npc_faronaar_personal_actor);
    RegisterCreatureAI(npc_faronaar_stellagosa_ride);
    RegisterSpellScript(spell_faronaar_stellagosa_ride);
    new go_faronaar_objective();
    new player_faronaar_chain();
}
