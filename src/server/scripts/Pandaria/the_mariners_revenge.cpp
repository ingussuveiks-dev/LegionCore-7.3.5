#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <array>

namespace
{
constexpr uint32 MapId = 870;
constexpr uint32 QuestId = 31190;
constexpr uint32 Captain = 63317;
constexpr uint64 CaptainSpawn = 235855;
constexpr uint32 Soggy = 64378;
constexpr uint32 DockCaptain = 64379;
constexpr uint32 Boat = 64350;
constexpr uint32 Cannon = 64235;
constexpr uint32 Jiao = 63330;
constexpr uint32 SummonBoat = 125319;
constexpr uint32 SummonCaptain = 125709;
constexpr uint32 BoatController = 125685;
constexpr uint32 SummonJiao = 131805;
constexpr uint32 RideCannon = 125750;
constexpr uint32 Harpoon = 125243;
constexpr uint32 Strike = 125245;
constexpr uint32 Wounded = 130771;
constexpr uint32 Fade = 131818;
constexpr uint32 Lifetime = 480000;
constexpr uint32 CallsToLaunch = 1700;
constexpr uint8 RequiredHits = 20;
constexpr int8 CannonSeat = 0;
constexpr int8 CaptainSeat = 1;
constexpr int8 OperatorSeat = 0;

std::array<uint32, 4> const WeakPoints{64222, 64228, 64229, 64230};
std::array<uint32, 4> const Confirmations{125246, 125308, 125309, 125328};
std::array<uint32, 4> const Wounds{125776, 125777, 125778, 125779};
// The original quest POI marks the southern dock (-1293, 3112).
Position const Dock{-1293.0f, 3112.0f, 0.523f, 2.55f};
Position const Launch{-1299.0f, 3116.0f, 0.12f, 2.10f};
Position const Leviathan{-1416.92f, 3217.34f, 11.0f, 0.0f};
Position const Approach{-1361.92f, 3217.34f, 0.12f, 1.57f};
std::array<Position, 4> const SeaLane{{Launch, {-1312.0f, 3116.0f, 0.12f}, {-1340.0f, 3190.0f, 0.12f}, Approach}};
constexpr float OrbitRadius = 55.0f;
constexpr float Turn = float(2.0 * M_PI);

bool AtSea(Player& player)
{
    return player.GetMapId() == MapId && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && !player.isInFlight();
}

bool NeedsVoyage(Player& player)
{
    return AtSea(player) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

bool Owns(Player const& player, WorldObject const& actor)
{
    auto const scope = actor.GetQuestObjectScope().lock();
    return scope && scope->Owner == player.GetGUID() && !actor.IsQuestObjectExpired();
}

bool SameVoyage(WorldObject const& first, WorldObject const& second)
{
    auto const scope = first.GetQuestObjectScope().lock();
    return scope && scope == second.GetQuestObjectScope().lock() && !first.IsQuestObjectExpired() &&
        !second.IsQuestObjectExpired();
}

Creature* Passenger(Creature& vehicle, int8 seat)
{
    auto* kit = vehicle.GetVehicleKit();
    auto* unit = kit ? kit->GetPassenger(seat) : nullptr;
    return unit ? unit->ToCreature() : nullptr;
}

Player* Operator(Creature& cannon)
{
    auto* kit = cannon.GetVehicleKit();
    auto* unit = kit ? kit->GetPassenger(OperatorSeat) : nullptr;
    return unit ? unit->ToPlayer() : nullptr;
}

void Speak(Creature& captain, Player& player, uint8 group)
{
    sCreatureTextMgr->SendChat(&captain, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
}

TempSummon* Publish(Player& player, uint32 entry, uint32 spell, Position const& position)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(719);
    if (!properties)
        return nullptr;

    auto* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    player.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(position);
    actor->SetCreatorGUID(player.GetGUID());
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    if (entry == Boat || entry == Jiao)
        actor->SetDisableGravity(true);
    if (entry == DockCaptain)
    {
        actor->setFaction(35);
        actor->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
    }
    actor->setActive(true);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    auto* result = actor.release();
    result->InitSummon();
    return result;
}

bool InstallPassenger(Creature& parent, uint32 entry, int8 seat)
{
    auto* kit = parent.GetVehicleKit();
    if (!kit || !kit->HasEmptySeat(seat))
        return false;
    auto* accessory = parent.GetMap()->SummonCreature(entry, parent, nullptr, Lifetime, &parent);
    if (!accessory)
        return false;
    if (!SameVoyage(parent, *accessory))
    {
        accessory->DespawnOrUnsummon();
        return false;
    }
    accessory->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    accessory->AddUnitTypeMask(UNIT_MASK_ACCESSORY);
    accessory->SetReactState(REACT_PASSIVE);
    accessory->EnterVehicle(&parent, seat);
    return true;
}

void ReturnToPier(Player& player)
{
    if (player.GetMapId() == MapId && player.IsAlive() && !player.HasPendingTeleport())
    {
        if (player.GetVehicle())
            player.ExitVehicle();
        player.CastSpell(&player, Fade, true);
        player.NearTeleportTo(Dock.GetPositionX(), Dock.GetPositionY(), Dock.GetPositionZ(), Dock.GetOrientation());
    }
    player.RemoveAurasDueToSpell(BoatController);
    player.RemoveAurasDueToSpell(RideCannon);
}

bool WalkToPier(Creature& captain)
{
    captain.GetMap()->LoadGrid(Dock.GetPositionX(), Dock.GetPositionY());
    PathGenerator path(&captain);
    path.SetPathLengthLimit(250.0f);
    if (!path.CalculatePath(Dock) || path.GetPathType() != PATHFIND_NORMAL || path.GetPath().size() < 2)
        return false;
    Movement::MoveSplineInit walk(captain);
    walk.MovebyPath(path.GetPath());
    walk.SetWalk(false);
    return walk.Launch() > 0;
}

void SailTo(Creature& boat, Position const& destination, float speed)
{
    Movement::MoveSplineInit move(boat);
    move.MoveTo(destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(), false);
    move.SetVelocity(speed);
    move.Launch();
}

void SailAroundJiao(Creature& boat)
{
    Movement::PointsArray points;
    for (uint8 point = 0; point < 24; ++point)
    {
        float const angle = point * (Turn / 24.0f);
        points.emplace_back(Leviathan.GetPositionX() + OrbitRadius * std::cos(angle),
            Leviathan.GetPositionY() + OrbitRadius * std::sin(angle), Approach.GetPositionZ());
    }
    Movement::MoveSplineInit circle(boat);
    circle.MovebyPath(points);
    circle.SetSmooth();
    circle.SetCyclic();
    circle.SetVelocity(8.5f);
    circle.Launch();
}

void SailThroughLane(Creature& boat, bool inbound)
{
    Movement::PointsArray points{{boat.GetPositionX(), boat.GetPositionY(), boat.GetPositionZ()}};
    auto append = [&points](Position const& point) {
        points.emplace_back(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
    };
    if (inbound)
    {
        float angle = Leviathan.GetAngle(&boat);
        if (angle > 0.015f)
            for (angle += Turn / 24.0f; angle < Turn; angle += Turn / 24.0f)
                points.emplace_back(Leviathan.GetPositionX() + OrbitRadius * std::cos(angle),
                    Leviathan.GetPositionY() + OrbitRadius * std::sin(angle), Approach.GetPositionZ());
        std::for_each(SeaLane.rbegin(), SeaLane.rend(), append);
    }
    else
        std::for_each(SeaLane.begin() + 1, SeaLane.end(), append);

    Movement::MoveSplineInit lane(boat);
    lane.MovebyPath(points);
    lane.SetVelocity(25.0f);
    lane.Launch();
}

class MarinerBoatAI : public ScriptedAI
{
public:
    explicit MarinerBoatAI(Creature* boat) : ScriptedAI(boat) { }

    bool PrepareCaptain(Player& player, Creature* original)
    {
        if (original)
            if (auto* guide = Publish(player, Soggy, SummonCaptain, original->GetPosition()))
            {
                Speak(*guide, player, 0);
                if (WalkToPier(*guide))
                {
                    _guide = guide->GetGUID();
                    return true;
                }
                guide->DespawnOrUnsummon();
            }
        return InstallPassenger(*me, Soggy, CaptainSeat);
    }

    void OnSpellClick(Unit* clicker) override
    {
        auto* player = clicker ? clicker->ToPlayer() : nullptr;
        auto* cannon = Passenger(*me, CannonSeat);
        if (_stage != Stage::Dock || !player || !NeedsVoyage(*player) || player->GetVehicle() ||
            !Owns(*player, *me) || !player->InSamePhase(me) || !player->IsWithinDistInMap(me, 12.0f) ||
            !player->IsWithinLOSInMap(me) || !cannon || !Passenger(*me, CaptainSeat) || !SameVoyage(*me, *cannon) ||
            !cannon->GetVehicleKit() || !cannon->GetVehicleKit()->HasEmptySeat(OperatorSeat))
            return;

        player->CastSpell(cannon, RideCannon, true);
    }

    bool CanFire(Player& player, Creature& cannon) const
    {
        return _stage == Stage::Circle && &cannon == Passenger(*me, CannonSeat) &&
            Operator(cannon) == &player && player.GetVehicleBase() == &cannon && NeedsVoyage(player) &&
            Owns(player, *me) && SameVoyage(*me, cannon);
    }

    bool CanHit(Player& player, Creature& cannon, Creature& weakPoint) const
    {
        return CanFire(player, cannon) && weakPoint.IsAlive() && weakPoint.GetVehicleBase() &&
            weakPoint.GetVehicleBase() == me->GetMap()->GetCreature(_jiao) &&
            SameVoyage(*me, weakPoint) && cannon.IsWithinDistInMap(&weakPoint, 300.0f) &&
            cannon.IsWithinLOSInMap(&weakPoint) &&
            std::find(WeakPoints.begin(), WeakPoints.end(), weakPoint.GetEntry()) != WeakPoints.end();
    }

    void Hit(Player& player, Creature& cannon, Creature& weakPoint)
    {
        if (!CanHit(player, cannon, weakPoint) || player.GetQuestObjectiveData(QuestId, weakPoint.GetEntry()) >= RequiredHits)
            return;

        auto const index = std::find(WeakPoints.begin(), WeakPoints.end(), weakPoint.GetEntry()) - WeakPoints.begin();
        player.KilledMonsterCredit(weakPoint.GetEntry());
        weakPoint.CastSpell(&weakPoint, Confirmations[index], true);
        if (player.GetQuestObjectiveData(QuestId, weakPoint.GetEntry()) == RequiredHits)
        {
            weakPoint.CastSpell(weakPoint.GetVehicleBase(), Wounds[index], true);
            if (auto* captain = Passenger(*me, CaptainSeat))
                Speak(*captain, player, 7 + index);
        }
        if (std::all_of(WeakPoints.begin(), WeakPoints.end(), [&player](uint32 entry) {
            return player.GetQuestObjectiveData(QuestId, entry) == RequiredHits;
        }))
            _stage = Stage::Victory;
    }

    void UpdateLifecycle(uint32 diff) override
    {
        auto* summon = me->ToTempSummon();
        auto* player = summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
        if (_stage == Stage::Dock)
        {
            SeatCaptain();
            if (auto* cannon = Passenger(*me, CannonSeat))
                if (player && Operator(*cannon) == player && player->GetVehicleBase() == cannon)
                    Depart(*player);
            return;
        }

        auto* cannon = Passenger(*me, CannonSeat);
        if (!player || !AtSea(*player) || !Owns(*player, *me) || !cannon || Operator(*cannon) != player)
        {
            Finish(player, false);
            return;
        }

        switch (_stage)
        {
            case Stage::Outbound:
                GiveInstructions(*player, diff);
                if (me->movespline->Finalized())
                {
                    if (me->GetExactDist(Approach) > 3.0f)
                    {
                        Finish(player, false);
                        return;
                    }
                    auto* beast = me->GetMap()->GetCreature(_jiao);
                    if (!beast)
                    {
                        Finish(player, false);
                        return;
                    }
                    for (int8 seat = 0; seat < int8(WeakPoints.size()); ++seat)
                        if (auto* point = Passenger(*beast, seat); point && player->GetQuestObjectiveData(QuestId, point->GetEntry()) == RequiredHits)
                            point->CastSpell(beast, Wounds[seat], true);
                    SailAroundJiao(*me);
                    _stage = Stage::Circle;
                }
                break;
            case Stage::Victory:
                StartRetreat(*player, diff);
                break;
            case Stage::Inbound:
                GiveFarewell(*player, diff);
                if (me->movespline->Finalized())
                    Finish(player, me->GetExactDist(Launch) < 3.0f);
                break;
            default:
                break;
        }
    }

private:
    enum class Stage { Dock, Outbound, Circle, Victory, Inbound };

    void SeatCaptain()
    {
        if (_guide.IsEmpty())
            return;
        auto* captain = me->GetMap()->GetCreature(_guide);
        if (captain && !captain->movespline->Finalized())
            return;
        _guide.Clear();
        if (captain && !captain->IsDespawn() && SameVoyage(*me, *captain) && captain->GetExactDist(Dock) < 3.0f)
        {
            captain->AddUnitTypeMask(UNIT_MASK_ACCESSORY);
            captain->EnterVehicle(me, CaptainSeat);
            return;
        }
        if (captain)
            captain->DespawnOrUnsummon();
        if (!InstallPassenger(*me, Soggy, CaptainSeat))
            me->DespawnOrUnsummon();
    }

    void Depart(Player& player)
    {
        auto* beast = Publish(player, Jiao, SummonJiao, Leviathan);
        if (!beast)
        {
            Finish(&player, false);
            return;
        }
        _jiao = beast->GetGUID();
        for (int8 seat = 0; seat < int8(WeakPoints.size()); ++seat)
            if (!InstallPassenger(*beast, WeakPoints[seat], seat))
            {
                Finish(&player, false);
                return;
            }
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        player.CastSpell(&player, BoatController, true);
        SailThroughLane(*me, false);
        _stage = Stage::Outbound;
    }

    bool DialogueReady(uint32 diff)
    {
        if (_delay > diff)
        {
            _delay -= diff;
            return false;
        }
        return true;
    }

    void GiveInstructions(Player& player, uint32 diff)
    {
        if (_line < 4 && DialogueReady(diff))
        {
            if (auto* captain = Passenger(*me, CaptainSeat))
                Speak(*captain, player, 1 + _line);
            ++_line;
            _delay = CallsToLaunch;
        }
    }

    void StartRetreat(Player& player, uint32 diff)
    {
        if (!DialogueReady(diff))
            return;
        auto* captain = Passenger(*me, CaptainSeat);
        if (_victoryLine < 2)
        {
            if (captain)
                Speak(*captain, player, 5 + _victoryLine);
            ++_victoryLine;
            _delay = 1800;
            return;
        }

        if (auto* beast = me->GetMap()->GetCreature(_jiao))
        {
            beast->CastSpell(beast, Wounded, true);
            SailTo(*beast, Position{-1490.0f, 3217.34f, -12.0f}, 9.5f);
        }
        SailThroughLane(*me, true);
        _stage = Stage::Inbound;
        _delay = 1600;
    }

    void GiveFarewell(Player& player, uint32 diff)
    {
        if (_victoryLine < 5 && DialogueReady(diff))
        {
            if (auto* captain = Passenger(*me, CaptainSeat))
                Speak(*captain, player, 9 + _victoryLine);
            ++_victoryLine;
            _delay = 2400;
        }
    }

    void Finish(Player* player, bool completed)
    {
        if (auto* beast = me->GetMap()->GetCreature(_jiao))
            beast->DespawnOrUnsummon();
        if (player && player->HasAura(BoatController))
        {
            ReturnToPier(*player);
            if (completed && player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE)
                Publish(*player, DockCaptain, SummonCaptain, Dock);
        }
        me->DespawnOrUnsummon();
    }

    Stage _stage = Stage::Dock;
    ObjectGuid _guide;
    ObjectGuid _jiao;
    uint32 _delay = 0;
    uint8 _line = 0;
    uint8 _victoryLine = 0;
};

Creature* FindBoat(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Boat))
        if (auto* boat = player.GetMap()->GetCreature(guid); boat && !boat->IsDespawn() && Owns(player, *boat))
            return boat;
    return nullptr;
}

void OfferBoat(Player& player, Creature* original)
{
    if (!NeedsVoyage(player) || player.GetVehicle() || FindBoat(player))
        return;
    auto* boat = Publish(player, Boat, SummonBoat, Launch);
    if (!boat)
        return;
    auto* ai = dynamic_cast<MarinerBoatAI*>(boat->AI());
    if (!ai || !InstallPassenger(*boat, Cannon, CannonSeat) || !ai->PrepareCaptain(player, original))
        boat->DespawnOrUnsummon();
}

class npc_mariners_revenge : public CreatureScript
{
public:
    npc_mariners_revenge() : CreatureScript("npc_mariners_revenge") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (actor->GetMapId() == MapId && actor->GetEntry() == Boat && actor->HasQuestObjectScope())
            return new MarinerBoatAI(actor);
        return new ScriptedAI(actor);
    }

    bool OnQuestAccept(Player* player, Creature* captain, Quest const* quest) override
    {
        if (captain->GetMapId() == MapId && captain->GetEntry() == Captain && captain->GetDBTableGUIDLow() == CaptainSpawn &&
            quest->GetQuestId() == QuestId)
            OfferBoat(*player, captain);
        return false;
    }
};

class player_mariners_revenge : public PlayerScript
{
public:
    player_mariners_revenge() : PlayerScript("player_mariners_revenge") { }

    void OnUpdate(Player* player, uint32) override
    {
        if (player->HasAura(BoatController) && (!player->GetVehicle() || !FindBoat(*player)))
            ReturnToPier(*player);
        else if (NeedsVoyage(*player) && !player->GetVehicle() && player->GetExactDist(Dock) < 18.0f)
            OfferBoat(*player, nullptr);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (player->HasAura(BoatController))
            ReturnToPier(*player);
    }
};

MarinerBoatAI* ControlledBoat(Creature* cannon, Player*& player)
{
    if (!cannon || cannon->GetEntry() != Cannon || cannon->GetMapId() != MapId)
        return nullptr;
    auto* hull = cannon->GetVehicleBase();
    auto* boat = hull ? hull->ToCreature() : nullptr;
    auto* ai = boat && boat->GetEntry() == Boat ? dynamic_cast<MarinerBoatAI*>(boat->AI()) : nullptr;
    player = Operator(*cannon);
    return ai && player && ai->CanFire(*player, *cannon) ? ai : nullptr;
}

class spell_mariner_launch_harpoon : public SpellScript
{
    PrepareSpellScript(spell_mariner_launch_harpoon);

    SpellCastResult Check()
    {
        Player* player = nullptr;
        return GetExplTargetDest() && ControlledBoat(GetCaster()->ToCreature(), player) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_mariner_launch_harpoon::Check);
    }
};

class spell_mariner_harpoon_impact : public SpellScript
{
    PrepareSpellScript(spell_mariner_harpoon_impact);

    void Select(std::list<WorldObject*>& targets)
    {
        Player* player = nullptr;
        auto* cannon = GetCaster()->ToCreature();
        auto* boat = ControlledBoat(cannon, player);
        auto const* impact = GetExplTargetDest();
        if (!boat || !impact)
        {
            targets.clear();
            return;
        }

        Creature* closest = nullptr;
        float distance = 6.0f;
        for (auto* target : targets)
            if (auto* weakPoint = target->ToCreature(); weakPoint && boat->CanHit(*player, *cannon, *weakPoint))
            {
                float const candidate = weakPoint->GetExactDist(*impact);
                if (candidate < distance)
                {
                    closest = weakPoint;
                    distance = candidate;
                }
            }
        targets.clear();
        if (closest)
            targets.push_back(closest);
    }

    void Count(SpellEffIndex)
    {
        Player* player = nullptr;
        auto* cannon = GetCaster()->ToCreature();
        auto* boat = ControlledBoat(cannon, player);
        if (auto* weakPoint = GetHitCreature(); boat && weakPoint)
            boat->Hit(*player, *cannon, *weakPoint);
    }

    void KeepTarget(SpellEffIndex effect)
    {
        if (GetCaster()->GetEntry() == Cannon && GetCaster()->GetMapId() == MapId)
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mariner_harpoon_impact::Select, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mariner_harpoon_impact::Select, EFFECT_1, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_mariner_harpoon_impact::Count, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_mariner_harpoon_impact::KeepTarget, EFFECT_1, SPELL_EFFECT_DAMAGE_FROM_MAX_HEALTH_PCT);
    }
};

class spell_mariner_wound_jiao : public SpellScript
{
    PrepareSpellScript(spell_mariner_wound_jiao);

    void Select(WorldObject*& target)
    {
        auto* point = GetCaster()->ToCreature();
        auto* beast = point ? point->GetVehicleBase() : nullptr;
        if (point && beast && beast->GetEntry() == Jiao && beast->GetGUID() == GetOriginalTargetGUID() &&
            point->GetMapId() == MapId && SameVoyage(*point, *beast))
            target = beast;
        else
            target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mariner_wound_jiao::Select, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};
}

void AddSC_the_mariners_revenge()
{
    new npc_mariners_revenge();
    new player_mariners_revenge();
    RegisterSpellScript(spell_mariner_launch_harpoon);
    RegisterSpellScript(spell_mariner_harpoon_impact);
    RegisterSpellScript(spell_mariner_wound_jiao);
}
