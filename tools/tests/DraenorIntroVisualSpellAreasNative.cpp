#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

#include <fstream>
#include <sstream>
#include <tuple>

namespace
{
constexpr uint32 TanaanIntro = 1265, TanaanZone = 7025, BloodBowl = 7041, UmbralHalls = 7042;
constexpr uint32 BlackrockQuarry = 7043;

void CheckScene(LootPlayer& player, uint32 spell, uint32 package, bool expected, uint32 script = 0)
{
    auto info = sSpellMgr->GetSpellInfo(spell);
    auto effect = info ? info->GetEffect(EFFECT_0) : nullptr;
    auto scene = effect ? sSpellMgr->GetSpellScene(effect->MiscValue) : nullptr;
    Require(effect && effect->ApplyAuraName == SPELL_AURA_ACTIVATE_SCENE && scene && scene->SceneScriptPackageID == int32(package) &&
        scene->scriptID == script, "The original scene binding is missing");
    if (player.HasAura(spell) != expected)
        throw std::runtime_error("Native area update set scene aura " + std::to_string(spell) +
            (expected ? " inactive" : " active") + " for race " + std::to_string(player.getRace()));
    if (expected)
        Require(player.HasSceneStatus(effect->MiscValue, SCENE_LAUNCH), "Native spell aura did not publish its scene");
}

void CheckArmingPrisoners(Map& map, bool baseline)
{
    Position const yrel(4613.97f, -2223.53f, 9.63803f, 1.28408f);
    Position const thrall(4627.54f, -2259.73f, 19.4881f, 2.37951f);
    for (auto const& [race, before, prepare, guid, arrival] : {
        std::tuple{RACE_HUMAN, 34436u, 35019u, 546u, yrel}, std::tuple{RACE_ORC, 34741u, 35005u, 547u, thrall}})
    {
        LootPlayer player(KeepSession(map, "Blackrock arming prisoners probe"), map, guid, arrival);
        PrepareVisitor(player, race);
        player.SetLevel(90);
        player.SetRewardedQuest(before);
        player.UpdateZone(TanaanZone, BlackrockQuarry);
        Require(player.GetAreaId() == BlackrockQuarry, "The original Prepare for Battle quest giver must be in Blackrock Quarry");
        CheckScene(player, 163770, 922, !baseline);
        CheckScene(player, 163246, 906, false);

        player.SetQuestStatus(prepare, QUEST_STATUS_COMPLETE);
        player.SetQuestSlot(0, prepare);
        player.SetQuestUpdate(prepare);
        CheckScene(player, 163246, 906, false);

        player.RemoveActiveQuest(prepare);
        player.SetQuestSlot(0, 0);
        player.SetRewardedQuest(prepare);
        player.SetQuestUpdate(prepare);
        CheckScene(player, 163770, 922, baseline);
        CheckScene(player, 163246, 906, !baseline);
        Require(player.GetQuestStatus(34439) == QUEST_STATUS_NONE, "Arming Prisoners started The Battle of the Forge");

        player.SetQuestStatus(34439, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, 34439);
        player.SetQuestUpdate(34439);
        CheckScene(player, 163246, 906, baseline);
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Blackrock transit scene starts only after reward and Arming Prisoners waits for the next quest\n" :
        "PASS both Blackrock reward-state transitions from Cave to Ridge to Arming Prisoners and cleanup at The Battle of the Forge\n");
}

void CheckDraenorVisuals()
{
    bool const repaired = !sConfigMgr->GetBoolDefault("NativeDraenorIntroVisuals.Baseline", false);
    bool const blackrockRepaired = !sConfigMgr->GetBoolDefault("NativeDraenorIntroVisuals.BlackrockBaseline", false);
    bool const prodigalRepaired = !sConfigMgr->GetBoolDefault("NativeDraenorIntroVisuals.ProdigalBaseline", false);
    bool const prepareBaseline = std::getenv("LEGION_TANAAN_PREPARE_BASELINE") != nullptr;
    LoadBarrensQuests(
#include "NativeDraenorIntroVisuals.inc"
        , 10);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (159176,159177,161119,162676,163246,163263,163452,163618,163770,178256)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN (628,629,672,723,729,730,736,740,753)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN (628,629,672,723,729,730,736,740,753)");
    if (auto const* path = std::getenv("LEGION_TANAAN_PREPARE_SQL"))
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
        Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The candidate requires a private spell_area table");
        std::ifstream file(path);
        Require(bool(file), "The Blackrock Prepare for Battle migration could not be opened");
        std::ostringstream sql;
        sql << file.rdbuf();
        WorldDatabase.DirectExecute(sql.str().c_str());
        WorldDatabase.DirectExecute(sql.str().c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellAreas();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{TanaanIntro,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{TanaanIntro,{}}});

    Map map(TanaanIntro, 300, 0, DIFFICULTY_NONE);
    Position placement(3936.72f, -2505.22f, 69.7308f, 0.0f);
    LootPlayer alliance(KeepSession(map, "Draenor Alliance visual probe"), map, 544, placement);
    LootPlayer horde(KeepSession(map, "Draenor Horde visual probe"), map, 545, placement);
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    for (auto* player : {&alliance, &horde})
    {
        player->SetLevel(90);
        player->UpdateZone(TanaanZone, BloodBowl);
        CheckScene(*player, 159176, 1029, false);
        CheckScene(*player, 159177, 817, false);
        player->SetQuestStatus(34420, QUEST_STATUS_INCOMPLETE);
        player->SetQuestSlot(0, 34420);
        player->UpdateArea(BloodBowl);
        CheckScene(*player, 159176, 1029, false);
        CheckScene(*player, 159177, 817, false);
        player->SetQuestStatus(34420, QUEST_STATUS_COMPLETE);
        player->UpdateArea(BloodBowl);
        CheckScene(*player, 159176, 1029, repaired);
        CheckScene(*player, 159177, 817, repaired);
        player->UpdateArea(UmbralHalls);
        CheckScene(*player, 159176, 1029, false);
        CheckScene(*player, 159177, 817, false);
        player->RemoveActiveQuest(34420);
        player->SetQuestSlot(0, 0);
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(34420);
        player->UpdateArea(BloodBowl);
        CheckScene(*player, 159176, 1029, false);
        CheckScene(*player, 159177, 817, false);
    }

    for (auto const& variant : {std::pair{&alliance, 34436u}, std::pair{&horde, 34741u}})
    {
        LootPlayer& player = *variant.first;
        uint32 const quest = variant.second;
        player.UpdateArea(UmbralHalls);
        CheckScene(player, 161119, 858, false);
        player.SetQuestStatus(quest, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, quest);
        player.UpdateArea(UmbralHalls);
        CheckScene(player, 161119, 858, repaired);
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The visual scene credited Keli'dan's defeat");
        player.SetQuestStatus(quest, QUEST_STATUS_COMPLETE);
        player.UpdateArea(UmbralHalls);
        CheckScene(player, 161119, 858, false);
    }
    std::cout << (repaired ? "PASS native area and quest-state scene publication, both factions, departure and terminal auras\n" :
        "EXPECTED COUNTERFACTUAL: original contradictory rules publish none of the three native scenes\n");

    alliance.RemoveActiveQuest(34436);
    alliance.SetQuestSlot(0, 0);
    alliance.UpdateArea(BlackrockQuarry);
    uint32 const powderScript = sObjectMgr->GetScriptId("sceneTrigger_q34987");
    Require(powderScript, "The original gunpowder scene callback registration is missing from world data");
    CheckScene(alliance, 162676, 893, false, powderScript);
    CheckScene(alliance, 163263, 908, false);
    alliance.SetQuestStatus(34987, QUEST_STATUS_INCOMPLETE);
    alliance.SetQuestSlot(0, 34987);
    alliance.SetQuestStatus(34439, QUEST_STATUS_INCOMPLETE);
    alliance.SetQuestSlot(1, 34439);
    alliance.UpdateArea(BlackrockQuarry);
    CheckScene(alliance, 162676, 893, false, powderScript);
    CheckScene(alliance, 163263, 908, blackrockRepaired);
    alliance.SetQuestStatus(34987, QUEST_STATUS_COMPLETE);
    alliance.SetQuestStatus(34439, QUEST_STATUS_COMPLETE);
    alliance.UpdateArea(BlackrockQuarry);
    CheckScene(alliance, 162676, 893, blackrockRepaired, powderScript);
    CheckScene(alliance, 163263, 908, blackrockRepaired);
    alliance.UpdateArea(UmbralHalls);
    CheckScene(alliance, 162676, 893, false, powderScript);
    CheckScene(alliance, 163263, 908, false);

    for (auto const& variant : {std::pair{&alliance, 35884u}, std::pair{&horde, 34446u}})
    {
        LootPlayer& player = *variant.first;
        uint32 const quest = variant.second;
        player.UpdateArea(TanaanZone);
        CheckScene(player, 163618, 912, false);
        float const ordinarySpeed = player.GetSpeed(MOVE_RUN);
        player.SetQuestStatus(quest, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(2, quest);
        player.UpdateArea(TanaanZone);
        CheckScene(player, 163618, 912, blackrockRepaired);
        Require(player.HasAura(178256) == blackrockRepaired && (player.GetSpeed(MOVE_RUN) > ordinarySpeed) == blackrockRepaired,
            "Panicked Rush did not follow the original incomplete-quest condition");
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The escape presentation completed the quest");
        player.SetQuestStatus(quest, QUEST_STATUS_COMPLETE);
        player.UpdateArea(TanaanZone);
        CheckScene(player, 163618, 912, false);
        Require(!player.HasAura(178256) && player.GetSpeed(MOVE_RUN) == ordinarySpeed, "Panicked Rush persisted after reaching the dock");
    }
    std::cout << (blackrockRepaired ? "PASS Blackrock Forge, gunpowder and both native dock escape presentations\n" :
        "EXPECTED COUNTERFACTUAL: original Blackrock rules suppress all restored scenes and the escape pace\n");

    uint32 constexpr prodigalQuest = 34437, prodigalSpell = 163452, prodigalScene = 736;
    auto info = sSpellMgr->GetSpellInfo(prodigalSpell);
    auto scene = sSpellMgr->GetSpellScene(prodigalScene);
    Require(info && info->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_ACTIVATE_SCENE6 &&
        info->GetEffect(EFFECT_0)->MiscValue == prodigalScene && info->GetEffect(EFFECT_1)->ApplyAuraName == SPELL_AURA_DUMMY &&
        scene && scene->SceneScriptPackageID == 911 && !scene->scriptID,
        "The original Prodigal Frostwolf scene and replay marker are missing");
    horde.UpdateArea(BlackrockQuarry);
    Require(!horde.HasAura(prodigalSpell) && !horde.HasSceneStatus(prodigalScene, SCENE_LAUNCH),
        "The scene started before accepting The Prodigal Frostwolf");
    horde.SetQuestStatus(prodigalQuest, QUEST_STATUS_COMPLETE);
    horde.SetQuestSlot(3, prodigalQuest);
    horde.UpdateArea(UmbralHalls);
    Require(!horde.HasAura(prodigalSpell), "The scene started outside Blackrock Quarry");
    horde.UpdateArea(BlackrockQuarry);
    Require(horde.HasAura(prodigalSpell) == prodigalRepaired && horde.HasSceneStatus(prodigalScene, SCENE_LAUNCH) == prodigalRepaired,
        "The native area update did not publish the Prodigal Frostwolf scene");
    if (prodigalRepaired)
    {
        horde.CompleteActiveSpellScene(prodigalScene);
        horde.UpdateArea(BlackrockQuarry);
        Require(horde.HasSceneStatus(prodigalScene, SCENE_COMPLETE), "The active aura replayed a completed scene");
    }
    horde.RemoveActiveQuest(prodigalQuest);
    horde.SetQuestSlot(3, 0);
    const_cast<RewardedQuestSet&>(horde.getRewardedQuests()).insert(prodigalQuest);
    horde.UpdateArea(BlackrockQuarry);
    Require(!horde.HasAura(prodigalSpell), "The Prodigal Frostwolf scene aura remained after turn-in");
    std::cout << (prodigalRepaired ? "PASS native Prodigal Frostwolf scene entry, terminal receipt and aura cleanup\n" :
        "EXPECTED COUNTERFACTUAL: original Prodigal Frostwolf rules suppress the existing scene\n");

    CheckArmingPrisoners(map, prepareBaseline);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckDraenorVisuals);
}
