#pragma once

#include "DraenorRingBlessing.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "GossipDef.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "SpellMgr.h"

namespace DraenorRingBlessing
{
namespace
{
constexpr uint32 BeginRitual = 1;
constexpr uint32 MinimumPlayback = 30;
constexpr uint32 MaximumPlayback = 115;

Route const& ForPlayer(Player const& player)
{
    return player.GetTeamId() == TEAM_HORDE ? Horde : Alliance;
}

Position const& CeremonyPosition(Route const& route)
{
    static Position const karabor{85.9205f, -2753.97f, 62.5327f};
    static Position const throne{4185.7f, 5234.f, 65.45f};
    return route.Quest == LightBeWithYou ? karabor : throne;
}

bool AtCeremony(Player& player, Route const& route)
{
    return player.GetMapId() == MapId && player.IsInWorld() && player.CanContact() && player.IsAlive() &&
        !player.HasPendingTeleport() && !player.isInFlight() && !player.IsFlying() && !player.GetVehicle() &&
        player.GetExactDist(&CeremonyPosition(route)) <= 25.f;
}

bool IsSpeaker(Creature const& actor, Route const& route)
{
    return actor.GetMapId() == MapId && actor.GetEntry() == route.Speaker && actor.GetDBTableGUIDLow() == route.SpeakerSpawn;
}

bool CanStartRitual(Player& player, Creature const& actor, Route const& route)
{
    return IsSpeaker(actor, route) && AtCeremony(player, route) && actor.IsAlive() &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.HasAura(route.RitualSpell) &&
        player.IsWithinDistInMap(&actor, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&actor);
}

bool HasScenePackage(uint32 id, uint32 package)
{
    auto const* scene = sSpellMgr->GetSpellScene(id);
    return scene && uint32(scene->SceneScriptPackageID) == package;
}

void ClearRitual(Player& player, Route const& route)
{
    if (auto* progress = player.getQuestStatus(route.Quest); progress && progress->SavedScriptData > Acknowledged)
    {
        progress->SavedScriptData = 0;
        player.SetQuestStatus(route.Quest, progress->Status);
    }
    player.RemoveAurasDueToSpell(route.RitualSpell);
    player.RemoveAurasDueToSpell(Kneel);
    player.SendSpellScene(route.RitualScene, nullptr, false, nullptr);
}

class BlessingSpeaker final : public CreatureScript
{
public:
    BlessingSpeaker() : CreatureScript("npc_draenor_ring_blessing") { }

    CreatureAI* GetAI(Creature* actor) const override { return new SmartAI(actor); }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        auto const& route = ForPlayer(*player);
        if (!CanStartRitual(*player, *actor, route))
            return false;
        auto const* text = sBroadcastTextStore.LookupEntry(route.ReadyText);
        if (!text)
        {
            TC_LOG_ERROR("quest", "Ring blessing %u is missing its original gossip line %u", route.Quest, route.ReadyText);
            return true;
        }
        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->GetGossipMenu().SetMenuId(0);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None,
            DB2Manager::GetBroadcastTextValue(text, player->GetSession()->GetSessionDbLocaleIndex()), GOSSIP_SENDER_MAIN, BeginRitual);
        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, actor->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        auto const& route = ForPlayer(*player);
        if (!IsSpeaker(*actor, route) || sender != GOSSIP_SENDER_MAIN || action != BeginRitual)
            return false;
        if (!CanStartRitual(*player, *actor, route))
            return true;
        if (!HasScenePackage(route.RitualScene, route.RitualPackage))
        {
            TC_LOG_ERROR("quest", "Ring blessing %u is missing its original ceremony scene %u", route.Quest, route.RitualScene);
            return true;
        }
        player->CLOSE_GOSSIP_MENU();
        auto* progress = player->getQuestStatus(route.Quest);
        progress->SavedScriptData = uint32(GameTime::GetGameTime());
        player->SetQuestStatus(route.Quest, QUEST_STATUS_INCOMPLETE);
        player->CastSpell(player, Kneel, true);
        player->CastSpell(player, route.RitualSpell, true);
        if (!player->HasAura(route.RitualSpell) || !player->HasSceneStatus(route.RitualScene, SCENE_LAUNCH) ||
            player->HasSceneStatus(route.RitualScene, SCENE_COMPLETE))
        {
            ClearRitual(*player, route);
            TC_LOG_WARN("quest", "Ring blessing %u did not publish its ceremony for player %u", route.Quest, player->GetGUIDLow());
        }
        return true;
    }
};

class BlessingTerminal final : public SceneTriggerScript
{
public:
    BlessingTerminal() : SceneTriggerScript("scene_draenor_ring_blessing") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        auto const& route = ForPlayer(*player);
        if (uint32(scene->MiscValue) != route.RitualScene || uint32(scene->SceneScriptPackageID) != route.RitualPackage)
            return false;
        if (event == "cancel")
            ClearRitual(*player, route);
        if (event != "complete" || !player->HasSceneStatus(route.RitualScene, SCENE_COMPLETE))
            return true;

        auto* progress = player->getQuestStatus(route.Quest);
        uint32 const started = progress ? progress->SavedScriptData : 0;
        auto const elapsed = GameTime::GetGameTime() - started;
        if (!progress || progress->Status != QUEST_STATUS_INCOMPLETE || started <= Acknowledged ||
            !AtCeremony(*player, route) || !player->HasAura(route.RitualSpell) || elapsed < MinimumPlayback || elapsed > MaximumPlayback)
        {
            ClearRitual(*player, route);
            return true;
        }

        progress->SavedScriptData = Acknowledged;
        player->CastSpell(player, route.FinishSpell, true);
        if (player->GetQuestObjectiveData(route.Quest, BlessingCredit) != 1)
        {
            if (auto* current = player->getQuestStatus(route.Quest))
                current->SavedScriptData = 0;
            player->SetQuestStatus(route.Quest, QUEST_STATUS_INCOMPLETE);
            TC_LOG_WARN("quest", "Ring blessing %u completed playback without its native credit for player %u", route.Quest, player->GetGUIDLow());
        }
        else
        {
            player->SetQuestStatus(route.Quest, player->GetQuestStatus(route.Quest));
            if (!player->HasAura(route.BlessingSpell))
                player->CastSpell(player, route.BlessingSpell, true);
        }
        ClearRitual(*player, route);
        return true;
    }
};

class BlessingPlayer final : public PlayerScript
{
public:
    BlessingPlayer() : PlayerScript("player_draenor_ring_blessing") { }

    void OnLogin(Player* player) override { ResetPresentation(*player); }
    void OnBeforeLogout(Player* player) override { ResetPresentation(*player); }

    void OnUpdate(Player* player, uint32) override
    {
        auto const& route = ForPlayer(*player);
        auto* progress = player->getQuestStatus(route.Quest);
        bool const nearby = AtCeremony(*player, route);
        if (nearby && progress && progress->Status == QUEST_STATUS_COMPLETE && progress->SavedScriptData != Acknowledged)
            if (auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest))
            {
                for (auto const& objective : quest->GetObjectives())
                    if (objective.ObjectID == BlessingCredit)
                        player->SetQuestObjectiveData(quest, &objective, 0);
                player->IncompleteQuest(route.Quest);
            }
        if (player->HasAura(route.RitualSpell) && (!progress || progress->Status != QUEST_STATUS_INCOMPLETE ||
            progress->SavedScriptData <= Acknowledged || !nearby || GameTime::GetGameTime() - progress->SavedScriptData > MaximumPlayback))
            ClearRitual(*player, route);

        bool const attending = nearby && (player->IsActiveQuest(route.Quest) ||
            (player->GetQuestRewardStatus(route.Quest) && player->HasAura(route.BlessingSpell)));
        if (attending)
        {
            if (!player->HasAura(route.CrowdSpell) && HasScenePackage(route.CrowdScene, route.CrowdPackage))
                player->CastSpell(player, route.CrowdSpell, true);
        }
        else if (player->HasAura(route.CrowdSpell))
        {
            player->RemoveAurasDueToSpell(route.CrowdSpell);
            player->RemoveAurasDueToSpell(route.BlessingSpell);
        }
    }

private:
    static void ResetPresentation(Player& player)
    {
        auto const& route = ForPlayer(player);
        auto const* progress = player.getQuestStatus(route.Quest);
        if (player.HasAura(route.RitualSpell) || (progress && progress->SavedScriptData > Acknowledged))
            ClearRitual(player, route);
        player.RemoveAurasDueToSpell(route.CrowdSpell);
    }
};
}

void AddSC_draenor_ring_blessing()
{
    new BlessingSpeaker();
    new BlessingTerminal();
    new BlessingPlayer();
}
}
