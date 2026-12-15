#define DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
#include "NativeDraenorLevelingCombat.cpp"

#include "AchievementMgr.h"
#include "LootMgr.h"

struct KargSaveQuestRows
{
    using Type = void (Player::*)(CharacterDatabaseTransaction&);
    friend Type Access(KargSaveQuestRows);
};
template struct FixtureAccess<KargSaveQuestRows, &Player::_SaveQuestStatus>;

template<unsigned Index> struct KargLoadQuestRows
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(KargLoadQuestRows<Index>);
};
template struct FixtureAccess<KargLoadQuestRows<0>, &Player::_LoadQuestStatus>;
template struct FixtureAccess<KargLoadQuestRows<1>, &Player::_LoadQuestStatusObjectives>;
template struct FixtureAccess<KargLoadQuestRows<2>, &Player::_LoadQuestStatusRewarded>;

namespace
{
constexpr uint32 KargQuest = 33785;
constexpr uint32 ThunderlordCredit = 74186;
constexpr uint32 HallKarg = 74238;
constexpr uint64 HallSpawn = 348833;

PreparedQueryResult ReadKargQuestRows(Player const& player, CharacterDatabaseStatements statementId)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(statementId);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    PreparedQueryResult result;
    auto callback = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback(
        [&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Karg quest rows did not load from the fixture");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return result;
}

void LoadKargFixture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT c.* FROM legion_world.creature c "
        "JOIN legion_world.creature_template_wdb w ON w.Entry=c.id WHERE c.map=1116 AND "
        "(c.guid IN(347609,348833) OR (c.areaId IN(6867,6868,6779) AND w.KillCredit1=74186 AND c.PhaseId='' AND c.spawntimesecs>0))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT l.* FROM legion_world.creature_loot_template l "
        "WHERE l.Entry IN(SELECT t.lootid FROM creature c JOIN legion_world.creature_template t ON t.entry=c.id WHERE t.lootid>0)");
    if (auto const* path = std::getenv("LEGION_KARG_HALL_SQL"))
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE karg_hall_template_seed AS SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template LIKE karg_hall_template_seed");
        auto table = WorldDatabase.Query("SHOW CREATE TABLE creature_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The candidate requires a private creature template table");
        WorldDatabase.DirectExecute("INSERT INTO creature_template SELECT * FROM karg_hall_template_seed");
        std::ifstream file(path);
        Require(bool(file), "The Karg hall migration could not be opened");
        std::ostringstream sql;
        sql << file.rdbuf();
        WorldDatabase.DirectExecute(sql.str().c_str());
        WorldDatabase.DirectExecute(sql.str().c_str());
        sObjectMgr->LoadCreatureTemplates();
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN(72373,73097)) OR (source_type=9 AND entryorguid BETWEEN 7309700 AND 7309703)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6720) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(32993,33785)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(72373,73097,7309700,7309701,7309702,7309703))");
    if (auto const* path = std::getenv("LEGION_KARG_RECOVERY_SQL"))
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE karg_hall_starter_seed LIKE legion_world.creature_queststarter");
        WorldDatabase.DirectExecute("INSERT INTO karg_hall_starter_seed SELECT * FROM legion_world.creature_queststarter");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter LIKE karg_hall_starter_seed");
        auto table = WorldDatabase.Query("SHOW CREATE TABLE creature_queststarter");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The recovery migration requires a private quest starter table");
        WorldDatabase.DirectExecute("INSERT INTO creature_queststarter SELECT * FROM karg_hall_starter_seed");
        std::ifstream file(path);
        Require(bool(file), "The Karg recovery migration could not be opened");
        std::ostringstream sql;
        sql << file.rdbuf();
        WorldDatabase.DirectExecute(sql.str().c_str());
        WorldDatabase.DirectExecute(sql.str().c_str());
        auto relation = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE id=74238 AND quest=33785");
        Require(relation && relation->Fetch()[0].GetUInt64() == 1, "The recovery migration did not install exactly one Hall relation");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LootIdSet lootIds, referenceIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
    LootTemplates_Reference.LoadAndCollectLootIds(referenceIds);
    LootTemplates_Creature.CheckLootRefs();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 2000000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadPhaseDefinitions();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCompletedAchievements();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckKargHall(bool baseline, bool missingCompanion, bool recovery, bool reconnect)
{
    Require(!reconnect || (!baseline && missingCompanion && recovery), "Reconnect requires the Hall recovery path");
    Map map(Draenor, 300, 0, DIFFICULTY_NONE);
    auto enter = [&map]
    {
        auto candidate = std::make_unique<DungeonPlayer>(map, RACE_ORC, 2620000 + KargQuest * 4 + RACE_ORC);
        Prepare(*candidate);
        candidate->SetLevel(92);
        candidate->GetReputationMgr().LoadFromDB(nullptr);
        candidate->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        return candidate;
    };
    auto currentPlayer = enter();
    DungeonPlayer& player = *currentPlayer;
    auto reload = [&]
    {
        auto transaction = CharacterDatabase.BeginTransaction();
        (currentPlayer.get()->*Access(KargSaveQuestRows{}))(transaction);
        CharacterDatabase.CommitTransaction(transaction);
        currentPlayer.reset();
        currentPlayer = enter();
        DungeonPlayer& returned = *currentPlayer;
        (returned.*Access(KargLoadQuestRows<0>{}))(ReadKargQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUS));
        (returned.*Access(KargLoadQuestRows<1>{}))(ReadKargQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES));
        (returned.*Access(KargLoadQuestRows<2>{}))(ReadKargQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUSREW));
        Require(returned.GetQuestRewardStatus(32993) && returned.GetQuestRewardStatus(33493) &&
            !returned.GetQuestRewardStatus(33010) && returned.GetSummonList(73097)->empty(),
            "The returning character did not load the expected history without Karg");
    };
    auto& hall = FindEnemy(map, HallSpawn);
    Require(hall.GetEntry() == HallKarg && hall.hasInvolvedQuest(KargQuest) && hall.hasQuest(KargQuest) == recovery,
        "Unexpected Hunter's Hall quest relation");
    Require(hall.isQuestGiver() != baseline,
        "Hunter's Hall did not load the expected questgiver flag");
    auto const* quest = sQuestDataStore->GetQuestTemplate(KargQuest);
    Require(quest, "The authored Karg quest was not loaded");
    auto claim = [&map](DungeonPlayer& candidate, Creature& giver, Quest const& rewardQuest)
    {
        UpdateQuestPhase(candidate, map, giver);
        WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        packet.QuestID = rewardQuest.GetQuestId();
        packet.QuestGiverGUID = giver.GetGUID();
        packet.ItemChoiceID = ChooseReward(candidate, rewardQuest);
        candidate.GetSession()->HandleQuestGiverChooseReward(packet);
        auto const money = candidate.GetMoney();
        auto const experience = candidate.GetUInt32Value(PLAYER_FIELD_XP);
        auto const faction = rewardQuest.RewardFactionId[0];
        auto const reputation = faction ? candidate.GetReputationMgr().GetReputation(faction) : 0;
        candidate.GetSession()->HandleQuestGiverChooseReward(packet);
        Require(candidate.GetMoney() == money && candidate.GetUInt32Value(PLAYER_FIELD_XP) == experience &&
            (!faction || candidate.GetReputationMgr().GetReputation(faction) == reputation), "A duplicate turn-in granted another reward");
        if (packet.ItemChoiceID && candidate.GetItemCount(packet.ItemChoiceID))
            candidate.DestroyItemCount(packet.ItemChoiceID, candidate.GetItemCount(packet.ItemChoiceID), true);
    };

    auto rejectHallOffer = [&](DungeonPlayer& candidate)
    {
        UpdateQuestPhase(candidate, map, hall);
        Require(candidate.GetQuestDialogStatus(&hall) == QuestGiverStatus::None, "Ineligible character saw a Hall Karg marker");
        candidate.PrepareQuestMenu(hall.GetGUID());
        Require(candidate.PlayerTalkClass->GetQuestMenu().Empty(), "Ineligible character saw a Hall Karg offer");
        AcceptAt(candidate, map, hall, KargQuest);
        Require(!candidate.IsActiveQuest(KargQuest), "Hall Karg accepted an ineligible character");
    };
    rejectHallOffer(player);
    if (recovery)
    {
        DungeonPlayer alliance(map, RACE_HUMAN, 2620000 + KargQuest * 4 + RACE_HUMAN);
        Prepare(alliance);
        alliance.SetLevel(92);
        alliance.SetRewardedQuest(32993);
        alliance.SetRewardedQuest(33493);
        rejectHallOffer(alliance);
    }
    claim(player, hall, *quest);
    Require(!player.IsActiveQuest(KargQuest) && !player.GetQuestRewardStatus(KargQuest),
        "The ender offered or automatically rewarded the quest");

    player.SetRewardedQuest(32992);
    auto const* previous = sQuestDataStore->GetQuestTemplate(32993);
    Require(previous && !previous->GetObjectives().empty(), "The preceding Karg quest was missing");
    player.AddQuestAndCheckCompletion(previous, nullptr);
    player.SetQuestObjectiveData(previous, &previous->GetObjectives().front(), 1);
    player.CompleteQuest(32993);
    auto& original = FindEnemy(map, 347609);
    claim(player, original, *previous);
    Require(player.GetQuestRewardStatus(32993), "The preceding quest could not be turned in");
    if (recovery)
        rejectHallOffer(player);
    UpdateQuestPhase(player, map, original);
    for (uint32 t = 0; t < 5000; t += 100)
    {
        original.Update(100);
        player.Unit::Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    Creature* companion = nullptr;
    if (auto const* summons = player.GetSummonList(73097))
        for (auto guid : *summons)
            if (auto* creature = map.GetCreature(guid); creature && creature->IsAlive())
            {
                companion = creature;
                break;
            }
    Require(companion, "The original reward did not publish the private Karg");
    AcceptAt(player, map, *companion, KargQuest);
    Require(player.IsActiveQuest(KargQuest), "The original personal Karg did not offer the quest");

    auto first = WorldDatabase.Query("SELECT MAX(guid) FROM creature WHERE guid NOT IN(347609,348833)");
    Require(first && !first->Fetch()[0].IsNull(), "The fixture needs an original Thunderlord to verify progress reset");
    uint64 const partialKillSpawn = first->Fetch()[0].GetUInt64();
    Kill(player, map, FindEnemy(map, partialKillSpawn), false);
    Require(player.GetQuestObjectiveData(KargQuest, ThunderlordCredit) == 1, "Expected one real death before abandoning");

    player.SetRewardedQuest(33493);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(KargQuest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(KargQuest) && !player.GetQuestRewardStatus(KargQuest),
        "The abandon packet did not clear the active, unrewarded attempt");

    if (missingCompanion)
    {
        auto const guid = companion->GetGUID();
        companion->DespawnOrUnsummon();
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetCreature(guid), "The lost-companion control still has its original Karg actor");
        UpdateQuestPhase(player, map, hall);
        if (recovery)
        {
            Require(!player.GetQuestRewardStatus(33010), "The retry should work immediately after Return to the Pack");
            auto const marker = player.GetQuestDialogStatus(&hall);
            Require(marker == QuestGiverStatus::Quest || marker == QuestGiverStatus::Trivial,
                "Hunter's Hall did not publish the eligible quest marker");
            player.PrepareQuestMenu(hall.GetGUID());
            Require(player.PlayerTalkClass->GetQuestMenu().GetMenuItemCount() == 1 &&
                player.PlayerTalkClass->GetQuestMenu().GetItem(0).QuestId == KargQuest,
                "Hunter's Hall did not publish the eligible quest menu");
        }
        AcceptAt(player, map, hall, KargQuest);
        if (!recovery)
        {
            Require(!player.IsActiveQuest(KargQuest) && !player.GetQuestRewardStatus(KargQuest),
                "Hunter's Hall unexpectedly started an abandoned quest without a starter relation");
            std::cout << "EXPECTED COUNTERFACTUAL quest 33785 cannot reaccept at Hunter's Hall after companion loss\n";
            return;
        }
    }
    else
    {
        AcceptAt(player, map, *companion, KargQuest);
        companion->DespawnOrUnsummon();
    }
    Require(player.IsActiveQuest(KargQuest) && player.GetQuestObjectiveData(KargQuest, ThunderlordCredit) == 0,
        "The quest did not restart with a clean counter after Return to the Pack");
    if (!missingCompanion)
        player.SetRewardedQuest(33010);
    claim(player, hall, *quest);
    Require(!player.GetQuestRewardStatus(KargQuest), "Hunter's Hall rewarded an unfinished quest");

    auto enemies = WorldDatabase.PQuery("SELECT guid FROM creature WHERE guid NOT IN(347609,348833,%llu) ORDER BY guid LIMIT 25",
        static_cast<unsigned long long>(partialKillSpawn));
    Require(bool(enemies), "The Hunter's Hall fixture has no authored Thunderlord placements");
    uint32 count = 0;
    do
    {
        auto& enemy = FindEnemy(map, enemies->Fetch()[0].GetUInt64());
        if (count % 3 == 2)
            KillWithGuardian(*currentPlayer, map, enemy);
        else
            Kill(*currentPlayer, map, enemy, count % 3 == 1);
        Require(currentPlayer->GetQuestObjectiveData(KargQuest, ThunderlordCredit) == ++count,
            "An original Thunderlord death failed to credit the quest");
        if (reconnect && count == 1)
        {
            reload();
            Require(currentPlayer->GetQuestStatus(KargQuest) == QUEST_STATUS_INCOMPLETE &&
                currentPlayer->GetQuestObjectiveData(KargQuest, ThunderlordCredit) == 1,
                "Reconnect did not preserve the new attempt's one kill");
            claim(*currentPlayer, hall, *quest);
            Require(!currentPlayer->GetQuestRewardStatus(KargQuest), "Hall Karg rewarded a reconnected but unfinished attempt");
        }
    } while (enemies->NextRow());
    Require(count == 25 && currentPlayer->GetQuestStatus(KargQuest) == QUEST_STATUS_COMPLETE,
        "The real deaths did not finish Karg Unchained");
    if (reconnect)
    {
        reload();
        Require(currentPlayer->GetQuestStatus(KargQuest) == QUEST_STATUS_COMPLETE &&
            currentPlayer->GetQuestObjectiveData(KargQuest, ThunderlordCredit) == 25,
            "Reconnect did not preserve the finished but unrewarded attempt");
    }

    UpdateQuestPhase(*currentPlayer, map, hall);
    Require(currentPlayer->CanInteractWithQuestGiver(&hall) != baseline, "Unexpected native questgiver interaction result");
    if (!baseline)
    {
        auto const marker = currentPlayer->GetQuestDialogStatus(&hall);
        Require(marker == QuestGiverStatus::RewardCompleteNoPOI || marker == QuestGiverStatus::RewardCompletePOI,
            "Hunter's Hall did not publish the completed quest marker");
    }
    claim(*currentPlayer, hall, *quest);
    Require(currentPlayer->GetQuestRewardStatus(KargQuest) != baseline, "Unexpected native Hunter's Hall reward result");
    if (!baseline)
        rejectHallOffer(*currentPlayer);
    if (reconnect)
    {
        reload();
        Require(currentPlayer->GetQuestRewardStatus(KargQuest), "Reconnect did not preserve the Hall reward");
        rejectHallOffer(*currentPlayer);
        auto const money = currentPlayer->GetMoney();
        claim(*currentPlayer, hall, *quest);
        Require(currentPlayer->GetMoney() == money, "Hall Karg paid again after the reward was reloaded");
        std::cout << "PASS Hunter's Hall restored a partial attempt, a completed attempt and its single reward from saved quest rows\n";
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL Karg blocked by the missing flag\n" :
        missingCompanion ? "PASS Hunter's Hall reaccept after companion loss and saved Return to the Pack, clean counter, 25 deaths and one reward\n" :
        "PASS original Karg offer and reaccept after saved Return to the Pack, clean counter, 25 distinct actual Thunderlord deaths and one Hunter's Hall reward\n");
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto chars = CharacterDatabase.Query("SELECT DATABASE()");
        auto auth = LoginDatabase.Query("SELECT DATABASE()");
        Require(chars && chars->Fetch()[0].GetString() == "fixture_char" && auth &&
            auth->Fetch()[0].GetString() == "fixture_auth", "Use isolated character and login schemas");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        LoadKargFixture();
        bool const recovery = std::getenv("LEGION_KARG_RECOVERY_SQL") || std::getenv("LEGION_KARG_RECOVERY_DEPLOYED");
        CheckKargHall(std::getenv("NAZGRIM_GRAVE_BASELINE") != nullptr, std::getenv("LEGION_KARG_LOST_COMPANION") != nullptr,
            recovery, std::getenv("LEGION_KARG_RECONNECT") != nullptr);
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
