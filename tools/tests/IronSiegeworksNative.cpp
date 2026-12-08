#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"

namespace
{
constexpr uint32 MinorCredit = 87624;
constexpr uint32 KullahCredit = 84384;
constexpr uint32 MineCredit = 88860;
constexpr uint32 Siegeworks = 6983;

void AddOrder(Player& player)
{
    auto const* order = sQuestDataStore->GetQuestTemplate(player.GetTeam() == HORDE ? 36696 : 36674);
    Require(order, "The faction's Siegeworks order is missing");
    player.AddQuest(order, nullptr);
}

struct Variant
{
    uint32 QuestId;
    uint32 KullahObjective;
    uint8 Race;
    int8 NativeSlot;
};

void CheckVariant(Variant variant, bool baseline)
{
    Quest const* quest = sQuestDataStore->GetQuestTemplate(variant.QuestId);
    Require(quest && quest->Type == QUEST_TYPE_TASK, "Iron Siegeworks task is missing");
    auto kullah = std::find_if(quest->Objectives.begin(), quest->Objectives.end(), [](QuestObjective const& objective)
    {
        return objective.ObjectID == KullahCredit;
    });
    auto progress = std::find_if(quest->Objectives.begin(), quest->Objectives.end(), [](QuestObjective const& objective)
    {
        return objective.Type == QUEST_OBJECTIVE_TASK_IN_ZONE;
    });
    auto native = sQuestObjectiveStore.LookupEntry(variant.KullahObjective);
    Require(native && native->QuestID == variant.QuestId && native->ObjectID == KullahCredit &&
        native->StorageIndex == variant.NativeSlot, "The 7.3.5 Kullah objective changed");
    bool const aliased = baseline && variant.NativeSlot == 4;
    Require(kullah != quest->Objectives.end() && kullah->ID == variant.KullahObjective &&
        kullah->StorageIndex == (aliased ? 0 : variant.NativeSlot) && kullah->TaskStep == 20.0f,
        "The world Kullah objective has an unexpected layout or weight");
    Require(progress != quest->Objectives.end(), "The native progress bar is missing");

    // The full area and spawn checks are separate from this objective-storage test.
    Map map(1116, 301, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, variant.Race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    AddOrder(player);
    player.AddQuest(quest, nullptr);
    Require(player.GetQuestStatus(variant.QuestId) == QUEST_STATUS_INCOMPLETE, "Fixture task was not added");
    player.QuestObjectiveSatisfy(KullahCredit, 1, QUEST_OBJECTIVE_MONSTER);
    Require(player.GetQuestObjectiveData(quest, kullah->StorageIndex) == 1, "Kullah did not increment its slot");
    Require(player.GetQuestObjectiveData(quest, 0) == (aliased ? 1 : 0), "Kullah unexpectedly changed minor Grom'kar progress");
    player.QuestObjectiveSatisfy(KullahCredit, 3, QUEST_OBJECTIVE_MONSTER);
    player.QuestObjectiveSatisfy(MineCredit, 8, QUEST_OBJECTIVE_MONSTER);
    Require(!player.HasQuestObjectiveComplete(quest, *progress), "Task completed below 100 points");

    player.QuestObjectiveSatisfy(MineCredit, 1, QUEST_OBJECTIVE_MONSTER);
    Require((player.FindQuestSlot(variant.QuestId) == MAX_QUEST_LOG_SIZE) == aliased,
        "Nine mines should only complete the original aliased 101-point counterfactual");
    if (!aliased)
    {
        Require(!player.HasQuestObjectiveComplete(quest, *progress), "Task completed at 98 points");
        player.QuestObjectiveSatisfy(MineCredit, 1, QUEST_OBJECTIVE_MONSTER);
        Require(player.FindQuestSlot(variant.QuestId) == MAX_QUEST_LOG_SIZE, "The 100-point task did not auto-reward");
    }

    uint64 money = player.GetMoney();
    player.QuestObjectiveSatisfy(MineCredit, 1, QUEST_OBJECTIVE_MONSTER);
    Require(player.FindQuestSlot(variant.QuestId) == MAX_QUEST_LOG_SIZE && player.GetMoney() == money,
        "Progress after completion awarded the task again");

    DungeonPlayer retry(map, variant.Race, 102);
    retry.SetLevel(100);
    AddOrder(retry);
    retry.AddQuest(quest, nullptr);
    retry.QuestObjectiveSatisfy(MinorCredit, 3, QUEST_OBJECTIVE_MONSTER);
    Require(retry.GetQuestObjectiveData(quest, 0) == 3 &&
        retry.GetQuestObjectiveData(quest, kullah->StorageIndex) == (aliased ? 3 : 0),
        "Minor progress unexpectedly changed Kullah's counter");
    uint16 slot = retry.FindQuestSlot(variant.QuestId);
    retry.RemoveActiveQuest(variant.QuestId);
    retry.SetQuestSlot(slot, 0);
    retry.AddQuest(quest, nullptr);
    Require(retry.GetQuestObjectiveData(quest, 0) == 0 && retry.GetQuestObjectiveData(quest, kullah->StorageIndex) == 0,
        "Abandoned quest totals contaminated the new attempt");

    std::cout << (aliased ? "EXPECTED COUNTERFACTUAL " : "PASS ") << variant.QuestId
              << " native progress slots, completion threshold and fresh attempt\n";
}

void CheckAdmission(uint8 race, bool baseline)
{
    Map map(1116, 304, 0, DIFFICULTY_NONE);
    DungeonPlayer visitor(map, race);
    visitor.SetLevel(99);
    visitor.UpdateAreaQuestTasks(Siegeworks, 0);
    for (uint32 id : {36822u, 36823u, 37585u, 37622u})
        Require(visitor.FindQuestSlot(id) == MAX_QUEST_LOG_SIZE, "Iron Siegeworks admitted a player below level 100");

    visitor.SetLevel(100);
    if (!baseline)
    {
        visitor.UpdateAreaQuestTasks(Siegeworks, 0);
        for (uint32 id : {36822u, 36823u})
            Require(visitor.FindQuestSlot(id) == MAX_QUEST_LOG_SIZE, "The daily assault opened without an order");
    }
    AddOrder(visitor);
    visitor.UpdateAreaQuestTasks(Siegeworks, 0);
    for (uint32 id : {36822u, 36823u, 37585u, 37622u})
    {
        auto task = sQuestV2CliTaskStore.LookupEntry(id);
        Require(task && task->FiltRaces, "Iron Siegeworks lost its native race mask");
        bool const eligible = (task->FiltRaces & visitor.getRaceMask()) != 0;
        Require((visitor.FindQuestSlot(id) < MAX_QUEST_LOG_SIZE) == (eligible || baseline),
            "Native area task admission disagrees with the client race mask");
    }
    visitor.UpdateAreaQuestTasks(0, Siegeworks);
    visitor.UpdateAreaQuestTasks(Siegeworks, 0);
    for (uint32 id : {36822u, 36823u, 37585u, 37622u})
    {
        auto task = sQuestV2CliTaskStore.LookupEntry(id);
        bool const eligible = (task->FiltRaces & visitor.getRaceMask()) != 0;
        Require((visitor.FindQuestSlot(id) < MAX_QUEST_LOG_SIZE) == (eligible || baseline),
            "Native area task re-entry disagrees with the client race mask");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL " : "PASS ")
              << "Iron Siegeworks native area admission by level and faction, race " << unsigned(race) << '\n';
}

void CheckDemonHunterAdmission(uint8 race, bool baseline)
{
    constexpr uint32 Quest = 39742, Prerequisite = 38672, Vault = 7814;
    auto task = sQuestV2CliTaskStore.LookupEntry(Quest);
    Require(task && task->FiltClasses == (1 << (CLASS_DEMON_HUNTER - 1)) && task->FiltCompletedQuest[0] == Prerequisite,
        "The original Vault class or prerequisite metadata changed");
    Map map(1468, 305, 0, DIFFICULTY_NONE);
    DungeonPlayer hunter(map, race);
    DungeonPlayer demonHunter(map, race, 102);
    demonHunter.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
    for (auto visitor : {&hunter, &demonHunter})
    {
        visitor->SetLevel(100);
        visitor->UpdateAreaQuestTasks(Vault, 0);
        Require(visitor->FindQuestSlot(Quest) == MAX_QUEST_LOG_SIZE, "Vault task ignored its rewarded prerequisite");
        visitor->SetRewardedQuest(Prerequisite);
        visitor->UpdateAreaQuestTasks(Vault, 0);
        Require((visitor->FindQuestSlot(Quest) < MAX_QUEST_LOG_SIZE) == (visitor == &demonHunter || baseline),
            "Vault task admission disagrees with the original Demon Hunter class mask");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL " : "PASS ")
              << "Vault task class mask and prerequisite, race " << unsigned(race) << '\n';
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
        std::unordered_map<uint32, std::vector<uint32>> maps{{1220, {}}, {1116, {}}, {1468, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("IRON_SIEGEWORKS_BASELINE") != nullptr;
        for (Variant variant : {Variant{36822, 275934, RACE_HUMAN, 4}, Variant{37585, 276496, RACE_HUMAN, 4},
            Variant{36823, 276160, RACE_ORC, 3}, Variant{37622, 276529, RACE_ORC, 3}})
            CheckVariant(variant, baseline);
        bool const baselineAdmission = std::getenv("IRON_SIEGEWORKS_ADMISSION_BASELINE") != nullptr;
        CheckAdmission(RACE_HUMAN, baselineAdmission);
        CheckAdmission(RACE_ORC, baselineAdmission);
        CheckDemonHunterAdmission(RACE_NIGHTELF, baselineAdmission);
        CheckDemonHunterAdmission(RACE_BLOODELF, baselineAdmission);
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
