#define DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
#include "NativeDraenorLevelingCombat.cpp"

#include "AchievementMgr.h"
#include "Garrison.h"
#include "GarrisonMap.h"
#include "LootMgr.h"
#include "MapManager.h"

void AddSC_garrison_general();

struct KargMapRegistry
{
    using Type = std::vector<Map*> MapManager::*;
    friend Type Access(KargMapRegistry);
};
template struct FixtureAccess<KargMapRegistry, &MapManager::i_maps>;

struct KargGarrisonSite
{
    using Type = GarrSiteLevelEntry const* (Garrison::*)[GARRISON_TYPE_MAX];
    friend Type Access(KargGarrisonSite);
};
template struct FixtureAccess<KargGarrisonSite, &Garrison::_siteLevel>;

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
constexpr uint32 Frostwall = 1152, MasterSiegesmith = 33828, ReturnToThePack = 33493, WheresMyWolf = 33826;
constexpr uint64 ChampionSpawn = 1000013, UratokSpawn = 334922, DurotanSpawn = 338288;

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

void LoadKargFixture(bool returnChain)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const questActors = returnChain ? "347609,348833,1000013,334922,338288" : "347609,348833";
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature AS SELECT c.* FROM legion_world.creature c "
        "JOIN legion_world.creature_template_wdb w ON w.Entry=c.id WHERE c.guid IN(" + questActors + ") OR "
        "(c.map=1116 AND c.areaId IN(6867,6868,6779) AND w.KillCredit1=74186 AND c.PhaseId='' AND c.spawntimesecs>0)").c_str());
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
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6720) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(32993,33493,33785,33828)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(72373,73097,7309700,7309701,7309702,7309703))");
    if (auto const* path = std::getenv("LEGION_KARG_RETURN_SQL"))
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE conditions");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The return migration requires a private conditions table");
        std::ifstream file(path);
        Require(bool(file), "The optional Karg migration could not be opened");
        std::ostringstream sql;
        sql << file.rdbuf();
        for (unsigned attempt = 0; attempt < 2; ++attempt)
        {
            WorldDatabase.DirectExecute(sql.str().c_str());
            auto result = WorldDatabase.Query("SELECT COUNT(*),SUM(ConditionValue1=33826) FROM conditions "
                "WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry=33828 AND ElseGroup=0");
            Require(result && result->Fetch()[0].GetUInt64() == 1 && result->Fetch()[1].GetUInt32() == 1,
                "The migration did not preserve the wolf-rescue requirement");
        }
    }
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
    if (returnChain)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=171253");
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
    if (returnChain)
    {
        AddSC_garrison_general();
        sScriptDataStore->LoadSpellScriptNames();
    }
    sScriptMgr->SwapScriptContext(true);
    if (returnChain)
        sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void ClaimRouteReward(DungeonPlayer& player, Map& map, Creature& giver, Quest const& quest)
{
    UpdateQuestPhase(player, map, giver);
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestID = quest.GetQuestId();
    packet.QuestGiverGUID = giver.GetGUID();
    packet.ItemChoiceID = ChooseReward(player, quest);
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    auto const money = player.GetMoney();
    auto const experience = player.GetUInt32Value(PLAYER_FIELD_XP);
    auto const faction = quest.RewardFactionId[0];
    auto const reputation = faction ? player.GetReputationMgr().GetReputation(faction) : 0;
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(player.GetMoney() == money && player.GetUInt32Value(PLAYER_FIELD_XP) == experience &&
        (!faction || player.GetReputationMgr().GetReputation(faction) == reputation), "A duplicate turn-in granted another reward");
    if (packet.ItemChoiceID && player.GetItemCount(packet.ItemChoiceID))
        player.DestroyItemCount(packet.ItemChoiceID, player.GetItemCount(packet.ItemChoiceID), true);
}

void VisitFrostwall(DungeonPlayer& player, Map& world, MapInstanced& parent, GarrisonMap& home, Quest const& quest)
{
    auto& maps = sMapMgr->*Access(KargMapRegistry{});
    Require(!maps.at(Draenor) && !maps.at(Frostwall), "The private Frostwall map slots are occupied");
    maps.at(Draenor) = &world;
    maps.at(Frostwall) = &parent;
    parent.m_GarrisonedMaps.emplace(player.GetGUIDLow(), &home);
    struct Detach
    {
        DungeonPlayer& Player;
        std::vector<Map*>& Maps;
        MapInstanced& Parent;
        ~Detach()
        {
            Player.UnbindInstance(Frostwall, DIFFICULTY_NORMAL);
            sInstanceSaveMgr->UnloadInstanceSave(Player.GetGUIDLow());
            Parent.m_GarrisonedMaps.erase(Player.GetGUIDLow());
            Maps.at(Frostwall) = nullptr;
            Maps.at(Draenor) = nullptr;
        }
    } detach{player, maps, parent};
    Garrison* estate = player.GetGarrisonPtr();
    Require(estate, "The player's native garrison state is missing");
    for (auto const* level : sGarrSiteLevelStore)
        if (level->MapID == Frostwall)
            (estate->*Access(KargGarrisonSite{}))[GARRISON_TYPE_GARRISON] = level;
    Require(estate->GetGarrisonMapID() == Frostwall, "The matching first-tier Frostwall site did not load");
    player.GetSession()->SetServerControlledPlayer();
    player.GetSession()->SetMap(&world);
    player.CombatStop(true);
    Require(player.CastSpell(&player, 171253, false) == SPELL_CAST_OK, "The Frostwall Hearthstone spell did not start");
    for (uint32 t = 0; t < 15000 && !player.IsBeingTeleportedFar(); t += 100)
        player.Unit::Update(100);
    Require(player.IsBeingTeleportedFar() && !player.IsBeingTeleportedSeamlessly() &&
        player.GetTeleportDest().GetMapId() == Frostwall, "The Hearthstone did not request the owned Frostwall map");
    WorldPackets::Movement::SuspendTokenResponse suspend{WorldPacket(CMSG_SUSPEND_TOKEN_RESPONSE)};
    player.GetSession()->HandleSuspendTokenResponse(suspend);
    WorldPackets::Movement::WorldPortResponse load{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    player.GetSession()->HandleWorldPortResponse(load);
    Require(player.GetMap() == &home && player.IsInWorld() && home.GetGarrison() == estate, "The Hearthstone did not arrive in the owner's Frostwall");

    auto const* placement = sObjectMgr->GetCreatureData(DurotanSpawn);
    Require(placement && placement->mapid == Frostwall && placement->id == 74163, "Frostwall's Durotan placement is missing");
    home.LoadGrid(placement->posX, placement->posY);
    home.PlayerRelocation(&player, placement->posX, placement->posY, placement->posZ, placement->orientation);
    std::list<Creature*> targets;
    player.GetCreatureListWithEntryInGrid(targets, placement->id, 15.f);
    auto const durotan = std::find_if(targets.begin(), targets.end(), [](Creature* actor)
    {
        return actor->GetDBTableGUIDLow() == DurotanSpawn && actor->IsAlive() && actor->hasInvolvedQuest(ReturnToThePack);
    });
    Require(durotan != targets.end(), "Frostwall's original Durotan is missing");
    ClaimRouteReward(player, home, **durotan, quest);
    Require(player.GetQuestRewardStatus(ReturnToThePack) && !player.GetQuestRewardStatus(KargQuest),
        "Durotan did not reward Return to the Pack independently of Karg");

    // Use the nearby Frostwall area boundary. Its area decision and seamless
    // acknowledgement go through the ordinary movement and map handlers.
    constexpr float Inside = 5781.f, Outside = 5808.f, Y = 4483.f;
    home.LoadGrid(Inside, Y);
    float const insideZ = home.GetGridMapHeigh(Inside, Y);
    float const outsideZ = home.GetGridMapHeigh(Outside, Y);
    Require(insideZ > INVALID_HEIGHT && outsideZ > INVALID_HEIGHT, "The Frostwall border terrain is missing");
    home.PlayerRelocation(&player, Inside, Y, insideZ + 0.1f, 0.f);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    Require(player.UpdatePosition(Outside, Y, outsideZ + 0.1f, 0.f), "The Frostwall boundary movement failed");
    player.Update(1000);
    Require(player.IsBeingTeleportedSeamlessly() && player.GetTeleportDest().GetMapId() == Draenor,
        "Frostwall did not request the normal seamless departure");
    player.GetSession()->HandleSuspendTokenResponse(suspend);
    Require(player.GetMap() == &world && player.IsInWorld(), "Frostwall departure did not restore the world map");
    std::cout << "PASS 33493 Hearthstone transfer, Durotan reward and Frostwall departure without 33785 reward\n";
}

bool CompleteReturnToThePack(DungeonPlayer& player, Map& map, MapInstanced& parent, GarrisonMap& home, bool baseline)
{
    auto const* siegesmith = sQuestDataStore->GetQuestTemplate(MasterSiegesmith);
    auto const* breadcrumb = sQuestDataStore->GetQuestTemplate(ReturnToThePack);
    Require(siegesmith && breadcrumb, "The original Frostfire handoff quests are missing");
    auto& champion = FindEnemy(map, ChampionSpawn);
    Require(champion.GetEntry() == 72940 && champion.hasQuest(MasterSiegesmith) && champion.hasQuest(ReturnToThePack),
        "The original Frostwolf Champion quest links are missing");
    AcceptAt(player, map, champion, MasterSiegesmith);
    Require(!player.IsActiveQuest(MasterSiegesmith), "The main quest ignored Where's My Wolf?!");
    player.SetRewardedQuest(WheresMyWolf);
    player.PrepareQuestMenu(champion.GetGUID());
    auto const& menu = player.PlayerTalkClass->GetQuestMenu();
    bool offered = false;
    for (uint32 i = 0; i < menu.GetMenuItemCount(); ++i)
        offered |= menu.GetItem(i).QuestId == MasterSiegesmith;
    AcceptAt(player, map, champion, MasterSiegesmith);
    if (baseline)
    {
        Require(!offered && !player.IsActiveQuest(MasterSiegesmith) && !player.GetQuestRewardStatus(KargQuest),
            "The original 33785 reward dependency did not block the main quest");
        std::cout << "EXPECTED COUNTERFACTUAL 33828 blocks 33493 when the optional 33785 was abandoned\n";
        return false;
    }

    Require(offered && player.GetQuestStatus(MasterSiegesmith) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestRewardStatus(KargQuest), "The main quest did not open after the wolf rescue");
    AcceptAt(player, map, champion, ReturnToThePack);
    Require(!player.IsActiveQuest(ReturnToThePack), "Frostwall breadcrumb accepted before the siegesmith reward");
    auto& uratok = FindEnemy(map, UratokSpawn);
    Require(uratok.GetEntry() == 76594, "Missing original Master Siegesmith Uratok");
    KillWithGuardian(player, map, uratok);
    Require(player.GetQuestStatus(MasterSiegesmith) == QUEST_STATUS_COMPLETE, "Uratok's death did not complete the siege quest");
    ClaimRouteReward(player, map, champion, *siegesmith);
    Require(player.GetQuestRewardStatus(MasterSiegesmith), "The siege quest did not award its native reward");
    AcceptAt(player, map, champion, ReturnToThePack);
    Require(player.GetQuestStatus(ReturnToThePack) == QUEST_STATUS_COMPLETE, "The original Frostwall breadcrumb did not start");
    VisitFrostwall(player, map, parent, home, *breadcrumb);
    return true;
}

void CheckKargHall(bool baseline, bool missingCompanion, bool recovery, bool reconnect, bool returnChain)
{
    Require(!reconnect || (!baseline && missingCompanion && recovery), "Reconnect requires the Hall recovery path");
    constexpr uint32 Character = 2620000 + KargQuest * 4 + RACE_ORC;
    Map map(Draenor, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(Frostwall, 300);
    GarrisonMap home(Frostwall, 300, Character, &parent, ObjectGuid::Create<HighGuid::Player>(Character));
    auto enter = [&map]
    {
        auto candidate = std::make_unique<DungeonPlayer>(map, RACE_ORC, Character);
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
        ClaimRouteReward(candidate, map, giver, rewardQuest);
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

    auto first = WorldDatabase.Query("SELECT MAX(guid) FROM creature WHERE guid NOT IN(347609,348833,1000013,334922,338288)");
    Require(first && !first->Fetch()[0].IsNull(), "The fixture needs an original Thunderlord to verify progress reset");
    uint64 const partialKillSpawn = first->Fetch()[0].GetUInt64();
    Kill(player, map, FindEnemy(map, partialKillSpawn), false);
    Require(player.GetQuestObjectiveData(KargQuest, ThunderlordCredit) == 1, "Expected one real death before abandoning");

    if (!returnChain)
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
        if (returnChain && !CompleteReturnToThePack(player, map, parent, home, std::getenv("LEGION_KARG_RETURN_BASELINE") != nullptr))
            return;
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

    auto enemies = WorldDatabase.PQuery("SELECT guid FROM creature WHERE guid NOT IN(347609,348833,1000013,334922,338288,%llu) ORDER BY guid LIMIT 25",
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
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        bool const returnChain = std::getenv("LEGION_KARG_RETURN_CHAIN") || std::getenv("LEGION_KARG_RETURN_SQL");
        std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}, {Frostwall, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        LoadKargFixture(returnChain);
        bool const recovery = std::getenv("LEGION_KARG_RECOVERY_SQL") || std::getenv("LEGION_KARG_RECOVERY_DEPLOYED");
        CheckKargHall(std::getenv("NAZGRIM_GRAVE_BASELINE") != nullptr, std::getenv("LEGION_KARG_LOST_COMPANION") != nullptr,
            recovery, std::getenv("LEGION_KARG_RECONNECT") != nullptr, returnChain);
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
