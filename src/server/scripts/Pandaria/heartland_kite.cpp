#include "DB2Stores.h"
#include "GossipDef.h"
#include "HeartlandKite.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "WorldSession.h"

namespace
{
using namespace HeartlandKite;
constexpr uint32 BorrowMenu = 54047, ChooseMenu = 54048;
constexpr uint32 BorrowText = 62724, ChooseText = 62726;
constexpr uint32 TaxiOption = 1, ColorOption = 2;
constexpr int32 StartReturn = 1;
constexpr uint32 Lifetime = 240000;
constexpr float WaterRange = 105.0f;

// The rail follows the fields marked by the original quest POI. Heights
// include clearance for the intervening ridges and Halfhill rooftops.
std::array<Position, 23> const Route{{
    {-221.924f, 461.653f, 224.0f}, {-173, 565, 225}, {-142, 715, 210}, {-76, 803, 187},
    {-26, 790, 189}, {35, 784, 191}, {86, 817, 193}, {144, 861, 207}, {196, 895, 208},
    {154, 973, 202}, {70, 1010, 198}, {10, 1109, 198}, {-44, 1140, 199}, {-130, 1118, 200},
    {-230, 1076, 194}, {-274, 1000, 231}, {-265, 934, 243}, {-214, 858, 244}, {-193, 755, 208},
    {-223, 634, 201}, {-239, 580, 242}, {-221.924f, 461.653f, 243}, {-221.924f, 461.653f, 188.5f}
}};

// Sites reconstructed inside the Legion Heartland polygon on verified terrain.
std::array<Position, 55> const Fields{{
    {-81, 800, 160.779f}, {-73, 808, 160.796f}, {-71, 798, 160.786f}, {-79, 807, 160.791f},
    {-31, 787, 160.917f}, {-23, 795, 160.917f}, {-21, 785, 160.917f}, {-29, 794, 160.917f},
    {30, 781, 163.067f}, {38, 789, 162.04f}, {40, 779, 162.549f}, {32, 788, 162.756f},
    {81, 814, 163.828f}, {89, 822, 162.799f}, {91, 812, 161.123f}, {83, 821, 163.811f},
    {139, 858, 159.49f}, {147, 866, 158.358f}, {149, 856, 160.024f}, {141, 865, 158.422f},
    {191, 892, 168.144f}, {199, 900, 179.522f}, {201, 890, 173.305f}, {193, 899, 173.44f},
    {149, 970, 166.519f}, {157, 978, 166.072f}, {151, 977, 167.147f},
    {65, 1007, 166.809f}, {73, 1015, 167.678f}, {75, 1005, 166.551f}, {67, 1014, 165.892f},
    {5, 1106, 171.397f}, {13, 1114, 172.134f}, {15, 1104, 173.349f}, {7, 1113, 172.228f},
    {-49, 1137, 171.9f}, {-41, 1145, 171.852f}, {-39, 1135, 171.341f}, {-47, 1144, 172.046f},
    {-135, 1115, 171.579f}, {-127, 1123, 172.599f}, {-125, 1113, 172.566f}, {-133, 1122, 171.912f},
    {-235, 1073, 165.935f}, {-227, 1081, 166.168f}, {-225, 1071, 166.254f}, {-233, 1080, 165.935f},
    {-279, 997, 160.883f}, {-271, 1005, 160.883f}, {-269, 995, 160.883f}, {-277, 1004, 160.883f},
    {-270, 931, 161.845f}, {-262, 939, 161.632f}, {-260, 929, 162.052f}, {-268, 938, 161.416f}
}};

bool IsWingNga(Creature const* actor)
{
    return actor && actor->GetEntry() == WingNga && actor->GetDBTableGUIDLow() == WingSpawn &&
        actor->GetMapId() == MapId && actor->IsAlive();
}

bool WantsKite(Player& player)
{
    return player.IsAlive() && player.CanContact() && player.GetMapId() == MapId && !player.GetVehicle() &&
        !player.HasPendingTeleport() && !player.IsSpectator() && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

bool CanChoose(Player const& player, Kite const& kite)
{
    return !kite.FriendshipRequired || player.GetReputationMgr().GetReputation(Friendship) >= kite.FriendshipRequired;
}

TempSummon* Publish(Player& player, uint32 entry, uint32 spell, Position const& site, Kite const* model)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(model ? KiteProperties : 3054);
    if (!properties)
        return nullptr;
    auto* map = player.GetMap();
    map->LoadGrid(site.GetPositionX(), site.GetPositionY());
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
        entry, model ? model->VehicleId : 0, player.GetTeam(), site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), site.GetOrientation()) ||
        (model && (!actor->GetVehicleKit() || !actor->GetVehicleKit()->HasEmptySeat(0))))
        return nullptr;

    player.BindQuestObject(QuestId, actor.get(), !model);
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetHomePosition(site);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    if (model)
    {
        actor->setFaction(player.getFaction());
        actor->SetCanFly(true);
        actor->SetDisableGravity(true);
        actor->setActive(true);
    }
    else
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    actor->InitStats(Lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    if (!model)
        actor->CastSpell(actor.get(), Dust, true);
    return actor.release();
}

class npc_heartland_wing_nga : public CreatureScript
{
public:
    npc_heartland_wing_nga() : CreatureScript("npc_heartland_wing_nga") { }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        if (!IsWingNga(actor) || !WantsKite(*player))
            return false;
        auto& menu = player->PlayerTalkClass->GetGossipMenu();
        player->PlayerTalkClass->ClearMenus();
        menu.SetMenuId(BorrowMenu);
        menu.AddMenuItem(BorrowMenu, 0, BorrowMenu, 0);
        menu.AddMenuItem(BorrowMenu, 1, BorrowMenu, TaxiOption);
        player->PlayerTalkClass->SendGossipMenu(BorrowText, actor->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        if (!IsWingNga(actor) || (sender != BorrowMenu && sender != ChooseMenu))
            return false;
        if (action == TaxiOption)
        {
            player->GetSession()->SendTaxiMenu(actor);
            return true;
        }
        if (!WantsKite(*player))
            return true;
        if (sender == BorrowMenu && action == 0)
        {
            auto& menu = player->PlayerTalkClass->GetGossipMenu();
            player->PlayerTalkClass->ClearMenus();
            menu.SetMenuId(ChooseMenu);
            for (std::size_t i = 0; i < Kites.size(); ++i)
                if (CanChoose(*player, Kites[i]))
                    menu.AddMenuItem(ChooseMenu, uint32(i), ChooseMenu, ColorOption + uint32(i));
            player->PlayerTalkClass->SendGossipMenu(ChooseText, actor->GetGUID());
            return true;
        }
        if (sender == ChooseMenu && action >= ColorOption && action < ColorOption + Kites.size() &&
            CanChoose(*player, Kites[action - ColorOption]))
        {
            player->PlayerTalkClass->SendCloseGossip();
            player->CastSpell(player, Kites[action - ColorOption].Summon, true);
        }
        return true;
    }
};

class spell_heartland_borrow_kite : public SpellScript
{
    PrepareSpellScript(spell_heartland_borrow_kite);

    void Launch(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        auto* player = GetCaster()->ToPlayer();
        auto const* kite = Find(uint32(GetSpellInfo()->GetEffect(effect)->MiscValue));
        if (!player || !kite || kite->Summon != GetSpellInfo()->Id || !WantsKite(*player) || !CanChoose(*player, *kite))
            return;
        auto* wing = player->FindNearestCreature(WingNga, INTERACTION_DISTANCE);
        if (!IsWingNga(wing) || !player->InSamePhase(wing) || !player->IsWithinLOSInMap(wing))
            return;
        for (auto const& variant : Kites)
            for (auto const& guid : *player->GetSummonList(variant.Entry))
                if (auto* existing = ObjectAccessor::GetCreature(*player, guid); existing && !existing->IsDespawn() && !existing->IsQuestObjectExpired())
                    return;
        if (auto* ride = Publish(*player, kite->Entry, kite->Summon, Landing, kite))
            player->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, 1, ride, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_heartland_borrow_kite::Launch, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

struct npc_heartland_kite : ScriptedAI
{
    explicit npc_heartland_kite(Creature* actor) : ScriptedAI(actor) { }

    Player* Passenger() const
    {
        auto* ride = me->ToTempSummon();
        return ride ? ObjectAccessor::GetPlayer(*me, ride->GetSummonerGUID()) : nullptr;
    }

    void DoAction(int32 action) override
    {
        if (_ended)
            return;
        if (action == EndFlight)
            Land(Passenger());
        else if (action == StartReturn && _started && !_returning)
        {
            if (me->movespline->Finalized())
            {
                Land(Passenger());
                return;
            }
            G3D::Vector3 const current = me->movespline->ComputePosition();
            float const high = std::max(265.0f, current.z);
            Movement::PointsArray home{current};
            for (auto const& point : {G3D::Vector3{current.x, current.y, high},
                    G3D::Vector3{Landing.GetPositionX(), Landing.GetPositionY(), high},
                    G3D::Vector3{Landing.GetPositionX(), Landing.GetPositionY(), Landing.GetPositionZ() + 3.0f}})
                if ((point - home.back()).length() >= 0.1f)
                    home.push_back(point);
            _returning = Fly(home, 24.0f);
        }
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_ended)
            return;
        auto* player = Passenger();
        bool const seated = player && RideOf(*player) == me;
        _elapsed += diff;
        if (_elapsed >= Lifetime - 1000 || (_started && (!seated || me->IsQuestObjectExpired())))
        {
            Land(player);
            return;
        }
        if (!_started)
        {
            if (seated)
                Start(*player);
            else if (_elapsed >= 4000)
                Land(nullptr);
            return;
        }
        if (me->movespline->Finalized())
            Land(player);
    }

    void JustDied(Unit*) override { Land(Passenger()); }

private:
    void Start(Player& player)
    {
        auto const* kite = Find(me->GetEntry());
        if (!kite || player.GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
        {
            Land(&player);
            return;
        }
        _started = true;
        for (auto const& site : Fields)
            if (auto* spot = Publish(player, DustySpot, Dust, site, nullptr))
                _spots.push_back(spot->GetGUID());
        if (_spots.size() < std::size_t(std::max(0, int32(Needed) - player.GetQuestObjectiveData(QuestId, DustySpot))))
        {
            Land(&player);
            return;
        }
        me->CastSpell(&player, KiteAura, true);
        if (kite->Entry == 63284)
            player.SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_DANCE);
        Movement::PointsArray points;
        points.emplace_back(Landing.GetPositionX(), Landing.GetPositionY(), Landing.GetPositionZ());
        for (std::size_t i = 0; i < Route.size(); ++i)
        {
            auto const& site = Route[i];
            points.emplace_back(site.GetPositionX(), site.GetPositionY(),
                site.GetPositionZ() + (i + 1 == Route.size() ? 0.0f : kite->Altitude));
        }
        Fly(points, kite->Speed);
    }

    bool Fly(Movement::PointsArray const& points, float speed)
    {
        Movement::MoveSplineInit movement(*me);
        movement.MovebyPath(points);
        movement.SetVelocity(speed);
        movement.SetFly();
        return movement.Launch() > 0;
    }

    void Land(Player* player)
    {
        if (_ended)
            return;
        _ended = true;
        if (player)
        {
            player->RemoveAurasDueToSpell(KiteAura, me->GetGUID());
            if (me->GetEntry() == 63284 && player->GetUInt32Value(UNIT_FIELD_EMOTE_STATE) == EMOTE_STATE_DANCE)
                player->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_ONESHOT_NONE);
            if (player->GetVehicleBase() == me)
                player->ExitVehicle(&Landing);
            if (player->IsAlive() && player->GetMap() == me->GetMap() && !player->HasPendingTeleport())
            {
                player->SetFallInformation(0, Landing.GetPositionZ());
                if (player->GetExactDist(Landing) > 2.0f)
                    player->NearTeleportTo(Landing);
            }
        }
        for (auto const& guid : _spots)
            if (auto* spot = me->GetMap()->GetCreature(guid))
                spot->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    GuidVector _spots;
    uint32 _elapsed = 0;
    bool _started = false;
    bool _returning = false;
    bool _ended = false;
};

Player* FlightOwner(Unit* caster, bool requireWork)
{
    if (!caster)
        return nullptr;
    // The native water spell casts as the charmer while the action bar and
    // selected mover remain the player's real kite.
    auto* player = caster->ToPlayer();
    if (!player)
        if (auto* summon = caster->ToTempSummon())
            player = ObjectAccessor::GetPlayer(*summon, summon->GetSummonerGUID());
    if (!player || !player->IsAlive() || player->HasPendingTeleport())
        return nullptr;
    auto* ride = RideOf(*player);
    if (!ride || ride->IsQuestObjectExpired() || player->GetUnitBeingMoved() != ride || (caster != player && caster != ride))
        return nullptr;
    if (requireWork && player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
        return nullptr;
    return player;
}

class spell_heartland_water_bucket : public SpellScript
{
    PrepareSpellScript(spell_heartland_water_bucket);

    SpellCastResult Check()
    {
        auto* destination = GetExplTargetDest();
        auto* caster = GetCaster();
        auto* pilot = FlightOwner(caster, true);
        auto* ride = pilot ? RideOf(*pilot) : nullptr;
        return ride && destination && destination->IsPositionValid() &&
            ride->GetExactDist2d(destination) <= WaterRange && std::abs(ride->GetPositionZ() - destination->GetPositionZ()) <= 115.0f ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_heartland_water_bucket::Check); }
};

class spell_heartland_water_splash : public SpellScript
{
    PrepareSpellScript(spell_heartland_water_splash);

    TempSummon* OwnDust(Player& player, WorldObject* target)
    {
        auto* creature = target ? target->ToCreature() : nullptr;
        auto* spot = creature ? creature->ToTempSummon() : nullptr;
        return spot && spot->GetEntry() == DustySpot && spot->GetSummonerGUID() == player.GetGUID() &&
            spot->HasQuestObjectScope() && !spot->IsQuestObjectExpired() && !spot->IsDespawn() &&
            spot->CanTargetQuestObject(&player) && spot->HasAura(Dust) && player.InSamePhase(spot) ? spot : nullptr;
    }

    void Select(std::list<WorldObject*>& targets)
    {
        targets.clear();
        auto* player = FlightOwner(GetCaster(), true);
        auto* destination = GetExplTargetDest();
        if (!player || !destination)
            return;
        float const radius = GetSpellInfo()->GetEffect(EFFECT_0)->CalcRadius(GetCaster());
        for (auto const& guid : *player->GetSummonList(DustySpot))
            if (auto* spot = OwnDust(*player, ObjectAccessor::GetCreature(*player, guid)); spot &&
                spot->GetExactDist2d(destination) <= radius && std::abs(spot->GetPositionZ() - destination->GetPositionZ()) <= 15.0f)
                targets.push_back(spot);
    }

    void Hit(SpellEffIndex)
    {
        auto* player = FlightOwner(GetCaster(), true);
        if (auto* spot = player ? OwnDust(*player, GetHitUnit()) : nullptr)
        {
            spot->RemoveAurasDueToSpell(Dust);
            player->KilledMonsterCredit(DustySpot, spot->GetGUID());
            spot->DespawnOrUnsummon();
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_heartland_water_splash::Select, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_heartland_water_splash::Hit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_heartland_kite_return : public SpellScript
{
    PrepareSpellScript(spell_heartland_kite_return);

    void Recall(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (auto* player = FlightOwner(GetCaster(), false))
            if (auto* ride = RideOf(*player))
                if (auto* pilot = ride->GetDisabledAI() ? ride->GetDisabledAI() : ride->GetAI())
                    pilot->DoAction(StartReturn);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_heartland_kite_return::Recall, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class heartland_kite_player : public PlayerScript
{
public:
    heartland_kite_player() : PlayerScript("heartland_kite_player") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* ride = RideOf(*player))
            if (auto* pilot = ride->GetDisabledAI() ? ride->GetDisabledAI() : ride->GetAI())
                pilot->DoAction(EndFlight);
    }
};
}

void AddSC_heartland_kite()
{
    new npc_heartland_wing_nga();
    RegisterCreatureAI(npc_heartland_kite);
    RegisterSpellScript(spell_heartland_borrow_kite);
    RegisterSpellScript(spell_heartland_water_bucket);
    RegisterSpellScript(spell_heartland_water_splash);
    RegisterSpellScript(spell_heartland_kite_return);
    new heartland_kite_player();
}
