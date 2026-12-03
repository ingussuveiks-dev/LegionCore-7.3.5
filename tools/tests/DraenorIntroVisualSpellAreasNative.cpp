#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 TanaanIntro = 1265, TanaanZone = 7025, BloodBowl = 7041, UmbralHalls = 7042;

void CheckScene(LootPlayer& player, uint32 spell, uint32 package, bool expected)
{
    auto info = sSpellMgr->GetSpellInfo(spell);
    auto effect = info ? info->GetEffect(EFFECT_0) : nullptr;
    auto scene = effect ? sSpellMgr->GetSpellScene(effect->MiscValue) : nullptr;
    Require(effect && effect->ApplyAuraName == SPELL_AURA_ACTIVATE_SCENE && scene && scene->SceneScriptPackageID == int32(package) &&
        !scene->scriptID, "The original visual-only scene binding is missing");
    Require(player.HasAura(spell) == expected, "Native area update applied the wrong scene aura");
    if (expected)
        Require(player.HasSceneStatus(effect->MiscValue, SCENE_LAUNCH), "Native spell aura did not publish its scene");
}

void CheckDraenorVisuals()
{
    bool const repaired = !sConfigMgr->GetBoolDefault("NativeDraenorIntroVisuals.Baseline", false);
    LoadBarrensQuests(
#include "NativeDraenorIntroVisuals.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (159176,159177,161119)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN (628,629,672)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN (628,629,672)");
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
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckDraenorVisuals);
}
