#include "DB2Stores.h"
#include "GossipDef.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "XarilBombingRun.h"
#include <array>

namespace
{
using namespace XarilBombingRun;
constexpr uint32 CaveXaril = 63606, HubXaril = 62151;
constexpr uint64 CaveSpawn = 372220, HubSpawn = 239706;
constexpr uint32 FlyerVehicle = 2325, FlyerProperties = 3267;
constexpr uint32 SerumImpact = 126310, Reaction = 128620;
constexpr uint32 FlightMenu = 54897, FlightOption = 1;
constexpr uint32 Lifetime = 720000, RespawnDelay = 18000;
constexpr uint32 TargetUpdateInterval = 1000;
constexpr int32 BeginReturn = 1;
constexpr int8 PassengerSeat = 0;
Position const Chamber{-93.43f, 4423.66f, 53.9816f};
Position const Ledge{-87.56f, 4605.67f, 80.219f};
Position const Hub{125.0f, 3230.0f, 215.649f, 4.9f};

// Heights retain clearance above the terrain around the temple.
std::array<Position, 5> const HubRail{{
    {125,3230,340}, {160,3450,370}, {240,3750,470}, {270,4090,530}, {560,4410,380}
}};
std::array<Position, 5> const LedgeRail{{
    {-87.56f,4605.67f,135}, {112,4590,310}, {300,4670,310}, {480,4690,330}, {560,4410,380}
}};

struct Encampment
{
    Position Flight;
    uint32 Heavy;
};

std::array<Encampment, 6> const Camps{{
    {{560,4410,280},63637}, {{520,4480,270},63625}, {{600,4480,260},65513},
    {{660,4550,210},63637}, {{815,4460,190},63625}, {{730,4435,230},65513}
}};
constexpr size_t TargetsPerCamp = 11;

bool AtLocation(Player& player)
{
    return player.GetMapId() == Pandaria && player.IsAlive() && player.CanContact() &&
        !player.IsSpectator() && !player.isInFlight() && !player.HasPendingTeleport();
}

bool AtXaril(Player& player, Creature const& source)
{
    return AtLocation(player) && !player.GetVehicle() && source.GetMap() == player.GetMap() &&
        source.IsAlive() && player.InSamePhase(&source) && player.canSeeOrDetect(&source) &&
        player.IsWithinDistInMap(&source, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&source);
}

bool IsCaveXaril(Creature const& source)
{
    return source.GetEntry() == CaveXaril && source.GetDBTableGUIDLow() == CaveSpawn;
}

bool IsHubXaril(Creature const& source)
{
    return source.GetEntry() == HubXaril && source.GetDBTableGUIDLow() == HubSpawn;
}

uint32 FlightQuest(Player& player, Creature const& source)
{
    if (!AtXaril(player, source))
        return 0;
    // The hub also lets characters with the earlier accepted story quest resume.
    if ((IsCaveXaril(source) || IsHubXaril(source)) && player.GetQuestStatus(Story) == QUEST_STATUS_INCOMPLETE)
        return Story;
    if (IsHubXaril(source) && player.GetQuestStatus(Daily) == QUEST_STATUS_INCOMPLETE)
        return Daily;
    return 0;
}

TempSummon* Publish(Player& player, uint32 quest, uint32 entry, Position const& position, Creature* aircraft = nullptr)
{
    bool const flyer = !aircraft;
    auto const* properties = flyer ? sSummonPropertiesStore.LookupEntry(FlyerProperties) : nullptr;
    if (flyer && !properties)
        return nullptr;
    auto* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, flyer ? &player : nullptr, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            entry, flyer ? FlyerVehicle : 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(),
            position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    player.BindQuestObject(quest, actor.get(), !flyer);
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(position);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetReactState(REACT_PASSIVE);
    if (flyer)
    {
        actor->setFaction(player.getFaction());
        actor->SetCanFly(true);
        actor->SetDisableGravity(true);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, quest == Story ? StorySummon : DailySummon);
        actor->setActive(true);
    }
    else
    {
        actor->SetCreatorGUID(aircraft->GetGUID());
        actor->setFaction(14);
        actor->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    auto* published = actor.release();
    published->InitSummon();
    return published;
}

void Append(Movement::PointsArray& points, Position const& site)
{
    points.emplace_back(site.GetPositionX(), site.GetPositionY(), site.GetPositionZ());
}

class npc_xaril_questgiver : public CreatureScript
{
public:
    npc_xaril_questgiver() : CreatureScript("npc_xaril_questgiver") { }

    CreatureAI* GetAI(Creature* source) const override
    {
        if (source->GetEntry() == CaveXaril)
            return new SmartAI(source);
        return new ScriptedAI(source);
    }

    bool OnGossipHello(Player* player, Creature* source) override
    {
        if (!FlightQuest(*player, *source))
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(source->GetGUID());
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(FlightMenu);
        menu.AddMenuItem(FlightMenu, 0, FlightMenu, FlightOption);
        player->PlayerTalkClass->SendGossipMenu(player->GetGossipTextId(source), source->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* source, uint32 sender, uint32 action) override
    {
        if (sender != FlightMenu || action != FlightOption)
            return false;
        if (uint32 const quest = FlightQuest(*player, *source))
        {
            player->PlayerTalkClass->SendCloseGossip();
            player->CastSpell(player, quest == Story ? StorySummon : DailySummon, true);
        }
        return true;
    }
};

class npc_xaril_flyer : public ScriptedAI
{
public:
    explicit npc_xaril_flyer(Creature* actor) : ScriptedAI(actor), _fromCave(actor->GetExactDist(Chamber) < 35.0f) { }

    Player* Owner() const
    {
        auto* summon = me->ToTempSummon();
        return summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
    }

    uint32 Quest() const { return me->GetEntry() == StoryFlyer ? Story : Daily; }

    bool CanBomb(Player& player) const
    {
        return _stage == Stage::Combat && AtLocation(player) && !me->IsQuestObjectExpired() &&
            player.GetQuestStatus(Quest()) == QUEST_STATUS_INCOMPLETE && player.GetUnitBeingMoved() == me;
    }

    void DoAction(int32 action) override
    {
        if (action == RecoverPassenger)
            Land(Owner(), false);
        else if (action == BeginReturn && _stage == Stage::Combat)
            FlyHome();
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_stage == Stage::Ended)
            return;
        auto* player = Owner();
        bool const seated = player && player->GetVehicleBase() == me;
        _elapsed += diff;
        if (_stage == Stage::Boarding)
        {
            if (seated)
                Start(*player);
            else if (_elapsed >= 4000)
                Land(player, false);
            return;
        }
        if (!seated || !AtLocation(*player) || me->IsQuestObjectExpired() || _elapsed >= Lifetime - 2000)
        {
            Land(player, false);
            return;
        }
        if (_stage == Stage::Combat)
        {
            if (player->GetQuestStatus(Quest()) == QUEST_STATUS_COMPLETE && Quest() == Story)
                FlyHome();
            else if (_targetUpdate <= diff)
            {
                _targetUpdate = TargetUpdateInterval;
                Replenish(*player, TargetUpdateInterval);
            }
            else
                _targetUpdate -= diff;
            return;
        }
        if (!me->movespline->Finalized())
            return;
        if (_stage == Stage::Tunnel)
            TakeOff(LedgeRail);
        else if (_stage == Stage::Outbound)
            StartCombat(*player);
        else if (_stage == Stage::Inbound)
            Land(player, me->GetExactDist(Hub) < 4.0f);
    }

private:
    enum class Stage { Boarding, Tunnel, Outbound, Combat, Inbound, Ended };
    struct Target
    {
        ObjectGuid Guid;
        uint32 Cooldown = 0;
    };

    Movement::PointsArray Here() const
    {
        return {{me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()}};
    }

    bool Fly(Movement::PointsArray const& points, float speed, bool cyclic = false)
    {
        Movement::MoveSplineInit movement(*me);
        movement.MovebyPath(points);
        movement.SetVelocity(speed);
        movement.SetFly();
        if (cyclic)
            movement.SetCyclic();
        return movement.Launch() > 0;
    }

    void Start(Player& player)
    {
        me->SetPhaseId(player.GetPhases(), false);
        player.TalkedToCreature(HubXaril, me->GetGUID());
        if (_fromCave)
        {
            me->SetCanFly(false);
            me->SetDisableGravity(false);
            me->GetMap()->LoadGrid(Ledge.GetPositionX(), Ledge.GetPositionY());
            PathGenerator path(me);
            path.SetPathLengthLimit(250);
            if (!path.CalculatePath(Ledge) || path.GetPathType() != PATHFIND_NORMAL || path.GetPath().size() < 2)
            {
                Land(&player, false);
                return;
            }
            _stage = Stage::Tunnel;
            Movement::MoveSplineInit walk(*me);
            walk.MovebyPath(path.GetPath());
            walk.SetVelocity(12.0f);
            if (!walk.Launch())
                Land(&player, false);
            return;
        }
        TakeOff(HubRail);
    }

    void TakeOff(std::array<Position, 5> const& rail)
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        auto points = Here();
        for (auto const& point : rail)
            Append(points, point);
        _stage = Stage::Outbound;
        if (!Fly(points, 32.0f))
            Land(Owner(), false);
    }

    void StartCombat(Player& player)
    {
        _stage = Stage::Combat;
        Replenish(player, 0);
        Movement::PointsArray points;
        for (auto const& camp : Camps)
            Append(points, camp.Flight);
        if (!Fly(points, 17.0f, true))
            Land(&player, false);
    }

    void Replenish(Player& player, uint32 diff)
    {
        if (player.GetQuestStatus(Quest()) != QUEST_STATUS_INCOMPLETE)
            return;
        auto* map = me->GetMap();
        for (size_t camp = 0; camp < Camps.size(); ++camp)
            for (size_t slot = 0; slot < TargetsPerCamp; ++slot)
            {
                Target& target = _targets[camp][slot];
                Creature* actor = target.Guid ? map->GetCreature(target.Guid) : nullptr;
                if (actor && actor->IsAlive())
                    continue;
                if (target.Guid)
                {
                    if (actor)
                        actor->DespawnOrUnsummon();
                    target.Guid.Clear();
                    target.Cooldown = RespawnDelay;
                }
                if (target.Cooldown > diff)
                {
                    target.Cooldown -= diff;
                    continue;
                }
                auto const& site = Camps[camp];
                auto const entry = slot == TargetsPerCamp - 1 ? site.Heavy : Infantry[(slot + camp) % Infantry.size()];
                float const x = site.Flight.GetPositionX() + 4.0f * int32(slot % 4) - 6.0f;
                float const y = site.Flight.GetPositionY() + 4.0f * int32(slot / 4) - 4.0f;
                map->LoadGrid(x, y);
                float const floor = map->GetHeight(x, y, site.Flight.GetPositionZ(), true, 250.0f);
                if (floor != INVALID_HEIGHT && floor + 12.0f < site.Flight.GetPositionZ())
                    if (auto* enemy = Publish(player, Quest(), entry, Position{x, y, floor}, me))
                        target.Guid = enemy->GetGUID();
                target.Cooldown = RespawnDelay;
            }
    }

    void FlyHome()
    {
        auto points = Here();
        points.emplace_back(me->GetPositionX(), me->GetPositionY(), 380.0f);
        for (auto point = HubRail.rbegin(); point != HubRail.rend(); ++point)
            Append(points, *point);
        Append(points, Hub);
        _stage = Stage::Inbound;
        if (!Fly(points, 35.0f))
            Land(Owner(), false);
    }

    void Land(Player* player, bool arrived)
    {
        if (_stage == Stage::Ended)
            return;
        _stage = Stage::Ended;
        if (player)
        {
            Position const& recovery = arrived || !_fromCave ? Hub : Chamber;
            if (player->GetVehicleBase() == me)
                player->ExitVehicle(&recovery);
            player->RemoveAurasDueToSpell(Quest() == Story ? StorySummon : DailySummon);
            if (AtLocation(*player))
            {
                player->SetFallInformation(0, recovery.GetPositionZ());
                if (player->GetExactDist(recovery) > 2.0f)
                    player->NearTeleportTo(recovery);
            }
        }
        for (auto const& camp : _targets)
            for (auto const& target : camp)
                if (auto* enemy = me->GetMap()->GetCreature(target.Guid))
                    enemy->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    std::array<std::array<Target, TargetsPerCamp>, Camps.size()> _targets;
    Stage _stage = Stage::Boarding;
    uint32 _elapsed = 0;
    uint32 _targetUpdate = TargetUpdateInterval;
    bool _fromCave = false;
};

npc_xaril_flyer* FlightAI(Player& player)
{
    auto* actor = player.GetVehicleCreatureBase();
    if (!XarilBombingRun::FlightQuest(actor))
        return nullptr;
    auto* ai = dynamic_cast<npc_xaril_flyer*>(actor->GetDisabledAI() ? actor->GetDisabledAI() : actor->AI());
    return ai && ai->Owner() == &player ? ai : nullptr;
}

Player* FlightOperator(Unit* caster)
{
    if (auto* player = caster->ToPlayer())
        return player;
    if (auto* actor = caster->ToCreature(); XarilBombingRun::FlightQuest(actor))
        if (auto* summon = actor->ToTempSummon())
            if (auto* player = ObjectAccessor::GetPlayer(*summon, summon->GetSummonerGUID());
                player && player->GetVehicleBase() == actor)
                return player;
    return nullptr;
}

class spell_xaril_launch : public SpellScript
{
    PrepareSpellScript(spell_xaril_launch);

    void Launch(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        if (!player || !AtLocation(*player) || player->GetVehicle())
            return;
        auto* source = player->FindNearestCreature(HubXaril, INTERACTION_DISTANCE);
        if (!source)
            source = player->FindNearestCreature(CaveXaril, INTERACTION_DISTANCE);
        uint32 const quest = source ? FlightQuest(*player, *source) : 0;
        if (!quest || GetSpellInfo()->Id != (quest == Story ? StorySummon : DailySummon))
            return;
        for (auto const entry : {StoryFlyer, DailyFlyer})
            for (auto const& guid : *player->GetSummonList(entry))
                if (auto* other = player->GetMap()->GetCreature(guid); other && !other->IsDespawn() && !other->IsQuestObjectExpired())
                    return;
        Position const& start = IsCaveXaril(*source) ? Chamber : Hub;
        if (auto* flyer = Publish(*player, quest, quest == Story ? StoryFlyer : DailyFlyer, start))
            player->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, PassengerSeat + 1, flyer, true);
    }

    void Register() override { OnEffectHit += SpellEffectFn(spell_xaril_launch::Launch, EFFECT_0, SPELL_EFFECT_SUMMON); }
};

class spell_xaril_choose_impact : public SpellScript
{
    PrepareSpellScript(spell_xaril_choose_impact);

    SpellCastResult Check()
    {
        auto* player = FlightOperator(GetCaster());
        auto* flight = player ? FlightAI(*player) : nullptr;
        auto const* destination = GetExplTargetDest();
        return flight && flight->CanBomb(*player) && destination && destination->IsPositionValid() &&
            player->GetVehicleBase()->GetExactDist(*destination) <= GetSpellInfo()->GetMaxRange(false) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_xaril_choose_impact::Check); }
};

class spell_xaril_toxin : public SpellScript
{
    PrepareSpellScript(spell_xaril_toxin);

    void Select(std::list<WorldObject*>& targets)
    {
        auto* player = FlightOperator(GetCaster());
        auto* flight = player ? FlightAI(*player) : nullptr;
        if (!flight || !flight->CanBomb(*player))
        {
            targets.clear();
            return;
        }
        auto const scope = player->GetVehicleBase()->GetQuestObjectScope().lock();
        targets.remove_if([this, &scope, player](WorldObject* target) {
            auto* enemy = target->ToCreature();
            return !enemy || !IsPrivateTarget(*enemy) || !enemy->IsAlive() || enemy->IsQuestObjectExpired() ||
                enemy->GetQuestObjectScope().lock() != scope || !enemy->CanTargetQuestObject(player) ||
                (GetSpellInfo()->Id == Reaction && !enemy->HasAura(SerumImpact));
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_xaril_toxin::Select, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

class spell_xaril_return : public SpellScript
{
    PrepareSpellScript(spell_xaril_return);

    void Recall(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (auto* player = FlightOperator(GetCaster()))
            if (auto* flight = FlightAI(*player))
                flight->DoAction(BeginReturn);
    }

    void Register() override { OnEffectHitTarget += SpellEffectFn(spell_xaril_return::Recall, EFFECT_0, SPELL_EFFECT_DUMMY); }
};

class player_xaril_flight : public PlayerScript
{
public:
    player_xaril_flight() : PlayerScript("player_xaril_flight") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* flight = FlightAI(*player))
            flight->DoAction(RecoverPassenger);
    }
};
}

void AddSC_xaril_bombing_run()
{
    new npc_xaril_questgiver();
    RegisterCreatureAI(npc_xaril_flyer);
    RegisterSpellScript(spell_xaril_launch);
    RegisterSpellScript(spell_xaril_choose_impact);
    RegisterSpellScript(spell_xaril_toxin);
    RegisterSpellScript(spell_xaril_return);
    new player_xaril_flight();
}
