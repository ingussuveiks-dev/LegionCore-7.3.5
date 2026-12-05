#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"

namespace
{
constexpr uint32 MapId = 1536;
constexpr uint32 Lair = 7974;
constexpr uint32 QuestId = 40647;
constexpr uint32 Intro = 200590;
constexpr uint32 Scene = 1177;
constexpr uint32 ScenePackage = 1541;

void CheckScene(uint8 race, bool baseline)
{
    Map map(MapId, 302, 0, DIFFICULTY_NONE);
    DungeonPlayer druid(map, race);
    druid.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
    druid.SetLevel(100);

    druid.UpdateArea(Lair);
    Require(!druid.HasAura(Intro) && !druid.HasSceneStatus(Scene, SCENE_LAUNCH), "The entrance scene played without the quest");
    druid.SetQuestStatus(QuestId, QUEST_STATUS_INCOMPLETE);
    druid.SetQuestSlot(0, QuestId);
    druid.UpdateArea(0);
    Require(!druid.HasAura(Intro), "The entrance scene played outside Ursoc's Lair");
    druid.UpdateArea(Lair);
    Require(druid.HasAura(Intro) == !baseline && druid.HasSceneStatus(Scene, SCENE_LAUNCH) == !baseline,
        "The existing area rule did not publish the expected scene");
    Require(druid.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        !druid.GetQuestObjectiveData(QuestId, 101334) && !druid.GetQuestObjectiveData(QuestId, 104543) &&
        !druid.GetQuestObjectiveData(QuestId, 101390), "The entrance presentation granted quest credit");
    if (!baseline)
    {
        druid.UpdateArea(Lair);
        Require(druid.HasAura(Intro) && druid.HasSceneStatus(Scene, SCENE_LAUNCH), "An area refresh interrupted the active scene");
        druid.CompleteActiveSpellScene(Scene);
        Require(!druid.HasAura(Intro) && druid.HasSceneStatus(Scene, SCENE_COMPLETE), "The scene acknowledgement did not retire the aura");
    }

    druid.UpdateArea(0);
    Require(!druid.HasAura(Intro), "The entrance aura remained after leaving the lair");
    druid.UpdateArea(Lair);
    Require(druid.HasAura(Intro) == !baseline, "An incomplete quest did not regain the entrance aura on re-entry");
    druid.SetQuestStatus(QuestId, QUEST_STATUS_COMPLETE);
    druid.UpdateArea(Lair);
    Require(!druid.HasAura(Intro), "The entrance aura remained after quest completion");
    druid.RemoveActiveQuest(QuestId);
    druid.SetQuestSlot(0, 0);
    druid.SetRewardedQuest(QuestId);
    druid.UpdateArea(Lair);
    Require(!druid.HasAura(Intro), "The scene played after turn-in");

    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL " : "PASS ")
              << "Ursoc's Lair entry and scene lifecycle, race " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sQuestDataStore->LoadQuests();
        sSpellMgr->LoadSpellScene();
        sSpellMgr->LoadSpellAreas();
        auto spell = sSpellMgr->GetSpellInfo(Intro);
        auto effect = spell ? spell->GetEffect(EFFECT_0) : nullptr;
        auto scene = sSpellMgr->GetSpellScene(Scene);
        Require(effect && effect->ApplyAuraName == SPELL_AURA_ACTIVATE_SCENE && effect->MiscValue == Scene &&
            scene && scene->SceneScriptPackageID == ScenePackage && scene->PlaybackFlags == 25 && !scene->scriptID,
            "The original 7.3.5 scene binding changed");
        std::unordered_map<uint32, std::vector<uint32>> maps{{MapId, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("URSOC_LAIR_BASELINE") != nullptr;
        CheckScene(RACE_NIGHTELF, baseline);
        CheckScene(RACE_TAUREN, baseline);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
