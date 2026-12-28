#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "AshranCorpseLoot.h"
#include "AshranMgr.hpp"
#include "Corpse.h"
#include "DraenorWarPlanning.h"
#include "GameObjectModel.h"
#include "GarrisonMap.h"
#include "LootPackets.h"
#include "MapManager.h"
#include "MiscPackets.h"

#include <chrono>
#include <span>
#include <thread>

void AddSC_garrison_war_planning();

struct WarPlanningResetTag { using Type = time_t World::*; friend Type Access(WarPlanningResetTag); };
template struct FixtureAccess<WarPlanningResetTag, &World::m_NextDailyQuestReset>;
struct WarPlanningTaskAreasTag { using Type = QuestAreaTaskMap QuestDataStoreMgr::*; friend Type Access(WarPlanningTaskAreasTag); };
template struct FixtureAccess<WarPlanningTaskAreasTag, &QuestDataStoreMgr::_questAreaTaskStore>;
struct WarPlanningDailyLoginTag
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(WarPlanningDailyLoginTag);
};
template struct FixtureAccess<WarPlanningDailyLoginTag, &Player::_LoadDailyQuestStatus>;

namespace
{
namespace War = DraenorWarPlanning;
constexpr std::array<uint64, 12> SiegeworksSpawns{
    372260, 333157, 372262, 372261, 333061, 333064, 333093, 333128, 333134, 333167, 333215, 333216};
constexpr std::array<uint64, 5> GorianSpawns{372278, 321851, 321868, 321721, 321725};
constexpr std::array<uint64, 5> ShattrathSpawns{327658, 327841, 328163, 327696, 327937};
constexpr std::array<uint64, 5> PitSpawns{306009, 306502, 306564, 306719, 306752};
constexpr char QuestIds[] = "36675,36697,36674,36696,36822,36823,38191,38178,37523,37524,36685,36699,"
    "36686,36701,38204,38205,36809,36807,36383,36489,36684,36698";

bool RewardPersistenceBaseline() { return std::getenv("LEGION_WAR_BOARD_REWARD_BASELINE"); }

LONG WINAPI WarPlanningCrashTrace(EXCEPTION_POINTERS* error)
{
    HMODULE module = nullptr;
    auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<char const*>(address), &module))
    {
        char modulePath[MAX_PATH]{};
        GetModuleFileNameA(module, modulePath, MAX_PATH);
        std::cerr << "War Planning probe fault in " << modulePath << " at RVA " << std::hex
            << (address - reinterpret_cast<uintptr_t>(module)) << std::dec << " on thread " << GetCurrentThreadId() << '\n';
    }
    return CrashTrace(error);
}

struct UnloadManagedMaps
{
    ~UnloadManagedMaps()
    {
        for (auto const* entry : sMapStore)
            if (sMapMgr->FindBaseMap(entry->ID))
                std::cout << "POINT stopping native base-map updates for map " << entry->ID << '\n';
        sMapMgr->UnloadAll();
    }
};

void RequireStoredWarReward(LootPlayer const& player, uint32 quest, uint32 balance, bool expectedReceipt)
{
    for (unsigned attempt = 0; attempt < 300; ++attempt)
    {
        auto rows = CharacterDatabase.PQuery("SELECT total_count,(SELECT COUNT(*) FROM character_queststatus_daily "
            "WHERE guid=" UI64FMTD " AND quest=%u) FROM character_currency WHERE guid=" UI64FMTD " AND currency=%u",
            player.GetGUIDLow(), quest, player.GetGUIDLow(), CURRENCY_TYPE_APEXIS_CRYSTAL);
        if (rows && rows->Fetch()[0].GetUInt32() == balance)
        {
            Require(rows->Fetch()[1].GetUInt32() == uint32(expectedReceipt),
                "The daily receipt did not commit with the native Apexis reward");
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Require(false, "The native reward did not save its Apexis balance");
}

void ReadWarLoginReceipts(LootPlayer& player)
{
    // Drop the session's in-memory daily state without clearing the database.
    player.DailyReset();
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_DAILYQUESTSTATUS);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&player](PreparedQueryResult rows) {
        (player.*Access(WarPlanningDailyLoginTag{}))(std::move(rows));
    });
    for (unsigned attempt = 0; attempt < 300; ++attempt)
    {
        if (query.InvokeIfReady())
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Require(false, "The native daily quest login query did not finish");
}

void LoadWarPlanning(bool baseline, void (*loadAdditionalQuestInputs)() = nullptr)
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    std::string const questFilter = std::string(" WHERE ID IN(") + QuestIds + ')';
    query.replace(query.find(" WHERE ID IN"), std::string::npos, questFilter);
    uint64 const expected = baseline ? 20 : 22;
    LoadBarrensQuests(query.c_str(), expected);
    std::string const addonQuery = std::string("SELECT ID, MaxLevel, AllowableClasses, SourceSpellID, PrevQuestID, NextQuestID, ExclusiveGroup, "
        "RewardMailTemplateID, RewardMailDelay, RequiredSkillID, RequiredSkillPoints, RequiredMinRepFaction, RequiredMaxRepFaction, "
        "RequiredMinRepValue, RequiredMaxRepValue, ProvidedItemCount, SpecialFlags, RewardMailTitle FROM quest_template_addon") + questFilter;
    auto addons = WorldDatabase.Query(addonQuery.c_str());
    Require(addons && addons->GetRowCount() == expected, "The War Planning Map quest addons are missing");
    do
    {
        Field* row = addons->Fetch();
        Quest* quest = sQuestDataStore->GetQuestTemplates().at(row[0].GetUInt32());
        uint32 const derivedFlags = quest->SpecialFlags;
        quest->LoadQuestTemplateAddon(row);
        quest->SetSpecialFlag(derivedFlags);
        if (quest->IsDaily())
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);
        if (quest->ExclusiveGroup > 0)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, quest->GetQuestId());
    } while (addons->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(261143,347864,261341,261223,"
        "372260,333157,372262,372261,333061,333064,333093,333128,333134,333167,333215,333216,"
        "372278,321851,321868,321721,321725,327658,327841,328163,327696,327937,306009,306502,306564,306719,306752)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(106681,130627,25394059,25394060)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(236165,236206)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(36674,36696,38191,38178,37523,37524,36685,36699,36686,36701,36684,36698)");
    if (loadAdditionalQuestInputs)
        loadAdditionalQuestInputs();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "The War Planning Map could not load client strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadDisplayChoiceData();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::Corpse, 3670000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (loadAdditionalQuestInputs)
    {
        sQuestDataStore->LoadCreatureQuestRelations();
        sConditionMgr->LoadConditions();
    }

    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    loot += " WHERE Entry IN (SELECT lootid FROM creature_template WHERE entry IN (SELECT DISTINCT id FROM creature))";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The Iron Siegeworks combat fixture has no original loot tables");
    (LootTemplates_Reference.*Access(LoadLootTableTag{}))();
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}, {1159, {}}, {1153, {}}, {1331, {}}, {1330, {}}, {AshranCorpseLoot::MapId, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!baseline)
        AddSC_garrison_war_planning();
    sScriptMgr->SwapScriptContext(true);

    auto& areas = sQuestDataStore->*Access(WarPlanningTaskAreasTag{});
    for (uint32 id : {36822,36823,38204,38205,36809,36807,36383,36489})
    {
        auto* task = sQuestDataStore->GetQuestTemplate(id);
        if (!task && baseline)
            continue;
        Require(task && task->Type == QUEST_TYPE_TASK && task->AreaGroupID, "Missing War Planning Map area task");
        for (auto area : sDB2Manager.GetAreasForGroup(task->AreaGroupID))
            areas[area].insert(task);
    }
}

void SetUp(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
}

void Transfer(LootPlayer& player, Map& map, Position const& destination)
{
    player.CombatStop(true);
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&map);
    player.Relocate(destination);
    map.LoadGrid(player.GetPositionX(), player.GetPositionY());
    map.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    player.Unit::AddToWorld();
    player.GetSession()->SetMap(&map);
}

void OpenBoard(LootPlayer& player, GameObject const& board)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = board.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Tick(player, 200);
}

void SelectBoard(LootPlayer& player, uint32 response, uint32 choice = 109)
{
    WorldPackets::Misc::ChoiceResponse selection{WorldPacket(CMSG_CHOICE_RESPONSE)};
    selection.ChoiceID = choice;
    selection.ResponseID = response;
    player.GetSession()->HandleChoiceResponse(selection);
    Tick(player, 200);
}

void ConquerSiegeworks(LootPlayer& player, Map& field, War::Assault const& site, uint32 parentQuest, bool finishWithPet)
{
    std::size_t const faction = War::Faction(player);
    Transfer(player, field, SpawnPoint(SiegeworksSpawns[0]));
    uint32 const task = site.Task[faction];
    player.UpdateAreaQuestTasks(6983, 0);
    Require(player.GetQuestStatus(task) == QUEST_STATUS_INCOMPLETE, "The real area did not activate progress for the selected order");
    for (std::size_t index = 0; index < SiegeworksSpawns.size(); ++index)
    {
        auto const spawn = SiegeworksSpawns[index];
        auto const* data = sObjectMgr->GetCreatureData(spawn);
        Move(player, SpawnPoint(spawn));
        auto* enemy = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(War::DraenorMap, data->id, spawn));
        Require(enemy && enemy->IsAlive(), "A real Iron Siegeworks combat actor is unavailable");
        if (finishWithPet && index + 1 == SiegeworksSpawns.size())
        {
            LootPet pet(player, field);
            pet.m_ControlledByPlayer = true;
            Defeat(pet, *enemy);
        }
        else
            Defeat(player, *enemy);
        Tick(player, 250);
        Require(player.GetQuestObjectiveData(parentQuest, site.Credit) == (index + 1 == SiegeworksSpawns.size()),
            "The order received its credit before or after actual 100 percent area progress");
    }
}

void CheckWarOrder(std::size_t faction)
{
    auto const& site = War::Assaults[2];
    uint32 const order = site.Order[faction], missive = site.Missive[faction];
    uint32 const homeId = War::GarrisonMaps[faction][1];
    uint64 const boardSpawn = faction ? 130627 : 106681, scoutSpawn = faction ? 347864 : 261143;
    uint32 const scoutEntry = faction ? 78495 : 81152;
    uint8 const race = faction ? RACE_ORC : RACE_HUMAN;
    uint32 const ownerId = order * 10 + 1;

    MapInstanced parent(homeId, 0);
    GarrisonMap home(homeId, 0, ownerId, &parent, ObjectGuid::Create<HighGuid::Player>(ownerId));
    Require(!home.GetGarrison(), "A new garrison map held a garrison before the owner had entered");
    Map field(War::DraenorMap, order, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetGOData(boardSpawn);
    Require(placement && placement->id == War::BoardEntries[faction], "The original War Planning Map placement is missing");
    Position const standing{placement->posX, placement->posY, placement->posZ, placement->orientation};
    LootPlayer player(KeepSession(home, "War order owner"), home, ownerId, standing);
    LootPlayer visitor(KeepSession(home, "War order visitor"), home, ownerId + 1, standing);
    struct Detach
    {
        LootPlayer& player;
        LootPlayer& visitor;
        ~Detach() { player.GetSession()->SetPlayer(nullptr); visitor.GetSession()->SetPlayer(nullptr); }
    } detach{player, visitor};
    SetUp(player, race);
    SetUp(visitor, race);
    auto* loadedBoard = player.FindNearestGameObject(placement->id, 10.f);
    Require(loadedBoard && loadedBoard->isSpawned() && loadedBoard->GetDBTableGUIDLow() == boardSpawn,
        "The original War Planning Map did not publish in the garrison instance");
    auto& board = *loadedBoard;
    board.Update(5000);

    SelectBoard(player, 236);
    Require(player.GetQuestStatus(order) == QUEST_STATUS_NONE, "A response without the original board was accepted");
    OpenBoard(visitor, board);
    SelectBoard(visitor, 236);
    Require(visitor.GetQuestStatus(order) == QUEST_STATUS_NONE, "A visitor used another owner's map");

    OpenBoard(player, board);
    auto& reset = sWorld->*Access(WarPlanningResetTag{});
    reset += DAY;
    SelectBoard(player, 236);
    Require(player.GetQuestStatus(order) == QUEST_STATUS_NONE, "An old response survived the daily reset");
    reset -= DAY;

    OpenBoard(player, board);
    SelectBoard(player, 236);
    Require(player.GetQuestStatus(order) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(order), false),
        "The original map did not accept the selected order or granted it fully complete");
    OpenBoard(player, board);
    SelectBoard(player, 235);
    Require(player.GetQuestStatus(War::Assaults[1].Order[faction]) == QUEST_STATUS_NONE, "A second order was accepted in the same day");

    ConquerSiegeworks(player, field, site, order, faction != 0);

    Transfer(player, home, SpawnPoint(scoutSpawn));
    auto& scout = FindActor(player, scoutEntry, scoutSpawn);
    uint64 const apexis = player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL);
    Reward(player, scout, order);
    Require(player.IsQuestDailyRewarded(order) && player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == apexis + 800,
        "The native scout did not turn in the order and award 800 Apexis Crystals");
    bool const persisted = !RewardPersistenceBaseline();
    RequireStoredWarReward(player, order, apexis + 800, persisted);
    ReadWarLoginReceipts(player);
    Require(player.IsQuestDailyRewarded(order) == persisted, "The login query loaded the wrong War Planning receipt");
    Move(player, board.GetPosition());
    OpenBoard(player, board);
    SelectBoard(player, 235);
    if (!persisted)
    {
        Require(player.IsActiveQuest(War::Assaults[1].Order[faction]), "The lost daily receipt did not reopen the board");
        return;
    }
    Require(player.GetQuestStatus(War::Assaults[1].Order[faction]) == QUEST_STATUS_NONE, "The board opened a second order after reward");

    ItemPosCountVec destinations;
    uint32 const itemId = faction ? 122402 : 122406;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, itemId, 1) == EQUIP_ERR_OK, "The original Scouting Missive would not fit");
    auto* item = player.StoreNewItem(destinations, itemId, true);
    Require(item, "The original Scouting Missive is missing");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = item->GetGUID();
    accept.QuestID = missive;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(missive) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(missive, site.Credit),
        "The original missive was not accepted or copied the earlier order's credit");

    for (auto spawn : SiegeworksSpawns)
    {
        auto const* data = sObjectMgr->GetCreatureData(spawn);
        auto* enemy = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(War::DraenorMap, data->id, spawn));
        if (enemy && !enemy->IsAlive())
        {
            enemy->Respawn(false, 0);
            if (!enemy->IsAlive())
                enemy->Respawn(false, 0);
        }
    }
    ConquerSiegeworks(player, field, site, missive, faction == 0);
    Transfer(player, home, SpawnPoint(scoutSpawn));
    Reward(player, scout, missive);
    Require(player.GetQuestStatus(missive) == QUEST_STATUS_NONE && player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == apexis + 1600,
        "The valid missive could not award its separate reward on the same day");
    RequireStoredWarReward(player, order, apexis + 1600, true);
    RequireStoredWarReward(player, missive, apexis + 1600, false);
}

void EnterGroupAssault(LootPlayer& player, Map& field, uint32 task)
{
    uint32 zone = 0, area = 0;
    field.GetZoneAndAreaId(zone, area, player.GetPositionX(), player.GetPositionY(), player.GetPositionZ());
    auto const* tasks = sQuestDataStore->GetQuestTask(area);
    Require(tasks && tasks->contains(sQuestDataStore->GetQuestTemplate(task)), "A real combat actor is outside the task's 26972 areas");
    player.UpdateAreaQuestTasks(area, 0);
}

void DefeatGroupAssault(LootPlayer& player, Map& field, War::Assault const& site, std::span<uint64 const> spawns, bool petFinisher = false)
{
    auto const faction = War::Faction(player);
    uint32 const order = site.Order[faction], task = site.Task[faction];
    for (uint64 spawn : spawns)
    {
        Move(player, SpawnPoint(spawn));
        EnterGroupAssault(player, field, task);
        auto const* data = sObjectMgr->GetCreatureData(spawn);
        auto* enemy = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(War::DraenorMap, data->id, spawn));
        Require(enemy && enemy->IsAlive(), "A real group assault actor is unavailable");
        if (petFinisher && spawn == spawns.back())
        {
            LootPet pet(player, field);
            pet.m_ControlledByPlayer = true;
            Defeat(pet, *enemy);
        }
        else
            Defeat(player, *enemy);
        Tick(player, 250);
        if (player.GetQuestObjectiveData(order, site.Credit) != (spawn == spawns.back()))
        {
            std::cerr << "Order " << order << " failed the progress check at creature guid " << spawn << ", task " << task << '\n';
            for (auto const& objective : sQuestDataStore->GetQuestTemplate(task)->GetObjectives())
                std::cerr << objective.ObjectID << ' ' << player.GetQuestObjectiveData(task, objective.ObjectID) << '\n';
            Require(false, "The group assault did not reach 100 percent on the expected enemy");
        }
    }
}

void CheckGroupAssault(std::size_t faction, War::Assault const& site, uint32 choiceId, uint32 response, std::span<uint64 const> spawns)
{
    auto& reset = sWorld->*Access(WarPlanningResetTag{});
    auto const choice = std::find_if(War::Choices.begin(), War::Choices.end(), [choiceId](War::Choice const& row) { return row.Id == choiceId; });
    Require(choice != War::Choices.end(), "The group assault is absent from the board rotation");
    reset = (War::Choices.size() * 1000 + (choice - War::Choices.begin())) * DAY;

    uint32 const order = site.Order[faction], task = site.Task[faction];
    uint32 const mapId = War::GarrisonMaps[faction][0], playerId = order * 10 + 1;
    uint64 const boardSpawn = faction ? 25394060 : 25394059, scoutSpawn = faction ? 261223 : 261341;
    MapInstanced parent(mapId, 0);
    GarrisonMap home(mapId, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    Map field(War::DraenorMap, order, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetGOData(boardSpawn);
    Require(placement && placement->id == War::BoardEntries[faction], "The level-two garrison board is absent");
    Position const standing{placement->posX, placement->posY, placement->posZ, placement->orientation};
    LootPlayer player(KeepSession(home, "War order group assault owner"), home, playerId, standing);
    struct Detach { LootPlayer& player; ~Detach() { player.GetSession()->SetPlayer(nullptr); } } detach{player};
    SetUp(player, faction ? RACE_ORC : RACE_HUMAN);
    auto* board = player.FindNearestGameObject(placement->id, 10.f);
    Require(board && board->isSpawned() && board->GetDBTableGUIDLow() == boardSpawn, "The level-two board failed to publish");
    board->Update(5000);

    Transfer(player, field, SpawnPoint(spawns.front()));
    EnterGroupAssault(player, field, task);
    Require(player.GetQuestStatus(task) == QUEST_STATUS_NONE, "An assault task appeared without a matching order");

    Transfer(player, home, standing);
    OpenBoard(player, *board);
    SelectBoard(player, response, choiceId);
    Require(player.GetQuestStatus(order) == QUEST_STATUS_INCOMPLETE, "The level-two board did not grant the group assault");
    Transfer(player, field, SpawnPoint(spawns.front()));
    EnterGroupAssault(player, field, task);
    Require(player.GetQuestStatus(task) == QUEST_STATUS_INCOMPLETE, "The group assault did not start in its original area");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(order);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(order) == QUEST_STATUS_NONE && player.GetQuestStatus(task) == QUEST_STATUS_NONE,
        "Abandoning the only assault order left its area progress active");

    Transfer(player, home, standing);
    OpenBoard(player, *board);
    SelectBoard(player, response, choiceId);
    Transfer(player, field, SpawnPoint(spawns.front()));
    EnterGroupAssault(player, field, task);
    Require(player.GetQuestStatus(order) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(task) == QUEST_STATUS_INCOMPLETE,
        "The same-day selection failed after the order was abandoned");

    DefeatGroupAssault(player, field, site, spawns);

    Transfer(player, home, SpawnPoint(scoutSpawn));
    auto& scout = FindActor(player, faction ? 78495 : 81152, scoutSpawn);
    auto const before = player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL);
    Reward(player, scout, order);
    auto const* quest = sQuestDataStore->GetQuestTemplate(order);
    Require(player.IsQuestDailyRewarded(order) && player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == before + quest->RewardCurrencyCount[0],
        "The level-two scout did not grant the original group assault reward");
}

void LootAshranFragments(LootPlayer& player, LootPlayer& victim, Map& field, OutdoorPvPAshran& ashran, uint32 corpseId, uint32 count)
{
    victim.SetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT, count * 2, false);
    victim.setDeathState(DEAD);
    victim.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE);
    ashran.HandlePlayerResurrects(&victim, AshranZoneID);
    ashran.HandlePlayerKilled(&victim);

    auto* body = new Corpse(CORPSE_RESURRECTABLE_PVP);
    Require(body->Create(corpseId, &victim), "The Ashran opponent's corpse did not initialize");
    sObjectAccessor->AddCorpse(body);
    Require(field.AddToMap(body), "The Ashran opponent's corpse did not publish");
    victim.RemovedInsignia(&player);

    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Corpse>(field.GetId(), 0, corpseId);
    auto* bones = ObjectAccessor::GetCorpse(player, guid);
    auto* loot = player.GetPersonalLoot(guid);
    Require(bones && bones->GetType() == CORPSE_BONES && loot && loot->isOpen, "Native Remove Insignia did not publish the owned loot");
    auto const fragment = std::find_if(loot->items.begin(), loot->items.end(), [](LootItem const& item)
    {
        return item.item.CurrencyID == CURRENCY_TYPE_ARTIFACT_FRAGMENT;
    });
    Require(fragment != loot->items.end() && fragment->count == count, "The corpse's Artifact Fragment share changed");
    WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
    request.Loot.emplace_back();
    request.Loot.back().Object = loot->GetGUID();
    request.Loot.back().LootListID = std::distance(loot->items.begin(), fragment) + 1;

    uint32 const before = player.GetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT);
    player.GetSession()->HandleAutostoreLootItemOpcode(request);
    player.GetSession()->HandleAutostoreLootItemOpcode(request);
    Require(player.GetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT) == before + count, "The original loot packet did not grant the fragment share exactly once");
    player.GetSession()->DoLootRelease(guid);
    player.RemoveLoot(guid);
    field.RemoveFromMap(bones, true);
}

void CheckAshranOrder(std::size_t faction, bool baseline)
{
    uint32 const questId = War::AshranOrders[faction];
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].Type == QUEST_OBJECTIVE_OBTAIN_CURRENCY &&
        quest->GetObjectives()[0].Amount == War::AshranOrderCredit, "The original Ashran fragment objective changed");

    uint32 const mapId = War::GarrisonMaps[faction][1], playerId = questId * 10 + 1;
    uint64 const boardSpawn = faction ? 130627 : 106681, scoutSpawn = faction ? 347864 : 261143;
    MapInstanced parent(mapId, 0);
    GarrisonMap home(mapId, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    Map field(AshranCorpseLoot::MapId, 300, questId, DIFFICULTY_PVEVP_SCENARIO);
    OutdoorPvPAshran ashran;
    ashran.SetMap(&field);
    std::set<OutdoorPvP*> controllers{&ashran};
    field.OutdoorPvPList = &controllers;

    auto const* placement = sObjectMgr->GetGOData(boardSpawn);
    Require(placement, "The faction War Planning Map is missing");
    Position const standing{placement->posX, placement->posY, placement->posZ, placement->orientation};
    Position const battlefield{4440.0f, -4230.0f, 27.0f, 0.0f};
    LootPlayer player(KeepSession(home, "Ashran daily owner"), home, playerId, standing);
    LootPlayer victim(KeepSession(field, "Ashran opponent"), field, playerId + 1, battlefield);
    struct Detach
    {
        LootPlayer& player;
        LootPlayer& victim;
        Map& field;
        ~Detach() { player.GetSession()->SetPlayer(nullptr); victim.GetSession()->SetPlayer(nullptr); field.OutdoorPvPList = nullptr; }
    } detach{player, victim, field};
    SetUp(player, faction ? RACE_ORC : RACE_HUMAN);
    SetUp(victim, faction ? RACE_HUMAN : RACE_ORC);

    uint32 const precision = sDB2Manager.GetCurrencyPrecision(CURRENCY_TYPE_ARTIFACT_FRAGMENT);
    player.ModifyCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT, 100 * precision);
    auto const threshold = [&] { return player.GetQuestObjectiveData(questId, CURRENCY_TYPE_ARTIFACT_FRAGMENT); };
    if (baseline)
        player.AddQuestAndCheckCompletion(quest, nullptr);
    else
    {
        auto& reset = sWorld->*Access(WarPlanningResetTag{});
        auto const choice = std::find_if(War::Choices.begin(), War::Choices.end(), [](War::Choice const& row) { return row.Id == 120; });
        Require(choice != War::Choices.end(), "The original Ashran choice is missing");
        reset = (War::Choices.size() * 1000 + (choice - War::Choices.begin())) * DAY;
        auto* board = player.FindNearestGameObject(War::BoardEntries[faction], 10.f);
        Require(board && board->isSpawned() && board->GetDBTableGUIDLow() == boardSpawn, "The original board did not publish");
        board->Update(5000);
        OpenBoard(player, *board);
        SelectBoard(player, 258, 120);
        OpenBoard(player, *board);
        SelectBoard(player, 257, 120);
        Require(player.GetQuestStatus(War::Assaults[1].Order[faction]) == QUEST_STATUS_NONE, "Ashran allowed a second daily order");
    }
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !threshold(), "An existing wallet balance counted toward the Ashran order");
    player.ModifyCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT, precision);
    Require(!threshold(), "Fragments acquired outside Ashran counted for the order");

    Transfer(player, field, battlefield);
    LootAshranFragments(player, victim, field, ashran, playerId + 2, 99 * precision);
    if (baseline)
    {
        Require(!threshold(), "The original missing fragment credit did not reproduce");
        return;
    }
    Require(threshold() == 9900 && player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(quest, false),
        "99 actual fragments did not record the correct partial progress");
    player.ModifyCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT, -150 * int32(precision));
    Require(threshold() == 9900, "Spending fragments reduced the amount obtained");
    LootAshranFragments(player, victim, field, ashran, playerId + 3, precision);
    Require(threshold() == 10000 && player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "The 100th fragment did not complete the order");

    Transfer(player, home, SpawnPoint(scoutSpawn));
    auto& scout = FindActor(player, faction ? 78495 : 81152, scoutSpawn);
    uint32 const fragments = player.GetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT);
    uint32 const apexis = player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL);
    Reward(player, scout, questId);
    Require(player.IsQuestDailyRewarded(questId) && player.GetCurrency(CURRENCY_TYPE_APEXIS_CRYSTAL) == apexis + 1000 &&
        player.GetCurrency(CURRENCY_TYPE_ARTIFACT_FRAGMENT) == fragments, "The original Ashran reward consumed fragments or did not grant 1000 Apexis Crystals");
    bool const persisted = !RewardPersistenceBaseline();
    RequireStoredWarReward(player, questId, apexis + 1000, persisted);
    ReadWarLoginReceipts(player);
    Require(player.IsQuestDailyRewarded(questId) == persisted, "The login query loaded the wrong Ashran receipt");
}

void CheckWarPlanning()
{
    SetUnhandledExceptionFilter(WarPlanningCrashTrace);
    UnloadManagedMaps unloadManagedMaps;
    bool const baseline = std::getenv("STOLEN_HEART_BASELINE");
    LoadWarPlanning(baseline);
    if (baseline)
    {
        Require(!sObjectMgr->GetGameObjectTemplate(236165)->ScriptId && !sObjectMgr->GetGameObjectTemplate(236206)->ScriptId,
            "A War Planning Map was already scripted in the original fixture");
        std::cout << "EXPECTED COUNTERFACTUAL: both War Planning Maps lacked a behavior binding\n";
        return;
    }

    if (std::getenv("ASHRAN_DAILY_BASELINE"))
    {
        CheckAshranOrder(0, true);
        CheckAshranOrder(1, true);
        std::cout << "EXPECTED COUNTERFACTUAL: actual Ashran corpse looting did not advance either daily order\n";
        return;
    }

    auto& reset = sWorld->*Access(WarPlanningResetTag{});
    auto const choice = std::find_if(War::Choices.begin(), War::Choices.end(), [](War::Choice const& row) { return row.Id == 109; });
    Require(choice != War::Choices.end(), "The original Iron Siegeworks choice is missing");
    reset = (War::Choices.size() * 1000 + (choice - War::Choices.begin())) * DAY;
    CheckWarOrder(0);
    CheckWarOrder(1);
    if (RewardPersistenceBaseline())
    {
        CheckAshranOrder(0, false);
        CheckAshranOrder(1, false);
        std::cout << "EXPECTED COUNTERFACTUAL native Apexis paid but the four daily receipts were missing after login readback\n";
        return;
    }
    std::cout << "PASS real War Planning Map, owner and daily admission, quest item acceptance, fresh same-day combat and both scout rewards\n";
    for (std::size_t faction : {0, 1})
    {
        CheckGroupAssault(faction, War::Assaults[5], 5102, 5103, GorianSpawns);
        CheckGroupAssault(faction, War::Assaults[13], 5102, 5104, ShattrathSpawns);
        CheckGroupAssault(faction, War::Assaults[14], 5101, 5102, PitSpawns);
    }
    std::cout << "PASS both level-two boards, real Gorian, Heart of Shattrath and Pit combat, abandon, retry and turn-in\n";
    CheckAshranOrder(0, false);
    CheckAshranOrder(1, false);
    std::cout << "PASS both Ashran board orders, original fragment looting, 99/100 threshold, spending and native scout turn-in\n";
}
}

#ifndef DRAENOR_WAR_PLANNING_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    int const status = RunBarrensNativeProbe(argc, argv, CheckWarPlanning, false);
    MySQL::Library_End();
    return status;
}
#endif
