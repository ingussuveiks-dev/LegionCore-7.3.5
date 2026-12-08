#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "ScenePackets.h"
#include <chrono>
#include <thread>

void AddSC_highmountain_spearfishing();

struct SpearfishingScenesTag
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(SpearfishingScenesTag);
};
template struct FixtureAccess<SpearfishingScenesTag, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Salmon = QUEST_MIGRATING_HIGHMOUNTAIN_SALMON, SceneAura = 205405, Scene = 1217, Package = 1576;
constexpr uint32 SpearfishingArea = 7732, Credit = 103740;
Position const FishingBank{4657.31f, 4814.46f, 688.109f, 0.0f};
Position const WhitewaterWash{3845.0f, 4923.0f, 640.349f, 0.0f};

void LoadSpearfishing(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(41253,41694)");
    ShadowWorldTable("quest_objectives", "QuestID IN(41253,41694)");
    ShadowWorldTable("world_quest_update", "QuestID=41253");
    ShadowWorldTable("spell_scene", "MiscValue IN(1216,1217)");
    ShadowWorldTable("spell_scene_event", "MiscValue IN(1216,1217)");
    ShadowWorldTable("spell_area", "spell=205405");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "HighmountainSpearfishing.inc"
        , 2);
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_spearfishing_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_spearfishing_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadWorldQuestTemplates();
    if (migration.empty())
        return;
    sObjectMgr->LoadScriptNames();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_highmountain_spearfishing();
    sScriptMgr->SwapScriptContext(true);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

uint32 SceneInstance(Player const& player, uint32 spellScene = Scene)
{
    auto const& scenes = player.*Access(SpearfishingScenesTag{});
    for (auto const& [instance, misc] : scenes)
        if (misc == spellScene)
            return instance;
    return 0;
}

void SceneEvent(Player& player, uint32 instance, std::string const& event)
{
    WorldPacket wire(CMSG_SCENE_TRIGGER_EVENT);
    wire.WriteBits(event.size(), 6);
    wire.FlushBits();
    wire << instance;
    wire.WriteString(event);
    WorldPackets::Scene::SceneTriggerEvent packet(std::move(wire));
    packet.Read();
    Require(packet.SceneInstanceID == instance && packet.Event == event, "Native scene packet decoding differs");
    player.GetSession()->HandleSceneTriggerEvent(packet);
}

void MoveBanks(LootPlayer& player, Position const& position, uint32 area)
{
    Move(player, position);
    player.UpdateZone(Highmountain, area);
    Advance(player, 400);
}

void CheckSalmonRoute(uint8 race)
{
    Map map(MapId, Salmon * 10 + race, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(map, "Migrating salmon"), map, Salmon * 10 + race, FishingBank);
    PrepareVisitor(player, race);
    Require(player.GetAreaId() == SpearfishingArea, "The fishing bank is outside the native spearfishing area");
    player.SetLevel(110);
    player.GetPhaseMgr().NotifyStoresReloaded();
    player.SetSkill(SKILL_FISHING, 1, 75, 800);
    player.RefreshWorldQuestAreaTasks();
    Require(!player.HasAura(SceneAura) && !SceneInstance(player), "An unqualified player received the scene");
    player.SetRewardedQuest(Unlock);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
    player.SetSkill(SKILL_FISHING, 1, 74, 800);
    player.RefreshWorldQuestAreaTasks();
    Require(!SceneInstance(player) && player.GetQuestStatus(Salmon) == QUEST_STATUS_NONE, "Fishing skill 74 admitted the rotation");
    player.SetSkill(SKILL_FISHING, 1, 75, 800);
    player.RefreshWorldQuestAreaTasks();
    Advance(player, 400);
    Require(player.GetQuestStatus(Salmon) == QUEST_STATUS_INCOMPLETE && player.HasAura(SceneAura), "Qualified player lost the spearfishing aura");
    auto first = SceneInstance(player);
    Require(first, "The native spell aura did not publish the scene instance");
    auto const* quest = sQuestDataStore->GetQuestTemplate(Salmon);
    Require(quest && player.CanRewardWorldQuest(quest), "The newly accepted rotation is not eligible for native credit");

    SceneEvent(player, first + 700, "credit");
    SceneEvent(player, first, "Visual");
    SceneEvent(player, first, "Credit");
    Require(!player.GetQuestObjectiveData(Salmon, Credit), "An unknown scene or event awarded a fish");
    SceneEvent(player, first, "credit");
    SceneEvent(player, first, "credit");
    Require(player.GetQuestObjectiveData(Salmon, Credit) == 1, "A client burst of repeated events advanced more than one fish");
    MoveBanks(player, WhitewaterWash, 7724);
    Require(!SceneInstance(player) && !player.HasAura(SceneAura), "Leaving the fishing area did not close the scene");
    SceneEvent(player, first, "credit");
    Require(player.GetQuestObjectiveData(Salmon, Credit) == 1, "The previous scene advertised credit outside the river");
    MoveBanks(player, FishingBank, SpearfishingArea);
    auto const current = SceneInstance(player);
    Require(current && current != first && player.GetQuestObjectiveData(Salmon, Credit) == 1,
        "Entering the river again did not restore the genuine partial catch count in a new scene");
    SceneEvent(player, first, "credit");
    Require(player.GetQuestObjectiveData(Salmon, Credit) == 1, "A retired scene instance awarded credit after re-entry");
    auto const before = player.GetItemCount(ITEM_HIGHMOUNTAIN_SALMON);
    for (uint32 count = 2; count <= 12; ++count)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(125));
        SceneEvent(player, current, "credit");
        if (count < 12)
            Require(player.GetQuestObjectiveData(Salmon, Credit) == count && !player.WorldQuestCompleted(Salmon),
                "A legitimate separate spearfishing event missed or skipped the native count");
    }
    Advance(player, 400);
    Require(player.WorldQuestCompleted(Salmon), "The twelfth salmon did not complete the world quest");
    Require(!player.CanRewardWorldQuest(quest), "The completed rotation still awards credit");
    Require(!SceneInstance(player) && !player.HasAura(SceneAura), "Completing the world quest did not retire the scene and aura");
    auto const reward = player.GetItemCount(ITEM_HIGHMOUNTAIN_SALMON) - before;
    Require(reward >= 20 && reward <= 40 && reward % 5 == 0, "The world quest did not deliver the configured fishing reward");
    SceneEvent(player, current, "credit");
    Require(player.GetItemCount(ITEM_HIGHMOUNTAIN_SALMON) == before + reward, "A completed scene duplicated salmon rewards");
    std::cout << "PASS twelve actual spearfishing events and once-only reward for race " << unsigned(race) << '\n';
}

void CheckSpearfishing()
{
    auto const migration = sConfigMgr->GetStringDefault("HighmountainSpearfishing.Migration", "");
    LoadSpearfishing(migration);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Salmon);
    auto const* task = sQuestV2CliTaskStore.LookupEntry(Salmon);
    auto const* effect = sSpellMgr->GetSpellInfo(SceneAura)->Effects[EFFECT_0];
    Require(quest && quest->IsWorld() && quest->AreaGroupID == 4452 && quest->GetObjectives().size() == 1 &&
        quest->GetObjectives().front().ObjectID == Credit && quest->GetObjectives().front().Amount == 12 &&
        task && task->FiltMinSkillID == SKILL_FISHING && task->FiltMinSkillValue == 75 &&
        effect->ApplyAuraName == SPELL_AURA_ACTIVATE_SCENE && effect->MiscValue == Scene,
        "The 7.3.5 salmon objective, required skill or presentation aura changed");
    auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(Salmon, quest->QuestInfoID, 10918);
    if (migration.empty())
    {
        Require(!rotation && !sSpellMgr->GetSpellScene(Scene), "The original missing spearfishing route was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: no world rotation or native scene row for migrating salmon\n";
        return;
    }
    auto const* scene = sSpellMgr->GetSpellScene(Scene);
    Require(scene && scene->SceneScriptPackageID == Package && rotation && rotation->Timer == 43200 &&
        rotation->AreaIDs == std::vector<uint32>{SpearfishingArea}, "The correct salmon scene or world-state location was not loaded");
    Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "Could not start the native fishing rotation");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
        CheckSalmonRoute(race);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSpearfishing, false); }
