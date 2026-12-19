#include "hellfire_citadel.h"
#include "DB2Stores.h"
#include "HellfireCitadelAttunements.h"
#include "MotionMaster.h"
#include "Player.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "WaypointManager.h"

namespace
{
using namespace HellfireCitadelAttunements;

struct CitadelShortcut
{
    uint32 Portal, Flight, Path, ArrivalSpell;
    uint64 Spawn;
    Position LaunchEnd;
    bool Fel;
};

Position const EntryPoint{3973.25f, -756.733f, 35.1607f, 1.81813f};
CitadelShortcut const Shortcuts[] = {
    {96234, 189647, 457700, 186909, 19616952, {3960.0443f, -710.5609f, 56.f}, false},
    {96233, 189665, 457730, 186911, 19616953, {3962.9530f, -709.8265f, 56.f}, true},
};

bool IsEntrancePortal(Creature const& actor, CitadelShortcut const& route)
{
    return actor.GetMapId() == MapId && actor.GetEntry() == route.Portal && actor.GetDBTableGUIDLow() == route.Spawn;
}

bool HasConduit(Player const& player, RaidDifficulty const& mode, bool fel)
{
    return std::any_of(&mode, Difficulties.data() + Difficulties.size(), [&](RaidDifficulty const& quest)
    {
        return player.GetQuestRewardStatus(fel ? quest.FelQuest : quest.SoulQuest);
    });
}

bool CanSeeShortcut(Player const& player, CitadelShortcut const& route)
{
    if (!player.IsInWorld() || player.GetMapId() != MapId || player.IsSpectator() || !player.GetInstanceScript())
        return false;
    auto const* mode = ForDifficulty(player.GetMap()->GetDifficultyID());
    if (!mode)
        return false;
    if (HasConduit(player, *mode, route.Fel))
        return true;
    if (!player.GetGroup())
        return false;
    for (auto const& reference : player.GetMap()->GetPlayers())
        if (auto* member = reference.getSource(); member && member != &player && member->IsInWorld() &&
            member->GetMap() == player.GetMap() && !member->IsSpectator() && member->GetGroup() == player.GetGroup() &&
            HasConduit(*member, *mode, route.Fel))
            return true;
    return false;
}

bool AtEntranceFlight(Player const& player)
{
    return player.IsInWorld() && player.GetMapId() == MapId && player.GetExactDist2d(&EntryPoint) < 70.f;
}

bool HasFlightAura(Player const& player)
{
    return player.HasAura(Shortcuts[0].Flight) || player.HasAura(Shortcuts[1].Flight);
}

struct npc_hfc_attunement_portal final : ScriptedAI
{
    explicit npc_hfc_attunement_portal(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        auto* player = seer ? seer->ToPlayer() : nullptr;
        auto const& route = Shortcuts[me->GetEntry() == Shortcuts[1].Portal ? 1 : 0];
        return IsEntrancePortal(*me, route) && player && CanSeeShortcut(*player, route);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_refresh > diff)
            _refresh -= diff;
        else
        {
            _refresh = IN_MILLISECONDS;
            me->UpdateObjectVisibility();
        }
    }

private:
    uint32 _refresh = IN_MILLISECONDS;
};

class spell_hfc_attunement_flight final : public SpellScript
{
    PrepareSpellScript(spell_hfc_attunement_flight);

    SpellCastResult CheckEntrance()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const& route = Shortcuts[GetSpellInfo()->Id == Shortcuts[1].Flight ? 1 : 0];
        if (!player || !AtEntranceFlight(*player) || !player->IsAlive() || player->isInCombat() || player->IsMounted() ||
            player->HasPendingTeleport() || player->GetTransport() || player->GetVehicle() || player->IsFlying() ||
            player->IsFalling() || player->isInFlight() || HasFlightAura(*player) || !CanSeeShortcut(*player, route))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        auto* portal = player->GetMap()->GetCreature(GetOriginalTargetGUID());
        if (!portal || !IsEntrancePortal(*portal, route) || !portal->IsAlive() ||
            !player->IsWithinDistInMap(portal, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(portal))
            return SPELL_FAILED_BAD_TARGETS;
        auto const* path = sWaypointMgr->GetPathScript(route.Path);
        auto const* arrival = sSpellMgr->GetSpellTargetPosition(route.ArrivalSpell);
        if (!path || path->empty() || !arrival || arrival->target_mapId != MapId)
        {
            TC_LOG_ERROR("quest", "Hellfire Citadel entrance portal %u is missing its movement path or arrival", route.Portal);
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        }
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hfc_attunement_flight::CheckEntrance);
    }
};

class spell_hfc_attunement_flight_timeout final : public AuraScript
{
    PrepareAuraScript(spell_hfc_attunement_flight_timeout);

    void BoundFlight(AuraEffect const*, AuraEffectHandleModes)
    {
        GetAura()->SetMaxDuration(12 * IN_MILLISECONDS);
        GetAura()->SetDuration(12 * IN_MILLISECONDS);
    }

    void RestoreMovement(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* player = GetTarget()->ToPlayer();
        if (!player || !AtEntranceFlight(*player) ||
            player->GetMotionMaster()->GetCurrentMovementGeneratorType() != WAYPOINT_MOTION_TYPE)
            return;
        player->StopMoving();
        player->GetMotionMaster()->Initialize();
        if (player->IsAlive() && !player->HasPendingTeleport())
            player->NearTeleportTo(EntryPoint);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_hfc_attunement_flight_timeout::BoundFlight, EFFECT_1, SPELL_AURA_FLY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_hfc_attunement_flight_timeout::RestoreMovement, EFFECT_1, SPELL_AURA_FLY, AURA_EFFECT_HANDLE_REAL);
    }
};

class player_hfc_attunement_arrival final : public PlayerScript
{
public:
    player_hfc_attunement_arrival() : PlayerScript("player_hfc_attunement_arrival") { }

    void OnMovementInform(Player* player, uint32 type, uint32 id) override
    {
        if (type != WAYPOINT_MOTION_TYPE || !AtEntranceFlight(*player))
            return;
        for (auto const& route : Shortcuts)
        {
            if (id != route.Path || !player->HasAura(route.Flight))
                continue;
            player->RemoveAurasDueToSpell(route.Flight);
            if (!player->IsAlive() || player->HasPendingTeleport())
                return;
            if (player->GetExactDist(&route.LaunchEnd) < 3.f &&
                player->CastSpell(player, route.ArrivalSpell, true) == SPELL_CAST_OK)
                return;
            TC_LOG_WARN("quest", "Hellfire Citadel entrance path %u ended without a valid transfer", id);
            player->NearTeleportTo(EntryPoint);
        }
    }

    void OnBeforeLogout(Player* player) override
    {
        if (!AtEntranceFlight(*player) || !HasFlightAura(*player))
            return;
        player->GetMotionMaster()->Initialize();
        for (auto const& route : Shortcuts)
            player->RemoveAurasDueToSpell(route.Flight);
        if (!player->IsAlive() || player->HasPendingTeleport())
            return;
        player->GetTeleportDest().WorldRelocate(MapId, EntryPoint.GetPositionX(), EntryPoint.GetPositionY(),
            EntryPoint.GetPositionZ(), EntryPoint.GetOrientation());
        player->SetSemaphoreTeleportFar(true);
        player->SetSemaphoreTeleportNear(false);
    }
};
}

class instance_hellfire_citadel : public InstanceMapScript
{
public:
    instance_hellfire_citadel() : InstanceMapScript("instance_hellfire_citadel", 1448) {}

    struct instance_hellfire_citadel_InstanceMapScript : public InstanceScript
    {
        instance_hellfire_citadel_InstanceMapScript(InstanceMap* map) : InstanceScript(map) {}

        WorldLocation loc_res_pla;

        void Initialize() override
        {
            SetHeaders(DataHeader);
            SetBossNumber(MAX_ENCOUNTER);
        }

        void OnCreatureCreate(Creature* creature) override {}

        void OnGameObjectCreate(GameObject* gameObject) override {}

        void SetData(uint32 type, uint32 data) override {}

        uint32 GetData(uint32 type) const override
        {
            if (type == HellfireCitadelAttunements::IronReaverEncounter)
                if (DungeonEncounterEntry const* reaver = sDungeonEncounterStore.LookupEntry(HellfireCitadelAttunements::IronReaverEncounter))
                    return (GetCompletedEncounterMask() & (1u << reaver->Bit)) != 0;
            return 0;
        }

        ObjectGuid GetGuidData(uint32 type) const
        {
            return ObjectGuid::Empty;
        }

        WorldLocation* GetClosestGraveYard(float x, float y, float z) override
        {
            uint32 graveyardId = 5022;

            if (WorldSafeLocsEntry const* gy = sWorldSafeLocsStore.LookupEntry(graveyardId))
            {
                loc_res_pla.WorldRelocate(gy->MapID, gy->Loc.X, gy->Loc.Y, gy->Loc.Z);
            }

            return &loc_res_pla;
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_hellfire_citadel_InstanceMapScript(map);
    }
};

void AddSC_instance_hellfire_citadel()
{
    new instance_hellfire_citadel();
    RegisterCreatureAI(npc_hfc_attunement_portal);
    RegisterSpellScript(spell_hfc_attunement_flight);
    RegisterAuraScript(spell_hfc_attunement_flight_timeout);
    new player_hfc_attunement_arrival();
}
