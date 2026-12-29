#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"

void AddTanaanObstacleDocumentScript();

namespace
{
constexpr uint32 JungleMap = 1464, KilroggLetter = 240888, MagrilJournal = 240889;
constexpr uint32 LetterSpawn = 117092, JournalSpawn = 117101;
Position const Landing{3444.35f, -2146.33f, 7.46564f};
Position const LetterPosition{3661.43f, -1907.19f, 21.4286f};
Position const JournalPosition{3970.39f, -2176.58f, 39.1213f};

struct Course
{
    uint32 Invasion, Quest, FollowUp, Captain, CaptainSpawn, Scout, ScoutSpawn;
    Position ScoutPosition;
};

Course const HordeCourse{37889, 37890, 37934, 89822, 11317730, 90238, 11317731, {4037.06f, -1941.63f, 26.7855f}};
Course const AllianceCourse{38435, 38436, 38444, 91913, 11317729, 91923, 11317738, {4079.17f, -1939.07f, 26.4089f}};

void LoadObstacleCourse(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(11317729,11317730,11317731,11317738)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(117092,117101)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(240888,240889)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37890,37934,38436,38444)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37890,38436)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=6723 AND SourceEntry IN(4,5,9,10)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6723 AND entry IN(4,5,9,10)");
    auto temporary = WorldDatabase.Query("SHOW CREATE TABLE gameobject_template");
    Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The document migration must use an isolated template table");
    ApplyMigration(update);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37889,37890,37934,38435,38436,38444)");
    LoadBarrensQuests(sql.c_str(), 6);
    sObjectMgr->LoadScriptNames();
    if (update)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddTanaanObstacleDocumentScript();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPhaseDefinitions();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360599);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11317800);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 117200);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();

    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {JungleMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{JungleMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

void UseDocument(LootPlayer& player, GameObject const& document, bool reportUse = false)
{
    if (reportUse)
    {
        WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        report.Guid = document.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(report);
        return;
    }
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = document.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckCourse(Course const& route, bool horde)
{
    bool const baseline = std::getenv("LEGION_TANAAN_DOCUMENTS_BASELINE") != nullptr;
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map jungle(JungleMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(JungleMap), "The course probe needs its own maps");
    maps.at(DraenorMap) = &mainland;
    maps.at(JungleMap) = &jungle;
    struct Detach
    {
        std::vector<Map*>& Maps;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(JungleMap) = nullptr; }
    } detach{maps};

    for (auto const& pos : {Landing, LetterPosition, JournalPosition, route.ScoutPosition})
        jungle.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
    auto* captain = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(JungleMap, route.Captain, route.CaptainSpawn));
    auto* scout = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(JungleMap, route.Scout, route.ScoutSpawn));
    auto* letter = jungle.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(JungleMap, KilroggLetter, LetterSpawn));
    auto* journal = jungle.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(JungleMap, MagrilJournal, JournalSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(captain && scout && letter && journal && quest && captain->hasQuest(route.Quest) && scout->hasInvolvedQuest(route.Quest) && scout->hasQuest(route.FollowUp),
        "The existing course actors, exact documents and follow-up are required");

    uint32 const character = 360591 + uint32(horde) * 2;
    LootPlayer runner(KeepSession(mainland, "Obstacle Course scout"), mainland, character, TrailCamp);
    LootPlayer companion(KeepSession(mainland, "Another Obstacle Course scout"), mainland, character + 1, TrailCamp);
    for (auto* player : {&runner, &companion})
    {
        PrepareVisitor(*player, horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->GetSession()->SetServerControlledPlayer();
        player->GetAchievementMgr()->CheckAllAchievementCriteria(player);
        Require(!player->CanTakeQuest(quest, false), "The course opened before the faction's invasion reward");
        player->SetRewardedQuest(route.Invasion);
        PortToDock(*player, jungle, Landing);
        player->Update(100);
        if (!baseline)
        {
            MoveVisitor(jungle, *player, LetterPosition);
            UseDocument(*player, *letter);
            Require(!player->GetQuestObjectiveData(route.Quest, KilroggLetter) && !letter->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE),
                "A visitor without the course altered the shared document or acquired quest credit");
            MoveVisitor(jungle, *player, Landing);
            player->Update(100);
        }
        Accept(*player, *captain, route.Quest);
        Require(player->GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The native landing captain did not offer the original course after Invasion");
        if (!baseline)
        {
            UseDocument(*player, *letter);
            UseDocument(*player, *journal, true);
            Require(!player->GetQuestObjectiveData(route.Quest, KilroggLetter) && !player->GetQuestObjectiveData(route.Quest, MagrilJournal),
                "A document read outside interaction range credited the course");
        }
    }

    for (auto* player : {&runner, &companion})
    {
        bool const journalFirst = !baseline && player == &companion;
        auto* first = journalFirst ? journal : letter;
        auto* second = journalFirst ? letter : journal;
        Position const& firstPosition = journalFirst ? JournalPosition : LetterPosition;
        Position const& secondPosition = journalFirst ? LetterPosition : JournalPosition;
        MoveVisitor(jungle, *player, firstPosition);
        UseDocument(*player, *first);
        UseDocument(*player, *first, !baseline);
        if (baseline && player == &companion)
        {
            Require(!player->GetQuestObjectiveData(route.Quest, KilroggLetter) && letter->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE),
                "The stock letter was not blocked by the first reader's shared in-use state");
            std::cout << "EXPECTED COUNTERFACTUAL another player cannot read the active shared letter " << route.Quest << '\n';
            return;
        }
        Require(player->GetQuestObjectiveData(route.Quest, first->GetEntry()) == 1 &&
            !player->GetQuestObjectiveData(route.Quest, second->GetEntry()) && player->GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE &&
            !player->CanRewardQuest(quest, false), "One document must credit its own objective once and leave the course incomplete");

        if (!baseline && player == &runner)
        {
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player->FindQuestSlot(route.Quest);
            player->GetSession()->HandleQuestLogRemoveQuest(abandon);
            MoveVisitor(jungle, *player, Landing);
            player->Update(100);
            Accept(*player, *captain, route.Quest);
            Require(player->GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE &&
                !player->GetQuestObjectiveData(route.Quest, KilroggLetter) && !player->GetQuestObjectiveData(route.Quest, MagrilJournal),
                "The new course attempt retained a document from the abandoned quest");
            MoveVisitor(jungle, *player, firstPosition);
            UseDocument(*player, *first, true);
            Require(player->GetQuestObjectiveData(route.Quest, first->GetEntry()) == 1, "The new attempt could not read the original document again");
        }

        MoveVisitor(jungle, *player, secondPosition);
        UseDocument(*player, *second, !baseline);
        if (!baseline)
            UseDocument(*player, *second);
        Require(player->GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(route.Quest, KilroggLetter) == 1 &&
            player->GetQuestObjectiveData(route.Quest, MagrilJournal) == 1,
            "The second native document did not complete the active course");
        Require(baseline || (!letter->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE) && !journal->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE)),
            "Reading left a shared document locked for the next eligible player");
        MoveVisitor(jungle, *player, route.ScoutPosition);
        player->Update(100);
        TurnInCouncil(*player, *scout, route.Quest);
        Require(player->GetQuestRewardStatus(route.Quest) && !player->IsActiveQuest(route.Quest), "The phased scout did not accept the completed native course");
    }
    std::cout << "PASS Obstacle Course both document orders, both interaction packets, clean retry and phased scout reward " << route.Quest << std::endl;
}

void CheckObstacleCourse()
{
    LoadObstacleCourse(std::getenv("LEGION_TANAAN_DOCUMENTS_UPDATE"));
    CheckCourse(AllianceCourse, false);
    CheckCourse(HordeCourse, true);
}
}

#ifndef TANAAN_OBSTACLE_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckObstacleCourse, false); }
#endif
