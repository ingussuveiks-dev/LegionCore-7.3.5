#define NOTHING_REMAINS_NATIVE_SUPPORT_ONLY
#include "NativeShipwrightNothingRemains.cpp"
#undef NOTHING_REMAINS_NATIVE_SUPPORT_ONLY
#include "MiscPackets.h"

namespace
{
constexpr uint32 ShipyardResources = 824, ShipyardCost = 150;
constexpr uint32 ShipyardPlot = 98, ShipyardBuilding = 205;
constexpr uint32 GoldReserve = 17, ResourceReserve = 11;

struct Construction
{
    Council const& Faction;
    DraenorShipwright::Shipyard const& Dock;
    uint32 ExteriorPhase, Introduction, Foreman, ForemanSpawn;
    float ApproachX, ApproachY, ApproachZ;
};

constexpr Construction AllianceConstruction{AllianceCouncil, DraenorShipwright::AllianceShipyard, 4330, 39082, 93822, 25394109, 2136.0f, 404.0f, 16.35f};
constexpr Construction HordeConstruction{HordeCouncil, DraenorShipwright::HordeShipyard, 3400, 39236, 94789, 25394111, 5514.0f, 5028.0f, 12.92f};

PreparedQueryResult ReadGarrisonRow(CharacterDatabaseStatements statementId, uint32 character)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(statementId);
    statement->setUInt64(0, character);
    PreparedQueryResult result;
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback(
        [&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading the isolated garrison row");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return result;
}

void LoadConstruction()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(11039635,11317734) OR guid BETWEEN 25394109 AND 25394112");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38259,38574,39054,39082,39236,39241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38259,38574)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE (zoneId=6719 AND entry=10) OR (zoneId=6720 AND entry=50)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 "
        "AND ((SourceGroup=6719 AND SourceEntry=10) OR (SourceGroup=6720 AND SourceEntry=50))) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(39054,39082,39236,39241))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(37889,38258,38259,38435,38573,38574,39054,39082,39236,39241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(38259,38574,39054,39082,39236,39241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID IN(185915,186007)");
    for (char const* table : {"creature", "creature_queststarter", "creature_questender", "phase_definitions", "conditions", "quest_template", "quest_template_addon", "spell_target_position"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The construction probe requires isolated data");
    }
    ApplyMigration(std::getenv("LEGION_SHIPYARD_CONSTRUCTION_UPDATE"));
    auto const* introUpdate = std::getenv("LEGION_DRY_DOCK_UPDATE");
    ApplyMigration(introUpdate);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (!std::getenv("LEGION_SHIPYARD_CONSTRUCTION_BASELINE"))
        sSpellMgr->LoadSpellTargetPositions();
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37889,38258,38259,38435,38573,38574,39054,39082,39236,39241)");
    LoadBarrensQuests(sql.c_str(), 10);
    auto predecessors = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(38259,38574,39082,39236) AND PrevQuestID<>0");
    Require(predecessors && predecessors->GetRowCount() == (introUpdate ? 4 : 2), "The construction and dry dock prerequisites are missing");
    do
    {
        auto* fields = predecessors->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->prevQuests.push_back(fields[1].GetUInt32());
    } while (predecessors->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360550);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25394200);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(25394150);
    sObjectMgr->LoadCreatures();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}, {DraenorShipwright::AllianceShipyardMap, {}}, {DraenorShipwright::HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{DraenorShipwright::AllianceShipyardMap, Draenor}, {DraenorShipwright::HordeShipyardMap, Draenor}};
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableLineOfSightCalc(true);
    vmap.setEnableHeightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

void AcknowledgeDockTransfer(LootPlayer& traveler, Map& destination)
{
    Require(traveler.IsBeingTeleportedFar() && traveler.GetTeleportDest().GetMapId() == destination.GetId(), "The dock transfer was not sent");
    WorldPackets::Movement::SuspendTokenResponse suspend{WorldPacket(CMSG_SUSPEND_TOKEN_RESPONSE)};
    traveler.GetSession()->HandleSuspendTokenResponse(suspend);
    WorldPackets::Movement::WorldPortResponse load{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    traveler.GetSession()->HandleWorldPortResponse(load);
    Require(traveler.IsInWorld() && traveler.GetMap() == &destination, "The dock transfer did not arrive");
}

void CheckConstruction(Construction const& route)
{
    bool const horde = route.Faction.Map == HordeCouncil.Map;
    bool const baseline = std::getenv("LEGION_SHIPYARD_CONSTRUCTION_BASELINE") != nullptr;
    uint32 const character = 360531 + uint32(horde);
    auto const& dock = route.Dock;
    auto const* placement = sObjectMgr->GetCreatureData(dock.Surveyor);
    Require(placement && placement->id == RoarkEntry && placement->areaId == dock.ShoreArea, "The faction's original coastal Roark is missing");
    Map world(Draenor, 348, 0, DIFFICULTY_NONE);
    Map builtDock(dock.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(Draenor) && !maps.at(dock.DockMap), "The construction test needs isolated maps");
    maps.at(Draenor) = &world;
    maps.at(dock.DockMap) = &builtDock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 DockMap;
        ~Detach() { Maps.at(Draenor) = Maps.at(DockMap) = nullptr; }
    } detach{maps, dock.DockMap};
    Position const site{placement->posX, placement->posY, placement->posZ, placement->orientation};
    LootPlayer traveler(KeepSession(world, "Shipyard construction owner"), world, character, site);
    PrepareVisitor(traveler, horde ? RACE_ORC : RACE_HUMAN);
    traveler.SetLevel(100);
    traveler.GetSession()->SetMap(&world);
    auto const* quest = sQuestDataStore->GetQuestTemplate(dock.Quest);
    traveler.SetRewardedQuest(dock.Report);
    Require(quest && (baseline || !traveler.CanTakeQuest(quest, false)), "Construction opened without an owned garrison");
    OwnSite(traveler, route.Faction.Map);
    auto siteSave = CharacterDatabase.BeginTransaction();
    traveler.GetGarrison()->SaveToDB(siteSave);
    auto siteCommit = CharacterDatabase.AsyncCommitTransaction(siteSave);
    Require(siteCommit.m_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready && siteCommit.m_future.get(),
        "The existing garrison site could not be saved in the isolated database");
    Require(quest && traveler.CanTakeQuest(quest, false), "The matching construction quest did not open after the real report");
    Require(baseline || !sMapMgr->CanPlayerEnter(dock.DockMap, &traveler, false), "The unfinished shipyard admitted its future owner");
    traveler.AddQuestAndCheckCompletion(quest, &traveler);
    traveler.GetZoneAndAreaId(traveler.m_zoneId, traveler.m_areaId);
    traveler.GetPhaseMgr().Recalculate();
    traveler.GetPhaseMgr().Update();
    auto* roark = world.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, RoarkEntry, dock.Surveyor));
    Require(roark && roark->hasInvolvedQuest(dock.Quest) && traveler.GetPhases().count(route.ExteriorPhase),
        "The original coastal receiver did not appear in the shipyard quest phase");

    traveler.SetMoney(ShipyardCost * GOLD);
    Require(traveler.GetCurrency(ShipyardResources) == 0, "The isolated character must start without shipyard resources");
    TurnInCouncil(traveler, *roark, dock.Quest);
    Require(!traveler.GetQuestRewardStatus(dock.Quest) && traveler.GetMoney() == ShipyardCost * GOLD,
        "Roark accepted or charged a player without the required resources");
    traveler.ModifyCurrency(ShipyardResources, ShipyardCost * sDB2Manager.GetCurrencyPrecision(ShipyardResources));
    Require(traveler.GetCurrency(ShipyardResources) == ShipyardCost, "The fixture failed to add the exact resource cost");
    if (!baseline)
    {
        traveler.SetMoney((ShipyardCost - 1) * GOLD);
        TurnInCouncil(traveler, *roark, dock.Quest);
        Require(!traveler.GetQuestRewardStatus(dock.Quest) && traveler.GetCurrency(ShipyardResources) == ShipyardCost &&
            traveler.GetMoney() == (ShipyardCost - 1) * GOLD, "The surveyor charged an owner without enough gold");
        traveler.SetMoney(ShipyardCost * GOLD);
        traveler.RewardQuest(quest, 0, &traveler);
        Require(!traveler.GetQuestRewardStatus(dock.Quest) && traveler.GetCurrency(ShipyardResources) == ShipyardCost && traveler.GetMoney() == ShipyardCost * GOLD,
            "A direct reward without the coastal surveyor charged for construction");
    }
    traveler.SetMoney((ShipyardCost + GoldReserve) * GOLD);
    traveler.ModifyCurrency(ShipyardResources, ResourceReserve * sDB2Manager.GetCurrencyPrecision(ShipyardResources));
    TurnInCouncil(traveler, *roark, dock.Quest);
    auto* built = traveler.GetGarrison()->GetPlot(ShipyardPlot);
    std::cout << "POINT construction " << dock.Quest << " reward " << traveler.GetQuestRewardStatus(dock.Quest)
        << " building " << (built && built->BuildingInfo.PacketInfo ? built->BuildingInfo.PacketInfo->GarrBuildingID : 0)
        << " resources " << traveler.GetCurrency(ShipyardResources) << " money " << traveler.GetMoney() << '\n';
    Require(traveler.GetQuestRewardStatus(dock.Quest) && traveler.GetMoney() == GoldReserve * GOLD &&
        traveler.GetCurrency(ShipyardResources) == ResourceReserve,
        "Roark did not process the genuine construction turn-in at the original cost");
    if (baseline)
    {
        Require(!built || !built->BuildingInfo.PacketInfo, "Stock construction unexpectedly created the shipyard");
        std::cout << "EXPECTED COUNTERFACTUAL charged for quest " << dock.Quest << " without building the shipyard\n";
        return;
    }
    Require(built && built->BuildingInfo.PacketInfo && built->BuildingInfo.PacketInfo->Active &&
        built->BuildingInfo.PacketInfo->GarrBuildingID == ShipyardBuilding, "The genuine turn-in did not activate the shipyard");
    TurnInCouncil(traveler, *roark, dock.Quest);
    Require(traveler.GetMoney() == GoldReserve * GOLD && traveler.GetCurrency(ShipyardResources) == ResourceReserve,
        "A duplicate turn-in charged the remaining gold or resources");
    auto buildings = ReadGarrisonRow(CHAR_SEL_CHARACTER_GARRISON_BUILDINGS, character);
    Require(buildings && buildings->GetRowCount() == 1 && buildings->Fetch()[0].GetUInt32() == ShipyardPlot &&
        buildings->Fetch()[1].GetUInt32() == ShipyardBuilding && buildings->Fetch()[3].GetBool(), "The paid plot was not stored exactly once");
    Garrison restored(&traveler);
    Require(restored.LoadFromDB(ReadGarrisonRow(CHAR_SEL_CHARACTER_GARRISON, character), {}, buildings, {}, {}, {}, {}, {}) && restored.HasActiveShipyard(),
        "The native garrison loader did not restore the exterior plot");
    Require(traveler.isWatchingMovie() && traveler.HasPendingTeleport() && traveler.GetMap() == &world && traveler.GetTeleportDest().GetMapId() == dock.DockMap,
        "The original construction spell did not send its movie and defer the correct port");
    auto const wrongFactionMap = horde ? DraenorShipwright::AllianceShipyardMap : DraenorShipwright::HordeShipyardMap;
    Require(!sMapMgr->CanPlayerEnter(wrongFactionMap, &traveler, false), "Construction authorized the opposing docks");
    // The true reward used normal character persistence. The fixture has no socket session table.
    traveler.GetSession()->SetServerControlledPlayer();
    WorldPackets::Misc::CompleteMovie movie{WorldPacket(CMSG_COMPLETE_MOVIE)};
    traveler.GetSession()->HandleCompleteMovie(movie);
    std::cout << "POINT movie acknowledged " << dock.Quest << std::endl;
    traveler.Update(200);
    std::cout << "POINT deferred port processed " << dock.Quest << std::endl;
    AcknowledgeDockTransfer(traveler, builtDock);
    Require(traveler.GetAreaId() == dock.DockArea && std::abs(builtDock.GetHeight(dock.DockX, dock.DockY, dock.DockZ) - dock.DockZ) < 0.3f,
        "The movie return did not land on the extracted faction dock");
    Require(!built->CreateGameObject(&builtDock, traveler.GetGarrison()->GetFaction(), traveler.GetGarrison()),
        "The outside dock tried to spawn a placeholder town building");

    Position const outside = horde ? Position{5553.77f, 4607.81f, 145.f} : Position{1947.71f, 328.47f, 95.f};
    MoveVisitor(builtDock, traveler, outside);
    traveler.UpdateDraenorGarrisonMap(builtDock.GetAreaId(outside.GetPositionX(), outside.GetPositionY(), outside.GetPositionZ()));
    AcknowledgeDockTransfer(traveler, world);

    MoveVisitor(world, traveler, Position{route.ApproachX, route.ApproachY, route.ApproachZ});
    traveler.UpdateDraenorGarrisonMap(dock.ShoreArea);
    AcknowledgeDockTransfer(traveler, builtDock);
    Require(traveler.GetAreaId() == dock.DockArea, "A paid owner could not re-enter across the original coastal terrain");
    if (std::getenv("LEGION_DRY_DOCK_UPDATE"))
    {
        auto const* foremanSpawn = sObjectMgr->GetCreatureData(route.ForemanSpawn);
        Require(foremanSpawn && foremanSpawn->id == route.Foreman && foremanSpawn->areaId == dock.DockArea,
            "The built shipyard did not load the faction foreman's placement");
        MoveVisitor(builtDock, traveler, Position{foremanSpawn->posX, foremanSpawn->posY, foremanSpawn->posZ, foremanSpawn->orientation});
        auto* foreman = builtDock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.DockMap, route.Foreman, route.ForemanSpawn));
        Require(foreman && foreman->hasQuest(route.Introduction), "The faction foreman did not offer the dry dock introduction");
        Accept(traveler, *foreman, route.Introduction);
        Require(traveler.GetQuestStatus(route.Introduction) == QUEST_STATUS_COMPLETE && !traveler.GetQuestRewardStatus(route.Introduction),
            "After the paid construction and arrival, the original owner could not accept Let's Get To Work");
        std::cout << "PASS Paid owner accepted Let's Get To Work at the built shipyard " << route.Introduction << '\n';
    }
    std::cout << "PASS Native paid construction, movie, worldport and dock re-entry " << dock.Quest << '\n';
}

void CheckOldPaidConstruction(Construction const& route)
{
    bool const horde = route.Faction.Map == HordeCouncil.Map;
    auto const& dock = route.Dock;
    uint32 const character = 360533 + uint32(horde);
    Map world(Draenor, 348, 0, DIFFICULTY_NONE);
    Position const site{route.ApproachX, route.ApproachY, route.ApproachZ};
    LootPlayer traveler(KeepSession(world, "Existing paid shipyard owner"), world, character, site);
    PrepareVisitor(traveler, horde ? RACE_ORC : RACE_HUMAN);
    OwnSite(traveler, horde ? 1330 : 1331);
    traveler.SetLevel(100);
    traveler.SetMoney(35 * GOLD);
    traveler.ModifyCurrency(ShipyardResources, 25 * sDB2Manager.GetCurrencyPrecision(ShipyardResources));
    traveler.SetRewardedQuest((horde ? AllianceConstruction : HordeConstruction).Dock.Quest);
    traveler.GetGarrison()->RestoreShipyard();
    Require(!traveler.GetGarrison()->HasActiveShipyard(), "An opposing faction's reward restored the shipyard");
    traveler.SetRewardedQuest(dock.Quest);
    traveler.GetGarrison()->RestoreShipyard();
    Require(!traveler.GetGarrison()->HasActiveShipyard(), "A tier-two site restored the shipyard");
    OwnSite(traveler, route.Faction.Map);
    traveler.GetGarrison()->RestoreShipyard();
    traveler.GetGarrison()->RestoreShipyard();
    auto buildings = ReadGarrisonRow(CHAR_SEL_CHARACTER_GARRISON_BUILDINGS, character);
    Require(buildings && buildings->GetRowCount() == 1 && traveler.GetGarrison()->HasActiveShipyard() &&
        traveler.GetMoney() == 35 * GOLD && traveler.GetCurrency(ShipyardResources) == 25 && !traveler.HasPendingTeleport(),
        "Recovery did not persist exactly one already-paid shipyard without repayment or an automatic port");
    std::cout << "PASS Existing paid shipyard restored without a second charge " << dock.Quest << '\n';
}

void CheckConstructionRoutes()
{
    LoadConstruction();
    CheckConstruction(AllianceConstruction);
    CheckConstruction(HordeConstruction);
    if (!std::getenv("LEGION_SHIPYARD_CONSTRUCTION_BASELINE"))
    {
        CheckOldPaidConstruction(AllianceConstruction);
        CheckOldPaidConstruction(HordeConstruction);
    }
}
}

int main(int argc, char** argv)
{
    auto* trace = AddVectoredExceptionHandler(1, [](EXCEPTION_POINTERS* error) -> LONG
    {
        auto const* record = error->ExceptionRecord;
        if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
            std::cerr << "Shipyard probe fault RVA " << std::hex
                << (reinterpret_cast<uintptr_t>(record->ExceptionAddress) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)))
                << " address " << record->ExceptionInformation[1] << std::dec << '\n';
        return EXCEPTION_CONTINUE_SEARCH;
    });
    int const status = RunBarrensNativeProbe(argc, argv, CheckConstructionRoutes, false);
    if (trace)
        RemoveVectoredExceptionHandler(trace);
    return status;
}
