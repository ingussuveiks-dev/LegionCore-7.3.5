#define main LegionBonusObjectiveMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "AchievementMgr.h"
#include "ConditionMgr.h"
#include "QuestPackets.h"
#include "ScenarioMgr.h"
#include "SmartScriptMgr.h"
#include "Transaction.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Talador = 1116, Shattrath = 1207, Battle = 331;
constexpr uint32 KhadgarSpawn = 378791;

void LoadBattleFixture()
{
    auto port = WorldDatabase.Query("SELECT @@port");
    Require(port && port->Fetch()[0].GetUInt32() != 3306, "Use an isolated world database for scenario quest fixtures");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(378791,377218,377219)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33731,34099)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33731,34099)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6662 AND entry IN(29,30)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=75805");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6662 AND SourceEntry IN(29,30)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(33731,34099)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry=75805)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadAchievementCriteriaData();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, KhadgarSpawn + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void Visit(DungeonPlayer& player, Map& map, Creature& target)
{
    Approach(player, map, target);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void PlaceFixturePlayer(DungeonPlayer& player, Map& map, Position const& location)
{
    player.GetMapRef().unlink();
    player.RemoveFromGrid();
    player.SetMap(&map);
    player.Relocate(location);
    map.LoadGrid(location.GetPositionX(), location.GetPositionY());
    map.AddToGrid(static_cast<Player*>(&player),
        Cell(Trinity::ComputeCellCoord(location.GetPositionX(), location.GetPositionY())));
    player.GetMapRef().link(&map, &player);
}

uint32 RewardOption(Player const& player, Quest const& quest)
{
    if (auto options = sDB2Manager.GetQuestPackageItems(quest.PackageID))
        for (auto item : *options)
            if (player.CanSelectQuestPackageItem(item))
                return item->ItemID;
    if (auto options = sDB2Manager.GetQuestPackageItemsFallback(quest.PackageID); options && !options->empty())
        return options->front()->ItemID;
    return 0;
}

void CheckQuest(uint8 race, uint32 quest, uint32 previous, uint32 receiverSpawn, bool legacy = false)
{
    Map map(Talador, quest + race, 0, DIFFICULTY_NONE);
    Map battleMap(Shattrath, quest + race + 100, 0, DIFFICULTY_N_SCENARIO);
    DungeonPlayer player(map, race, 2810000 + race + (legacy ? 10 : 0));
    Prepare(player);
    player.SetLevel(96);
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    auto& khadgar = FindEnemy(map, KhadgarSpawn);
    Visit(player, map, khadgar);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = khadgar.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(!player.IsActiveQuest(quest), "Khadgar offered the battle before its story prerequisite");
    player.SetRewardedQuest(previous);
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    auto const tree = quest == 33731 ? 35001u : 34999u;
    Require(player.IsActiveQuest(quest) && !player.GetQuestObjectiveData(quest, tree), "Khadgar did not open a fresh Shattrath quest");
    auto& receiver = FindEnemy(map, receiverSpawn);
    auto const* definition = sQuestDataStore->GetQuestTemplate(quest);
    uint32 const item = RewardOption(player, *definition);
    Require(item, "The original Shattrath reward selection is missing");
    struct RemoveReward
    {
        DungeonPlayer& Player;
        uint32 Item;
        ~RemoveReward()
        {
            if (Player.HasItemCount(Item, 1))
                Player.DestroyItemCount(Item, Player.GetItemCount(Item), true);
        }
    } cleanup{player,item};
    auto discardReward = [&]
    {
        player.DestroyItemCount(item, 1, true);
        auto transaction = CharacterDatabase.BeginTransaction();
        player.SaveInventoryAndGoldToDB(transaction);
        auto saved = CharacterDatabase.AsyncCommitTransaction(transaction);
        Require(saved.m_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready && saved.m_future.get(),
            "The test reward was not removed from the private character database");
    };

    Visit(player, map, receiver);
    Require(player.InSamePhase(&receiver) && receiver.hasInvolvedQuest(quest), "The original receiver did not appear in the story phase");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest;
    reward.QuestGiverGUID = receiver.GetGUID();
    reward.ItemChoiceID = item;
    if (std::getenv("LEGION_SHATTRATH_COUNTERFACTUAL"))
    {
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The original premature completion did not reproduce");
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestRewardStatus(quest) && player.GetItemCount(item) == 1, "The original premature reward did not reproduce");
        discardReward();
        std::cout << "EXPECTED COUNTERFACTUAL quest " << quest << " completed and paid before its scenario event\n";
        return;
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Khadgar marked the new quest complete without its scenario");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(!player.GetQuestRewardStatus(quest) && !player.GetItemCount(item), "The receiver granted a reward without the native event");

    // Reproduce a legacy saved COMPLETE state. The native scenario can
    // arrive before a turn-in attempt, so both recovery paths matter.
    player.CompleteQuest(quest);
    if (!legacy)
    {
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(item),
            "The original receiver did not reopen an old unearned COMPLETE slot");
    }

    // Supply the authored events to isolate native quest completion from the encounter scripts.
    PlaceFixturePlayer(player, battleMap, {3716.06f, 1241.01f, 84.39f, 0.f});
    Scenario scenario(&battleMap, Battle);
    auto event = [&](uint32 id)
    {
        scenario.UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, id, 1, 0, &player, &player);
    };
    event(40688);
    Require(!scenario.GetCurrentStep() && !player.GetQuestObjectiveData(quest, tree),
        "An out-of-order final event completed the battle");
    constexpr std::array<std::array<uint32,3>,6> encounterEvents{{
        {{42809,0,0}}, {{42033,0,0}}, {{42032,42109,0}}, {{41623,0,0}},
        {{39193,40692,41842}}, {{40688,42038,0}}
    }};
    for (uint32 step = 0; step < encounterEvents.size(); ++step)
    {
        Require(scenario.GetCurrentStep() == step, "A native encounter event did not advance to its authored step");
        for (uint32 id : encounterEvents[step])
            if (id)
                event(id);
        std::cout << "OPEN criterion event fixture quest " << quest << " completed step " << step
            << " next " << uint32(scenario.GetCurrentStep()) << '\n';
    }
    Require(scenario.IsCompleted(false), "The matching native scenario did not finish");
    for (uint32 t = 0; t < 2500; t += 50)
        player.Unit::Update(50);
    Require(player.GetQuestObjectiveData(quest, tree) == 1, "The scenario did not record the correct faction criterion");
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "Native scenario completion did not advance the appropriate Shattrath quest");
    PlaceFixturePlayer(player, map, receiver.GetPosition());
    Visit(player, map, receiver);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest) && player.GetItemCount(item) == 1 && player.GetMoney() == money,
        "The original receiver did not give one reward after scenario completion");
    discardReward();
    std::cout << "PASS original quest " << quest << " native completion and receiver reward with "
        << (legacy ? "a legacy slot repaired by the scenario" : "an early reward rejected") << '\n';
}
}

int main(int argc, char** argv)
{
    std::cout << std::unitbuf;
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        LoadBattleFixture();
        std::unordered_map<uint32,std::vector<uint32>> maps{{Talador,{}},{Shattrath,{}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckQuest(RACE_ORC, 33731, 34962, 377218);
        CheckQuest(RACE_HUMAN, 34099, 34963, 377219);
        if (!std::getenv("LEGION_SHATTRATH_COUNTERFACTUAL"))
        {
            CheckQuest(RACE_ORC, 33731, 34962, 377218, true);
            CheckQuest(RACE_HUMAN, 34099, 34963, 377219, true);
        }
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
