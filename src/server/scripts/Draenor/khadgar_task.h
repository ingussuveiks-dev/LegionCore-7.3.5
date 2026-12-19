#ifndef DRAENOR_KHADGAR_TASK_H
#define DRAENOR_KHADGAR_TASK_H

#include "KhadgarTask.h"
#include "KairozdormuTrail.h"
#include "ObjectAccessor.h"

namespace KhadgarTask
{
constexpr uint32 Archmage = 83823, Spawn = 14620011, MapId = 1116, Menu = 16796;
constexpr uint32 PlanOption = 0, ScryingOption = 1, UpgradeOption = 2, KhadgarPhase = 167764;
constexpr uint32 UpgradeQuest = KairozdormuTrail::PowerUnleashed;
constexpr uint32 ReturnToTower = 84792, UpgradeComplete = 84794;
constexpr uint32 BeamAnchor = 86688, ColumnOfLight = 173473, StandingInLight = 173462;
constexpr uint32 AfterLightMinimum = 6500;
Position const BeamPoint{3170.7f, 757.5f, 81.32f, 0.f};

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
constexpr Chapter Upgrade{UpgradeQuest, 169473, UpgradeScene, 1028, 169472, UpgradeComplete, 30000, 180000, 18.0f};

Chapter const* ChapterForOption(Player const& player, uint32 option)
{
    if (option == PlanOption)
        return player.GetTeam() == ALLIANCE ? &AllianceIntro : &HordeIntro;
    if (option == ScryingOption)
        return &Scrying;
    if (option == UpgradeOption)
        return &Upgrade;
    return nullptr;
}

void CancelChapter(Player& player, Chapter const& chapter)
{
    // The native cleanup spells schedule aura removals. Cancellation and logout need to
    // retire this scene before another attempt starts or the character is saved.
    player.RemoveAurasDueToSpell(chapter.StartSpell);
    player.RemoveAurasDueToSpell(KhadgarPhase);
    if (chapter.Quest == UpgradeQuest)
        player.RemoveAurasDueToSpell(StandingInLight);
}

void ClearStaleScenes(Player& player)
{
    for (auto const* chapter : {&AllianceIntro, &HordeIntro, &Scrying, &Upgrade})
        if (player.HasAura(chapter->StartSpell))
            CancelChapter(player, *chapter);
    player.RemoveAurasDueToSpell(StandingInLight);
}

Creature* PublishUpgradeBeam(Player& player)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(3054);
    if (!properties)
        return nullptr;

    Map* map = player.GetMap();
    float const floor = map->GetHeight(BeamPoint.GetPositionX(), BeamPoint.GetPositionY(), BeamPoint.GetPositionZ() + 2.0f, true, 5.f);
    if (floor <= INVALID_HEIGHT || std::abs(floor - BeamPoint.GetPositionZ()) > 1.5f)
        return nullptr;
    auto anchor = std::make_unique<TempSummon>(properties, &player, false);
    auto const guid = sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate();
    if (!anchor->Create(guid, map, player.GetPhaseMask(), BeamAnchor, 0, player.GetTeam(),
        BeamPoint.GetPositionX(), BeamPoint.GetPositionY(), floor, BeamPoint.GetOrientation()))
        return nullptr;
    anchor->SetHomePosition(BeamPoint.GetPositionX(), BeamPoint.GetPositionY(), floor, BeamPoint.GetOrientation());
    anchor->SetCreatedBySpell(Upgrade.StartSpell);
    anchor->SetPhaseId(player.GetPhases(), false);
    anchor->SetReactState(REACT_PASSIVE);
    anchor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
    anchor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(UpgradeQuest, anchor.get());
    if (!anchor->HasQuestObjectScope())
        return nullptr;
    anchor->InitStats(Upgrade.Timeout);
    if (!map->AddToMap(static_cast<Creature*>(anchor.get())))
    {
        player.GetSummonList(BeamAnchor)->remove(anchor->GetGUID());
        return nullptr;
    }

    anchor->InitSummon();
    auto* actor = anchor.release();
    if (!actor->AddAura(ColumnOfLight, actor) || !actor->GetAreaObject(ColumnOfLight))
    {
        actor->DespawnOrUnsummon();
        return nullptr;
    }
    return actor;
}

struct npc_talador_khadgar_task : ScriptedAI
{
    explicit npc_talador_khadgar_task(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (me->GetMapId() == MapId && me->GetDBTableGUIDLow() == Spawn && quest->GetQuestId() == KairozdormuTrail::FugitiveDragon)
            SendTaladorLine(*player, *me, 86354, CHAT_MSG_MONSTER_SAY);
    }

    void MoveInLineOfSight(Unit* unit) override
    {
        ScriptedAI::MoveInLineOfSight(unit);
        if (auto* player = unit->ToPlayer())
            AcknowledgeTower(*player);
    }

    bool OpenUpgrade(Player& player)
    {
        if (me->GetEntry() != Archmage || me->GetDBTableGUIDLow() != Spawn || !CanWatch(player, Upgrade) ||
            !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(me))
            return false;

        AcknowledgeTower(player);
        player.PrepareGossipMenu(me, Menu, true);
        player.PlayerTalkClass->SendGossipMenu(24575, me->GetGUID());
        return true;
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

        if (chapter->Quest == UpgradeQuest)
        {
            AcknowledgeTower(*player);
            if (!player->GetQuestObjectiveData(UpgradeQuest, ReturnToTower))
                return;
        }

        ClearStaleScenes(*player);
        if (player->CastSpell(player, chapter->StartSpell, true) != SPELL_CAST_OK || !player->HasAura(chapter->StartSpell) ||
            !player->HasSceneStatus(chapter->Scene, SCENE_LAUNCH) || player->HasSceneStatus(chapter->Scene, SCENE_COMPLETE))
        {
            CancelChapter(*player, *chapter);
            return;
        }

        Attempt started{chapter, std::move(attempt), getMSTime()};
        if (chapter->Quest == UpgradeQuest)
        {
            auto* beam = PublishUpgradeBeam(*player);
            if (!beam)
            {
                CancelChapter(*player, *chapter);
                return;
            }
            started.Beam = beam->GetGUID();
        }
        _waiting.emplace(player->GetGUID(), std::move(started));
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

        auto& attempt = pending->second;
        if (complete && CanContinue(player, attempt) && GetMSTimeDiffToNow(attempt.Start) >= chapter.EarliestCompletion &&
            (chapter.Quest != UpgradeQuest || (attempt.LightTime && player.HasAura(StandingInLight, attempt.Beam) &&
                GetMSTimeDiffToNow(attempt.LightTime) >= AfterLightMinimum)))
        {
            attempt.CastingCredit = true;
            player.CastSpell(&player, chapter.FinishSpell, true);
        }
        RemoveBeam(&player, attempt);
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

    bool CanCleanUpUpgrade(Player& player) const
    {
        auto const pending = _waiting.find(player.GetGUID());
        return pending != _waiting.end() && pending->second.Route == &Upgrade && pending->second.CastingCredit &&
            player.GetQuestObjectiveData(UpgradeQuest, ReturnToTower) == 1;
    }

    void EnterLight(Player& player, Creature& beam)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end())
            return;
        auto& attempt = pending->second;
        if (attempt.Route != &Upgrade || attempt.Beam != beam.GetGUID() || attempt.LightTime || !CanContinue(player, attempt))
            return;
        if (beam.AddAura(StandingInLight, &player) && player.HasAura(StandingInLight, attempt.Beam))
            attempt.LightTime = getMSTime();
    }

    void Cancel(Player& player)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end())
            return;
        RemoveBeam(&player, pending->second);
        CancelChapter(player, *pending->second.Route);
        _waiting.erase(pending);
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
            RemoveBeam(player, pending->second);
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
        ObjectGuid Beam;
        uint32 LightTime = 0;
    };

    void AcknowledgeTower(Player& player)
    {
        if (me->GetEntry() == Archmage && me->GetDBTableGUIDLow() == Spawn && CanWatch(player, Upgrade) &&
            me->IsWithinDistInMap(&player, 9.0f) && player.IsWithinLOSInMap(me) &&
            !player.GetQuestObjectiveData(UpgradeQuest, ReturnToTower))
            player.KilledMonsterCredit(ReturnToTower);
    }

    void RemoveBeam(Player* player, Attempt const& attempt)
    {
        if (!attempt.Beam)
            return;
        if (player)
            player->RemoveAurasDueToSpell(StandingInLight, attempt.Beam);
        if (auto* beam = me->GetMap()->GetCreature(attempt.Beam))
        {
            beam->RemoveAurasDueToSpell(ColumnOfLight);
            beam->RemoveAllAreaObjects();
            beam->DespawnOrUnsummon();
        }
    }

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

class KhadgarTaskScript final : public CreatureScript
{
public:
    KhadgarTaskScript() : CreatureScript("npc_talador_khadgar_task") { }

    CreatureAI* GetAI(Creature* creature) const override { return new npc_talador_khadgar_task(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        auto* ai = dynamic_cast<npc_talador_khadgar_task*>(creature->AI());
        return ai && ai->OpenUpgrade(*player);
    }
};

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
        for (auto const* chapter : {&AllianceIntro, &Scrying, &Upgrade})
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

class spell_talador_ritual_arrival : public SpellScript
{
    PrepareSpellScript(spell_talador_ritual_arrival);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* archmage = player ? GetArchmage(*player) : nullptr;
        return archmage && archmage->CanCleanUpUpgrade(*player) ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void PreserveTowerReceipt(SpellEffIndex index)
    {
        // The real tower actor has already recorded arrival before the upgrade scene can start.
        PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_talador_ritual_arrival::Check);
        OnEffectHitTarget += SpellEffectFn(spell_talador_ritual_arrival::PreserveTowerReceipt, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }
};

class spell_talador_ritual_anchor : public SpellScript
{
    PrepareSpellScript(spell_talador_ritual_anchor);

    void UseScopedAnchor(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index); // The tower dialogue publishes the original actor in its accepted quest scope.
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_talador_ritual_anchor::UseScopedAnchor, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class at_talador_khadgar_column final : public AreaTriggerAI
{
public:
    using AreaTriggerAI::AreaTriggerAI;

    void CalculateDuration(int32& duration) override
    {
        if (auto* caster = at->GetCaster(); caster && caster->GetEntry() == BeamAnchor &&
            at->GetSpellId() == ColumnOfLight && at->InheritQuestObjectScope(caster))
            if (auto const scope = at->GetQuestObjectScope().lock())
            {
                at->AddPlayerInPersonnalVisibilityList(scope->Owner);
                duration = Upgrade.Timeout;
            }
    }

    bool IsValidTarget(Unit* caster, Unit* target, AreaTriggerActionMoment /*moment*/) override
    {
        auto const scope = at->GetQuestObjectScope().lock();
        return caster && caster->GetEntry() == BeamAnchor && target && target->IsPlayer() && scope &&
            !at->IsQuestObjectExpired() && target->GetGUID() == scope->Owner && target->IsAlive();
    }

    bool CreateUnitList(std::list<Unit*>& targets) override
    {
        if (auto const scope = at->GetQuestObjectScope().lock(); scope && !at->IsQuestObjectExpired())
            if (auto* owner = ObjectAccessor::GetPlayer(*at, scope->Owner))
                targets.push_back(owner);
        return true;
    }

    void OnUnitEnter(Unit* unit) override
    {
        auto* caster = at->GetCaster();
        if (IsValidTarget(caster, unit, AT_ACTION_MOMENT_ENTER))
            if (auto* archmage = GetArchmage(*unit->ToPlayer()))
                archmage->EnterLight(*unit->ToPlayer(), *caster->ToCreature());
    }
};

class player_talador_khadgar_task : public PlayerScript
{
public:
    player_talador_khadgar_task() : PlayerScript("player_talador_khadgar_task") { }

    void OnLogin(Player* player) override { ClearStaleScenes(*player); }
    void OnBeforeLogout(Player* player) override
    {
        if (auto* archmage = GetArchmage(*player))
            archmage->Cancel(*player);
        ClearStaleScenes(*player);
    }
};

void AddSC_talador_khadgar_task()
{
    new KhadgarTaskScript();
    RegisterSpellScript(spell_talador_khadgar_task_credit);
    RegisterSpellScript(spell_talador_ritual_arrival);
    RegisterSpellScript(spell_talador_ritual_anchor);
    RegisterAreaTriggerAI(at_talador_khadgar_column);
    new scene_talador_khadgar_task();
    new player_talador_khadgar_task();
}
}

#endif
