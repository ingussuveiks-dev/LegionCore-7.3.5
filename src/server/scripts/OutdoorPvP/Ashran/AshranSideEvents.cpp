#include "AshranSideEvents.hpp"
#include "CombatAI.h"
#include "GameObject.h"
#include "Map.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "WorldSession.h"
#include "Packets/WorldStatePackets.h"
#include <algorithm>

namespace
{
constexpr uint32 Quarry = 7275;
constexpr uint32 BurialGrounds = 7311;
constexpr uint32 BrutesRise = 7201;
constexpr uint32 AshranMine = 7548;
constexpr uint32 EmpoweredOre = 233143;
constexpr uint32 DroppedOre = 233168;
constexpr uint32 CarryingOre = 166579;
constexpr uint32 RisenSpirit = 81225;
constexpr uint32 WanderingSpirit = 165112;
constexpr uint32 CaptureButton = 177583;
constexpr uint32 CapturedSpirits = 177585;
constexpr uint32 Windwraith = 91919;
constexpr uint32 Rukmaz = 94113;
constexpr uint32 RedemptionMark = 186312;
constexpr uint32 CommonVictory = 95099;
constexpr uint32 EventLength = 30 * MINUTE * IN_MILLISECONDS;
constexpr uint32 RespawnDelay = 20 * IN_MILLISECONDS;
constexpr uint32 DropLifetime = 30 * IN_MILLISECONDS;
constexpr uint32 Pulse = IN_MILLISECONDS;

struct Rules
{
    uint8 Id;
    uint32 Area;
    char const* Name;
    uint32 Goal;
    uint32 Credit;
    uint32 EnableState;
    uint32 AllianceState;
    uint32 HordeState;
    uint32 CarrySpell;
};

constexpr Rules Events[] =
{
    { EventCollectEmpoweredOre, Quarry, "Collect Empowered Ore", 20, 94266,
        WorldStateEnableOreCollection, WorldStateOreCollectedAlliance, WorldStateOreCollectedHorde, CarryingOre },
    { EventRisenSpirits, BurialGrounds, "Risen Spirits", 20, 94265,
        WorldStateRisenSpiritsCaptureEnabled, WorldStateRisenSpiritsCapturedAlliance, WorldStateRisenSpiritsCapturedHorde, CapturedSpirits },
    { EventOgreFires, BrutesRise, "Ogre Fires", 1500, 94269,
        WorldStateFiresScoringEnabled, WorldStateFiresScoringAlliance, WorldStateFiresScoringHorde, 0 },
    { EventAshranExcavation, AshranMine, "Ashran Excavation", 30, 94267, 10287, 10290, 10291, RedemptionMark }
};

size_t EventIndex(uint8 event)
{
    return event == EventAshranExcavation ? 3 : event - EventCollectEmpoweredOre;
}

Rules const& For(uint8 event) { return Events[EventIndex(event)]; }

bool InArea(uint32 area, uint8 event)
{
    // Client WMO phase/name variants of the excavation, breach and vault.
    return area == For(event).Area || (event == EventAshranExcavation && area >= 7549 && area <= 7553);
}

AshranSideEvents* Controller(Player const& player)
{
    if (player.GetMapId() != AshranMapID)
        return nullptr;
    if (auto* battle = dynamic_cast<OutdoorPvPAshran*>(player.GetOutdoorPvP()))
        return &battle->SideEvents();
    return nullptr;
}
}

// The quarry and burial placements are walkable points from map 1191. The
// excavation placements follow WMO 9717, including group 46102 for Rukmaz.
AshranSideEvents::Site const AshranSideEvents::Ore[12] =
{
    { 82718, {4046.31f, -4379.47f, 56.71f, 5.80f} },
    { 82719, {4191.20f, -4509.92f, 63.89f, 2.67f} },
    { EmpoweredOre, {4109.16f, -4394.93f, 36.53f} },
    { EmpoweredOre, {4115.80f, -4416.27f, 36.53f} },
    { EmpoweredOre, {4123.91f, -4530.40f, 39.11f} },
    { EmpoweredOre, {4144.09f, -4501.96f, 41.77f} },
    { EmpoweredOre, {4162.49f, -4471.91f, 42.22f} },
    { EmpoweredOre, {4170.61f, -4382.83f, 49.38f} },
    { EmpoweredOre, {4075.73f, -4442.87f, 36.13f} },
    { EmpoweredOre, {4163.67f, -4464.47f, 39.46f} },
    { EmpoweredOre, {4094.20f, -4474.33f, 41.59f} },
    { EmpoweredOre, {4149.33f, -4405.33f, 45.19f} }
};

AshranSideEvents::Site const AshranSideEvents::Spirits[12] =
{
    { RisenSpirit, {4232.60f, -3904.40f, 2.33f} }, { RisenSpirit, {4266.33f, -3883.93f, 2.06f} },
    { RisenSpirit, {4300.21f, -3850.88f, 1.54f} }, { RisenSpirit, {4332.13f, -3907.53f, 14.86f} },
    { RisenSpirit, {4358.80f, -3965.20f, 24.73f} }, { RisenSpirit, {4391.11f, -3903.64f, 16.26f} },
    { RisenSpirit, {4424.40f, -3920.36f, 21.33f} }, { RisenSpirit, {4444.53f, -3970.87f, 24.19f} },
    { RisenSpirit, {4324.36f, -3956.36f, 22.66f} }, { RisenSpirit, {4361.78f, -4011.29f, 29.59f} },
    { RisenSpirit, {4266.31f, -3964.00f, 9.51f} }, { RisenSpirit, {4426.07f, -4000.40f, 22.53f} }
};

AshranSideEvents::Site const AshranSideEvents::Mine[12] =
{
    { Rukmaz, {4640.00f, -3956.33f, -61.61f, 3.14f} },
    { Windwraith, {4618.27f, -3976.67f, -61.67f} }, { Windwraith, {4682.67f, -3978.67f, -61.41f} },
    { Windwraith, {4705.95f, -3992.89f, -61.52f} }, { Windwraith, {4592.21f, -3937.23f, -61.87f} },
    { Windwraith, {4580.27f, -3971.20f, -61.54f} }, { Windwraith, {4480.18f, -4041.78f, -59.47f} },
    { Windwraith, {4389.87f, -3969.60f, -51.03f} }, { Windwraith, {4431.04f, -4057.71f, -36.65f} },
    { Windwraith, {4638.84f, -4130.22f, -42.50f} }, { Windwraith, {4672.53f, -4048.18f, -33.78f} },
    { Windwraith, {4522.31f, -4039.73f, -47.03f} }
};

// Native bonfires 238907, 238928, 238930, 238932 and 238934 on map 1191.
Position const AshranSideEvents::Fires[5] =
{
    {5071.68f, -4558.55f, 48.01f}, {4833.08f, -4378.59f, 47.13f}, {4918.15f, -4406.06f, 49.61f},
    {4904.89f, -4497.42f, 63.53f}, {4896.11f, -4578.70f, 77.23f}
};

bool AshranSideEvents::Handles(uint8 event)
{
    return (event >= EventCollectEmpoweredOre && event <= EventOgreFires) || event == EventAshranExcavation;
}

Map& AshranSideEvents::GetMap() const { return *_battle.m_map; }
AshranSideEvents::Event& AshranSideEvents::Get(uint8 event) { return _events[EventIndex(event)]; }
AshranSideEvents::Event const& AshranSideEvents::Get(uint8 event) const { return _events[EventIndex(event)]; }

bool AshranSideEvents::Eligible(Player const& player, uint8 event, bool alive) const
{
    TeamId const team = player.GetTeamId();
    return player.IsInWorld() && player.GetMap() == &GetMap() && team < TEAM_NEUTRAL &&
        _battle.m_PlayersInWar[team].count(player.GetGUID()) && !player.isGameMaster() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && (!alive || player.IsAlive()) && InArea(player.GetAreaId(), event);
}

bool AshranSideEvents::Near(WorldObject const& actor, WorldObject const& target, float distance) const
{
    return actor.IsWithinDistInMap(&target, distance) && actor.IsWithinLOSInMap(&target);
}

void AshranSideEvents::Announce(uint8 event, char const* suffix)
{
    for (auto const& roster : _battle.m_PlayersInWar)
        for (auto guid : roster)
            if (Player* player = ObjectAccessor::GetObjectInMap(guid, &GetMap(), static_cast<Player*>(nullptr)))
                player->GetSession()->SendNotification("%s %s", For(event).Name, suffix);
}

void AshranSideEvents::Warn(uint8 event) { Announce(event, "begins soon."); }

void AshranSideEvents::Start(uint8 event)
{
    Get(event).Time = EventLength;
    UpdateSpawns(event, 0);
    Broadcast(event);
    Announce(event, "has begun!");
}

void AshranSideEvents::RemoveSpawn(ObjectGuid guid)
{
    if (guid.IsEmpty())
        return;
    if (guid.IsGameObject())
    {
        if (GameObject* object = GetMap().GetGameObject(guid))
            object->Delete();
    }
    else if (Creature* creature = GetMap().GetCreature(guid))
        creature->DespawnOrUnsummon();
}

void AshranSideEvents::Stop(uint8 event)
{
    Event& state = Get(event);
    for (auto const& [guid, count] : state.Carry)
        if (Player* player = ObjectAccessor::GetObjectInMap(guid, &GetMap(), static_cast<Player*>(nullptr)))
            player->RemoveAura(For(event).CarrySpell, guid);
    for (Spawn const& spawn : state.Spawns)
        RemoveSpawn(spawn.Guid);
    if (event == EventCollectEmpoweredOre)
    {
        for (auto const& [guid, time] : _droppedOre)
            RemoveSpawn(guid);
        _droppedOre.clear();
    }
    if (event == EventOgreFires)
    {
        for (Fire const& fire : _fires)
            RemoveSpawn(fire.Banner);
        _fires = {};
    }
    if (event == EventRisenSpirits)
        for (auto const& roster : _battle.m_PlayersInWar)
            for (auto guid : roster)
                if (Player* player = ObjectAccessor::GetObjectInMap(guid, &GetMap(), static_cast<Player*>(nullptr)))
                    player->RemoveAura(CaptureButton, guid);
    state = {};
    Broadcast(event);
}

void AshranSideEvents::Retire(Spawn& spawn)
{
    ObjectGuid guid = spawn.Guid;
    spawn = { ObjectGuid::Empty, RespawnDelay };
    RemoveSpawn(guid);
}

AshranSideEvents::Spawn* AshranSideEvents::FindSpawn(uint8 event, ObjectGuid guid)
{
    if (!Get(event).Time || guid.IsEmpty())
        return nullptr;
    for (Spawn& spawn : Get(event).Spawns)
        if (spawn.Guid == guid)
            return &spawn;
    return nullptr;
}

void AshranSideEvents::UpdateSpawns(uint8 event, uint32 diff)
{
    if (event == EventOgreFires)
        return;

    Event& state = Get(event);
    Site const* sites = event == EventCollectEmpoweredOre ? Ore : event == EventRisenSpirits ? Spirits : Mine;
    for (size_t i = 0; i < state.Spawns.size(); ++i)
    {
        Spawn& spawn = state.Spawns[i];
        if (!spawn.Guid.IsEmpty())
        {
            if (spawn.Guid.IsGameObject() ? GetMap().GetGameObject(spawn.Guid) != nullptr :
                GetMap().GetCreature(spawn.Guid) != nullptr)
                continue;
            spawn = { ObjectGuid::Empty, RespawnDelay };
        }
        if (spawn.Delay > diff)
        {
            spawn.Delay -= diff;
            continue;
        }

        Site const& site = sites[i];
        if (site.Entry == EmpoweredOre)
        {
            if (GameObject* object = GetMap().SummonGameObject(site.Entry, site.Location, 0.f, 0.f, 0.f, 0.f, 1.f, EventLength / IN_MILLISECONDS))
                spawn.Guid = object->GetGUID();
        }
        else if (TempSummon* creature = GetMap().SummonCreature(site.Entry, site.Location))
        {
            creature->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
            if (site.Entry == Windwraith || site.Entry == RisenSpirit)
                creature->setFaction(14);
            if (site.Entry == RisenSpirit)
                creature->AddAura(WanderingSpirit, creature);
            if (site.Entry == Windwraith)
            {
                creature->SetReactState(REACT_AGGRESSIVE);
                creature->AIM_Initialize(new AggressorAI(creature));
            }
            else
                creature->SetReactState(REACT_PASSIVE);
            spawn.Guid = creature->GetGUID();
        }
        spawn.Delay = RespawnDelay;
    }
}

bool AshranSideEvents::CanCaptureSpirit(Player const& player, Creature const& spirit) const
{
    if (!Get(EventRisenSpirits).Time || spirit.GetEntry() != RisenSpirit || !spirit.IsAlive() || !spirit.HasAura(WanderingSpirit) ||
        !Eligible(player, EventRisenSpirits, true) || !player.HasAura(CaptureButton) ||
        !Near(player, spirit, 25.f) || !player.canSeeOrDetect(&spirit))
        return false;
    for (Spawn const& spawn : Get(EventRisenSpirits).Spawns)
        if (spawn.Guid == spirit.GetGUID())
            return true;
    return false;
}

void AshranSideEvents::CaptureSpirit(Player& player, Creature& spirit)
{
    if (!CanCaptureSpirit(player, spirit))
        return;
    Event& state = Get(EventRisenSpirits);
    uint8 count = 1;
    auto existing = state.Carry.find(player.GetGUID());
    if (existing != state.Carry.end())
        count += existing->second;

    if (!player.HasAura(CapturedSpirits, player.GetGUID()) && !player.AddAura(CapturedSpirits, &player))
        return;
    state.Carry[player.GetGUID()] = count;
    Retire(*FindSpawn(EventRisenSpirits, spirit.GetGUID()));
    Score(EventRisenSpirits, player.GetTeamId(), 1);
}

void AshranSideEvents::TakeOre(Player& player, GameObject& ore)
{
    constexpr uint8 event = EventCollectEmpoweredOre;
    Event& state = Get(event);
    if (!state.Time || !Eligible(player, event, true) || !ore.isSpawned() || player.IsMounted() || player.GetVehicle() ||
        ore.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
        !player.CanUseBattlegroundObject() || !Near(player, ore, ore.GetInteractionDistance()) ||
        !player.canSeeOrDetect(&ore) || player.HasAura(CarryingOre) || state.Carry.count(player.GetGUID()))
        return;

    Spawn* source = FindSpawn(event, ore.GetGUID());
    auto drop = _droppedOre.find(ore.GetGUID());
    if (!source && drop == _droppedOre.end())
        return;
    if (!player.AddAura(CarryingOre, &player))
        return;
    player.RemoveAurasByType(SPELL_AURA_MOD_STEALTH);
    player.RemoveAurasByType(SPELL_AURA_MOD_INVISIBILITY);
    state.Carry.emplace(player.GetGUID(), 1);
    if (source)
        Retire(*source);
    else
    {
        _droppedOre.erase(drop);
        ore.Delete();
    }
}

void AshranSideEvents::HandleKill(Player& player, Unit& victim)
{
    if (victim.IsAlive())
        return;
    if (victim.GetEntry() == RisenSpirit)
    {
        if (Spawn* spawn = FindSpawn(EventRisenSpirits, victim.GetGUID()))
            Retire(*spawn);
        return;
    }
    if (victim.GetEntry() != Windwraith)
        return;
    constexpr uint8 event = EventAshranExcavation;
    Spawn* spawn = FindSpawn(event, victim.GetGUID());
    if (!spawn)
        return;
    // Unit::Kill has resolved the player or pet/guardian owner. Retire the
    // actual victim before taking any path that could emit a second credit.
    spawn->Guid.Clear();
    spawn->Delay = RespawnDelay;
    if (Creature* creature = victim.ToCreature())
        creature->DespawnOrUnsummon(3 * IN_MILLISECONDS);
    if (!Eligible(player, event, true) || !player.IsWithinDistInMap(&victim, 80.f))
        return;
    auto& carry = Get(event).Carry;
    auto existing = carry.find(player.GetGUID());
    uint8 const count = existing == carry.end() ? 0 : existing->second;
    if (count < 10)
        if (Aura* aura = player.AddAura(RedemptionMark, &player, nullptr, count + 1))
        {
            aura->SetStackAmount(count + 1);
            carry[player.GetGUID()] = count + 1;
        }
}

void AshranSideEvents::Release(uint8 event, ObjectGuid guid, Player* player, bool dropOre)
{
    Event& state = Get(event);
    auto found = state.Carry.find(guid);
    if (found == state.Carry.end())
        return;
    uint8 const count = found->second;
    state.Carry.erase(found);
    if (player)
        player->RemoveAura(For(event).CarrySpell, guid);
    if (event == EventCollectEmpoweredOre && dropOre && player && InArea(player->GetAreaId(), event))
    {
        if (GameObject* drop = GetMap().SummonGameObject(DroppedOre, player->GetPosition(), 0.f, 0.f, 0.f, 0.f, 1.f, DropLifetime / IN_MILLISECONDS))
            _droppedOre.emplace(drop->GetGUID(), DropLifetime);
    }
    if (event == EventRisenSpirits)
    {
        // The carried spirits already count towards the total. Losing them
        // removes only this player's contribution.
        for (uint8 team = 0; team < TEAM_NEUTRAL; ++team)
            if (_battle.m_PlayersInWar[team].count(guid))
            {
                state.Scores[team] -= std::min(state.Scores[team], uint32(count));
                Broadcast(event);
                break;
            }
    }
}

void AshranSideEvents::Leave(Player& player, uint32 area, bool died)
{
    for (Rules const& rules : Events)
        if (Get(rules.Id).Time && (died || !area || (InArea(area, rules.Id) && !InArea(player.GetAreaId(), rules.Id))))
            Release(rules.Id, player.GetGUID(), &player, died);
    if (died || !area || (area == BurialGrounds && player.GetAreaId() != BurialGrounds))
        player.RemoveAura(CaptureButton, player.GetGUID());
}

void AshranSideEvents::Deposit(Player& player, uint8 event)
{
    Event& state = Get(event);
    auto found = state.Carry.find(player.GetGUID());
    if (found == state.Carry.end())
        return;
    TeamId const team = player.GetTeamId();
    size_t const receiver = event == EventAshranExcavation ? 0 : size_t(team);
    Creature* actor = GetMap().GetCreature(state.Spawns[receiver].Guid);
    if (!actor || !actor->IsAlive() || !Near(player, *actor, event == EventAshranExcavation ? 5.f : 7.f))
        return;

    uint8 const count = found->second;
    state.Carry.erase(found);
    player.RemoveAura(For(event).CarrySpell, player.GetGUID());
    Score(event, team, count);
}

void AshranSideEvents::UpdatePlayers(uint8 event)
{
    Event& state = Get(event);
    Rules const& rules = For(event);
    for (auto it = state.Carry.begin(); it != state.Carry.end();)
    {
        ObjectGuid guid = (it++)->first;
        Player* player = ObjectAccessor::GetObjectInMap(guid, &GetMap(), static_cast<Player*>(nullptr));
        if (!player || !Eligible(*player, event, true) || !player->HasAura(rules.CarrySpell, guid))
            Release(event, guid, player, player && !player->IsAlive());
    }

    for (auto const& roster : _battle.m_PlayersInWar)
        for (auto guid : roster)
        {
            Player* player = ObjectAccessor::GetObjectInMap(guid, &GetMap(), static_cast<Player*>(nullptr));
            if (!player)
                continue;
            bool const eligible = Eligible(*player, event, true);
            if (event == EventRisenSpirits)
            {
                if (eligible && !player->HasAura(CaptureButton, guid))
                    player->AddAura(CaptureButton, player);
                else if (!eligible)
                    player->RemoveAura(CaptureButton, guid);
            }
            else if (eligible)
            {
                Deposit(*player, event);
                if (!state.Time)
                    return;
            }
        }
}

void AshranSideEvents::UpdateBanner(size_t index)
{
    Fire& fire = _fires[index];
    RemoveSpawn(fire.Banner);
    fire.Banner.Clear();
    if (fire.Owner >= TEAM_NEUTRAL)
        return;

    Position const& location = Fires[index];
    uint32 const entry = g_CrossroadsBanners[fire.Owner][0].entry;
    if (GameObject* banner = GetMap().SummonGameObject(entry, location, 0.f, 0.f, 0.f, 0.f, 1.f, EventLength / IN_MILLISECONDS))
    {
        banner->SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE);
        fire.Banner = banner->GetGUID();
    }
}

void AshranSideEvents::UpdateFires()
{
    constexpr uint8 event = EventOgreFires;
    constexpr int32 full = 20;
    constexpr uint32 rates[] = {0, 1, 5, 10, 25, 50};
    uint32 controlled[TEAM_NEUTRAL]{};
    for (size_t i = 0; i < _fires.size(); ++i)
    {
        Position const& location = Fires[i];
        int32 present[TEAM_NEUTRAL]{};
        for (uint8 team = 0; team < TEAM_NEUTRAL; ++team)
            for (auto guid : _battle.m_PlayersInWar[team])
                if (Player* player = ObjectAccessor::GetObjectInMap(guid, &GetMap(), static_cast<Player*>(nullptr)))
                    if (Eligible(*player, event, true) && !player->IsFlying() &&
                        !player->HasAuraType(SPELL_AURA_MOD_STEALTH) && !player->HasAuraType(SPELL_AURA_MOD_INVISIBILITY) &&
                        player->GetExactDist(&location) <= 15.f && player->IsWithinLOS(location.GetPositionX(), location.GetPositionY(), location.GetPositionZ() + 1.f))
                        ++present[team];

        Fire& fire = _fires[i];
        TeamId const before = fire.Owner;
        int32 const pressure = std::clamp(present[TEAM_ALLIANCE] - present[TEAM_HORDE], -5, 5);
        fire.Progress = std::clamp(fire.Progress + pressure, -full, full);
        if (fire.Progress == full)
            fire.Owner = TEAM_ALLIANCE;
        else if (fire.Progress == -full)
            fire.Owner = TEAM_HORDE;
        else if ((fire.Owner == TEAM_ALLIANCE && fire.Progress <= 0) || (fire.Owner == TEAM_HORDE && fire.Progress >= 0))
            fire.Owner = TEAM_NEUTRAL;
        if (fire.Owner != before)
            UpdateBanner(i);
        if (fire.Owner < TEAM_NEUTRAL)
            ++controlled[fire.Owner];
    }

    Event& state = Get(event);
    for (uint8 team = 0; team < TEAM_NEUTRAL; ++team)
        state.Scores[team] += rates[controlled[team]];
    uint32 const alliance = state.Scores[TEAM_ALLIANCE];
    uint32 const horde = state.Scores[TEAM_HORDE];
    if (alliance != horde && std::max(alliance, horde) >= For(event).Goal)
        Finish(event, alliance > horde ? TEAM_ALLIANCE : TEAM_HORDE);
    else
        Broadcast(event);
}

void AshranSideEvents::Score(uint8 event, TeamId team, uint32 count)
{
    Event& state = Get(event);
    if (!state.Time || team >= TEAM_NEUTRAL)
        return;
    state.Scores[team] += count;
    if (state.Scores[team] >= For(event).Goal)
        Finish(event, team);
    else
        Broadcast(event);
}

void AshranSideEvents::Finish(uint8 event, TeamId team)
{
    _battle.EndEvent(event);
    Announce(event, team == TEAM_ALLIANCE ? "was won by the Alliance." : "was won by the Horde.");
    for (auto guid : _battle.m_PlayersInWar[team])
        if (Player* player = ObjectAccessor::GetObjectInMap(guid, &GetMap(), static_cast<Player*>(nullptr)))
            if (Eligible(*player, event, false) && player->GetTeamId() == team)
            {
                player->KilledMonsterCredit(CommonVictory);
                player->KilledMonsterCredit(For(event).Credit);
            }
}

void AshranSideEvents::Update(uint32 diff)
{
    _pulse += diff;
    if (_pulse < Pulse)
        return;
    uint32 const elapsed = _pulse;
    _pulse %= Pulse;

    for (auto it = _droppedOre.begin(); it != _droppedOre.end();)
        if (it->second <= elapsed || !GetMap().GetGameObject(it->first))
        {
            RemoveSpawn(it->first);
            it = _droppedOre.erase(it);
        }
        else
        {
            it->second -= elapsed;
            ++it;
        }

    for (Rules const& rules : Events)
    {
        uint8 const event = rules.Id;
        Event& state = Get(event);
        if (!state.Time)
            continue;
        if (state.Time <= elapsed)
        {
            _battle.EndEvent(event);
            continue;
        }
        state.Time -= elapsed;
        UpdateSpawns(event, elapsed);
        if (event == EventOgreFires)
            UpdateFires();
        else
            UpdatePlayers(event);
    }
}

template<class Visitor> void AshranSideEvents::VisitWorldStates(uint8 event, Visitor visit) const
{
    Event const& state = Get(event);
    Rules const& rules = For(event);
    visit(rules.EnableState, state.Time != 0);
    visit(rules.AllianceState, std::min(state.Scores[TEAM_ALLIANCE], rules.Goal));
    visit(rules.HordeState, std::min(state.Scores[TEAM_HORDE], rules.Goal));
    if (event == EventOgreFires)
    {
        visit(WorldStateFiresScoringMax, state.Time ? rules.Goal : 0);
        visit(WorldStateFiresControlledAlliance, std::count_if(_fires.begin(), _fires.end(), [](Fire const& f) { return f.Owner == TEAM_ALLIANCE; }));
        visit(WorldStateFiresControlledHorde, std::count_if(_fires.begin(), _fires.end(), [](Fire const& f) { return f.Owner == TEAM_HORDE; }));
    }
    if (event == EventAshranExcavation)
        visit(10292, state.Time ? rules.Goal : 0);
}

void AshranSideEvents::Broadcast(uint8 event)
{
    VisitWorldStates(event, [this](uint32 id, uint32 value) { _battle.SendUpdateWorldState(id, value); });
}

void AshranSideEvents::FillWorldStates(WorldPackets::WorldState::InitWorldStates& packet) const
{
    for (Rules const& rules : Events)
        VisitWorldStates(rules.Id, [&packet](uint32 id, uint32 value) { packet.Worldstates.emplace_back(id, int32(value)); });
}

void AshranSideEvents::RemoveWorldStates(Player& player) const
{
    for (Rules const& rules : Events)
        VisitWorldStates(rules.Id, [&player](uint32 id, uint32) { player.SendUpdateWorldState(id, 0); });
}

class go_ashran_empowered_ore : public GameObjectScript
{
public:
    go_ashran_empowered_ore() : GameObjectScript("go_ashran_empowered_ore") { }

    bool OnGossipHello(Player* player, GameObject* ore) override
    {
        if (ore->GetMapId() != AshranMapID)
            return false;
        if (AshranSideEvents* events = Controller(*player))
            events->TakeOre(*player, *ore);
        return true;
    }
};

class spell_ashran_capture_risen_spirit : public SpellScriptLoader
{
public:
    spell_ashran_capture_risen_spirit() : SpellScriptLoader("spell_ashran_capture_risen_spirit") { }

    class Cast : public SpellScript
    {
        PrepareSpellScript(Cast);

        SpellCastResult Check()
        {
            Player* player = GetCaster()->ToPlayer();
            Unit* target = GetExplTargetUnit();
            if (player && target && target->IsCreature())
                if (AshranSideEvents* events = Controller(*player))
                    if (events->CanCaptureSpirit(*player, *target->ToCreature()))
                        return SPELL_CAST_OK;
            return SPELL_FAILED_BAD_TARGETS;
        }

        void Register() override { OnCheckCast += SpellCheckCastFn(Cast::Check); }
    };

    class Channel : public AuraScript
    {
        PrepareAuraScript(Channel);

        void Complete(AuraEffect const*, AuraEffectHandleModes)
        {
            if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
                return;
            Unit* caster = GetCaster();
            Player* player = caster ? caster->ToPlayer() : nullptr;
            Creature* spirit = GetTarget()->ToCreature();
            if (player && spirit)
                if (AshranSideEvents* events = Controller(*player))
                    events->CaptureSpirit(*player, *spirit);
        }

        void Register() override
        {
            AfterEffectRemove += AuraEffectRemoveFn(Channel::Complete, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL);
        }
    };

    SpellScript* GetSpellScript() const override { return new Cast(); }
    AuraScript* GetAuraScript() const override { return new Channel(); }
};

void AddSC_AshranSideEvents()
{
    new go_ashran_empowered_ore();
    new spell_ashran_capture_risen_spirit();
}
