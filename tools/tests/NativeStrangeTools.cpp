#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 AlliancePlans = 39054, StrangeTools = 39276;
constexpr uint32 Roark = 94429, Yanas = 95002;
constexpr uint32 LunarfallRoark = 25394110, FrostwallRoark = 25394112, LunarfallYanas = 25394113;
Position const DryDock{2184.72f, 275.50f, 0.4875f};
Position const YanasPosition{2182.49f, 270.14f, 1.05436f};
Position const FrostwallDryDock{5410.85f, 5017.62f, 3.1248f};

void CheckStrangeTools()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(25394110,25394112,25394113)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(39054,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(39054,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(38259,38574,39054,39082,39236,39241,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(39054,39082,39236,39241,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(39054,39276)");
    for (char const* table : {"creature", "creature_queststarter", "creature_questender", "quest_template", "quest_template_addon", "conditions"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Strange Tools requires isolated world data");
    }

    // The isolated data snapshot predates the released foremen and Roark placements.
    auto const* dryDocks = std::getenv("LEGION_DRY_DOCK_UPDATE");
    Require(dryDocks, "The baseline needs the released dry dock data");
    ApplyMigration(dryDocks);
    auto const* update = std::getenv("LEGION_STRANGE_TOOLS_UPDATE");
    ApplyMigration(update);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38259,38574,39054,39082,39236,39241,39276)");
    LoadBarrensQuests(sql.c_str(), 7);
    auto const* quest = sQuestDataStore->GetQuestTemplate(StrangeTools);
    auto previous = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=39276");
    Require(quest && quest->GetObjectives().empty() && previous && previous->Fetch()[0].GetUInt32() == AlliancePlans,
        "The original simple handoff must require Alliance Shipbuilding");
    const_cast<Quest*>(quest)->prevQuests.push_back(AlliancePlans);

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
    sConditionMgr->LoadConditions();
    sObjectMgr->LoadCreatures();

    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{AllianceShipyardMap, DraenorMap}, {HordeShipyardMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);

    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map lunarfall(AllianceShipyardMap, 348, 0, DIFFICULTY_NONE);
    Map frostwall(HordeShipyardMap, 348, 0, DIFFICULTY_NONE);
    auto& worldMaps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!worldMaps.at(DraenorMap) && !worldMaps.at(AllianceShipyardMap) && !worldMaps.at(HordeShipyardMap), "The dock maps must be isolated");
    worldMaps.at(DraenorMap) = &mainland;
    worldMaps.at(AllianceShipyardMap) = &lunarfall;
    worldMaps.at(HordeShipyardMap) = &frostwall;
    struct Detach
    {
        std::vector<Map*>& Maps;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(AllianceShipyardMap) = Maps.at(HordeShipyardMap) = nullptr; }
    } detach{worldMaps};

    lunarfall.LoadGrid(DryDock.GetPositionX(), DryDock.GetPositionY());
    lunarfall.LoadGrid(YanasPosition.GetPositionX(), YanasPosition.GetPositionY());
    frostwall.LoadGrid(FrostwallDryDock.GetPositionX(), FrostwallDryDock.GetPositionY());
    auto* roark = lunarfall.GetCreature(ObjectGuid::Create<HighGuid::Creature>(AllianceShipyardMap, Roark, LunarfallRoark));
    auto* hordeRoark = frostwall.GetCreature(ObjectGuid::Create<HighGuid::Creature>(HordeShipyardMap, Roark, FrostwallRoark));
    auto* yanas = lunarfall.GetCreature(ObjectGuid::Create<HighGuid::Creature>(AllianceShipyardMap, Yanas, LunarfallYanas));
    Require(roark && hordeRoark, "The two released dry dock Roark placements must be loaded");
    if (!update)
    {
        Require(!roark->hasQuest(StrangeTools) && !yanas, "The original missing handoff did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL no Strange Tools offer or actual Yanas in Lunarfall\n";
        return;
    }
    Require(roark->hasQuest(StrangeTools) && yanas && yanas->hasInvolvedQuest(StrangeTools) &&
        yanas->GetAreaId() == AllianceShipyard.DockArea, "The native Lunarfall handoff did not load at its original actors");

    LootPlayer alliance(KeepSession(mainland, "Lunarfall shipbuilder"), mainland, 360569, TrailCamp);
    PrepareVisitor(alliance, RACE_HUMAN);
    alliance.SetLevel(100);
    GiveVerifiedShipyard(alliance, AllianceShipyard);
    alliance.GetSession()->SetServerControlledPlayer();
    PortToDock(alliance, lunarfall, DryDock);
    Require(!alliance.CanTakeQuest(quest, false), "The Alliance handoff opened before the blueprint was turned in");
    alliance.SetRewardedQuest(AlliancePlans);
    Require(alliance.CanTakeQuest(quest, false), "The legitimate blueprint reward did not unlock the original handoff");
    Accept(alliance, *roark, StrangeTools);
    Require(alliance.GetQuestStatus(StrangeTools) == QUEST_STATUS_COMPLETE && !alliance.GetQuestRewardStatus(StrangeTools),
        "The objective-free visit must be active until the actual receiver pays");
    TurnInCouncil(alliance, *roark, StrangeTools);
    Require(!alliance.GetQuestRewardStatus(StrangeTools), "The original offerer mistakenly accepted the handoff");
    MoveVisitor(lunarfall, alliance, YanasPosition);
    TurnInCouncil(alliance, *yanas, StrangeTools);
    TurnInCouncil(alliance, *yanas, StrangeTools);
    Require(alliance.GetQuestRewardStatus(StrangeTools) && !alliance.IsActiveQuest(StrangeTools) && !alliance.CanTakeQuest(quest, false),
        "Only the actual Yanas handoff should pay the quest once");

    LootPlayer horde(KeepSession(mainland, "Frostwall shipbuilder"), mainland, 360570, TrailCamp);
    PrepareVisitor(horde, RACE_ORC);
    horde.SetLevel(100);
    GiveVerifiedShipyard(horde, HordeShipyard);
    horde.GetSession()->SetServerControlledPlayer();
    horde.SetRewardedQuest(AlliancePlans);
    PortToDock(horde, frostwall, FrostwallDryDock);
    Accept(horde, *hordeRoark, StrangeTools);
    Require(!horde.CanTakeQuest(quest, false) && !horde.IsActiveQuest(StrangeTools), "Frostwall's shared Roark offered the Alliance visit");
    std::cout << "PASS Native Strange Tools handoff from Alliance Roark to Yanas, single reward and faction admission\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckStrangeTools, false); }
