#ifndef LEGION_TANAAN_ASSAULT_BASE_SCRIPT_H
#define LEGION_TANAAN_ASSAULT_BASE_SCRIPT_H

#include "TanaanAssaultBase.h"

namespace TanaanAssaultBase
{
Route const& For(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? Alliance : Horde;
}

namespace
{
bool CanAct(Player& player, Route const& route)
{
    return For(player).Quest == route.Quest && player.IsInWorld() && player.GetMapId() == MapId &&
        player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE;
}

bool AtFlag(Player& player, Route const& route)
{
    return CanAct(player, route) && player.GetExactDist(route.Flag) < 18.0f &&
        player.GetQuestObjectiveData(route.Quest, route.EscortCredit) && !player.GetQuestObjectiveData(route.Quest, BannerCredit);
}

bool OwnsEscort(Player const& player, Creature const& escort, Route const& route)
{
    auto const* summon = escort.ToTempSummon();
    return summon && summon->GetSummonerGUID() == player.GetGUID() && escort.GetEntry() == route.Escort &&
        escort.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == route.EscortSpell && escort.HasQuestObjectScope() &&
        !escort.IsQuestObjectExpired() && escort.CanTargetQuestObject(&player);
}

bool HasBanner(Player& player, Route const& route)
{
    std::list<GameObject*> banners;
    player.GetGameObjectListWithEntryInGrid(banners, route.Banner, 20.0f);
    return std::any_of(banners.begin(), banners.end(), [&player](GameObject const* banner)
    {
        return banner->isSpawned() && !banner->IsPreDelete() && banner->HasQuestObjectScope() && banner->CanTargetQuestObject(&player);
    });
}

void SetSceneRequest(Player& player, Route const& route, uint32 state)
{
    if (auto* progress = player.getQuestStatus(route.Quest); progress && progress->SavedScriptData != state)
    {
        progress->SavedScriptData = state;
        player.SetQuestStatus(route.Quest, progress->Status);
    }
}
}

bool CanSummonEscort(Player* player, Route const& route)
{
    if (!player || !CanAct(*player, route) || player->GetExactDist(route.Start) > 18.0f ||
        player->GetQuestObjectiveData(route.Quest, route.EscortCredit))
        return false;
    for (auto const& guid : *player->GetSummonList(route.Escort))
        if (auto const* escort = player->GetMap()->GetCreature(guid); escort && escort->IsInWorld() &&
            escort->IsAlive() && !escort->IsDespawn() && OwnsEscort(*player, *escort, route))
            return false;
    return true;
}

bool CanPublishBanner(WorldObject& source, Route const& route, Position const& position)
{
    if (position.GetExactDist(route.Flag) > 0.1f)
        return false;
    if (auto* player = source.ToPlayer())
        return AtFlag(*player, route);
    auto const* escort = source.ToCreature();
    auto const* summon = escort ? escort->ToTempSummon() : nullptr;
    auto* player = summon && summon->GetSummoner() ? summon->GetSummoner()->ToPlayer() : nullptr;
    return player && CanAct(*player, route) && OwnsEscort(*player, *escort, route) && escort->IsAlive() &&
        escort->GetExactDist(route.EscortEnd) < 2.0f && !player->GetQuestObjectiveData(route.Quest, BannerCredit);
}

struct go_tanaan_assault_banner : GameObjectAI
{
    explicit go_tanaan_assault_banner(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (!player)
            return true;
        Route const& route = For(*player);
        if (!AtFlag(*player, route) || player->GetUnitBeingMoved() != player || player->IsNonMeleeSpellCast(false) ||
            player->HasAura(route.SceneSpell) || go->GetEntry() != route.Banner || go->GetMapId() != MapId ||
            go->GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER || go->GetGOInfo()->spellCaster.spell != route.SceneSpell ||
            !go->isSpawned() || !go->HasQuestObjectScope() || !go->CanTargetQuestObject(player) ||
            !player->canSeeOrDetect(go) || !go->IsWithinDistInMap(player, go->GetInteractionDistance()) ||
            !player->IsWithinLOSInMap(go))
            return true;

        if (player->NeedDismount())
            player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        SetSceneRequest(*player, route, SceneRequested);
        if (player->CastSpell(player, route.SceneSpell, false) != SPELL_CAST_OK)
            SetSceneRequest(*player, route, 0);
        return true;
    }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }
};

class AssaultBannerScene : public SceneTriggerScript
{
public:
    AssaultBannerScene() : SceneTriggerScript("scene_tanaan_assault_banner") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        auto const& route = For(*player);
        if (uint32(scene->MiscValue) != route.Scene || uint32(scene->SceneScriptPackageID) != route.ScenePackage)
            return false;

        auto const* progress = player->getQuestStatus(route.Quest);
        if (!progress || progress->SavedScriptData != SceneRequested)
            return true;
        if (event == "cancel")
        {
            SetSceneRequest(*player, route, 0);
            player->RemoveAurasDueToSpell(route.SceneSpell);
            return true;
        }
        if (event != "complete" || !player->HasSceneStatus(route.Scene, SCENE_COMPLETE))
            return true;

        SetSceneRequest(*player, route, 0);
        if (AtFlag(*player, route) && player->HasAura(route.SceneSpell))
            player->CastSpell(player, route.FlagSpell, true);
        return true;
    }
};

class AssaultBaseRecovery : public PlayerScript
{
public:
    AssaultBaseRecovery() : PlayerScript("player_tanaan_assault_base") { }

    void OnLogin(Player* player) override
    {
        Route const& route = For(*player);
        SetSceneRequest(*player, route, 0);
        player->RemoveAurasDueToSpell(route.SceneSpell);
    }

    void OnUpdateZone(Player* player, uint32 zone, uint32 /*area*/) override
    {
        if (zone != 6723 || player->GetMapId() != MapId)
            return;

        Route const& route = For(*player);
        if (AtFlag(*player, route) && !player->HasAura(route.SceneSpell) && !HasBanner(*player, route))
            player->SummonGameObject(route.Banner, route.Flag, route.Flag.GetOrientation(), 0, 0, 0, 0, 20);
        else if (CanSummonEscort(player, route))
            player->CastSpell(player, route.EscortSpell, true);
    }
};
}

#endif
