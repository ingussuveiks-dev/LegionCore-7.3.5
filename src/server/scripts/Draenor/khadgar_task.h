#ifndef DRAENOR_KHADGAR_TASK_H
#define DRAENOR_KHADGAR_TASK_H

#include "KhadgarTask.h"
#include "KairozdormuTrail.h"
#include "ObjectAccessor.h"

namespace KhadgarTask
{
constexpr uint32 Archmage = 83823, Spawn = 14620011, MapId = TowerMap, Menu = 16796;
constexpr uint32 PlanOption = 0, ScryingOption = 1, UpgradeOption = 2, SecondScryingOption = 4, KhadgarPhase = 167764;
constexpr uint32 KirinTorOption = 5, KirinTorCleanup = 170199;
constexpr uint32 UnbrokenCircleOption = 3, UnbrokenCircleStart = 170589, UnbrokenCircleCleanup = 170590;
constexpr uint32 PrisonerOption = 6, PrisonerStart = 170609, PrisonerCleanup = 170610;
constexpr uint32 BreakingBadnessOption = 7, GaronaStart = 180335, GaronaCleanup = 180336;
constexpr uint32 GaronaDemon = 90674, DemonProperties = 3640, DemonSummon = 180347, DemonTiming = 180348;
constexpr uint32 DemonFight = 180346, DemonVictory = 180349, DemonAppearance = 181608;
constexpr uint32 MindFog = 181396, MindFogSlow = 181397;
constexpr uint32 DemonTimingMs = 49000, AfterVictoryMs = 35000;
constexpr uint32 RingBeamSummon = 174588, RingBeamArea = 174575, RingVision = 174577;
constexpr uint32 UpgradeQuest = KairozdormuTrail::PowerUnleashed;
constexpr uint32 ColumnOfLight = 173473, StandingInLight = 173462;
constexpr uint32 CordanaPhase = 167860, WoundedKhadgarAnimation = 1034;
constexpr uint32 HunterConclusionSpell = 173712;
Position const BeamPoint{3170.7f, 757.5f, 81.32f, 0.f};
Position const KirinTorBeamPoint{3169.89f, 757.608f, 81.2703f, 0.f};
Position const FoundryBeamPoint{3170.27f, 758.013f, 81.2705f, 0.f};
Position const CordanaPoint{3175.99f, 777.092f, 78.3903f, 0.5110f};
Position const WoundedKhadgarPoint{3179.616f, 776.222f, 78.335f, 1.0624f};
Position const InterrogationPoint{3224.55f, 786.205f, 80.8672f};
Position const DemonPoint{3229.61f, 788.092f, 81.2035f, 2.914f};

struct RitualBeam
{
    uint32 Entry;
    Position const* Location;
    uint32 MinimumAfterEntry;
    uint32 Spell = ColumnOfLight;
    uint32 ContactAura = StandingInLight;
    uint32 Delay = 0;
    bool RequireExpiredAura = false;
    uint32 AnchorSpell = 0;
};

constexpr RitualBeam PowerBeam{86688, &BeamPoint, 6500};
constexpr RitualBeam KirinTorBeam{87035, &KirinTorBeamPoint, 17500};
constexpr RitualBeam FoundryBeam{87272, &FoundryBeamPoint, 37500, RingBeamArea, RingVision, 25300, true, RingBeamSummon};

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
    RitualBeam const* Beam = nullptr;
};

constexpr Chapter AllianceIntro{35989, 167768, AllianceScene, 977, 167842, 83860, 95000, 150000, 24.0f};
constexpr Chapter HordeIntro{35989, 173155, HordeScene, 1027, 167842, 83860, 95000, 150000, 24.0f};
constexpr Chapter Scrying{ScryingQuest, 169316, ScryingScene, 997, 169319, ScryingCredit, 50000, 90000, 40.0f};
constexpr Chapter Upgrade{UpgradeQuest, 169473, UpgradeScene, 1028, 169472, UpgradeComplete, 30000, 180000, 18.0f, &PowerBeam};
constexpr Chapter SecondScrying{SecondScryingQuest, 169745, SecondScryingScene, 1002, SecondScryingCleanup, SecondScryingCredit, 85000, 160000, 48.0f};
constexpr Chapter KirinTor{KirinTorQuest, 170197, KirinTorScene, 1008, KirinTorCleanup, KirinTorCredit, 45500, 180000, 24.0f, &KirinTorBeam};
constexpr Chapter UnbrokenCircle{UnbrokenCircleQuest, UnbrokenCircleStart, UnbrokenCircleScene, 1012, UnbrokenCircleCleanup,
    UnbrokenCircleCredit, 62800, 180000, 24.0f, &FoundryBeam};
constexpr Chapter Prisoner{PrisonerQuest, PrisonerStart, PrisonerScene, 1013, PrisonerCleanup, PrisonerCredit, 76000, 180000, 85.0f};
constexpr Chapter BreakingBadness{BreakingBadnessQuest, GaronaStart, BreakingBadnessScene, 1384, GaronaCleanup,
    BreakingBadnessCredit, DemonTimingMs + AfterVictoryMs, 270000, 85.0f};

Chapter const* ChapterForOption(Player const& player, uint32 option)
{
    if (option == PlanOption)
        return player.GetTeam() == ALLIANCE ? &AllianceIntro : &HordeIntro;
    if (option == ScryingOption)
        return &Scrying;
    if (option == UpgradeOption)
        return &Upgrade;
    if (option == SecondScryingOption)
        return &SecondScrying;
    if (option == KirinTorOption)
        return &KirinTor;
    if (option == UnbrokenCircleOption)
        return &UnbrokenCircle;
    if (option == PrisonerOption)
        return &Prisoner;
    if (option == BreakingBadnessOption)
        return &BreakingBadness;
    return nullptr;
}

Chapter const* ChapterForBeam(Unit const& caster)
{
    for (auto const* chapter : {&Upgrade, &KirinTor, &UnbrokenCircle})
        if (caster.GetEntry() == chapter->Beam->Entry && caster.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) ==
            (chapter->Beam->AnchorSpell ? chapter->Beam->AnchorSpell : chapter->StartSpell))
            return chapter;
    return nullptr;
}

void CancelChapter(Player& player, Chapter const& chapter)
{
    // The native cleanup spells schedule aura removals. Cancellation and logout need to
    // retire this scene before another attempt starts or the character is saved.
    player.RemoveAurasDueToSpell(chapter.StartSpell);
    player.RemoveAurasDueToSpell(KhadgarPhase);
    if (chapter.Beam)
        player.RemoveAurasDueToSpell(chapter.Beam->ContactAura);
    if (chapter.Quest == SecondScryingQuest || chapter.Quest == UnbrokenCircleQuest || chapter.Quest == PrisonerQuest || chapter.Quest == BreakingBadnessQuest)
        player.RemoveAurasDueToSpell(CordanaPhase);
    if (chapter.Quest == BreakingBadnessQuest)
        for (uint32 spell : {DemonTiming, DemonFight, DemonVictory, MindFogSlow})
            player.RemoveAurasDueToSpell(spell);
}

void ClearStaleScenes(Player& player)
{
    for (auto const* chapter : {&AllianceIntro, &HordeIntro, &Scrying, &Upgrade, &SecondScrying, &KirinTor, &UnbrokenCircle, &Prisoner, &BreakingBadness})
        if (player.HasAura(chapter->StartSpell))
            CancelChapter(player, *chapter);
    player.RemoveAurasDueToSpell(StandingInLight);
    player.RemoveAurasDueToSpell(RingVision);
    player.RemoveAurasDueToSpell(HunterConclusionSpell);
    for (uint32 spell : {DemonTiming, DemonFight, DemonVictory, MindFogSlow})
        player.RemoveAurasDueToSpell(spell);
}

TempSummon* PublishTowerActor(Player& player, uint32 entry, Position const& location, uint32 createdBySpell,
    uint32 lifetime, uint32 quest = 0)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(3054);
    if (!properties)
        return nullptr;

    Map* map = player.GetMap();
    map->LoadGrid(location.GetPositionX(), location.GetPositionY());
    float const floor = map->GetHeight(location.GetPositionX(), location.GetPositionY(), location.GetPositionZ() + 2.0f, true, 5.f);
    if (floor <= INVALID_HEIGHT || std::abs(floor - location.GetPositionZ()) > 1.5f)
        return nullptr;
    auto summon = std::make_unique<TempSummon>(properties, &player, false);
    auto const guid = sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate();
    if (!summon->Create(guid, map, player.GetPhaseMask(), entry, 0, player.GetTeam(),
        location.GetPositionX(), location.GetPositionY(), floor, location.GetOrientation()))
        return nullptr;
    summon->SetHomePosition(location.GetPositionX(), location.GetPositionY(), floor, location.GetOrientation());
    summon->SetCreatedBySpell(createdBySpell);
    summon->SetPhaseId(player.GetPhases(), false);
    summon->SetReactState(REACT_PASSIVE);
    summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    summon->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    if (entry == Cordana)
        summon->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
    else
        summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    if (entry == Archmage)
    {
        summon->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
        summon->SetAnimKitId(WoundedKhadgarAnimation);
    }
    if (quest)
    {
        player.BindQuestObject(quest, summon.get());
        if (!summon->HasQuestObjectScope())
            return nullptr;
    }
    summon->InitStats(lifetime);
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
    {
        player.GetSummonList(entry)->remove(summon->GetGUID());
        return nullptr;
    }
    summon->InitSummon();
    return summon.release();
}

Creature* PublishUpgradeBeam(Player& player, Chapter const& chapter)
{
    uint32 const spell = chapter.Beam->AnchorSpell ? chapter.Beam->AnchorSpell : chapter.StartSpell;
    auto* actor = PublishTowerActor(player, chapter.Beam->Entry, *chapter.Beam->Location, spell, chapter.Timeout, chapter.Quest);
    if (!actor)
        return nullptr;
    if (!chapter.Beam->Delay && (!actor->AddAura(chapter.Beam->Spell, actor) || !actor->GetAreaObject(chapter.Beam->Spell)))
    {
        actor->DespawnOrUnsummon();
        return nullptr;
    }
    return actor;
}

Creature* FindScryingActor(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SecondScryingCleanup)
            return actor;
    return nullptr;
}

void UpdateScryingActors(Player& player)
{
    if (player.GetMapId() != MapId || !player.CanContact() || player.GetExactDist(&CordanaPoint) > 40.0f)
        return;

    bool const eligible = CanMeetCordana(player);
    for (auto const& [entry, location] : {std::pair{Cordana, &CordanaPoint}, std::pair{Archmage, &WoundedKhadgarPoint}})
    {
        auto* actor = FindScryingActor(player, entry);
        bool const visible = eligible && (entry != Archmage || !player.HasAura(HunterConclusionSpell));
        if (visible && !actor)
            PublishTowerActor(player, entry, *location, SecondScryingCleanup, SecondScrying.Timeout);
        else if (!visible && actor)
            actor->DespawnOrUnsummon();
    }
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

    bool OpenChapter(Player& player)
    {
        if (me->GetEntry() != Archmage || me->GetDBTableGUIDLow() != Spawn ||
            !me->IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !player.IsWithinLOSInMap(me))
            return false;

        uint32 text = 0;
        if (CanWatch(player, Upgrade))
        {
            AcknowledgeTower(player);
            text = 24575;
        }
        else if (CanWatch(player, SecondScrying))
            text = 24600;
        else if (CanWatch(player, KirinTor))
            text = 24622;
        else if (CanWatch(player, UnbrokenCircle))
            text = 24667;
        else if (CanWatch(player, Prisoner))
            text = 24673;
        else if (CanWatch(player, BreakingBadness))
            text = 24421;
        if (!text)
            return false;

        player.PrepareGossipMenu(me, Menu, true);
        player.PlayerTalkClass->SendGossipMenu(text, me->GetGUID());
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
        SpellCastResult const cast = player->CastSpell(player, chapter->StartSpell, true);
        if (cast != SPELL_CAST_OK || !player->HasAura(chapter->StartSpell) ||
            !player->HasSceneStatus(chapter->Scene, SCENE_LAUNCH) || player->HasSceneStatus(chapter->Scene, SCENE_COMPLETE))
        {
            if (chapter == &KirinTor || chapter == &UnbrokenCircle || chapter == &Prisoner || chapter == &BreakingBadness)
                TC_LOG_WARN("quest", "Khadgar scene %u did not launch: cast %u, aura %u, launch %u, complete %u", chapter->Quest,
                    unsigned(cast), unsigned(player->HasAura(chapter->StartSpell)), unsigned(player->HasSceneStatus(chapter->Scene, SCENE_LAUNCH)),
                    unsigned(player->HasSceneStatus(chapter->Scene, SCENE_COMPLETE)));
            CancelChapter(*player, *chapter);
            return;
        }

        Attempt started{chapter, std::move(attempt), getMSTime()};
        if (chapter->Beam)
        {
            auto* beam = PublishUpgradeBeam(*player, *chapter);
            if (!beam)
            {
                if (chapter == &KirinTor || chapter == &UnbrokenCircle)
                    TC_LOG_WARN("quest", "Khadgar ritual %u could not publish the scoped column actor %u", chapter->Quest, chapter->Beam->Entry);
                CancelChapter(*player, *chapter);
                return;
            }
            started.Beam = beam->GetGUID();
            started.BeamStarted = !chapter->Beam->Delay;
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
        bool const witnessedBeam = !chapter.Beam || (attempt.LightTime &&
            (chapter.Beam->RequireExpiredAura ? attempt.VisionExpired : player.HasAura(chapter.Beam->ContactAura, attempt.Beam)) &&
            GetMSTimeDiffToNow(attempt.LightTime) >= chapter.Beam->MinimumAfterEntry);
        bool const witnessedPrisoner = &chapter != &Prisoner || attempt.WitnessedInterrogation || IsAtInterrogation(player);
        bool const defeatedDemon = &chapter != &BreakingBadness || (attempt.VictoryTime && player.HasAura(DemonVictory) &&
            GetMSTimeDiffToNow(attempt.VictoryTime) >= AfterVictoryMs);
        if (complete && CanContinue(player, attempt) && GetMSTimeDiffToNow(attempt.Start) >= chapter.EarliestCompletion && witnessedBeam && witnessedPrisoner && defeatedDemon)
        {
            attempt.CastingCredit = true;
            player.CastSpell(&player, chapter.FinishSpell, true);
        }
        RemoveBeam(&player, attempt);
        RemoveDemon(&player, attempt);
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

    bool CanCleanUpScene(Player& player, uint32 spell) const
    {
        auto const pending = _waiting.find(player.GetGUID());
        return pending != _waiting.end() && pending->second.Route->FinishSpell == spell && pending->second.CastingCredit;
    }

    void EnterLight(Player& player, Creature& beam)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end())
            return;
        auto& attempt = pending->second;
        if (!attempt.Route->Beam || attempt.Beam != beam.GetGUID() || attempt.LightTime || !CanContinue(player, attempt))
            return;
        uint32 const aura = attempt.Route->Beam->ContactAura;
        if (beam.AddAura(aura, &player) && player.HasAura(aura, attempt.Beam))
            attempt.LightTime = getMSTime();
    }

    void EndRingVision(Player& player, ObjectGuid caster)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end())
            return;
        auto& attempt = pending->second;
        if (attempt.Route == &UnbrokenCircle && attempt.Beam == caster && attempt.LightTime && CanContinue(player, attempt))
            attempt.VisionExpired = true;
    }

    void DemonTimingExpired(Player& player)
    {
        auto pending = _waiting.find(player.GetGUID());
        if (pending != _waiting.end() && pending->second.Route == &BreakingBadness && CanContinue(player, pending->second))
            pending->second.TimingExpired = true;
    }

    bool CanSummonDemon(Player& player) const
    {
        auto const pending = _waiting.find(player.GetGUID());
        return pending != _waiting.end() && pending->second.Route == &BreakingBadness && pending->second.TimingExpired &&
            !pending->second.Demon && !pending->second.VictoryTime && CanContinue(player, pending->second) &&
            GetMSTimeDiffToNow(pending->second.Start) >= DemonTimingMs && !player.IsFlying() && !player.isInFlight() && IsAtInterrogation(player);
    }

    void SummonDemon(Player& player, SpellInfo const& spell)
    {
        if (!CanSummonDemon(player))
            return;

        auto const* properties = sSummonPropertiesStore.LookupEntry(DemonProperties);
        Map* map = player.GetMap();
        float const floor = map->GetHeight(DemonPoint.GetPositionX(), DemonPoint.GetPositionY(), DemonPoint.GetPositionZ() + 2.0f, true, 5.f);
        if (!properties || floor <= INVALID_HEIGHT || std::abs(floor - DemonPoint.GetPositionZ()) > 1.5f)
            return;

        auto demon = std::make_unique<TempSummon>(properties, &player, false);
        auto const guid = sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate();
        if (!demon->Create(guid, map, player.GetPhaseMask(), GaronaDemon, 0, player.GetTeam(),
            DemonPoint.GetPositionX(), DemonPoint.GetPositionY(), floor, DemonPoint.GetOrientation()))
            return;

        demon->SetPhaseId(player.GetPhases(), false);
        demon->SetCreatedBySpell(DemonSummon);
        demon->SetHomePosition(demon->GetPosition());
        player.BindQuestObject(BreakingBadnessQuest, demon.get());
        if (!demon->HasQuestObjectScope())
            return;
        demon->InitStats(std::min(spell.GetDuration(), int32(BreakingBadness.Timeout)));
        demon->SetTempSummonType(TEMPSUMMON_TIMED_OR_DEAD_DESPAWN);
        if (!map->AddToMap(static_cast<Creature*>(demon.get())))
        {
            player.GetSummonList(GaronaDemon)->remove(demon->GetGUID());
            return;
        }
        _waiting.at(player.GetGUID()).Demon = demon->GetGUID();
        auto* actor = demon.release();
        actor->InitSummon();
    }

    void DemonDefeated(Player& player, Creature& demon)
    {
        auto pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end() || pending->second.Route != &BreakingBadness || pending->second.Demon != demon.GetGUID() ||
            pending->second.VictoryTime || demon.IsAlive() || !CanContinue(player, pending->second))
            return;

        demon.RemoveAllAreaObjects();
        if (player.CastSpell(&player, DemonVictory, true) == SPELL_CAST_OK && player.HasAura(DemonVictory))
            pending->second.VictoryTime = getMSTime();
        else
            TC_LOG_WARN("quest", "Breaking Badness could not acknowledge the owned demon's defeat");
    }

    void Cancel(Player& player)
    {
        auto const pending = _waiting.find(player.GetGUID());
        if (pending == _waiting.end())
            return;
        RemoveBeam(&player, pending->second);
        RemoveDemon(&player, pending->second);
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
            auto& attempt = pending->second;
            bool const interruptedVision = player && attempt.Route == &UnbrokenCircle && attempt.LightTime &&
                !attempt.VisionExpired && !player->HasAura(RingVision, attempt.Beam);
            if (player && !interruptedVision && CanContinue(*player, attempt) && StartDelayedBeam(attempt) && ContinueDemon(*player, attempt))
            {
                if (pending->second.Route == &Prisoner && !pending->second.WitnessedInterrogation && IsAtInterrogation(*player))
                    pending->second.WitnessedInterrogation = true;
                ++pending;
                continue;
            }
            Chapter const& chapter = *pending->second.Route;
            RemoveBeam(player, pending->second);
            RemoveDemon(player, pending->second);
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
        bool BeamStarted = false;
        bool VisionExpired = false;
        bool WitnessedInterrogation = false;
        ObjectGuid Demon;
        uint32 VictoryTime = 0;
        bool TimingExpired = false;
    };

    static bool IsAtInterrogation(Player const& player)
    {
        return player.GetExactDist(&InterrogationPoint) <= 14.0f &&
            player.IsWithinLOS(InterrogationPoint.GetPositionX(), InterrogationPoint.GetPositionY(), InterrogationPoint.GetPositionZ() + 1.0f);
    }

    bool ContinueDemon(Player& player, Attempt& attempt)
    {
        if (attempt.Route != &BreakingBadness || attempt.VictoryTime)
            return true;
        if (attempt.Demon)
        {
            auto const* demon = me->GetMap()->GetCreature(attempt.Demon);
            return demon && demon->IsAlive() && !demon->IsDespawn() && !demon->IsQuestObjectExpired() &&
                player.GetExactDist(&InterrogationPoint) <= 35.0f;
        }
        if (!CanSummonDemon(player))
            return true;

        player.CastSpell(&player, DemonFight, true);
        if (player.HasAura(DemonFight) && player.CastSpell(DemonPoint, DemonSummon, true) == SPELL_CAST_OK && attempt.Demon)
            return true;
        TC_LOG_WARN("quest", "Breaking Badness could not publish the owned demon from spell %u", DemonSummon);
        return false;
    }

    void RemoveDemon(Player* player, Attempt const& attempt)
    {
        if (attempt.Route != &BreakingBadness)
            return;
        if (attempt.Demon)
            if (auto* demon = me->GetMap()->GetCreature(attempt.Demon))
            {
                demon->RemoveAllAreaObjects();
                demon->DespawnOrUnsummon();
            }
        if (player)
            for (uint32 spell : {DemonTiming, DemonFight, DemonVictory, MindFogSlow})
                player->RemoveAurasDueToSpell(spell);
    }

    bool StartDelayedBeam(Attempt& attempt)
    {
        auto const* ritual = attempt.Route->Beam;
        if (!ritual || attempt.BeamStarted || GetMSTimeDiffToNow(attempt.Start) < ritual->Delay)
            return true;

        auto* beam = me->GetMap()->GetCreature(attempt.Beam);
        if (!beam || !beam->IsAlive() || beam->IsQuestObjectExpired() ||
            !beam->AddAura(ritual->Spell, beam) || !beam->GetAreaObject(ritual->Spell))
        {
            TC_LOG_WARN("quest", "Khadgar ritual %u could not start the scoped column %u", attempt.Route->Quest, ritual->Entry);
            return false;
        }
        attempt.BeamStarted = true;
        return true;
    }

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
            player->RemoveAurasDueToSpell(attempt.Route->Beam->ContactAura, attempt.Beam);
        if (auto* beam = me->GetMap()->GetCreature(attempt.Beam))
        {
            beam->RemoveAurasDueToSpell(attempt.Route->Beam->Spell);
            beam->RemoveAllAreaObjects();
            beam->DespawnOrUnsummon();
        }
    }

    bool CanWatch(Player const& player, Chapter const& chapter) const
    {
        return me->GetMapId() == MapId && me->IsAlive() && player.GetMap() == me->GetMap() && player.IsAlive() &&
            !player.IsSpectator() && !player.HasPendingTeleport() && player.GetQuestStatus(chapter.Quest) == QUEST_STATUS_INCOMPLETE &&
            (chapter.Quest != KirinTorQuest || player.GetQuestRewardStatus(HunterHunted)) &&
            (chapter.Quest != UnbrokenCircleQuest || HasUnbrokenCirclePrerequisites(player)) &&
            (chapter.Quest != PrisonerQuest || HasPrisonerPrerequisites(player)) &&
            (chapter.Quest != BreakingBadnessQuest || player.GetQuestRewardStatus(OrbQuest)) &&
            me->GetExactDist(&player) <= chapter.Range;
    }

    bool CanContinue(Player& player, Attempt const& attempt) const
    {
        Chapter const& chapter = *attempt.Route;
        if (!player.CanContact() || !CanWatch(player, chapter) || !player.HasAura(chapter.StartSpell) ||
            player.GetQuestCancellationReceipt(chapter.Quest) != attempt.Receipt || GetMSTimeDiffToNow(attempt.Start) >= chapter.Timeout)
            return false;

        if ((&chapter != &KirinTor && &chapter != &UnbrokenCircle) || attempt.VisionExpired)
            return true;

        auto* beam = me->GetMap()->GetCreature(attempt.Beam);
        if (!beam || !beam->IsAlive() || beam->IsDespawn() || beam->IsQuestObjectExpired())
            return false;
        if (!attempt.BeamStarted)
            return true; // The Foundry column is published after its charge.

        auto const* column = beam->GetAreaObject(chapter.Beam->Spell);
        return column && column->IsInWorld() && !column->IsQuestObjectExpired();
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
        return ai && ai->OpenChapter(*player);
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
        for (auto const* chapter : {&AllianceIntro, &Scrying, &Upgrade, &SecondScrying, &KirinTor, &UnbrokenCircle, &Prisoner, &BreakingBadness})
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

    SpellCastResult CheckCleanup()
    {
        uint32 const spell = GetSpellInfo()->Id;
        if (spell != SecondScryingCleanup && spell != KirinTorCleanup && spell != UnbrokenCircleCleanup && spell != PrisonerCleanup && spell != GaronaCleanup)
            return SPELL_CAST_OK;

        auto* player = GetCaster()->ToPlayer();
        auto* archmage = player ? GetArchmage(*player) : nullptr;
        return archmage && archmage->CanCleanUpScene(*player, spell) ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_talador_khadgar_task_credit::CheckCleanup);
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

class spell_talador_ring_vision final : public AuraScript
{
    PrepareAuraScript(spell_talador_ring_vision);

    void Recover(AuraEffect const*, AuraEffectHandleModes)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        if (auto* player = GetTarget()->ToPlayer())
            if (auto* archmage = GetArchmage(*player))
                archmage->EndRingVision(*player, GetCasterGUID());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_talador_ring_vision::Recover, EFFECT_2, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

class at_talador_khadgar_column final : public AreaTriggerAI
{
public:
    using AreaTriggerAI::AreaTriggerAI;

    void CalculateDuration(int32& duration) override
    {
        auto* caster = at->GetCaster();
        auto const* chapter = caster ? ChapterForBeam(*caster) : nullptr;
        if (chapter && at->GetSpellId() == chapter->Beam->Spell && at->InheritQuestObjectScope(caster))
            if (auto const scope = at->GetQuestObjectScope().lock())
            {
                at->AddPlayerInPersonnalVisibilityList(scope->Owner);
                duration = chapter->Timeout;
            }
    }

    bool IsValidTarget(Unit* caster, Unit* target, AreaTriggerActionMoment /*moment*/) override
    {
        auto const scope = at->GetQuestObjectScope().lock();
        return caster && ChapterForBeam(*caster) && target && target->IsPlayer() && scope &&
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

Player* GaronaDemonOwner(Unit* unit)
{
    auto* summon = unit && unit->GetEntry() == GaronaDemon ? unit->ToTempSummon() : nullptr;
    auto* owner = summon ? ObjectAccessor::GetPlayer(*summon, summon->GetSummonerGUID()) : nullptr;
    auto const scope = summon ? summon->GetQuestObjectScope().lock() : nullptr;
    return owner && scope && scope->Owner == owner->GetGUID() && !summon->IsQuestObjectExpired() &&
        scope->CancellationReceipt() == owner->GetQuestCancellationReceipt(BreakingBadnessQuest) &&
        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == DemonSummon ? owner : nullptr;
}

struct npc_talador_garona_demon final : ScriptedAI
{
    explicit npc_talador_garona_demon(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (GaronaDemonOwner(me) == summoner)
            AttackStart(summoner);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        auto* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || GaronaDemonOwner(me) != player)
        {
            damage = 0;
            return;
        }
        if (me->HealthBelowPctDamaged(67, damage))
        {
            _appearancePending = false;
            me->RemoveAurasDueToSpell(DemonAppearance, player->GetGUID());
        }
    }

    void JustDied(Unit* killer) override
    {
        auto* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (player && GaronaDemonOwner(me) == player)
            if (auto* archmage = GetArchmage(*player))
                archmage->DemonDefeated(*player, *me);
    }

    void UpdateAI(uint32 diff) override
    {
        auto* owner = GaronaDemonOwner(me);
        if (!owner || !UpdateVictim())
            return;

        if (_appearancePending)
        {
            if (_appearanceTimer <= diff)
            {
                _appearancePending = false;
                owner->CastSpell(me, DemonAppearance, true);
            }
            else
                _appearanceTimer -= diff;
        }

        if (_fogTimer <= diff)
        {
            me->CastSpell(owner, MindFog, true);
            _fogTimer = 21000;
        }
        else
            _fogTimer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _appearanceTimer = 2000;
    uint32 _fogTimer = 7000;
    bool _appearancePending = true;
};

class spell_talador_garona_demon : public SpellScript
{
    PrepareSpellScript(spell_talador_garona_demon);

    bool Validate(SpellInfo const* info) override
    {
        auto const* effect = info->GetEffect(EFFECT_0, DIFFICULTY_NONE);
        return effect && effect->MiscValue == GaronaDemon && effect->MiscValueB == DemonProperties && info->GetDuration() > 0;
    }

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto* archmage = player ? GetArchmage(*player) : nullptr;
        return archmage && archmage->CanSummonDemon(*player) ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void Publish(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        if (auto* player = GetCaster()->ToPlayer())
            if (auto* archmage = GetArchmage(*player))
                archmage->SummonDemon(*player, *GetSpellInfo());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_talador_garona_demon::Check);
        OnEffectHit += SpellEffectFn(spell_talador_garona_demon::Publish, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_talador_garona_timing : public AuraScript
{
    PrepareAuraScript(spell_talador_garona_timing);

    void Expire(AuraEffect const*, AuraEffectHandleModes)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        if (auto* player = GetTarget()->ToPlayer(); player && GetCasterGUID() == player->GetGUID())
            if (auto* archmage = GetArchmage(*player))
                archmage->DemonTimingExpired(*player);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_talador_garona_timing::Expire, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class at_talador_garona_mind_fog final : public AreaTriggerAI
{
public:
    explicit at_talador_garona_mind_fog(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    void CalculateDuration(int32& duration) override
    {
        auto* caster = at->GetCaster();
        if (!GaronaDemonOwner(caster) || !at->InheritQuestObjectScope(caster))
            duration = 1;
    }

    bool IsValidTarget(Unit* caster, Unit* target, AreaTriggerActionMoment) override
    {
        return target && target->IsAlive() && at->HasQuestObjectScope() && !at->IsQuestObjectExpired() && GaronaDemonOwner(caster) == target;
    }

    bool CreateUnitList(std::list<Unit*>& targets) override
    {
        if (auto* owner = GaronaDemonOwner(at->GetCaster()))
            targets.push_back(owner);
        return true;
    }

    void OnUnitEnter(Unit* unit) override
    {
        auto* caster = at->GetCaster();
        if (IsValidTarget(caster, unit, AT_ACTION_MOMENT_ENTER))
            caster->CastSpell(unit, MindFogSlow, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        if (unit && at->GetCasterGUID())
            unit->RemoveAurasDueToSpell(MindFogSlow, at->GetCasterGUID());
    }

    void OnRemove() override
    {
        if (auto const scope = at->GetQuestObjectScope().lock())
            if (auto* owner = ObjectAccessor::GetPlayer(*at, scope->Owner))
                OnUnitExit(owner);
    }
};

class player_talador_khadgar_task : public PlayerScript
{
public:
    player_talador_khadgar_task() : PlayerScript("player_talador_khadgar_task") { }

    void OnLogin(Player* player) override { ClearStaleScenes(*player); }
    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        UpdateScryingActors(*player);
        if (player->GetMapId() == MapId)
            for (auto const* chapter : {&KirinTor, &UnbrokenCircle, &Prisoner, &BreakingBadness})
                if (player->GetQuestStatus(chapter->Quest) == QUEST_STATUS_COMPLETE && !player->GetQuestObjectiveData(chapter->Quest, chapter->Credit))
                    player->IncompleteQuest(chapter->Quest);
    }
    void OnBeforeLogout(Player* player) override
    {
        if (auto* archmage = GetArchmage(*player))
            archmage->Cancel(*player);
        if (player->GetMapId() == MapId)
            for (uint32 entry : {Cordana, Archmage})
                if (auto* actor = FindScryingActor(*player, entry))
                    actor->DespawnOrUnsummon();
        ClearStaleScenes(*player);
    }
};

void AddSC_talador_khadgar_task()
{
    new KhadgarTaskScript();
    RegisterSpellScript(spell_talador_khadgar_task_credit);
    RegisterSpellScript(spell_talador_ritual_arrival);
    RegisterSpellScript(spell_talador_ritual_anchor);
    RegisterAuraScript(spell_talador_ring_vision);
    RegisterSpellScript(spell_talador_garona_demon);
    RegisterAuraScript(spell_talador_garona_timing);
    RegisterCreatureAI(npc_talador_garona_demon);
    RegisterAreaTriggerAI(at_talador_khadgar_column);
    RegisterAreaTriggerAI(at_talador_garona_mind_fog);
    new scene_talador_khadgar_task();
    new player_talador_khadgar_task();
}
}

#endif
