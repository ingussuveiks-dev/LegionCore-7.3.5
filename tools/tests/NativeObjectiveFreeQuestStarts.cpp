#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "ScriptsData.h"

namespace
{
constexpr uint32 Legion = 1220;
constexpr std::array<uint32, 7> Quests{38913, 39579, 39988, 39991, 40112, 40388, 44137};

void CheckStarts(bool baseline)
{
    Position const arrival{-79.1267f, 6859.22f, 31.0594f, 2.13864f};
    Map map(Legion, 310, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Quest start events", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 104, arrival);
    for (uint32 id : Quests)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        Require(quest && quest->StartScript == id && quest->GetObjectives().empty() &&
            quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT), "A native event quest lost its loader prerequisites");
        auto const starts = sQuestStartScripts.find(id);
        size_t const count = baseline ? (id == 44137 ? 7 : 4) : 1;
        Require(starts != sQuestStartScripts.end() && starts->second.size() == count, "The native script loader saw an unexpected event count");

        map.ScriptsStart(sQuestStartScripts, id, &player, &player);
        Require(player.GetQuestStatus(id) == QUEST_STATUS_NONE, "A start event admitted a player without an accepted quest");
        player.SetQuestStatus(id, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, id);
        map.ScriptsStart(sQuestStartScripts, id, &player, &player);
        bool const tracking = quest->HasFlag(QUEST_FLAGS_TRACKING);
        auto const expectedStatus = tracking ? QUEST_STATUS_REWARDED : QUEST_STATUS_COMPLETE;
        Require(player.GetQuestStatus(id) == expectedStatus && player.GetQuestRewardStatus(id) == tracking,
            "The command did not preserve the accepted quest's native completion or tracking reward");
        map.ScriptsStart(sQuestStartScripts, id, &player, &player);
        Require(player.GetQuestStatus(id) == expectedStatus && player.GetQuestRewardStatus(id) == tracking,
            "Replaying the start event changed the completed quest");
        player.RemoveActiveQuest(id);
        player.SetQuestSlot(0, 0);
    }
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: 31 native command-7 rows across seven objective-free quests" :
        "PASS seven native quest start events load once and complete only an accepted quest") << '\n';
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
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts AS SELECT * FROM legion_world.quest_start_scripts "
            "WHERE id IN(38913,39579,39988,39991,40112,40388,44137)");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptDataStore->LoadQuestStartScripts();
        std::unordered_map<uint32, std::vector<uint32>> maps{{Legion, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckStarts(std::getenv("OBJECTIVE_FREE_START_BASELINE") != nullptr);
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
