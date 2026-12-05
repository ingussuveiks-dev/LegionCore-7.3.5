#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"

namespace
{
constexpr uint32 Legion = 1220, OrderResources = 1220;
constexpr std::array<uint32, 27> Quests{
    36811, 37495, 37779, 37963, 37965, 38343, 38372, 38374, 38442,
    38716, 38748, 38842, 38939, 39029, 39119, 39274, 39317, 39371,
    39393, 39576, 39998, 40050, 40111, 40316, 42373, 42431, 43241};

void CheckRewards(uint8 race, bool baseline)
{
    Map map(Legion, 361 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 410 + race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    for (auto id : Quests)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        auto const errorSuffix = " for quest " + std::to_string(id);
        Require(quest && quest->Type == QUEST_TYPE_TASK && !quest->IsWorld() && quest->AreaGroupID,
            ("Expected normal leveling bonus objective" + errorSuffix).c_str());
        uint32 const before = player.GetCurrency(OrderResources);
        player.AddQuest(quest, nullptr);
        Require(player.GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE, ("Could not prepare the quest completion state" + errorSuffix).c_str());
        // Test the shared reward endpoint after completion, independently of each area's objective route.
        player.CompleteQuest(id);
        Require(player.GetQuestRewardStatus(id) && player.FindQuestSlot(id) == MAX_QUEST_LOG_SIZE,
            ("Native completion did not automatically reward the bonus objective" + errorSuffix).c_str());
        Require(player.GetCurrency(OrderResources) == before + (baseline ? 0u : 200u),
            ("Unexpected automatic Order Resources reward" + errorSuffix).c_str());
        Require(!player.CanCompleteQuest(id), ("A completed bonus objective could be completed twice" + errorSuffix).c_str());
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL all 27 original bonuses rewarded no Order Resources, race " :
        "PASS all 27 native automatic rewards granted 200 Order Resources once, race ") << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        std::unordered_map<uint32, std::vector<uint32>> maps{{Legion, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("LEGION_BONUS_RESOURCES_BASELINE") != nullptr;
        CheckRewards(RACE_HUMAN, baseline);
        CheckRewards(RACE_ORC, baseline);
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
