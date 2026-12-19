#ifndef DRAENOR_KHADGAR_TASK_H
#define DRAENOR_KHADGAR_TASK_H

#include "KhadgarTask.h"
#include "KairozdormuTrail.h"
#include "ObjectAccessor.h"

namespace KhadgarTask
{
constexpr uint32 Archmage = 83823, Spawn = 14620011, MapId = 1116, Menu = 16796;
constexpr uint32 PlanOption = 0, ScryingOption = 1, KhadgarPhase = 167764;

struct Chapter
{
    uint32 Quest;
    uint32 StartSpell;
    uint32 Scene;
    uint32 Package;
    uint32 FinishSpell;
    uint32 Credit;
    uint32 EarliestCompletion;
    uint32 Timeout;
    float Range;
};

constexpr Chapter AllianceIntro{35989, 167768, AllianceScene, 977, 167842, 83860, 95000, 150000, 24.0f};
constexpr Chapter HordeIntro{35989, 173155, HordeScene, 1027, 167842, 83860, 95000, 150000, 24.0f};
constexpr Chapter Scrying{35994, 169316, ScryingScene, 997, 169319, 84690, 50000, 90000, 40.0f};

Chapter const* ChapterForOption(Player const& player, uint32 option)
{
    if (option == PlanOption)
        return player.GetTeam() == ALLIANCE ? &AllianceIntro : &HordeIntro;
    if (option == ScryingOption)
        return &Scrying;
    return nullptr;
}

void CancelChapter(Player& player, Chapter const& chapter)
{
    // The native cleanup spells schedule aura removals. Cancellation and logout need to
    // retire this scene before another attempt starts or the character is saved.
    player.RemoveAurasDueToSpell(chapter.StartSpell);
    player.RemoveAurasDueToSpell(KhadgarPhase);
}

void ClearStaleScenes(Player& player)
{
    for (auto const* chapter : {&AllianceIntro, &HordeIntro, &Scrying})
        if (player.HasAura(chapter->StartSpell))
            CancelChapter(player, *chapter);
}

struct npc_talador_khadgar_task : ScriptedAI
{
    explicit npc_talador_khadgar_task(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (me->GetMapId() == MapId && me->GetDBTableGUIDLow() == Spawn && quest->GetQuestId() == KairozdormuTrail::FugitiveDragon)
            SendTaladorLine(*player, *me, 86354, CHAT_MSG_MONSTER_SAY);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        Chapter const* chapter = ChapterForOption(*player, option);
        if (menu != Menu || !chapter || me->GetEntry() != Archmage || me->GetDBTableGUIDLow() != Spawn ||
            !CanWatch(*player, *chapter) || player->isInCombat() || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;

        GossipMenu const& gossip = player->PlayerTalkClass->GetGossipMenu();
        if (gossip.GetMenuId() != Menu || !gossip.GetItem(option) || _waiting.count(player->GetGUID()))
            return;

        SpellScene const* scene = sSpellMgr->GetSpellScene(chapter->Scene);
        auto attempt = player->GetQuestCancellationReceipt(chapter->Quest);
        if (!attempt || !scene || scene->SceneScriptPackageID != int32(chapter->Package))
            return;

        ClearStaleScenes(*player);
        if (player->CastSpell(player, chapter->StartSpell, true) != SPELL_CAST_OK || !player->HasAura(chapter->StartSpell) ||
            !player->HasSceneStatus(chapter->Scene, SCENE_LAUNCH) || player->HasSceneStatus(chapter->Scene, SCENE_COMPLETE))
        {
            CancelChapter(*player, *chapter);
            return;
        }

        _waiting.emplace(player->GetGUID(), Attempt{chapter, std::move(attempt), getMSTime()});
        player->PlayerTalkClass->SendCloseGossip();
        player->PlayerTalkClass->ClearMenus();
    }

    void End(Player& player, SpellScene const& scene, bool complete)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end())
            return;

        Chapter const& chapter = *pending->second.Route;
        if (scene.MiscValue != int32(chapter.Scene) || scene.SceneScriptPackageID != int32(chapter.Package))
            return;
        if (complete && !player.HasSceneStatus(chapter.Scene, SCENE_COMPLETE))
            return; // A named scene event is not the playback-complete receipt.

        if (complete && CanContinue(player, pending->second) && GetMSTimeDiffToNow(pending->second.Start) >= chapter.EarliestCompletion)
        {
            pending->second.CastingCredit = true;
            player.CastSpell(&player, chapter.FinishSpell, true);
        }
        _waiting.erase(player.GetGUID());
        if (player.GetQuestStatus(chapter.Quest) != QUEST_STATUS_COMPLETE && player.HasAura(chapter.StartSpell))
            CancelChapter(player, chapter);
    }

    bool TakeCredit(Player& player, uint32 finishSpell)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end() || !pending->second.CastingCredit || finishSpell != pending->second.Route->FinishSpell ||
            !CanContinue(player, pending->second))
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
            Chapter const& chapter = *pending->second.Route;
            pending = _waiting.erase(pending);
            if (player && player->HasAura(chapter.StartSpell))
                CancelChapter(*player, chapter);
        }
    }

private:
    struct Attempt
    {
        Chapter const* Route;
        std::shared_ptr<QuestCancellationReceipt const> Receipt;
        uint32 Start;
        bool CastingCredit = false;
    };

    bool CanWatch(Player const& player, Chapter const& chapter) const
    {
        return me->GetMapId() == MapId && me->IsAlive() && player.GetMap() == me->GetMap() && player.IsAlive() &&
            !player.IsSpectator() && !player.HasPendingTeleport() && player.GetQuestStatus(chapter.Quest) == QUEST_STATUS_INCOMPLETE &&
            me->GetExactDist(&player) <= chapter.Range;
    }

    bool CanContinue(Player& player, Attempt const& attempt) const
    {
        Chapter const& chapter = *attempt.Route;
        return player.CanContact() && CanWatch(player, chapter) && player.HasAura(chapter.StartSpell) &&
            player.GetQuestCancellationReceipt(chapter.Quest) == attempt.Receipt && GetMSTimeDiffToNow(attempt.Start) < chapter.Timeout;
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
        if (event == "complete" || event == "cancel")
            if (auto* archmage = GetArchmage(*player))
                archmage->End(*player, *trigger, event == "complete");
        return true;
    }
};

class spell_talador_khadgar_task_credit : public SpellScript
{
    PrepareSpellScript(spell_talador_khadgar_task_credit);

    bool Validate(SpellInfo const* info) override
    {
        for (auto const* chapter : {&AllianceIntro, &Scrying})
            if (info->Id == chapter->FinishSpell)
                return info->GetEffect(EFFECT_0, DIFFICULTY_NONE)->MiscValue == int32(chapter->Credit);
        return false;
    }

    void CheckPlayback(SpellEffIndex index)
    {
        Player* player = GetHitPlayer();
        auto* archmage = player && GetCaster() == player ? GetArchmage(*player) : nullptr;
        if (!archmage || !archmage->TakeCredit(*player, GetSpellInfo()->Id))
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

    void OnLogin(Player* player) override { ClearStaleScenes(*player); }
    void OnBeforeLogout(Player* player) override { ClearStaleScenes(*player); }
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
