#define GARRISON_RESOURCE_QUEST_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonResourceQuest.cpp"
#include "AchievementMgr.h"
#include "GarrisonMgr.h"
#include "GarrisonPackets.h"
#include "MapManager.h"

#include <fstream>
#include <thread>

template <unsigned Index>
struct ForgeLoadQuestRows
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(ForgeLoadQuestRows<Index>);
};
template struct FixtureAccess<ForgeLoadQuestRows<0>, &Player::_LoadQuestStatus>;
template struct FixtureAccess<ForgeLoadQuestRows<1>, &Player::_LoadQuestStatusObjectives>;
template struct FixtureAccess<ForgeLoadQuestRows<2>, &Player::_LoadQuestStatusRewarded>;

struct ForgeSaveQuestRows
{
    using Type = void (Player::*)(CharacterDatabaseTransaction&);
    friend Type Access(ForgeSaveQuestRows);
};
template struct FixtureAccess<ForgeSaveQuestRows, &Player::_SaveQuestStatus>;

namespace
{
constexpr uint32 SecondOrder = 35172;
constexpr uint32 HordeSecondOrder = 37587;
constexpr uint32 SecondOrderTree = 38535;
constexpr uint32 WorkOrderStarted = 81669;
constexpr uint32 TutorialDelivery = 112971;
constexpr uint32 TruesteelIngot = 108257;
constexpr uint32 FillerSword = 25;

uint64 ShipmentProgress(Player& player, uint32 tree)
{
    auto const& progress = *player.GetAchievementMgr()->GetCriteriaProgressMap();
    auto const it = progress.find(tree);
    return it != progress.end() ? it->second.Counter : 0;
}

struct ForgeRoute
{
    uint32 MapId, Site, Tier, PlotId, Quest, Giver, Worker, Chest, Tutorial, Normal;
    uint8 Race;
    uint32 Building = 60;
};

constexpr ForgeRoute AllianceForge{1159, SITE_ID_GARRISON_ALLIANCE, 3, 18, 35168, 77359, 77792, 236640, 113, 103, RACE_HUMAN};
constexpr ForgeRoute HordeForge{1330, SITE_ID_GARRISON_HORDE, 2, 18, 37569, 79867, 79817, 237123, 124, 123, RACE_ORC};
constexpr ForgeRoute AllianceUpgradedForge{1159, SITE_ID_GARRISON_ALLIANCE, 3, 18, 35168, 77359, 77792, 236403, 113, 103, RACE_HUMAN, 117};
constexpr ForgeRoute HordeUpgradedForge{1330, SITE_ID_GARRISON_HORDE, 2, 19, 37569, 79867, 79817, 237127, 124, 123, RACE_ORC, 117};
constexpr ForgeRoute LevelThreeForgeRoutes[] = {
    {1159, SITE_ID_GARRISON_ALLIANCE, 3, 18, 35168, 77359, 77792, 236641, 113, 103, RACE_HUMAN, 118},
    {1159, SITE_ID_GARRISON_ALLIANCE, 3, 19, 35168, 77359, 77792, 236641, 113, 103, RACE_HUMAN, 118},
    {1159, SITE_ID_GARRISON_ALLIANCE, 3, 20, 35168, 77359, 77792, 236641, 113, 103, RACE_HUMAN, 118},
    {1153, SITE_ID_GARRISON_HORDE, 3, 18, 37569, 79867, 79817, 237131, 124, 123, RACE_ORC, 118},
    {1153, SITE_ID_GARRISON_HORDE, 3, 19, 37569, 79867, 79817, 237131, 124, 123, RACE_ORC, 118},
    {1153, SITE_ID_GARRISON_HORDE, 3, 20, 37569, 79867, 79817, 237131, 124, 123, RACE_ORC, 118}
};

class ForgePlayer : public LootPlayer
{
public:
    using LootPlayer::LootPlayer;
    ~ForgePlayer()
    {
        for (uint32 item : {109119u, 109118u, 109125u, 109124u, 113681u, TutorialDelivery, TruesteelIngot, FillerSword})
            DestroyItemCount(item, GetItemCount(item), true);
        this->*Access(ResourceGarrisonTag{}) = nullptr;
        GetSession()->SetPlayer(nullptr);
    }
};

class ForgeGarrison : public Garrison
{
public:
    explicit ForgeGarrison(Player& owner) : Garrison(&owner) { }

    Plot& LoadForge(ForgeRoute const& route)
    {
        _siteLevel[GARRISON_TYPE_GARRISON] = sGarrisonMgr.GetGarrSiteLevelEntry(route.Site, route.Tier);
        InitializePlots(GARRISON_TYPE_GARRISON);
        auto* plot = GetPlot(route.PlotId);
        Require(plot && GetGarrisonMapID() == int32(route.MapId), "The selected native Forge plot did not load");
        WorldPackets::Garrison::GarrisonBuildingInfo building;
        building.GarrPlotInstanceID = route.PlotId;
        building.GarrBuildingID = route.Building;
        building.Active = true;
        plot->SetBuildingInfo(building, _owner);
        _MissionGen = GameTime::GetGameTime() + DAY;
        return *plot;
    }

    ShipmentSet& Orders() { return _shipments[GARR_BTYPE_FORGE]; }

    ShipmentSet& PrepareCompletedOrders(uint32 shipmentId, uint32 containerId, uint32 count = 2)
    {
        auto const* shipment = sCharShipmentStore.LookupEntry(shipmentId);
        auto const* container = sCharShipmentContainerStore.LookupEntry(containerId);
        Require(shipment && container && shipment->ContainerID == containerId, "The shared shipment template changed");
        auto& queue = _shipments[container->GarrBuildingType];
        for (uint32 sequence = 1; sequence <= count; ++sequence)
        {
            WorldPackets::Garrison::Shipment order;
            order.ShipmentID = 800000000 + shipmentId * 10 + sequence;
            order.ShipmentRecID = shipmentId;
            order.end = GameTime::GetGameTime();
            queue.push_back(order);
        }
        return queue;
    }
};

PreparedQueryResult ReadForgeRows(CharacterDatabasePreparedStatement* statement)
{
    PreparedQueryResult result;
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback(
        [&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Forge database read did not finish");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return result;
}

PreparedQueryResult ReadForgeRows(CharacterDatabaseStatements statementId, ObjectGuid::LowType playerId)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(statementId);
    statement->setUInt64(0, playerId);
    return ReadForgeRows(statement);
}

PreparedQueryResult ReadForgeQuestRows(Player const& player, CharacterDatabaseStatements statementId)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(statementId);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    return ReadForgeRows(statement);
}

void SaveForgeQuestRows(Player& player)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    (player.*Access(ForgeSaveQuestRows{}))(transaction);
    CharacterDatabase.CommitTransaction(transaction);
}

void LoadForgeData()
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use a private character schema for the Forge test");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35168,37569,35172,37587)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=35172");
    if (char const* migration = std::getenv("LEGION_FORGE_SECOND_ORDER_SQL"))
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon AS SELECT * FROM legion_world.quest_template_addon WHERE ID IN(35168,37569,35172)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template AS SELECT * FROM legion_world.quest_template WHERE ID IN(35168,37569,35172)");
        for (auto const* name : {"quest_template_addon", "quest_template", "creature_queststarter", "conditions"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Forge offer candidate requires private quest data");
        }
        WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY (id, quest)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, "
            "ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3)");
        std::ifstream input(migration);
        Require(bool(input), "Could not open the second order candidate");
        std::vector<std::string> statements;
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                statements.push_back(std::move(statement));
        Require(statements.size() == 4, "The second order migration changed its expected data scope");
        for (unsigned attempt = 0; attempt < 2; ++attempt)
            for (auto const& statement : statements)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(35168,37569,35172,37587)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    // The shipment ranks have no separate reward. Keep a real title reward so
    // the native loader can initialize the reward catalog in this small fixture.
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_reward AS SELECT * FROM legion_world.achievement_reward WHERE entry IN(46,9405,9406,9407)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(35168,37569,35172)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_creature AS SELECT * FROM legion_world.garrison_building_creature WHERE BuildID IN(60,117,118) AND id IN(77359,77792,79867,79817)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_gameobject AS SELECT * FROM legion_world.garrison_building_gameobject WHERE BuildID IN(60,117,118) AND id IN(236640,237123,236403,237127,236641,237131)");
    if (char const* placement = std::getenv("LEGION_FORGE_LEVEL_THREE_SQL"))
    {
        for (auto const* table : {"garrison_building_creature", "garrison_building_gameobject"})
        {
            auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Forge placement candidate requires a private spawn table");
            WorldDatabase.DirectPExecute("ALTER TABLE %s MODIFY COLUMN idx INT NOT NULL AUTO_INCREMENT PRIMARY KEY", table);
        }
        std::ifstream input(placement);
        Require(bool(input), "Could not open the Forge placement candidate");
        std::vector<std::string> statements;
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                statements.push_back(std::move(statement));
        Require(statements.size() == 2, "Expected separate level-three Forge actor and chest inserts");
        // MySQL cannot read a temporary table again while inserting into it.
        // Mirror the current fixture rows for the migration's existing-row check.
        std::array<char const*, 2> const tables{"garrison_building_creature", "garrison_building_gameobject"};
        for (unsigned attempt = 0; attempt < 2; ++attempt)
            for (std::size_t i = 0; i < tables.size(); ++i)
            {
                std::string sql = statements[i];
                std::string const existing = "FROM `" + std::string(tables[i]) + "` AS existing";
                auto const start = sql.find(existing);
                Require(start != std::string::npos, "The Forge insert is missing its existing-placement check");
                sql.replace(start, existing.size(), "FROM `forge_level_three_existing` AS existing");
                WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE forge_level_three_existing AS SELECT * FROM %s", tables[i]);
                WorldDatabase.DirectExecute(sql.c_str());
                WorldDatabase.DirectExecute("DROP TEMPORARY TABLE forge_level_three_existing");
            }
        auto actors = WorldDatabase.Query("SELECT COUNT(*) FROM garrison_building_creature WHERE BuildID=118");
        auto chests = WorldDatabase.Query("SELECT COUNT(*) FROM garrison_building_gameobject WHERE BuildID=118");
        Require(actors && actors->Fetch()[0].GetUInt64() == 12 && chests && chests->Fetch()[0].GetUInt64() == 6,
            "Applying the Forge placement twice did not produce two actors and one chest per plot");
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_shipment AS SELECT * FROM legion_world.garrison_shipment WHERE ContainerID IN(49,58)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    std::string questQuery =
#include "NativeGarrisonSmoke.inc"
        ;
    questQuery.replace(questQuery.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35168,37569,35172)");
    LoadBarrensQuests(questQuery.c_str(), 3);
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadCompletedAchievements();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    sGarrisonMgr.Initialize();
    std::unordered_map<uint32, std::vector<uint32>> maps{{AllianceForge.MapId, {}}, {HordeForge.MapId, {}}, {1153, {}}, {1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void Order(LootPlayer& player, Creature const& worker, Position const* approach = nullptr)
{
    Move(player, approach ? *approach : worker.GetPosition());
    WorldPackets::Garrison::CreateShipment packet{WorldPacket(CMSG_CREATE_SHIPMENT)};
    packet.NpcGUID = worker.GetGUID();
    packet.Count = 1;
    player.GetSession()->HandleCreateShipment(packet);
    Advance(player, 1500);
}

void Collect(LootPlayer& player, GameObject& chest, uint32 updateMs = 1500, Position const* approach = nullptr)
{
    Move(player, approach ? *approach : chest.GetPosition());
    WorldPackets::GameObject::GameObjReportUse packet{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    packet.Guid = chest.GetGUID();
    player.GetSession()->HandleGameobjectReportUse(packet);
    Advance(player, updateMs);
}

Position CheckForgeInteractionPosition(LootPlayer& player, WorldObject const& target)
{
    auto* home = player.GetMap();
    auto const& phases = player.GetPhases();
    float const x = target.GetPositionX();
    float const y = target.GetPositionY();
    float const z = target.GetPositionZ();
    float const floor = home->GetHeight(phases, x, y, z + 1.0f, true, 6.0f, nullptr, &player);
    std::cout << "Forge position " << home->GetId() << ' ' << target.GetEntry() << ' ' << x << ' ' << y << ' ' << z << " floor " << floor << '\n';
    Require(std::abs(floor - z) < 1.25f, "The Forge actor or chest is not on its native floor");
    for (unsigned direction = 0; direction < 12; ++direction)
    {
        float const angle = float(direction) * float(M_PI) / 6.0f;
        float const px = x + 2.75f * std::cos(angle);
        float const py = y + 2.75f * std::sin(angle);
        float const pz = home->GetHeight(phases, px, py, z + 1.0f, true, 6.0f, nullptr, &player);
        if (std::abs(pz - floor) < 0.8f && home->isInLineOfSight(px, py, pz + 1.3f, x, y, z + 1.3f,
            phases, VMAP::ModelIgnoreFlags::Nothing, nullptr, &player))
            return Position{px, py, pz, angle + float(M_PI)};
    }
    throw std::runtime_error("No visible standing point was found beside the Forge actor or chest");
}

void FillBackpack(LootPlayer& player)
{
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
        if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            Require(player.AddItem(FillerSword, 1), "Could not fill a native inventory slot");
}

void CheckSharedShipmentLoot(LootPlayer& player, ForgeGarrison& estate)
{
    struct LootRoute
    {
        uint32 Chest, Container, Shipment, FirstAchievementTree;
        std::array<uint32, 2> Items;
    };
    constexpr LootRoute routes[]{
        {235886, 56, 110, 38560, {109119, 109118}},
        {235885, 55, 109, 38561, {109125, 109124}},
        {239067, 77, 175, 42657, {113681, 0}},
        {233832, 36, 71, 38571, {0, 0}},
        {237027, 66, 138, 42661, {0, 0}}
    };
    bool const missingCredit = std::getenv("LEGION_FORGE_CRITERIA_COUNTERFACTUAL") != nullptr;
    sWorld->setRate(RATE_DROP_CURRENCY_AMOUNT, 1.f);
    Map* map = player.GetMap();
    for (LootRoute const& route : routes)
    {
        auto* chest = new GameObject;
        Require(chest->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), route.Chest, map,
            1, player.GetPosition(), G3D::Quat(), 255, GO_STATE_READY) && map->AddToMap(chest), "The shared shipment chest did not publish");
        auto& queue = estate.PrepareCompletedOrders(route.Shipment, route.Container);
        estate.Update(120000);
        uint32 const resources = player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES);
        uint32 const firstItem = route.Items[0] ? player.GetItemCount(route.Items[0]) : 0;
        uint32 const secondItem = route.Items[1] ? player.GetItemCount(route.Items[1]) : 0;
        auto const progressBefore = ShipmentProgress(player, route.FirstAchievementTree);
        Collect(player, *chest);
        Collect(player, *chest);
        Require(queue.empty(), "Collecting the shared chest did not clear its finished orders");
        if (route.Items[0])
        {
            Require(player.GetItemCount(route.Items[0]) == firstItem + 2, "The shared chest did not pay both orders");
            if (route.Items[1])
                Require(player.GetItemCount(route.Items[1]) == secondItem + 2, "The paired shipment material was missing");
        }
        else
            Require(player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES) == resources + 60,
                "Two finished resource orders did not give exactly sixty resources");
        Require(ShipmentProgress(player, route.FirstAchievementTree) == progressBefore + (missingCredit ? 0 : 2),
            "The shared chest did not count each fully paid order exactly once");
        map->RemoveFromMap(chest, true);
    }
    std::cout << "PASS shared shipment item pairs, seals and resource payouts through native chest collection\n";
}

void CheckShipmentAchievementRanks(LootPlayer& player, ForgeGarrison& estate, GameObject& forgeChest)
{
    constexpr std::array<uint32, 3> achievements{9405, 9406, 9407};
    constexpr std::array<uint32, 3> thresholds{125, 250, 750};
    constexpr std::array<uint32, 3> forgeTrees{38563, 38576, 38586};
    constexpr std::array<uint32, 3> mineTrees{38560, 38573, 38595};
    constexpr uint32 mineChestEntry = 235886;
    constexpr uint32 mineOrder = 110;
    constexpr uint32 mineContainer = 56;
    constexpr uint32 forgeContainer = 49;
    constexpr uint32 blackrockOre = 109118;
    constexpr uint32 trueIronOre = 109119;
    Require(ShipmentProgress(player, forgeTrees.front()) == 2, "Rank check needs the two earlier Forge collections");
    Map* map = player.GetMap();
    auto* mineChest = new GameObject;
    Require(mineChest->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), mineChestEntry,
        map, 1, player.GetPosition(), G3D::Quat(), 255, GO_STATE_READY) && map->AddToMap(mineChest),
        "The mine chest did not publish for the rank check");

    uint32 forgeCount = 2;
    uint32 mineCount = 0;
    uint32 const startingIngots = player.GetItemCount(TruesteelIngot);
    uint32 const startingBlackrockOre = player.GetItemCount(blackrockOre);
    uint32 const startingTrueIronOre = player.GetItemCount(trueIronOre);
    auto collect = [&](GameObject& chest, uint32 shipment, uint32 container, uint32 amount)
    {
        uint32 const beforeIngots = player.GetItemCount(TruesteelIngot);
        uint32 const beforeBlackrockOre = player.GetItemCount(blackrockOre);
        uint32 const beforeTrueIronOre = player.GetItemCount(trueIronOre);
        auto& queue = estate.PrepareCompletedOrders(shipment, container, amount);
        estate.Update(120000);
        Collect(player, chest);
        Require(queue.empty(), "The rank check left mature work orders in a collected chest");
        if (container == forgeContainer)
            Require(player.GetItemCount(TruesteelIngot) == beforeIngots + amount,
                "The Forge rank batch did not deliver an ingot per order");
        else
            Require(player.GetItemCount(blackrockOre) == beforeBlackrockOre + amount &&
                player.GetItemCount(trueIronOre) == beforeTrueIronOre + amount,
                "The mine rank batch did not deliver both ores per order");
    };

    for (size_t rank = 0; rank < thresholds.size(); ++rank)
    {
        while (forgeCount + mineCount < thresholds[rank] - 1)
        {
            uint32 const batch = std::min(5u, thresholds[rank] - 1 - forgeCount - mineCount);
            if (forgeCount <= mineCount)
            {
                collect(forgeChest, AllianceForge.Normal, forgeContainer, batch);
                forgeCount += batch;
            }
            else
            {
                collect(*mineChest, mineOrder, mineContainer, batch);
                mineCount += batch;
            }
        }

        auto const guid = player.GetGUIDLow();
        auto savedAchievements = ReadForgeRows(CHAR_SEL_CHARACTER_ACHIEVEMENTS, guid);
        auto savedCriteria = ReadForgeRows(CHAR_SEL_CHARACTER_CRITERIAPROGRESS, guid);
        AchievementMgr<Player> reloaded(&player);
        reloaded.LoadFromDB(std::move(savedAchievements), std::move(savedCriteria));
        auto const& savedProgress = *reloaded.GetCriteriaProgressMap();
        Require(savedProgress.at(forgeTrees[rank]).Counter == forgeCount &&
            savedProgress.at(mineTrees[rank]).Counter == mineCount,
            "The pending rank did not reload both container totals");
        for (size_t index = 0; index < achievements.size(); ++index)
            Require(reloaded.HasAchieved(achievements[index], guid) == (index < rank),
                "The saved ranks do not match the threshold minus one");
        Require(!player.GetAchievementMgr()->HasAchieved(achievements[rank], guid),
            "The current rank unlocked early");

        collect(forgeChest, AllianceForge.Normal, forgeContainer, 1);
        ++forgeCount;
        Collect(player, forgeChest);
        Require(player.GetAchievementMgr()->HasAchieved(achievements[rank], guid),
            "The current rank did not unlock at its threshold");
        auto persisted = ReadForgeRows(CHAR_SEL_CHARACTER_ACHIEVEMENTS, guid);
        bool found = false;
        if (persisted)
            do
                found |= persisted->Fetch()[0].GetUInt32() == achievements[rank];
            while (persisted->NextRow());
        Require(found, "The collected threshold was not saved as an achievement");
        std::cout << "PASS shipment achievement " << achievements[rank] << " at " << thresholds[rank]
            << " orders, with both totals reloaded at the preceding order\n";
    }

    Require(player.GetItemCount(TruesteelIngot) == startingIngots + forgeCount - 2 &&
        player.GetItemCount(blackrockOre) == startingBlackrockOre + mineCount &&
        player.GetItemCount(trueIronOre) == startingTrueIronOre + mineCount,
        "Achievement thresholds did not match the actual shipment payouts");
    map->RemoveFromMap(mineChest, true);
}

void CheckSecondOrderUnavailable(LootPlayer& player, Creature const& giver)
{
    QuestStatus const previous = player.GetQuestStatus(SecondOrder);
    Move(player, giver.GetPosition());
    player.PrepareQuestMenu(giver.GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(SecondOrder),
        "The NPC offered the second order outside its eligible quest state");
    Accept(player, giver, SecondOrder);
    Require(player.GetQuestStatus(SecondOrder) == previous && !player.IsActiveQuest(SecondOrder),
        "The NPC accepted the second order outside its eligible quest state");
}

void CheckForge(ForgeRoute const& route, bool skipTutorial = false)
{
    bool const missingCredit = std::getenv("LEGION_FORGE_CRITERIA_COUNTERFACTUAL") != nullptr;
    bool const allianceSecondOrder = !std::getenv("LEGION_FORGE_SECOND_ORDER_MISSING");
    bool const playSecondOrder = allianceSecondOrder && route.Race == RACE_HUMAN;
    bool const reconnect = playSecondOrder && std::getenv("LEGION_FORGE_BETA_RECONNECT");
    uint32 const shipmentTree = route.Race == RACE_ORC ? 41397 : 38563;
    uint32 const nextShipmentTree = route.Race == RACE_ORC ? 41405 : 38576;
    uint32 const otherShipmentTree = route.Race == RACE_ORC ? 38563 : 41397;
    bool const levelThree = route.Building == 118;
    uint32 const playerId = levelThree ? (skipTutorial ? 2821100 : 2821120) + route.Race * 10 + route.PlotId :
        (route.Building == 60 ? 2821000 : 2821010) + route.Race;
    MapInstanced parent(route.MapId, 0);
    GarrisonMap home(route.MapId, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    Position const arrival = route.Race == RACE_ORC ? Position{5642.63f, 4507.24f, 119.89f} : Position{1820.90f, 232.568f, 72.9462f};
    auto owner = std::make_unique<ForgePlayer>(KeepSession(home, "Blacksmithing Forge owner"), home, playerId, arrival);
    auto& player = *owner;
    PrepareVisitor(player, route.Race);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    auto estate = std::make_unique<ForgeGarrison>(player);
    player.*Access(ResourceGarrisonTag{}) = estate.get();

    Plot& plot = estate->LoadForge(route);
    auto* building = plot.CreateGameObject(&home, estate->GetFaction(), estate.get());
    Require(building && home.AddToMap(building), "The native Forge failed to publish");

    Creature* giver = nullptr;
    Creature* worker = nullptr;
    GameObject* chest = nullptr;
    for (auto const& guid : plot.BuildingInfo.Spawns)
    {
        if (guid.IsCreature() && guid.GetEntry() == route.Giver)
            giver = home.GetCreature(guid);
        if (guid.IsCreature() && guid.GetEntry() == route.Worker)
            worker = home.GetCreature(guid);
        if (guid.IsGameObject() && guid.GetEntry() == route.Chest)
            chest = home.GetGameObject(guid);
    }
    if (levelThree && std::getenv("NAZGRIM_GRAVE_BASELINE"))
    {
        Require(!giver && !worker && !chest, "The existing level-three Forge unexpectedly published its original shipment actors");
        std::cout << "EXPECTED COUNTERFACTUAL level-three Forge has no shipment actors on map " << route.MapId << " plot " << route.PlotId << '\n';
        return;
    }
    Require(giver && worker && chest, "The Forge did not publish its original questgiver, worker and shipment chest");
    Require(giver->hasQuest(SecondOrder) == playSecondOrder && !worker->hasQuest(SecondOrder),
        "The second order starter was missing or published by the wrong actor");
    uint32 const firstOrderBit = sDB2Manager.GetQuestUniqueBitFlag(route.Quest);
    uint32 const secondOrderBit = sDB2Manager.GetQuestUniqueBitFlag(SecondOrder);
    Require(firstOrderBit == 16783 && sDB2Manager.GetQuestUniqueBitFlag(35168) == firstOrderBit &&
        sDB2Manager.GetQuestUniqueBitFlag(37564) == firstOrderBit && sDB2Manager.GetQuestUniqueBitFlag(37569) == firstOrderBit &&
        secondOrderBit == 16787 && sDB2Manager.GetQuestUniqueBitFlag(HordeSecondOrder) == secondOrderBit,
        "The first and second Forge orders do not map to the expected 26972 completion bits");
    auto const hasClientCompletionBit = [&player](uint32 bit)
    {
        uint32 const index = bit - 1;
        return player.HasFlag(PLAYER_FIELD_QUEST_COMPLETED + (index / 32), uint32{1} << (index % 32));
    };
    Move(player, giver->GetPosition());
    player.PrepareQuestMenu(giver->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(route.Quest), "The first work order is missing from the actual quest menu");
    Require(!hasClientCompletionBit(firstOrderBit) && !hasClientCompletionBit(secondOrderBit),
        "An unplayed Forge quest was already flagged in the client completion field");
    if (skipTutorial)
    {
        if (std::getenv("NAZGRIM_GRAVE_BASELINE"))
        {
            Require(!estate->canAddShipmentOrder(worker), "The old rank-two Forge unexpectedly offered ordinary orders");
            std::cout << "EXPECTED COUNTERFACTUAL upgraded Forge blocks work orders without quest " << route.Quest << '\n';
            return;
        }

        Position workerApproach, chestApproach;
        if (levelThree)
        {
            CheckForgeInteractionPosition(player, *giver);
            workerApproach = CheckForgeInteractionPosition(player, *worker);
            chestApproach = CheckForgeInteractionPosition(player, *chest);
        }

        player.AddItem(109119, 20);
        player.AddItem(109118, 20);
        plot.BuildingInfo.PacketInfo->Active = false;
        Require(!estate->canAddShipmentOrder(worker), "An inactive Forge still offered shipments");
        Order(player, *worker, levelThree ? &workerApproach : nullptr);
        Require(estate->Orders().empty(), "An inactive Forge queued an order");
        plot.BuildingInfo.PacketInfo->Active = true;
        Require(estate->canAddShipmentOrder(worker), "The upgraded Forge worker did not offer orders without the tutorial");
        estate->OnGossipSelect(worker);
        WorldPackets::Garrison::GarrisonRequestShipmentInfo info{WorldPacket(CMSG_GARRISON_REQUEST_SHIPMENT_INFO)};
        info.NpcGUID = worker->GetGUID();
        player.GetSession()->HandleGarrisonRequestShipmentInfo(info);
        Order(player, *worker, levelThree ? &workerApproach : nullptr);
        auto& queue = estate->Orders();
        Require(queue.size() == 1 && queue.front().ShipmentRecID == route.Normal && queue.front().ShipmentDuration == 14400,
            "The upgraded Forge did not queue its original four-hour order");
        queue.front().end = GameTime::GetGameTime();
        estate->Update(120000);
        Collect(player, *chest, 1500, levelThree ? &chestApproach : nullptr);
        Collect(player, *chest, 1500, levelThree ? &chestApproach : nullptr);
        Require(queue.empty() && player.GetItemCount(TruesteelIngot) == 1 && !player.HasItemCount(TutorialDelivery) &&
            ShipmentProgress(player, shipmentTree) == 1, "The upgraded Forge did not pay one ordinary order exactly once");
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && player.GetQuestStatus(SecondOrder) == QUEST_STATUS_NONE &&
            !hasClientCompletionBit(firstOrderBit) && !hasClientCompletionBit(secondOrderBit), "Skipping a tutorial wrote quest progress or completion");
        std::cout << "PASS upgraded Forge " << route.Building << " map " << route.MapId << " plot " << route.PlotId
            << " ordered and collected shipment " << route.Normal << " without quest " << route.Quest << '\n';
        return;
    }
    if (route.Building == 60)
        Require(!estate->canAddShipmentOrder(worker), "The tier-one Forge offered shipments before tutorial acceptance");
    if (playSecondOrder)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(SecondOrder);
        Require(quest && quest->prevQuests.size() == 1 && quest->prevQuests.front() == int32(route.Quest) &&
            quest->LogTitle == "Your Second Blacksmithing Work Order" && !quest->LogDescription.empty() && !quest->QuestDescription.empty(),
            "The second order did not load the first order prerequisite and existing English quest text");
        CheckSecondOrderUnavailable(player, *giver);
    }
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The first blacksmithing work order could not be accepted");
    if (playSecondOrder)
        CheckSecondOrderUnavailable(player, *giver);
    player.AddItem(109119, 20);
    player.AddItem(109118, 20);
    Order(player, *worker);
    Require(estate->Orders().size() == 1, "The worker did not queue a single order");

    if (std::getenv("LEGION_FORGE_HORDE_COUNTERFACTUAL") && route.Race == RACE_ORC)
    {
        Require(estate->Orders().front().ShipmentRecID == route.Normal && !player.GetQuestObjectiveData(route.Quest, WorkOrderStarted),
            "The old Horde path did not reproduce the normal order and missing tutorial credit");
        std::cout << "EXPECTED COUNTERFACTUAL Kinja queued 123 and omitted first-order credit\n";
        return;
    }

    Require(estate->Orders().front().ShipmentRecID == route.Tutorial && !estate->Orders().front().ShipmentDuration &&
        player.GetQuestObjectiveData(route.Quest, WorkOrderStarted) == 1, "The faction-specific instant tutorial order or start credit was missing");
    Require(!player.HasItemCount(TutorialDelivery), "The tutorial delivery appeared before collection");
    estate->Update(120000);
    Require(estate->Orders().front().finished, "The tutorial order did not mature");
    Require(!ShipmentProgress(player, shipmentTree), "Maturing an order counted before payout");
    if (!std::getenv("LEGION_FORGE_COLLECTION_COUNTERFACTUAL"))
    {
        FillBackpack(player);
        ItemPosCountVec destinations;
        Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, TutorialDelivery, 1) == EQUIP_ERR_INV_FULL,
            "The Forge test backpack has space for the delivery");
        auto const orderId = estate->Orders().front().ShipmentID;
        auto save = CharacterDatabase.BeginTransaction();
        estate->SaveToDB(save);
        CharacterDatabase.CommitTransaction(save);
        auto sites = ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON, playerId);
        auto buildings = ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_BUILDINGS, playerId);
        Require(sites && buildings, "The fixture Forge could not be saved before collection");
        Collect(player, *chest);
        Collect(player, *chest);
        Require(!player.HasItemCount(TutorialDelivery) && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
            "A full backpack received the tutorial delivery or quest credit");
        Require(!ShipmentProgress(player, shipmentTree), "A full backpack counted an undelivered tutorial order");
        if (std::getenv("LEGION_FORGE_FULL_BACKPACK_COUNTERFACTUAL"))
        {
            Require(estate->Orders().empty(), "The previous Forge build did not reproduce a lost finished order");
            Require(!ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS, playerId),
                "The old Forge failure did not delete the persisted order");
            std::cout << "EXPECTED COUNTERFACTUAL a full backpack consumed finished order for quest " << route.Quest << '\n';
            return;
        }
        Require(estate->Orders().size() == 1 && estate->Orders().front().finished && estate->Orders().front().ShipmentID == orderId,
            "A full backpack lost or recreated the finished order");
        auto orders = ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS, playerId);
        Require(orders && orders->GetRowCount() == 1 && orders->Fetch()[0].GetUInt64() == orderId,
            "The failed collections removed or changed the saved order");
        auto restored = std::make_unique<ForgeGarrison>(player);
        Require(restored->LoadFromDB(sites, {}, buildings, {}, {}, {}, orders, {}),
            "Could not reload the native Forge and shipment rows");
        restored->Update(120000);
        Require(restored->Orders().size() == 1 && restored->Orders().front().finished &&
            restored->Orders().front().ShipmentID == orderId, "The restored order was not ready for retry");
        player.*Access(ResourceGarrisonTag{}) = restored.get();
        estate = std::move(restored);
        player.DestroyItemCount(FillerSword, 1, true);
    }
    Collect(player, *chest);
    if (std::getenv("LEGION_FORGE_COLLECTION_COUNTERFACTUAL"))
    {
        Require(estate->Orders().empty() && !player.HasItemCount(TutorialDelivery) && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
            "The old zero-count shipment loot did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the finished Forge order disappeared without its delivery item\n";
        return;
    }
    Require(estate->Orders().empty() && player.GetItemCount(TutorialDelivery) == 1 && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The native shipment chest did not complete the first quest");
    Require(!ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS, playerId),
        "The successful collection did not remove the persisted order");
    auto receipt = CharacterDatabase.PQuery("SELECT COALESCE(SUM(i.count), 0) FROM item_instance i "
        "JOIN character_inventory ci ON ci.item=i.guid AND ci.guid=i.owner_guid "
        "WHERE i.owner_guid=%u AND i.itemEntry=%u", playerId, TutorialDelivery);
    Require(receipt && receipt->Fetch()[0].GetUInt64() == 1,
        "The collection deleted the order without persisting one delivery in the player's inventory");
    Collect(player, *chest);
    Require(player.GetItemCount(TutorialDelivery) == 1, "The empty shipment chest reissued the tutorial delivery");
    Require(ShipmentProgress(player, shipmentTree) == (missingCredit ? 0 : 1) && !ShipmentProgress(player, otherShipmentTree),
        "The tutorial shipment did not count exactly once for the player's own container");
    Require(!hasClientCompletionBit(firstOrderBit) && !hasClientCompletionBit(secondOrderBit),
        "Collecting the tutorial order set a completion bit before quest turn-in");
    if (playSecondOrder)
        CheckSecondOrderUnavailable(player, *giver);
    player.DestroyItemCount(FillerSword, 1, true);
    Move(player, worker->GetPosition());
    player.PrepareQuestMenu(worker->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(route.Quest), "The finished tutorial is missing from the worker's quest menu");
    Reward(player, *worker, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(TruesteelIngot) == 5 && !player.HasItemCount(TutorialDelivery),
        "The worker did not exchange the tutorial delivery for five ingots");
    Reward(player, *worker, route.Quest);
    Require(player.GetItemCount(TruesteelIngot) == 5, "The first order issued its quest reward twice");
    Require(hasClientCompletionBit(firstOrderBit) && !hasClientCompletionBit(secondOrderBit),
        "Rewarding the tutorial wrote the wrong client completion bit");
    for (auto quest : {SecondOrder, HordeSecondOrder})
    {
        if (playSecondOrder && quest == SecondOrder)
            continue;
        Require(!worker->hasQuest(quest) && !giver->hasQuest(quest), "The Forge published an unexpected second order offer");
        if (sQuestDataStore->GetQuestTemplate(quest))
        {
            Accept(player, *worker, quest);
            Require(!player.IsActiveQuest(quest), "The worker accepted a second order without a starter");
        }
    }
    if (playSecondOrder)
    {
        Move(player, giver->GetPosition());
        player.PrepareQuestMenu(giver->GetGUID());
        Require(player.PlayerTalkClass->GetQuestMenu().HasItem(SecondOrder), "The historical second order was not offered");
        Move(player, worker->GetPosition());
        CheckSecondOrderUnavailable(player, *worker);
        Move(player, giver->GetPosition());
        Accept(player, *giver, SecondOrder);
        Require(player.GetQuestStatus(SecondOrder) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(SecondOrder, SecondOrderTree),
            "The second order reused collection credit earned before acceptance");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(SecondOrder);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(player.GetQuestStatus(SecondOrder) == QUEST_STATUS_NONE, "Abandoning the second order left an active attempt");
        Accept(player, *giver, SecondOrder);
        Require(player.GetQuestStatus(SecondOrder) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(SecondOrder, SecondOrderTree),
            "The second order did not start a fresh attempt after abandonment");
        std::cout << "PASS Auria required the first order reward before offering the second order with English text\n";
    }
    Order(player, *worker);
    Require(estate->Orders().size() == 1 && estate->Orders().front().ShipmentRecID == route.Normal &&
        estate->Orders().front().ShipmentDuration == 14400, "Rewarding the tutorial did not return the Forge to its standard shipment");
    estate->Update(120000);
    Collect(player, *chest);
    Require(estate->Orders().size() == 1 && player.GetItemCount(TruesteelIngot) == 5, "An unfinished order was collected");
    Require(ShipmentProgress(player, shipmentTree) == (missingCredit ? 0 : 1), "An unfinished order counted for achievement progress");
    // Let the server's normal update find a four-hour order whose end time has passed.
    estate->Orders().front().end = GameTime::GetGameTime();
    estate->Update(120000);
    FillBackpack(player);
    if (reconnect)
    {
        auto shipmentSave = CharacterDatabase.BeginTransaction();
        estate->SaveToDB(shipmentSave);
        CharacterDatabase.CommitTransaction(shipmentSave);
        auto shipment = ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS, playerId);
        Require(shipment && shipment->GetRowCount() == 1 && shipment->Fetch()[0].GetUInt64() == estate->Orders().front().ShipmentID,
            "The reconnect fixture did not persist the actual shipment before collection");
        bool const collected = !std::getenv("LEGION_FORGE_BETA_RECONNECT_WITHOUT_COLLECTION");
        if (collected)
            Collect(player, *chest, 0);
        Require(estate->Orders().empty() == collected && player.GetItemCount(TruesteelIngot) == (collected ? 6 : 5) &&
            player.GetQuestStatus(SecondOrder) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(SecondOrder, SecondOrderTree),
            "The prior session must end before delayed quest credit with the expected shipment payout");
        Require(bool(ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS, playerId)) != collected,
            "The persistent shipment did not match its actual collection state on logout");
        SaveForgeQuestRows(player);
        owner.reset();

        ForgePlayer returned(KeepSession(home, "Returning Forge owner"), home, playerId, worker->GetPosition());
        PrepareVisitor(returned, route.Race);
        returned.SetLevel(91);
        returned.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(returned.getLevel()));
        auto achievements = ReadForgeRows(CHAR_SEL_CHARACTER_ACHIEVEMENTS, playerId);
        auto criteria = ReadForgeRows(CHAR_SEL_CHARACTER_CRITERIAPROGRESS, playerId);
        returned.GetAchievementMgr()->LoadFromDB(std::move(achievements), std::move(criteria), {}, {});
        (returned.*Access(ForgeLoadQuestRows<0>{}))(ReadForgeQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUS));
        Require(returned.GetQuestStatus(SecondOrder) == QUEST_STATUS_INCOMPLETE,
            "The saved quest did not preserve the pre-credit status");
        (returned.*Access(ForgeLoadQuestRows<1>{}))(ReadForgeQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES));
        (returned.*Access(ForgeLoadQuestRows<2>{}))(ReadForgeQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUSREW));
        Require(returned.GetQuestObjectiveData(SecondOrder, SecondOrderTree) == int32(collected),
            "The Forge objective did not reload according to the actual shipment payout");
        Advance(returned, 1500);
        returned.PrepareQuestMenu(worker->GetGUID());
        Require(returned.PlayerTalkClass->GetQuestMenu().HasItem(SecondOrder) &&
            returned.CanRewardQuest(sQuestDataStore->GetQuestTemplate(SecondOrder), false) == collected,
            "The worker's reward offer did not match the actual shipment payout after reconnect");
        auto const money = returned.GetMoney();
        Reward(returned, *worker, SecondOrder);
        if (!collected)
        {
            Require(returned.GetQuestStatus(SecondOrder) == QUEST_STATUS_INCOMPLETE && returned.GetMoney() == money,
                "The reconnected worker awarded the quest without collecting the shipment");
            std::cout << "PASS 35172 did not award an uncollected shipment after reconnect\n";
            return;
        }
        Require(returned.GetQuestRewardStatus(SecondOrder) && returned.GetMoney() > money,
            "The reconnected worker did not award the second order");
        auto const rewardedMoney = returned.GetMoney();
        Reward(returned, *worker, SecondOrder);
        Require(returned.GetMoney() == rewardedMoney, "The reconnected quest paid twice");
        std::cout << "PASS 35172 restored a paid shipment and rewarded once after immediate reconnect\n";
        return;
    }
    Collect(player, *chest);
    Collect(player, *chest);
    Require(estate->Orders().empty() && player.GetItemCount(TruesteelIngot) == 6,
        "The finished ordinary order did not grant exactly one ingot");
    Require(ShipmentProgress(player, shipmentTree) == (missingCredit ? 0 : 2) &&
        ShipmentProgress(player, nextShipmentTree) == (missingCredit ? 0 : 2) && !ShipmentProgress(player, otherShipmentTree),
        "Ordinary collection did not advance both achievement ranks exactly once for the actual container");
    Require(!ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS, playerId),
        "The ordinary shipment remained in persistent storage after collection");
    auto criteriaRow = CharacterDatabase.PQuery("SELECT counter FROM character_achievement_progress WHERE guid=%u AND criteria=%u",
        playerId, nextShipmentTree);
    Require(missingCredit ? !criteriaRow : criteriaRow && criteriaRow->Fetch()[0].GetUInt64() == 2,
        "The durable collection did not save progress for the next achievement rank");
    for (Creature const* actor : {giver, worker})
    {
        Move(player, actor->GetPosition());
        player.PrepareQuestMenu(actor->GetGUID());
        auto const& menu = player.PlayerTalkClass->GetQuestMenu();
        Require(menu.HasItem(SecondOrder) == (playSecondOrder && actor == worker) && !menu.HasItem(HordeSecondOrder),
            "The second quest menu did not reflect the completed collect objective");
    }
    Require(hasClientCompletionBit(firstOrderBit) && !hasClientCompletionBit(secondOrderBit) &&
        player.GetQuestStatus(SecondOrder) == (playSecondOrder ? QUEST_STATUS_COMPLETE : QUEST_STATUS_NONE) &&
        player.GetQuestStatus(HordeSecondOrder) == QUEST_STATUS_NONE,
        "Only the accepted second order should advance before turn-in");
    auto* rewardedQuery = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_QUESTSTATUSREW);
    rewardedQuery->setUInt32(0, player.GetSession()->GetAccountId());
    rewardedQuery->setUInt64(1, playerId);
    auto questRewards = ReadForgeRows(rewardedQuery);
    Require(questRewards && questRewards->GetRowCount() == 1 && questRewards->Fetch()[0].GetUInt32() == route.Quest &&
        questRewards->Fetch()[1].GetUInt64() == playerId,
        "The first order's shared client completion bit did not match one persistent reward for the specific quest");
    if (playSecondOrder)
    {
        Require(player.GetQuestObjectiveData(SecondOrder, SecondOrderTree) == 1, "The ordinary shipment did not complete the native 38535 tree once");
        auto const money = player.GetMoney();
        Reward(player, *worker, SecondOrder);
        Require(player.GetQuestRewardStatus(SecondOrder) && hasClientCompletionBit(secondOrderBit) && player.GetMoney() > money,
            "The second order did not pay at the original turn-in NPC");
        auto const rewardedMoney = player.GetMoney();
        Reward(player, *worker, SecondOrder);
        Require(player.GetMoney() == rewardedMoney, "The second order paid twice");
        CheckSecondOrderUnavailable(player, *giver);
        std::cout << "PASS 35172 reached its native reward once with the recovered Alliance offer\n";
    }
    player.DestroyItemCount(FillerSword, player.GetItemCount(FillerSword), true);
    if (route.Race == RACE_HUMAN && std::getenv("LEGION_FORGE_ACHIEVEMENT_RANKS"))
        CheckShipmentAchievementRanks(player, *estate, *chest);
    std::cout << "PASS Forge " << route.Building << " map " << route.MapId << " plot " << route.PlotId
        << " persisted order reload, full-backpack retry, durable delivery, original NPC reward and subsequent stackable order for quest "
        << route.Quest << '\n';
    if (missingCredit)
        std::cout << "EXPECTED COUNTERFACTUAL the native chest paid without crediting its shipment criteria\n";
    if (route.Race == RACE_ORC)
    {
        if (allianceSecondOrder)
        {
            auto const* quest = sQuestDataStore->GetQuestTemplate(SecondOrder);
            Require(quest, "The Alliance second order is missing");
            player.SetRewardedQuest(35168);
            Require(!player.CanTakeQuest(quest, false), "Horde could take the second order with a saved Alliance tutorial reward");
            player.RemoveRewardedQuest(35168);
        }
        CheckSharedShipmentLoot(player, *estate);
    }
}

void CheckBlacksmithing()
{
    LoadForgeData();
    if (std::getenv("LEGION_FORGE_LEVEL_THREE"))
    {
        bool const skipTutorial = !std::getenv("LEGION_FORGE_LEVEL_THREE_TUTORIAL");
        for (ForgeRoute const& route : LevelThreeForgeRoutes)
            CheckForge(route, skipTutorial);
        return;
    }
    if (std::getenv("LEGION_FORGE_SKIPPED_TUTORIAL"))
    {
        CheckForge(AllianceUpgradedForge, true);
        CheckForge(HordeUpgradedForge, true);
        return;
    }
    if (std::getenv("LEGION_FORGE_ACTIVE_UPGRADE"))
    {
        CheckForge(AllianceUpgradedForge);
        CheckForge(HordeUpgradedForge);
        return;
    }
    CheckForge(AllianceForge);
    CheckForge(HordeForge);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBlacksmithing, false); }
