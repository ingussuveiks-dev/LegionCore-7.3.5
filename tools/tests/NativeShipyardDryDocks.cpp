#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "SpellPackets.h"

namespace
{
constexpr uint32 Oil = 1101, TransportBlueprint = 127268, ReadTransportBlueprint = 186231, DryDockRoark = 94429;

struct DryDock
{
    Shipyard const& Yard;
    uint32 Intro, Plans, Foreman, ForemanSpawn, RoarkSpawn;
    Position ForemanPos, RoarkPos;
};

DryDock const Lunarfall{AllianceShipyard, 39082, 39054, 93822, 25394109, 25394110,
    {2184.72f, 379.35f, 5.9669f}, {2184.72f, 275.50f, 0.4875f}};
DryDock const Frostwall{HordeShipyard, 39236, 39241, 94789, 25394111, 25394112,
    {5327.27f, 4962.58f, 3.3592f}, {5410.85f, 5017.62f, 3.1248f}};

void LoadDryDocks()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid BETWEEN 25394109 AND 25394112");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38259,38574,39054,39082,39236,39241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(39054,39082,39236,39241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(38259,38574,39054,39082,39236,39241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(39054,39082,39236,39241)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(39054,39082,39236,39241)");
    for (char const* table : {"creature", "creature_queststarter", "creature_questender", "quest_template", "quest_template_addon", "conditions"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The dry dock test requires isolated world data");
    }
    auto const* update = std::getenv("LEGION_DRY_DOCK_UPDATE");
    ApplyMigration(update);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38259,38574,39054,39082,39236,39241)");
    LoadBarrensQuests(sql.c_str(), 6);
    auto links = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(39054,39082,39236,39241) AND PrevQuestID<>0");
    Require(links && links->GetRowCount() == (update ? 4 : 2), "The introductory quest prerequisites did not load");
    do
    {
        auto* row = links->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(row[0].GetUInt32()))->prevQuests.push_back(row[1].GetUInt32());
    } while (links->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360580);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25394200);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(25394150);
    if (update)
    {
        sAchievementMgr->LoadAchievementReferenceList();
        sAchievementMgr->LoadCriteriaList();
        sAchievementMgr->LoadAchievementCriteriaData();
        sAchievementMgr->LoadRewards();
        sAchievementMgr->LoadCompletedAchievements();
        sConditionMgr->LoadConditions();
        sObjectMgr->LoadCreatures();
    }
    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{AllianceShipyardMap, DraenorMap}, {HordeShipyardMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

void CheckDryDock(DryDock const& route, DryDock const& other, bool horde)
{
    auto const* introduction = sQuestDataStore->GetQuestTemplate(route.Intro);
    auto const* blueprint = sQuestDataStore->GetQuestTemplate(route.Plans);
    Require(introduction && blueprint, "The original dock quests are missing");
    if (!std::getenv("LEGION_DRY_DOCK_UPDATE"))
    {
        auto offered = WorldDatabase.PQuery("SELECT COUNT(*) FROM creature_queststarter WHERE id=%u AND quest=%u", route.Foreman, route.Intro);
        auto placed = WorldDatabase.PQuery("SELECT COUNT(*) FROM creature WHERE guid IN(%u,%u)", route.ForemanSpawn, route.RoarkSpawn);
        Require(offered && !offered->Fetch()[0].GetUInt64() && placed && !placed->Fetch()[0].GetUInt64(),
            "The missing dry dock introduction did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL missing dry dock introduction " << route.Intro << '\n';
        return;
    }

    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map dock(route.Yard.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(dock.GetId()), "The dry dock trial requires its own maps");
    maps.at(DraenorMap) = &mainland;
    maps.at(dock.GetId()) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 DockMap;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(DockMap) = nullptr; }
    } detach{maps, dock.GetId()};
    dock.LoadGrid(route.ForemanPos.GetPositionX(), route.ForemanPos.GetPositionY());
    dock.LoadGrid(route.RoarkPos.GetPositionX(), route.RoarkPos.GetPositionY());
    auto* foreman = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), route.Foreman, route.ForemanSpawn));
    auto* roark = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), DryDockRoark, route.RoarkSpawn));
    Require(foreman && roark && foreman->hasQuest(route.Intro) && roark->hasInvolvedQuest(route.Intro) && roark->hasQuest(route.Plans),
        "The native actor path from the foreman through Roark and the blueprint is missing");
    Require(foreman->GetAreaId() == route.Yard.DockArea && roark->GetAreaId() == route.Yard.DockArea, "The original dry dock actors did not spawn in the measured area");

    uint32 const character = 360565 + uint32(horde);
    LootPlayer traveler(KeepSession(mainland, "Shipyard dry dock visitor"), mainland, character, TrailCamp);
    PrepareVisitor(traveler, horde ? RACE_ORC : RACE_HUMAN);
    traveler.SetLevel(100);
    traveler.GetAchievementMgr()->CheckAllAchievementCriteria(&traveler);
    Require(traveler.GetAchievementMgr()->CanUpdate(), "The native trial must enable the character's achievement criteria as login does");
    Require(!traveler.CanTakeQuest(introduction, false), "The introduction opened before the paid construction");
    GiveVerifiedShipyard(traveler, route.Yard);
    traveler.GetSession()->SetServerControlledPlayer();
    PortToDock(traveler, dock, route.ForemanPos);
    std::cout << "POINT arrived at foreman " << route.Intro << std::endl;
    Require(!traveler.CanTakeQuest(blueprint, false), "Roark's blueprint opened before the foreman's delivery");
    traveler.SetRewardedQuest(other.Intro);
    Require(!traveler.CanTakeQuest(sQuestDataStore->GetQuestTemplate(other.Plans), false), "The other faction's blueprint opened from the shared Roark");
    Accept(traveler, *foreman, route.Intro);
    Require(traveler.GetQuestStatus(route.Intro) == QUEST_STATUS_COMPLETE && traveler.GetCurrency(Oil) == 0,
        "The foreman did not start the objective-free visit or paid the oil before Roark");
    TurnInCouncil(traveler, *foreman, route.Intro);
    Require(!traveler.GetQuestRewardStatus(route.Intro) && traveler.GetCurrency(Oil) == 0, "The offerer consumed the dry dock hand-in");
    MoveVisitor(dock, traveler, route.RoarkPos);
    TurnInCouncil(traveler, *roark, route.Intro);
    TurnInCouncil(traveler, *roark, route.Intro);
    Require(traveler.GetQuestRewardStatus(route.Intro) && traveler.GetCurrency(Oil) == 300, "Roark did not award the native 300 Oil exactly once");
    std::cout << "POINT awarded 300 Oil " << route.Intro << std::endl;
    Accept(traveler, *roark, route.Plans);
    Require(traveler.GetQuestStatus(route.Plans) == QUEST_STATUS_INCOMPLETE && traveler.GetItemCount(TransportBlueprint) == 1,
        "The matching native Shipbuilding offer did not supply the actual blueprint item");
    auto* item = traveler.GetItemByEntry(TransportBlueprint);
    Require(item && item->IsInWorld() && traveler.CanUseItem(item) == EQUIP_ERR_OK && traveler.GetUnitBeingMoved() == &traveler,
        "The native transport blueprint must be usable by the controlling owner");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = ReadTransportBlueprint;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(dock.GetId(), ReadTransportBlueprint, traveler.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = traveler.GetGUID();
    traveler.GetSession()->HandleUseItemOpcode(use);
    for (uint32 elapsed = 0; elapsed < 4000 && traveler.GetQuestStatus(route.Plans) != QUEST_STATUS_COMPLETE; elapsed += 100)
        traveler.Update(100);
    std::cout << "POINT blueprint " << route.Plans << " status " << traveler.GetQuestStatus(route.Plans)
        << " objective " << traveler.GetQuestObjectiveData(route.Plans, blueprint->GetObjectives().front().ObjectID)
        << " item " << traveler.GetItemCount(TransportBlueprint) << '\n';
    Require(traveler.GetQuestStatus(route.Plans) == QUEST_STATUS_COMPLETE && !traveler.GetItemCount(TransportBlueprint),
        "The original item use did not record the ship blueprint criteria and consume the document");
    TurnInCouncil(traveler, *roark, route.Plans);
    Require(traveler.GetQuestRewardStatus(route.Plans) && !traveler.IsActiveQuest(route.Plans), "Roark did not accept the learned blueprint");
    std::cout << "PASS Native dry dock introduction, 300 Oil, blueprint item use and Roark reward " << route.Intro << '\n';
}

void CheckDryDocks()
{
    LoadDryDocks();
    CheckDryDock(Lunarfall, Frostwall, false);
    CheckDryDock(Frostwall, Lunarfall, true);
}
}

int main(int argc, char** argv)
{
    auto* trace = AddVectoredExceptionHandler(1, [](EXCEPTION_POINTERS* error) -> LONG
    {
        auto const* record = error->ExceptionRecord;
        if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
            std::cerr << "Dry dock probe fault RVA " << std::hex
                << (reinterpret_cast<uintptr_t>(record->ExceptionAddress) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)))
                << " address " << record->ExceptionInformation[1] << std::dec << '\n';
        return EXCEPTION_CONTINUE_SEARCH;
    });
    int const status = RunBarrensNativeProbe(argc, argv, CheckDryDocks, false);
    if (trace)
        RemoveVectoredExceptionHandler(trace);
    return status;
}
