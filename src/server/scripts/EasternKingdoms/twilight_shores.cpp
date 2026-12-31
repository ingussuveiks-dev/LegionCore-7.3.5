#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GameObjectModel.h"
#include "Item.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Transport.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 EasternKingdoms = 0, TwilightShores = 28832, DockPlane = 50262, Seaplane = 50266, Pilot = 50286;
constexpr uint32 TakeOff = 93320, HarborPhase = 93310, FlyToHighbank = 93390, FlightProperties = 161;
constexpr uint64 DockPlaneSpawn = 910935;
constexpr int32 RiderLogout = 1;
constexpr int8 PassengerSeat = 0, PilotSeat = 1;
Position const Wharf{-8543.59f, 1268.99f, 4.62654f, 5.32325f};
Position const Launch{-8546.81f, 1273.95f, -0.13f, 0.731991f};
Position const Accelerate{-8483.0f, 1388.0f, 29.0f, 1.10f};
Position const Departure{-8390.0f, 1600.0f, 91.0f, 1.11f};

bool HasActiveCrossing(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == EasternKingdoms && player.GetTeam() == ALLIANCE &&
        player.GetQuestStatus(TwilightShores) == QUEST_STATUS_COMPLETE && player.FindQuestSlot(TwilightShores) < MAX_QUEST_LOG_SIZE;
}

TempSummon* MakeSeaplane(Player& passenger)
{
    auto properties = sSummonPropertiesStore.LookupEntry(FlightProperties);
    if (!properties)
        return nullptr;
    Map* map = passenger.GetMap();
    auto plane = std::make_unique<TempSummon>(properties, &passenger, false);
    if (!plane->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, passenger.GetPhaseMask(), Seaplane, 0,
            passenger.GetTeam(), Launch.GetPositionX(), Launch.GetPositionY(), Launch.GetPositionZ(), Launch.GetOrientation()) || !plane->GetVehicleKit())
        return nullptr;

    plane->SetHomePosition(Launch);
    plane->SetPhaseId(passenger.GetPhases(), false);
    plane->AddPlayerInPersonnalVisibilityList(passenger.GetGUID());
    passenger.BindQuestObject(TwilightShores, plane.get());
    if (!plane->HasQuestObjectScope())
        return nullptr;
    plane->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, TakeOff);
    plane->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    plane->setFaction(passenger.getFaction());
    plane->SetReactState(REACT_PASSIVE);
    plane->SetDisableGravity(true);
    plane->SetCanFly(true);
    plane->setActive(true);
    plane->InitStats(90000);
    plane->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(plane.get())))
        return nullptr;
    auto summoned = plane.release();
    summoned->InitSummon();
    return summoned;
}

struct npc_twilight_shores_seaplane : ScriptedAI
{
    explicit npc_twilight_shores_seaplane(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* occupant, int8 seat, bool apply) override
    {
        auto plane = me->ToTempSummon();
        auto passenger = occupant ? occupant->ToPlayer() : nullptr;
        if (plane && passenger && seat == PassengerSeat && passenger->GetGUID() == plane->GetSummonerGUID() && !apply && !_finished)
            Finish(passenger, false);
    }

    void DoAction(int32 action) override
    {
        if (action == RiderLogout && !_finished)
            if (auto passenger = GetPassenger())
                Finish(passenger, false);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_finished)
            return;
        if (_remaining <= diff)
        {
            Finish(GetPassenger(), false);
            return;
        }
        _remaining -= diff;

        Player* passenger = GetPassenger();
        Vehicle* vehicle = me->GetVehicleKit();
        Unit* occupant = vehicle ? vehicle->GetPassenger(PilotSeat) : nullptr;
        Creature* pilot = occupant ? occupant->ToCreature() : nullptr;
        auto scope = me->GetQuestObjectScope().lock();
        if (!passenger || !HasActiveCrossing(*passenger) || !scope || me->IsQuestObjectExpired() ||
            !pilot || pilot->GetEntry() != Pilot || !pilot->IsAlive() || pilot->GetQuestObjectScope().lock() != scope)
        {
            if (_leg != 0 || _remaining < 81000)
                Finish(passenger, false);
            return;
        }

        if (_leg == 0)
        {
            sCreatureTextMgr->SendChat(pilot, 0, passenger->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            Movement::PointsArray path{{Launch.GetPositionX(), Launch.GetPositionY(), Launch.GetPositionZ()},
                {-8529.0f, 1293.0f, 4.0f}, {-8510.0f, 1331.0f, 10.0f},
                {Accelerate.GetPositionX(), Accelerate.GetPositionY(), Accelerate.GetPositionZ()}};
            Fly(path, 19.0f);
            ++_leg;
            return;
        }
        if (_leg == 1 && !_spokeAtLiftOff && me->GetExactDist(&Launch) > 35.0f)
        {
            _spokeAtLiftOff = true;
            sCreatureTextMgr->SendChat(pilot, 1, passenger->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        }
        if (!me->movespline->Finalized())
            return;

        Position const& terminal = _leg == 1 ? Accelerate : Departure;
        if (me->GetExactDist(&terminal) > 2.0f)
        {
            Finish(passenger, false);
            return;
        }
        if (_leg == 1)
        {
            sCreatureTextMgr->SendChat(pilot, 2, passenger->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            Movement::PointsArray path{{Accelerate.GetPositionX(), Accelerate.GetPositionY(), Accelerate.GetPositionZ()},
                {-8441.0f, 1471.0f, 58.0f}, {Departure.GetPositionX(), Departure.GetPositionY(), Departure.GetPositionZ()}};
            Fly(path, 40.0f);
            ++_leg;
            return;
        }

        sCreatureTextMgr->SendChat(pilot, 3, passenger->GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        Finish(passenger, true);
    }

private:
    Player* GetPassenger() const
    {
        Vehicle* vehicle = me->GetVehicleKit();
        Unit* rider = vehicle ? vehicle->GetPassenger(PassengerSeat) : nullptr;
        auto plane = me->ToTempSummon();
        return plane && rider && rider->GetGUID() == plane->GetSummonerGUID() ? rider->ToPlayer() : nullptr;
    }

    void Fly(Movement::PointsArray const& path, float velocity)
    {
        Movement::MoveSplineInit flight(*me);
        flight.MovebyPath(path);
        flight.SetFly();
        flight.SetVelocity(velocity);
        flight.Launch();
    }

    void Finish(Player* passenger, bool arrived)
    {
        _finished = true;
        if (!passenger)
            if (auto plane = me->ToTempSummon())
                passenger = ObjectAccessor::GetPlayer(*me, plane->GetSummonerGUID());
        if (passenger)
        {
            bool const onFlight = passenger->GetVehicleBase() == me;
            if (onFlight)
                passenger->ExitVehicle();
            passenger->RemoveAurasDueToSpell(HarborPhase);
            if (arrived && HasActiveCrossing(*passenger))
            {
                if (passenger->CastSpell(passenger, FlyToHighbank, true) != SPELL_CAST_OK || !passenger->HasPendingTeleport())
                    passenger->NearTeleportTo(Wharf, false, true);
            }
            else if ((onFlight || _leg != 0) && !passenger->HasPendingTeleport() && passenger->GetMap() == me->GetMap() &&
                passenger->IsWithinDistInMap(me, 42.0f))
                passenger->NearTeleportTo(Wharf, false, true);
        }
        me->DespawnOrUnsummon();
    }

    uint32 _remaining = 90000;
    uint8 _leg = 0;
    bool _spokeAtLiftOff = false;
    bool _finished = false;
};

class spell_twilight_shores_launch : public SpellScript
{
    PrepareSpellScript(spell_twilight_shores_launch);

    SpellCastResult CheckLaunch()
    {
        auto passenger = GetCaster()->ToPlayer();
        if (!passenger || !HasActiveCrossing(*passenger) || passenger->GetVehicle() || passenger->IsFlying() || passenger->isInFlight())
            return SPELL_FAILED_BAD_TARGETS;
        auto dockPlane = passenger->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, DockPlane, DockPlaneSpawn));
        if (!dockPlane || !dockPlane->IsAlive() || !passenger->canSeeOrDetect(dockPlane) ||
            !passenger->IsWithinDistInMap(dockPlane, INTERACTION_DISTANCE) || !passenger->IsWithinLOSInMap(dockPlane))
            return SPELL_FAILED_BAD_TARGETS;

        for (auto const& guid : *passenger->GetSummonList(Seaplane))
            if (auto plane = passenger->GetMap()->GetCreature(guid); plane && !plane->IsDespawn() && !plane->IsQuestObjectExpired())
                return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void Board(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        if (CheckLaunch() != SPELL_CAST_OK)
            return;
        auto player = GetCaster()->ToPlayer();
        if (auto plane = MakeSeaplane(*player))
        {
            _published = true;
            player->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, PassengerSeat + 1, plane, true);
        }
    }

    void PhasePassenger(SpellEffIndex effect)
    {
        if (!_published)
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_twilight_shores_launch::CheckLaunch);
        OnEffectHit += SpellEffectFn(spell_twilight_shores_launch::Board, EFFECT_0, SPELL_EFFECT_SUMMON);
        OnEffectHit += SpellEffectFn(spell_twilight_shores_launch::PhasePassenger, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL_2);
    }

    bool _published = false;
};

class twilight_shores_logout : public PlayerScript
{
public:
    twilight_shores_logout() : PlayerScript("twilight_shores_logout") { }

    void OnBeforeLogout(Player* passenger) override
    {
        Unit* base = passenger->GetVehicleBase();
        auto plane = base ? base->ToTempSummon() : nullptr;
        if (plane && plane->GetEntry() == Seaplane && plane->GetSummonerGUID() == passenger->GetGUID() &&
            plane->HasQuestObjectScope() && plane->AI())
            plane->AI()->DoAction(RiderLogout);
    }
};

constexpr uint32 PartingPackages = 28592, TickerExplosives = 64669, PlantExplosives = 91976;
constexpr uint32 Highbank = 5140, Bomb = 49384, BombProperties = 2910, BombFocus = 1706;

struct BombSite
{
    uint32 Entry;
    uint64 Spawn;
    uint32 Credit;
};

constexpr BombSite BombSites[] = {{301320, 107397, 49381}, {301321, 107398, 49380}, {301322, 107399, 49144}};

bool CanPlantBomb(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == EasternKingdoms && player.GetAreaId() == Highbank && player.GetTeam() == HORDE &&
        player.GetQuestStatus(PartingPackages) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(PartingPackages) < MAX_QUEST_LOG_SIZE;
}

bool IsBombFocus(GameObject const* focus, BombSite const& site)
{
    return focus && focus->GetEntry() == site.Entry && focus->GetDBTableGUIDLow() == site.Spawn &&
        focus->GetMapId() == EasternKingdoms && focus->GetAreaId() == Highbank && focus->isSpawned() &&
        focus->GetGoType() == GAMEOBJECT_TYPE_SPELL_FOCUS && focus->GetGOInfo()->spellFocus.spellFocusType == BombFocus;
}

GameObject* FindBombFocus(Map& map, BombSite const& site)
{
    return map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), site.Entry, site.Spawn));
}

bool CanUseBombFocus(Player& player, GameObject const* focus, BombSite const& site)
{
    if (!IsBombFocus(focus, site) || player.GetQuestObjectiveData(PartingPackages, site.Credit) ||
        !player.IsWithinDistInMap(focus, 10.0f) || !player.IsWithinLOSInMap(focus))
        return false;

    for (auto const& guid : *player.GetSummonList(Bomb))
        if (auto* package = player.GetMap()->GetCreature(guid); package && !package->IsDespawn() &&
            !package->IsQuestObjectExpired() && package->IsWithinDistInMap(focus, 2.0f))
            return false;
    return true;
}

struct npc_highbank_parting_package : ScriptedAI
{
    explicit npc_highbank_parting_package(Creature* creature) : ScriptedAI(creature) { }

    void Arm(Player const& player, BombSite const& site)
    {
        _owner = player.GetGUID();
        _site = &site;
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!_site)
            return;

        Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
        auto* focus = FindBombFocus(*me->GetMap(), *_site);
        if (!owner || !CanPlantBomb(*owner) || me->IsQuestObjectExpired() ||
            !owner->IsWithinDistInMap(me, 20.0f) || !IsBombFocus(focus, *_site) || !me->IsWithinDistInMap(focus, 2.0f))
        {
            _site = nullptr;
            me->DespawnOrUnsummon();
            return;
        }

        if (diff < _placementTime)
        {
            _placementTime -= diff;
            return;
        }

        uint32 const credit = _site->Credit;
        _site = nullptr;
        if (!owner->GetQuestObjectiveData(PartingPackages, credit))
            owner->KilledMonsterCredit(credit);
    }

private:
    ObjectGuid _owner;
    BombSite const* _site = nullptr;
    uint32 _placementTime = IN_MILLISECONDS;
};

class spell_highbank_plant_parting_package : public SpellScript
{
    PrepareSpellScript(spell_highbank_plant_parting_package);

    bool Validate(SpellInfo const* spell) override
    {
        auto effect = spell->GetEffect(EFFECT_0);
        return effect && effect->Effect == SPELL_EFFECT_SUMMON && effect->MiscValue == Bomb &&
            effect->MiscValueB == BombProperties && spell->CastingReq.RequiresSpellFocus == BombFocus &&
            spell->GetDuration() > 0 && sSummonPropertiesStore.LookupEntry(BombProperties);
    }

    Player* GetPlanter()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const* item = GetCastItem();
        return player && item && item->GetEntry() == TickerExplosives && item->GetOwnerGUID() == player->GetGUID() &&
            CanPlantBomb(*player) ? player : nullptr;
    }

    SpellCastResult CheckPlanting()
    {
        auto* player = GetPlanter();
        if (!player)
            return SPELL_FAILED_BAD_TARGETS;
        for (auto const& site : BombSites)
            if (CanUseBombFocus(*player, FindBombFocus(*player->GetMap(), site), site))
                return SPELL_CAST_OK;
        return SPELL_FAILED_REQUIRES_SPELL_FOCUS;
    }

    void Plant(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* player = GetPlanter();
        auto const* focus = GetSpell()->GetFocusObject();
        if (!player || !focus)
            return;

        BombSite const* site = nullptr;
        for (auto const& candidate : BombSites)
            if (CanUseBombFocus(*player, focus, candidate))
                site = &candidate;
        if (!site)
            return;

        // The native focus determines the plant, and only this player's quest scope owns it.
        auto* map = player->GetMap();
        auto bomb = std::make_unique<TempSummon>(sSummonPropertiesStore.LookupEntry(BombProperties), player, false);
        if (!bomb->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player->GetPhaseMask(), Bomb, 0,
            player->GetTeam(), focus->GetPositionX(), focus->GetPositionY(), focus->GetPositionZ(), focus->GetOrientation()))
            return;

        bomb->SetHomePosition(focus->GetPosition());
        bomb->SetPhaseId(player->GetPhases(), false);
        bomb->AddPlayerInPersonnalVisibilityList(player->GetGUID());
        player->BindQuestObject(PartingPackages, bomb.get());
        if (!bomb->HasQuestObjectScope())
            return;
        bomb->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, PlantExplosives);
        bomb->SetReactState(REACT_PASSIVE);
        bomb->InitStats(GetSpellInfo()->GetDuration());
        bomb->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
        if (!map->AddToMap(static_cast<Creature*>(bomb.get())))
            return;

        auto* planted = bomb.release();
        planted->InitSummon();
        if (auto* ai = dynamic_cast<npc_highbank_parting_package*>(planted->AI()))
            ai->Arm(*player, *site);
        else
            planted->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_highbank_plant_parting_package::CheckPlanting);
        OnEffectHit += SpellEffectFn(spell_highbank_plant_parting_package::Plant, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

constexpr uint32 NightTerrors = 28170, TheGullet = 5139, SpiritRealm = 88981, SpiritPhase = 395;
constexpr uint32 LightOfSouls = 67537, PurifyingLight = 88983, ShrineVisual = 99634;
constexpr uint32 WailingDead = 47823, TormentedDead = 47824;

bool IsInTheGullet(WorldObject const& object)
{
    return object.GetMapId() == EasternKingdoms && object.GetAreaId() == TheGullet;
}

bool IsInSpiritRealm(Player const& player)
{
    return player.IsAlive() && IsInTheGullet(player) && player.HasAura(SpiritRealm) &&
        player.GetPhases().count(SpiritPhase) && player.GetQuestStatus(NightTerrors) == QUEST_STATUS_INCOMPLETE;
}

struct npc_gullet_spirit_shrine : ScriptedAI
{
    explicit npc_gullet_spirit_shrine(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who ? who->ToPlayer() : nullptr;
        uint32 const shrine = me->GetEntry();
        if (!player || !IsInSpiritRealm(*player) || !player->CanContact() || player->IsSpectator() ||
            player->HasPendingTeleport() || !IsInTheGullet(*me) || !me->GetPhases().count(SpiritPhase) ||
            shrine < 47838 || shrine > 47840 || me->GetDBTableGUIDLow() != 260981 + (shrine - 47838) ||
            !me->IsWithinDistInMap(player, 5.0f) || !me->IsWithinLOSInMap(player) ||
            player->GetQuestObjectiveData(NightTerrors, shrine))
            return;

        me->CastSpell(me, ShrineVisual, true);
        player->KilledMonsterCredit(shrine);
        if (player->GetQuestStatus(NightTerrors) == QUEST_STATUS_COMPLETE)
        {
            player->RemoveAurasDueToSpell(SpiritRealm);
            player->RemoveAurasDueToSpell(PurifyingLight);
        }
    }
};

class spell_gullet_purifying_light : public SpellScript
{
    PrepareSpellScript(spell_gullet_purifying_light);

    SpellCastResult CheckLight()
    {
        Player* player = GetCaster()->ToPlayer();
        Item const* item = GetCastItem();
        return player && player->CanContact() && !player->IsSpectator() && IsInSpiritRealm(*player) &&
            item && item->GetEntry() == LightOfSouls && item->GetOwnerGUID() == player->GetGUID()
            ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    bool IsGulletSpirit(WorldObject const* object)
    {
        auto const* spirit = object ? object->ToCreature() : nullptr;
        return spirit && spirit->IsAlive() && (spirit->GetEntry() == WailingDead || spirit->GetEntry() == TormentedDead) &&
            spirit->GetDBTableGUIDLow() >= 540900 && spirit->GetDBTableGUIDLow() <= 540916 &&
            IsInTheGullet(*spirit) && spirit->GetPhases().count(SpiritPhase) && GetCaster()->InSamePhase(spirit);
    }

    void SelectSpirits(std::list<WorldObject*>& targets)
    {
        targets.remove_if([this](WorldObject const* object) { return !IsGulletSpirit(object); });
    }

    void Purify(SpellEffIndex index)
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* target = GetHitUnit();
        if (!player || !IsInSpiritRealm(*player) || !IsGulletSpirit(target))
            return;
        PreventHitDefaultEffect(index);
        player->Kill(target, false, GetSpellInfo());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_gullet_purifying_light::CheckLight);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_gullet_purifying_light::SelectSpirits, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_gullet_purifying_light::Purify, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class gullet_spirit_realm_cleanup : public PlayerScript
{
public:
    gullet_spirit_realm_cleanup() : PlayerScript("gullet_spirit_realm_cleanup") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (player->HasAura(SpiritRealm) && (!player->IsAlive() || !IsInTheGullet(*player) ||
            player->GetQuestStatus(NightTerrors) != QUEST_STATUS_INCOMPLETE))
            Leave(player);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (player->HasAura(SpiritRealm))
            Leave(player);
    }

private:
    static void Leave(Player* player)
    {
        player->RemoveAurasDueToSpell(PurifyingLight);
        player->RemoveAurasDueToSpell(SpiritRealm);
    }
};

struct TwilightPortal
{
    uint32 Entry;
    uint64 Spawn;
    uint32 Map;
    uint32 Area;
    Team Faction;
    uint32 Spell;
    uint32 RequiredReward;
    bool AllowsComplete;
};

constexpr TwilightPortal TwilightPortals[] = {
    {204876, 540900, 0, 5136, HORDE, 82450, 26798, true},
    {207686, 107767, 1, 5429, HORDE, 82621, 26830, false},
    {205248, 540901, 0, 5140, ALLIANCE, 85546, 27537, false},
    {207694, 108361, 0, 5428, ALLIANCE, 85545, 27537, false}
};

class go_twilight_highlands_portal : public GameObjectScript
{
public:
    go_twilight_highlands_portal() : GameObjectScript("go_twilight_highlands_portal") { }

    bool OnGossipHello(Player* player, GameObject* portal) override
    {
        for (auto const& route : TwilightPortals)
        {
            if (portal->GetEntry() != route.Entry || portal->GetDBTableGUIDLow() != route.Spawn ||
                portal->GetMapId() != route.Map || portal->GetAreaId() != route.Area)
                continue;

            if (player->IsAlive() && player->CanContact() && !player->IsSpectator() && !player->HasPendingTeleport() &&
                player->GetTeam() == route.Faction && portal->isSpawned() && player->canSeeOrDetect(portal) &&
                player->IsWithinDistInMap(portal, portal->GetInteractionDistance()) && player->IsWithinLOSInMap(portal) &&
                (player->GetQuestRewardStatus(route.RequiredReward) ||
                    (route.AllowsComplete && player->GetQuestStatus(route.RequiredReward) == QUEST_STATUS_COMPLETE &&
                        player->FindQuestSlot(route.RequiredReward) < MAX_QUEST_LOG_SIZE)))
                player->CastSpell(player, route.Spell, false);
            return true;
        }
        return false;
    }
};

constexpr uint32 WingsOverHighbank = 27516, Thordun = 45172, Kurdran = 45167, Lightning = 45768, FlyingThordun = 45770;
constexpr uint32 SummonLightning = 85375, SummonThordun = 85378, WingsArrival = 85382, ThordunProperties = 2924;
constexpr uint64 ShoreThordun = 154498, HighbankKurdran = 153766;
constexpr int8 ThordunSeat = 0, GryphonRiderSeat = 1;
constexpr uint32 WingsMenu = 45172, StartWingsFlight = GOSSIP_ACTION_INFO_DEF + 1;
Position const ShoreFlightReturn{-4476.38f, -6005.69f, 28.2044f, 3.19207f};
Position const HighbankCourtyard{-4902.93f, -6629.21f, 10.93f, 1.57f};

bool HasActiveWings(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == EasternKingdoms && player.GetTeam() == ALLIANCE &&
        player.GetQuestStatus(WingsOverHighbank) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(WingsOverHighbank) < MAX_QUEST_LOG_SIZE;
}

TempSummon* MakeQuestFlightActor(Player& player, uint32 quest, uint32 entry, uint32 propertiesId, uint32 spell,
    Position const& site, bool flying, uint32 lifetime)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;

    Map* map = player.GetMap();
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            entry, 0, player.GetTeam(), site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), site.GetOrientation()))
        return nullptr;
    if (flying && !actor->GetVehicleKit())
        return nullptr;

    actor->SetHomePosition(site);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    actor->setFaction(player.getFaction());
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(true);
    if (flying)
    {
        actor->SetDisableGravity(true);
        actor->SetCanFly(true);
    }
    actor->InitStats(lifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    auto* summon = actor.release();
    summon->InitSummon();
    return summon;
}

TempSummon* MakeWingsActor(Player& player, uint32 entry, uint32 properties, uint32 spell)
{
    auto const* placement = sSpellMgr->GetSpellTargetPosition(spell);
    if (!placement || placement->target_mapId != player.GetMapId())
        return nullptr;
    Position const site{placement->target_X, placement->target_Y, placement->target_Z, placement->target_Orientation};
    return MakeQuestFlightActor(player, WingsOverHighbank, entry, properties, spell, site, entry == Lightning, 190000);
}

struct npc_highbank_lightning : ScriptedAI
{
    explicit npc_highbank_lightning(Creature* creature) : ScriptedAI(creature) { }

    void SetGuide(TempSummon& thordun) { _guide = thordun.GetGUID(); }

    void PassengerBoarded(Unit* occupant, int8 seat, bool apply) override
    {
        if (!apply && !_finished && !_landed && seat == GryphonRiderSeat)
            if (auto* player = occupant->ToPlayer(); player && player == GetRider())
                Finish(player);
    }

    void DoAction(int32 action) override
    {
        if (action == RiderLogout && !_finished)
            Finish(GetRider());
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_finished)
            return;

        Player* player = GetRider();
        auto* guide = me->GetMap()->GetCreature(_guide);
        if (_remaining <= diff || !player || !HasActiveWings(*player) || me->IsQuestObjectExpired() ||
            !guide || !guide->IsAlive() || guide->IsDespawn() || guide->IsQuestObjectExpired())
        {
            Finish(player);
            return;
        }
        _remaining -= diff;

        if (_landed)
        {
            auto* kurdran = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, Kurdran, HighbankKurdran));
            if (!kurdran || !kurdran->IsAlive() || !guide->IsWithinDistInMap(kurdran, 7.0f) ||
                !player->IsWithinDistInMap(guide, 22.0f) || !player->IsWithinLOSInMap(guide))
                return;
            guide->CastSpell(player, WingsArrival, true);
            if (player->GetQuestStatus(WingsOverHighbank) == QUEST_STATUS_COMPLETE)
                Finish(player);
            return;
        }

        auto* vehicle = me->GetVehicleKit();
        if (vehicle->GetPassenger(ThordunSeat) != guide || vehicle->GetPassenger(GryphonRiderSeat) != player)
        {
            if (_inFlight || _remaining < 183000)
                Finish(player);
            return;
        }
        if (!_inFlight)
        {
            Movement::PointsArray path{{me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()},
                {-4500.f, -6033.f, 54.f}, {-4595.f, -6120.f, 108.f}, {-4672.f, -6245.f, 130.f},
                {-4745.f, -6375.f, 112.f}, {-4807.f, -6545.f, 76.f}, {-4855.f, -6668.f, 50.f},
                {-4941.f, -6674.f, 47.f}, {-4931.f, -6642.f, 27.f},
                {HighbankCourtyard.GetPositionX(), HighbankCourtyard.GetPositionY(), HighbankCourtyard.GetPositionZ()}};
            Movement::MoveSplineInit flight(*me);
            flight.MovebyPath(path);
            flight.SetFly();
            flight.SetVelocity(10.0f);
            flight.SetFacing(HighbankCourtyard.GetOrientation());
            flight.Launch();
            _inFlight = true;
            return;
        }
        if (!me->movespline->Finalized())
            return;
        if (me->GetExactDist(&HighbankCourtyard) > 2.0f)
        {
            Finish(player);
            return;
        }

        auto* kurdran = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, Kurdran, HighbankKurdran));
        if (!kurdran || !kurdran->IsAlive())
        {
            Finish(player);
            return;
        }
        _landed = true;
        player->ExitVehicle();
        guide->ExitVehicle();
        guide->GetMotionMaster()->MovePoint(1, kurdran->GetNearPosition(3.0f, 0.f));
    }

private:
    Player* GetRider() const
    {
        auto* owner = me->ToTempSummon();
        return owner ? ObjectAccessor::GetPlayer(*me, owner->GetSummonerGUID()) : nullptr;
    }

    void Finish(Player* player)
    {
        _finished = true;
        if (player)
        {
            bool const seated = player->GetVehicleBase() == me;
            if (seated)
                player->ExitVehicle();
            if (!_landed && _inFlight && player->IsAlive() && !player->HasPendingTeleport() &&
                player->GetMap() == me->GetMap() && (seated || player->IsWithinDistInMap(me, 12.0f)))
                player->NearTeleportTo(ShoreFlightReturn, false, true);
        }
        if (auto* guide = me->GetMap()->GetCreature(_guide))
            guide->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    ObjectGuid _guide;
    uint32 _remaining = 190000;
    bool _inFlight = false;
    bool _landed = false;
    bool _finished = false;
};

class npc_highbank_shore_thordun : public CreatureScript
{
public:
    npc_highbank_shore_thordun() : CreatureScript("npc_highbank_shore_thordun") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanStart(*player, *creature))
            return false;
        player->PrepareQuestMenu(creature->GetGUID());
        player->PlayerTalkClass->GetGossipMenu().SetMenuId(WingsMenu);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "I'm ready. Let's go!", GOSSIP_SENDER_MAIN, StartWingsFlight);
        player->SEND_GOSSIP_MENU(68, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != StartWingsFlight)
            return false;
        if (!CanStart(*player, *creature))
            return true;

        player->CLOSE_GOSSIP_MENU();
        auto* gryphon = MakeWingsActor(*player, Lightning, FlightProperties, SummonLightning);
        if (!gryphon)
            return true;
        auto* flight = dynamic_cast<npc_highbank_lightning*>(gryphon->AI());
        auto* guide = flight ? MakeWingsActor(*player, FlyingThordun, ThordunProperties, SummonThordun) : nullptr;
        if (!guide)
        {
            gryphon->DespawnOrUnsummon();
            return true;
        }
        flight->SetGuide(*guide);
        guide->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, ThordunSeat + 1, gryphon, true);
        player->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, GryphonRiderSeat + 1, gryphon, true);
        return true;
    }

private:
    static bool CanStart(Player& player, Creature& creature)
    {
        if (creature.GetDBTableGUIDLow() != ShoreThordun || creature.GetEntry() != Thordun || !creature.IsAlive() ||
            !HasActiveWings(player) || player.GetVehicle() || player.IsFlying() || player.isInFlight() ||
            !player.canSeeOrDetect(&creature) || !player.IsWithinDistInMap(&creature, INTERACTION_DISTANCE) ||
            !player.IsWithinLOSInMap(&creature))
            return false;

        for (auto const& guid : *player.GetSummonList(Lightning))
            if (auto* gryphon = player.GetMap()->GetCreature(guid); gryphon && !gryphon->IsDespawn() && !gryphon->IsQuestObjectExpired())
                return false;
        return true;
    }
};

constexpr uint32 KrazzWorks = 28595, Samophlange = 64584, ParkedGyrocopter = 50268, Gyrocopter = 50267, SummonGyrocopter = 93323;
constexpr uint64 HighbankTowerGyrocopter = 540918;
Position const HighbankTower{-5006.19f, -6767.42f, 44.4698f, 0.15708f};
Position const KrazzworksArrival{-2741.62f, -6531.87f, 200.749f, 0.54f};

bool CanRideToKrazzworks(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == EasternKingdoms && player.GetTeam() == HORDE && player.HasItemCount(Samophlange, 1, false) &&
        player.GetQuestStatus(KrazzWorks) == QUEST_STATUS_COMPLETE && player.FindQuestSlot(KrazzWorks) < MAX_QUEST_LOG_SIZE;
}

struct npc_krazzworks_gyrocopter : ScriptedAI
{
    explicit npc_krazzworks_gyrocopter(Creature* creature) : ScriptedAI(creature) { }

    void DoAction(int32 action) override
    {
        if (action == RiderLogout && !_finished)
            Finish(Owner(), false);
    }

    void PassengerBoarded(Unit* occupant, int8 seat, bool apply) override
    {
        if (!apply && !_finished && seat == 0 && occupant == Owner())
            Finish(occupant->ToPlayer(), false);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (_finished)
            return;
        auto* player = Owner();
        if (!_boarded)
        {
            if (!player || !CanRideToKrazzworks(*player) || _boardingTime <= diff)
            {
                Finish(player, false);
                return;
            }
            _boardingTime -= diff;
            if (me->GetVehicleKit()->GetPassenger(0) != player)
                return;

            Movement::PointsArray path{{me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()},
                {-4960.f, -6755.f, 97.f}, {-4320.f, -6740.f, 159.f}, {-3560.f, -6665.f, 251.f},
                {-2910.f, -6560.f, 298.f}, {-2785.f, -6571.f, 260.f},
                {KrazzworksArrival.GetPositionX(), KrazzworksArrival.GetPositionY(), KrazzworksArrival.GetPositionZ()}};
            Movement::MoveSplineInit flight(*me);
            flight.MovebyPath(path);
            flight.SetFly();
            flight.SetVelocity(33.25f);
            flight.SetFacing(KrazzworksArrival.GetOrientation());
            flight.Launch();
            _boarded = true;
            return;
        }
        if (!player || !CanRideToKrazzworks(*player) || me->GetVehicleKit()->GetPassenger(0) != player ||
            me->IsQuestObjectExpired() || _flightTime <= diff)
        {
            Finish(player, false);
            return;
        }
        _flightTime -= diff;
        if (me->movespline->Finalized())
            Finish(player, me->GetExactDist(&KrazzworksArrival) < 2.0f);
    }

private:
    Player* Owner() const
    {
        auto* summon = me->ToTempSummon();
        return summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
    }

    void Finish(Player* player, bool arrived)
    {
        _finished = true;
        if (player)
        {
            bool const seated = player->GetVehicleBase() == me;
            if (seated)
                player->ExitVehicle();
            if (!arrived && _boarded && player->IsAlive() && !player->HasPendingTeleport() &&
                player->GetMap() == me->GetMap() && (seated || player->IsWithinDistInMap(me, 12.0f)))
                player->NearTeleportTo(HighbankTower, false, true);
        }
        me->DespawnOrUnsummon();
    }

    uint32 _boardingTime = 5000;
    uint32 _flightTime = 100000;
    bool _boarded = false;
    bool _finished = false;
};

class spell_krazzworks_gyrocopter : public SpellScript
{
    PrepareSpellScript(spell_krazzworks_gyrocopter);

    Creature* FindTaxi(Player& player) const
    {
        return player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, ParkedGyrocopter, HighbankTowerGyrocopter));
    }

    SpellCastResult CheckTaxi()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !CanRideToKrazzworks(*player) || player->GetVehicle() || player->IsFlying() || player->isInFlight())
            return SPELL_FAILED_BAD_TARGETS;
        auto* parked = FindTaxi(*player);
        if (!parked || !parked->IsAlive() || !player->canSeeOrDetect(parked) ||
            !player->IsWithinDistInMap(parked, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(parked))
            return SPELL_FAILED_BAD_TARGETS;
        for (auto const& guid : *player->GetSummonList(Gyrocopter))
            if (auto* ride = player->GetMap()->GetCreature(guid); ride && !ride->IsDespawn() && !ride->IsQuestObjectExpired())
                return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void Board(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (CheckTaxi() != SPELL_CAST_OK)
            return;
        auto& player = *GetCaster()->ToPlayer();
        if (auto* ride = MakeQuestFlightActor(player, KrazzWorks, Gyrocopter, FlightProperties, SummonGyrocopter,
                FindTaxi(player)->GetPosition(), true, 110000))
            player.CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, 1, ride, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krazzworks_gyrocopter::CheckTaxi);
        OnEffectHit += SpellEffectFn(spell_krazzworks_gyrocopter::Board, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class highbank_flight_logout : public PlayerScript
{
public:
    highbank_flight_logout() : PlayerScript("highbank_flight_logout") { }

    void OnBeforeLogout(Player* player) override
    {
        if (!player->IsInWorld())
            return;
        for (uint32 entry : {Lightning, Gyrocopter})
        {
            auto const guids = *player->GetSummonList(entry);
            for (auto const& guid : guids)
                if (auto* ride = player->GetMap()->GetCreature(guid); ride && ride->HasQuestObjectScope() && !ride->IsDespawn() && ride->IsAIEnabled)
                    ride->AI()->DoAction(RiderLogout);
        }
    }
};

constexpr uint32 KitchenSink = 28589, KrazzCannon = 49680, KrazzCannonCredit = 49831;
constexpr uint64 KrazzCannonNorth = 540919, KrazzCannonSouth = 540920;

bool IsKrazzCannon(Creature const* cannon)
{
    return cannon && cannon->GetEntry() == KrazzCannon && cannon->GetMapId() == EasternKingdoms && cannon->GetAreaId() == 5137 &&
        (cannon->GetDBTableGUIDLow() == KrazzCannonNorth || cannon->GetDBTableGUIDLow() == KrazzCannonSouth);
}

bool CanOperateKrazzCannon(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetTeam() == HORDE && player.GetQuestStatus(KitchenSink) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(KitchenSink) < MAX_QUEST_LOG_SIZE;
}

class vehicle_krazz_cannon : public VehicleScript
{
public:
    vehicle_krazz_cannon() : VehicleScript("vehicle_krazz_cannon") { }

    void OnAddPassenger(Vehicle* vehicle, Unit* occupant, int8 seat) override
    {
        auto* player = occupant ? occupant->ToPlayer() : nullptr;
        if (seat == 0 && IsKrazzCannon(vehicle->GetBase()->ToCreature()) && player && CanOperateKrazzCannon(*player) &&
            !player->GetQuestObjectiveData(KitchenSink, KrazzCannonCredit))
            player->KilledMonsterCredit(KrazzCannonCredit);
    }
};

class krazz_cannon_cleanup : public PlayerScript
{
public:
    krazz_cannon_cleanup() : PlayerScript("krazz_cannon_cleanup") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (IsKrazzCannon(player->GetVehicleCreatureBase()) && !CanOperateKrazzCannon(*player) &&
            player->GetQuestStatus(KitchenSink) != QUEST_STATUS_COMPLETE)
            player->ExitVehicle();
    }
};

class spell_krazz_cannon_boarding : public SpellScript
{
    PrepareSpellScript(spell_krazz_cannon_boarding);

    SpellCastResult CheckBoarding()
    {
        auto* player = GetCaster()->ToPlayer();
        Unit* target = GetExplTargetUnit();
        auto* cannon = target ? target->ToCreature() : nullptr;
        if (!player || !CanOperateKrazzCannon(*player) || player->GetVehicle() || !IsKrazzCannon(cannon) ||
            !cannon->IsAlive() || !cannon->GetVehicleKit() || !cannon->GetVehicleKit()->HasEmptySeat(0) ||
            !player->canSeeOrDetect(cannon) || !player->IsWithinDistInMap(cannon, INTERACTION_DISTANCE) ||
            !player->IsWithinLOSInMap(cannon))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void DeferBoardingCredit(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krazz_cannon_boarding::CheckBoarding);
        OnEffectHitTarget += SpellEffectFn(spell_krazz_cannon_boarding::DeferBoardingCredit, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
    }
};

constexpr uint32 Reprisal = 28590, Skyshredder = 207227, SkyshredderBlackout = 91959;
constexpr uint32 CaptainKrazz = 48993;
constexpr uint64 CaptainKrazzSpawn = 153270;
constexpr uint32 OffTheWall = 28591, DeckPatch = 49378, ShorePatch = 49000;
constexpr uint64 DeckPatchSpawn = 153905, ShorePatchSpawn = 153906;
Position const SkyshredderArrival{-5.14235f, -5.11182f, -17.6076f, 4.71239f};

bool CanBoardSkyshredder(Player& player, Creature const* captain)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        player.GetMapId() == EasternKingdoms && player.GetTeam() == HORDE && !player.GetTransport() &&
        !player.GetVehicle() && !player.isInFlight() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(Reprisal) == QUEST_STATUS_COMPLETE && player.FindQuestSlot(Reprisal) < MAX_QUEST_LOG_SIZE &&
        captain && captain->GetEntry() == CaptainKrazz && captain->GetDBTableGUIDLow() == CaptainKrazzSpawn &&
        captain->IsInWorld() && captain->IsAlive() && player.IsWithinDistInMap(captain, INTERACTION_DISTANCE) &&
        player.IsWithinLOSInMap(captain);
}

class npc_krazz_skyshredder_dispatch : public CreatureScript
{
public:
    npc_krazz_skyshredder_dispatch() : CreatureScript("npc_krazz_skyshredder_dispatch") { }

    bool OnQuestAccept(Player* player, Creature* captain, Quest const* quest) override
    {
        if (quest->GetQuestId() == Reprisal && CanBoardSkyshredder(*player, captain))
        {
            player->RemoveAurasDueToSpell(SkyshredderBlackout, captain->GetGUID());
            captain->AddAura(SkyshredderBlackout, player);
        }
        return false;
    }
};

class spell_skyshredder_blackout : public AuraScript
{
    PrepareAuraScript(spell_skyshredder_blackout);

    void RememberAttempt(AuraEffect const*, AuraEffectHandleModes)
    {
        if (auto* player = GetTarget()->ToPlayer())
            _attempt = player->GetQuestCancellationReceipt(Reprisal);
    }

    void Arrive(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* player = GetTarget()->ToPlayer();
        auto* caster = GetCaster();
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || !player || !caster ||
            !_attempt || _attempt != player->GetQuestCancellationReceipt(Reprisal) ||
            !CanBoardSkyshredder(*player, caster->ToCreature()))
            return;

        auto* ship = player->GetMap()->GetMovingTransportByEntry(Skyshredder);
        if (!ship || !ship->InSamePhase(player) || !ship->m_model)
            return;

        float x, y, z, orientation;
        SkyshredderArrival.GetPosition(x, y, z, orientation);
        ship->CalculatePassengerPosition(x, y, z, &orientation);
        float floor = ship->m_model->getHeight(x, y, z + 1.0f, 3.0f, player->GetPhases(), true);
        if (std::abs(floor - z) > 1.0f || !Trinity::IsValidMapCoord(x, y, floor, orientation))
            return;

        Position deck = SkyshredderArrival;
        deck.m_positionZ += floor - z;
        player->m_movementInfo.transport.Pos.Relocate(deck);
        player->m_movementInfo.transport.VehicleSeatIndex = -1;
        player->m_movementInfo.transport.MoveTime = ship->GetPathProgress();
        ship->AddPassenger(player);
        if (!player->TeleportTo(EasternKingdoms, x, y, floor, orientation,
            TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_UNSUMMON_PET | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_SPELL))
            ship->RemovePassenger(player);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_skyshredder_blackout::RememberAttempt, EFFECT_0, SPELL_AURA_SCREEN_EFFECT, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_skyshredder_blackout::Arrive, EFFECT_0, SPELL_AURA_SCREEN_EFFECT, AURA_EFFECT_HANDLE_REAL);
    }

    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

class npc_skyshredder_patch : public CreatureScript
{
public:
    npc_skyshredder_patch() : CreatureScript("npc_skyshredder_patch") { }

    bool OnQuestReward(Player* player, Creature* patch, Quest const* quest, uint32) override
    {
        auto* ship = patch->GetTransport();
        if (quest->GetQuestId() != OffTheWall || !player->GetQuestRewardStatus(OffTheWall) || !player->IsAlive() ||
            player->HasPendingTeleport() || player->GetTeam() != HORDE || player->GetMapId() != EasternKingdoms ||
            patch->GetEntry() != DeckPatch || patch->GetDBTableGUIDLow() != DeckPatchSpawn ||
            !ship || ship->GetEntry() != Skyshredder || player->GetTransport() != ship)
            return false;

        auto* map = player->GetMap();
        auto const* placement = sObjectMgr->GetCreatureData(ShorePatchSpawn);
        if (!placement || placement->id != ShorePatch || placement->mapid != EasternKingdoms)
            return false;

        map->LoadGrid(placement->posX, placement->posY);
        auto* shore = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, ShorePatch, ShorePatchSpawn));
        if (shore && shore->IsAlive() && player->InSamePhase(shore))
        {
            Position arrival = shore->GetNearPosition(1.5f, 0.0f);
            player->TeleportTo(EasternKingdoms, &arrival, TELE_TO_NOT_UNSUMMON_PET | TELE_TO_SPELL);
        }
        return false;
    }
};

}

void AddSC_krazz_cannon()
{
    new vehicle_krazz_cannon();
    new krazz_cannon_cleanup();
    RegisterSpellScript(spell_krazz_cannon_boarding);
}

void AddSC_skyshredder_dispatch()
{
    new npc_krazz_skyshredder_dispatch();
    RegisterAuraScript(spell_skyshredder_blackout);
}

void AddSC_skyshredder_shore()
{
    new npc_skyshredder_patch();
}

void AddSC_twilight_shores()
{
    RegisterCreatureAI(npc_twilight_shores_seaplane);
    RegisterSpellScript(spell_twilight_shores_launch);
    RegisterCreatureAI(npc_highbank_parting_package);
    RegisterSpellScript(spell_highbank_plant_parting_package);
    RegisterCreatureAI(npc_gullet_spirit_shrine);
    RegisterSpellScript(spell_gullet_purifying_light);
    new twilight_shores_logout();
    new gullet_spirit_realm_cleanup();
    new go_twilight_highlands_portal();
    RegisterCreatureAI(npc_highbank_lightning);
    new npc_highbank_shore_thordun();
    RegisterCreatureAI(npc_krazzworks_gyrocopter);
    RegisterSpellScript(spell_krazzworks_gyrocopter);
    new highbank_flight_logout();
    AddSC_krazz_cannon();
    AddSC_skyshredder_dispatch();
    AddSC_skyshredder_shore();
}
