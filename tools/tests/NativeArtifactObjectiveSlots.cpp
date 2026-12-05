#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"

namespace
{
struct Route
{
    uint32 Quest;
    uint32 FirstCredit;
    uint32 PreviouslyAliasedCredit;
    std::vector<std::pair<uint32, uint32>> RequiredKills;
    std::vector<uint32> RequiredItems;
};

Route const Routes[] = {
    {41626, 105091, 105092, {{105092, 1}, {104752, 3}}, {}},
    {42006, 105091, 105092, {{105092, 1}, {104752, 3}}, {}},
    {42377, 113913, 107295, {{107294, 1}, {107295, 1}, {107357, 1}, {107360, 1}, {107378, 1}, {108801, 1}}, {}},
    {42476, 107664, 107665, {{107665, 1}, {107705, 1}}, {141327, 141328, 141329}},
    {42477, 107664, 107710, {{107710, 1}, {107711, 1}, {107766, 1}}, {141330}},
    {43100, 102394, 109659, {{109659, 1}, {109696, 1}, {109693, 3}}, {139035}}
};

void CheckObjectives(bool baseline)
{
    Map map(1220, 310, 0, DIFFICULTY_NONE);
    Position const arrival{-881.6f, 4504.4f, 727.7f, 1.0f};
    WorldSession session(0, "Artifact objective slots", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 108, arrival);
    for (auto const& route : Routes)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
        Require(quest, "The live quest template did not load");
        auto count = [&](uint32 entry) { return player.GetQuestObjectiveData(route.Quest, entry); };
        auto start = [&]
        {
            player.SetQuestStatus(route.Quest, QUEST_STATUS_INCOMPLETE);
            player.SetQuestSlot(0, route.Quest);
        };
        auto abandon = [&]
        {
            player.RemoveActiveQuest(route.Quest);
            player.SetQuestSlot(0, 0);
        };
        start();
        player.KilledMonsterCredit(route.FirstCredit);
        Require(count(route.FirstCredit) == 1 && count(route.PreviouslyAliasedCredit) == int32(baseline),
            "The native credit did not match the expected shared or isolated objective slots");
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The first objective prematurely completed the entire quest");
        abandon();
        if (baseline)
            continue;

        start();
        Require(!count(route.FirstCredit) && !count(route.PreviouslyAliasedCredit), "Abandoning left an earlier objective in a new attempt");
        for (auto const& [entry, amount] : route.RequiredKills)
            for (uint32 count = 0; count < amount; ++count)
                player.KilledMonsterCredit(entry);
        if (!route.RequiredItems.empty())
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Combat credit substituted for an actual quest item");
        for (uint32 item : route.RequiredItems)
            Require(player.AddItem(item, 1), "An actual quest item could not be stored in the isolated fixture");
        bool const completed = player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !count(route.FirstCredit);
        for (uint32 item : route.RequiredItems)
            player.DestroyItemCount(item, 1, true);
        Require(completed, "The real required counts did not complete the quest while leaving the optional objective uncredited");
        abandon();
        std::cout << "PASS independent objective credits and required progression for quest " << route.Quest << '\n';
    }
    session.SetPlayer(nullptr);
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL: each of the six quests records an unrelated objective in its shared slot\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        DisableMgr::LoadDisables();
        sObjectMgr->LoadTrinityStrings();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        std::unordered_map<uint32, std::vector<uint32>> maps{{1220, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckObjectives(std::getenv("ARTIFACT_OBJECTIVE_SLOTS_BASELINE") != nullptr);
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
