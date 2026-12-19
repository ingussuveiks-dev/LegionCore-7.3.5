#ifndef DRAENOR_KHADGAR_TASK_H
#define DRAENOR_KHADGAR_TASK_H

#include "KhadgarTask.h"
#include "ObjectAccessor.h"

namespace KhadgarTask
{
constexpr uint32 Quest = 35989, Archmage = 83823, Spawn = 14620011;
constexpr uint32 MapId = 1116, Menu = 16796, PlanOption = 0;
constexpr uint32 Credit = 83860, FinishSpell = 167842, IntroPhase = 167764;
constexpr uint32 AllianceSpell = 167768, HordeSpell = 173155;
constexpr uint32 AlliancePackage = 977, HordePackage = 1027;
constexpr uint32 EarliestCompletion = 95000, AttemptTimeout = 150000;
constexpr float TowerRange = 24.0f;

struct Intro
{
    uint32 Spell;
    uint32 Scene;
    uint32 Package;
};

Intro GetIntro(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? Intro{AllianceSpell, AllianceScene, AlliancePackage} : Intro{HordeSpell, HordeScene, HordePackage};
}

void CancelIntro(Player& player)
{
    // Spell 178572 schedules these removals. Cancellation and logout need to
    // retire this scene before another attempt starts or the character is saved.
    player.RemoveAurasDueToSpell(AllianceSpell);
    player.RemoveAurasDueToSpell(HordeSpell);
    player.RemoveAurasDueToSpell(IntroPhase);
}

struct npc_talador_khadgar_task : ScriptedAI
{
    explicit npc_talador_khadgar_task(Creature* creature) : ScriptedAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != Menu || option != PlanOption || me->GetEntry() != Archmage || me->GetDBTableGUIDLow() != Spawn ||
            !CanWatch(*player) || player->isInCombat() || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;

        GossipMenu const& gossip = player->PlayerTalkClass->GetGossipMenu();
        if (gossip.GetMenuId() != Menu || !gossip.GetItem(PlanOption) || _waiting.count(player->GetGUID()))
            return;

        Intro const intro = GetIntro(*player);
        SpellScene const* scene = sSpellMgr->GetSpellScene(intro.Scene);
        auto attempt = player->GetQuestCancellationReceipt(Quest);
        if (!attempt || !scene || scene->SceneScriptPackageID != int32(intro.Package))
            return;

        if (player->HasAura(AllianceSpell) || player->HasAura(HordeSpell))
            CancelIntro(*player);
        if (player->CastSpell(player, intro.Spell, true) != SPELL_CAST_OK || !player->HasAura(intro.Spell) ||
            !player->HasSceneStatus(intro.Scene, SCENE_LAUNCH) || player->HasSceneStatus(intro.Scene, SCENE_COMPLETE))
        {
            CancelIntro(*player);
            return;
        }

        _waiting.emplace(player->GetGUID(), Attempt{std::move(attempt), getMSTime()});
        player->PlayerTalkClass->SendCloseGossip();
        player->PlayerTalkClass->ClearMenus();
    }

    void End(Player& player, bool complete)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end())
            return;

        Intro const intro = GetIntro(player);
        if (complete && !player.HasSceneStatus(intro.Scene, SCENE_COMPLETE))
            return; // A named scene event is not the playback-complete receipt.

        if (complete && CanContinue(player, pending->second) && GetMSTimeDiffToNow(pending->second.Start) >= EarliestCompletion)
        {
            pending->second.CastingCredit = true;
            player.CastSpell(&player, FinishSpell, true);
        }
        _waiting.erase(player.GetGUID());
        if (player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE)
            CancelIntro(player);
    }

    bool TakeCredit(Player& player)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end() || !pending->second.CastingCredit || !CanContinue(player, pending->second))
            return false;
        pending->second.CastingCredit = false;
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_waiting.empty())
            return;
        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 1000;

        for (auto pending = _waiting.begin(); pending != _waiting.end();)
        {
            Player* player = ObjectAccessor::FindPlayer(pending->first);
            if (player && CanContinue(*player, pending->second))
            {
                ++pending;
                continue;
            }
            pending = _waiting.erase(pending);
            if (player && (player->HasAura(AllianceSpell) || player->HasAura(HordeSpell)))
                CancelIntro(*player);
        }
    }

private:
    struct Attempt
    {
        std::shared_ptr<QuestCancellationReceipt const> Receipt;
        uint32 Start;
        bool CastingCredit = false;
    };

    bool CanWatch(Player const& player) const
    {
        return me->GetMapId() == MapId && me->IsAlive() && player.GetMap() == me->GetMap() && player.IsAlive() &&
            !player.IsSpectator() && !player.HasPendingTeleport() && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE &&
            me->GetExactDist(&player) <= TowerRange;
    }

    bool CanContinue(Player& player, Attempt const& attempt) const
    {
        return player.CanContact() && CanWatch(player) && player.HasAura(GetIntro(player).Spell) &&
            player.GetQuestCancellationReceipt(Quest) == attempt.Receipt && GetMSTimeDiffToNow(attempt.Start) < AttemptTimeout;
    }

    std::unordered_map<ObjectGuid, Attempt> _waiting;
    uint32 _checkTimer = 1000;
};

npc_talador_khadgar_task* GetArchmage(Player& player)
{
    if (player.GetMapId() != MapId)
        return nullptr;
    Creature* actor = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Archmage, Spawn));
    return actor ? dynamic_cast<npc_talador_khadgar_task*>(actor->AI()) : nullptr;
}

class scene_talador_khadgar_task : public SceneTriggerScript
{
public:
    scene_talador_khadgar_task() : SceneTriggerScript("scene_talador_khadgar_task") { }

    bool OnTrigger(Player* player, SpellScene const* trigger, std::string event) override
    {
        Intro const intro = GetIntro(*player);
        if (trigger->MiscValue == int32(intro.Scene) && trigger->SceneScriptPackageID == int32(intro.Package) &&
            (event == "complete" || event == "cancel"))
            if (auto* archmage = GetArchmage(*player))
                archmage->End(*player, event == "complete");
        return true;
    }
};

class spell_talador_khadgar_task_credit : public SpellScript
{
    PrepareSpellScript(spell_talador_khadgar_task_credit);

    bool Validate(SpellInfo const* info) override
    {
        return info->GetEffect(EFFECT_0, DIFFICULTY_NONE)->MiscValue == Credit;
    }

    void CheckPlayback(SpellEffIndex index)
    {
        Player* player = GetHitPlayer();
        auto* archmage = player && GetCaster() == player ? GetArchmage(*player) : nullptr;
        if (!archmage || !archmage->TakeCredit(*player))
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_talador_khadgar_task_credit::CheckPlayback, EFFECT_0, SPELL_EFFECT_KILL_CREDIT);
    }
};

class player_talador_khadgar_task : public PlayerScript
{
public:
    player_talador_khadgar_task() : PlayerScript("player_talador_khadgar_task") { }

    void OnLogin(Player* player) override { ClearStaleIntro(*player); }
    void OnBeforeLogout(Player* player) override { ClearStaleIntro(*player); }

private:
    static void ClearStaleIntro(Player& player)
    {
        if (player.HasAura(AllianceSpell) || player.HasAura(HordeSpell))
            CancelIntro(player);
    }
};

void AddSC_talador_khadgar_task()
{
    RegisterCreatureAI(npc_talador_khadgar_task);
    RegisterSpellScript(spell_talador_khadgar_task_credit);
    new scene_talador_khadgar_task();
    new player_talador_khadgar_task();
}
}

#endif
