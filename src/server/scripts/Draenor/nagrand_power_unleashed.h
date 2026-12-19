#ifndef LEGIONCORE_NAGRAND_POWER_UNLEASHED_H
#define LEGIONCORE_NAGRAND_POWER_UNLEASHED_H

#include "nagrand_kairozdormu_crossroads.h"

namespace KairozdormuTrail
{
namespace
{
constexpr uint32 KhadgarPortal = 230872, TowerTeleport = 169470;
Position const PortalSite{3737.1f, 4072.3f, 216.742f, 3.29f};
WorldLocation const TowerEntry{MapId, 3168.0f, 754.0f, 81.32f, 3.8f};

bool IsGladePortal(GameObject const& portal)
{
    return portal.GetMapId() == MapId && portal.GetEntry() == KhadgarPortal && portal.HasQuestObjectScope() &&
        portal.GetExactDist(&PortalSite) < 1.f;
}

bool CanUseGladePortal(Player& player, GameObject const& portal)
{
    auto const scope = portal.GetQuestObjectScope().lock();
    return IsGladePortal(portal) && scope && scope->Owner == player.GetGUID() && !portal.IsQuestObjectExpired() &&
        portal.isSpawned() && IsPresent(player) && player.CanContact() && player.GetMap() == portal.GetMap() &&
        player.GetQuestStatus(PowerUnleashed) == QUEST_STATUS_INCOMPLETE && !player.isInCombat() &&
        player.GetUnitBeingMoved() == &player && !player.GetVehicle() && !player.GetTransport() &&
        portal.IsWithinDistInMap(&player, portal.GetInteractionDistance()) &&
        player.canSeeOrDetect(&portal) && player.IsWithinLOSInMap(&portal);
}

GameObject* FindGladePortal(Player const& player)
{
    std::list<GameObject*> portals;
    player.GetGameObjectListWithEntryInGrid(portals, KhadgarPortal, 40.f);
    for (auto* portal : portals)
        if (IsGladePortal(*portal) && !portal->IsQuestObjectExpired() && portal->isSpawned())
            if (auto const scope = portal->GetQuestObjectScope().lock(); scope && scope->Owner == player.GetGUID())
                return portal;
    return nullptr;
}

void PublishGladePortal(Player& player)
{
    auto* const map = player.GetMap();
    auto portal = std::make_unique<GameObject>();
    auto const id = sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate();
    if (!portal->Create(id, KhadgarPortal, map, player.GetPhaseMask(), PortalSite, G3D::Quat{0.f, 0.f, 0.f, 1.f}, 100, GO_STATE_READY))
        return;
    portal->SetPhaseId(player.GetPhases(), false);
    portal->SetSpawnedByDefault(false);
    portal->SetRespawnTime(120);
    portal->SetLootState(GO_READY);
    portal->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(PowerUnleashed, portal.get());
    if (portal->HasQuestObjectScope() && map->AddToMap(portal.get()))
        portal.release();
}

class go_nagrand_power_unleashed_portal final : public GameObjectAI
{
public:
    using GameObjectAI::GameObjectAI;

    bool GossipUse(Player* player) override { return Use(*player); }
    bool GossipHello(Player* player, bool /*report*/) override { return Use(*player); }

private:
    bool Use(Player& player)
    {
        if (!IsGladePortal(*go))
            return false; // Preserve the template's placed Ley Portals.
        if (CanUseGladePortal(player, *go))
            player.CastSpell(&player, TowerTeleport, true);
        return true;
    }
};

class spell_nagrand_power_unleashed_portal final : public SpellScript
{
    PrepareSpellScript(spell_nagrand_power_unleashed_portal);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        if (player && IsPresent(*player) && player->GetExactDist(&PortalSite) <= 12.f)
            if (auto* portal = FindGladePortal(*player); portal && CanUseGladePortal(*player, *portal))
                return SPELL_CAST_OK;
        return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void SetTowerDestination(SpellEffIndex index)
    {
        auto* destination = GetHitDest();
        if (!destination || Check() != SPELL_CAST_OK)
        {
            PreventHitDefaultEffect(index);
            return;
        }
        destination->WorldRelocate(TowerEntry);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_nagrand_power_unleashed_portal::Check);
        OnEffectHitTarget += SpellEffectFn(spell_nagrand_power_unleashed_portal::SetTowerDestination, EFFECT_0, SPELL_EFFECT_TELEPORT_L);
    }
};

class player_nagrand_power_unleashed final : public PlayerScript
{
public:
    player_nagrand_power_unleashed() : PlayerScript("player_nagrand_power_unleashed") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (player->GetQuestStatus(PowerUnleashed) != QUEST_STATUS_INCOMPLETE || !IsPresent(*player) ||
            player->GetExactDist(&PortalSite) > 24.f || !FindActor(*player, Khadgar, Glade))
            return;
        if (!FindGladePortal(*player))
            PublishGladePortal(*player);
    }
};
}

void AddSC_nagrand_power_unleashed()
{
    RegisterGameObjectAI(go_nagrand_power_unleashed_portal);
    RegisterSpellScript(spell_nagrand_power_unleashed_portal);
    new player_nagrand_power_unleashed();
}
}

#endif
