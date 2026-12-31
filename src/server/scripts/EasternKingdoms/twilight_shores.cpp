#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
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
#include "SpellScript.h"
#include "TemporarySummon.h"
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
}
