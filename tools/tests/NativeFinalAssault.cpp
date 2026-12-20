#define NOTHING_REMAINS_NATIVE_SUPPORT_ONLY
#include "NativeShipwrightNothingRemains.cpp"
#undef NOTHING_REMAINS_NATIVE_SUPPORT_ONLY

#include "BladefuryInfiltration.h"

namespace
{
using namespace DraenorShipwright;
Position const TrailCamp{4162.f, 1814.f, 121.90f};
constexpr uint32 LibraryCard = 39000;

void LoadFinalAssault(bool includeLibraryCard = false)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(25394103,25394107,25394108)");
    WorldDatabase.DirectExecute(includeLibraryCard ?
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37841,38259,38574,39000)" :
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37841,38259,38574)");
    WorldDatabase.DirectExecute(includeLibraryCard ?
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37841,39000)" :
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=37841");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(37837,37841,38259,38574,39000)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(37837,37841,38259,38574,39000)");
    for (char const* table : {"creature", "creature_queststarter", "creature_questender", "quest_template", "quest_objectives"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Final Assault probe requires private world shadows");
    }
    // The test snapshot predates the restored Bladefury camp actor. Use the released placement.
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 25394103,90233,1116,6662,7391,1,1,'',4164,1814,121.87,3.083,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=25394103)");
    ApplyMigration(std::getenv("LEGION_FINAL_ASSAULT_UPDATE"));
    if (includeLibraryCard)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(37841,39000)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=39000");
        for (auto const* table : {"quest_template_addon", "conditions"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Library Card probe requires private world shadows");
        }
        ApplyMigration(std::getenv("LEGION_HFC_LIBRARY_CARD_UPDATE"));
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos,
        includeLibraryCard ? " WHERE ID IN(37837,37841,38259,38574,39000)" : " WHERE ID IN(37837,37841,38259,38574)");
    LoadBarrensQuests(sql.c_str(), includeLibraryCard ? 5 : 4);
    auto prerequisites = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=37841");
    Require(prerequisites && prerequisites->Fetch()[0].GetUInt32() == InsideJob, "The original infiltration prerequisite is missing");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(FinalAssault))->prevQuests.push_back(InsideJob);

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
    if (includeLibraryCard)
    {
        auto prerequisite = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=39000");
        Require(bool(prerequisite), "The Library Card quest requires the original prerequisite row");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(LibraryCard))->prevQuests.push_back(prerequisite->Fetch()[0].GetUInt32());
        if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
            sConditionMgr->LoadConditions();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360560);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25394200);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(25394150);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{AllianceShipyardMap, DraenorMap}, {HordeShipyardMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

void PortToDock(LootPlayer& traveler, Map& destination, Position const& approach)
{
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(maps.at(destination.GetId()) == &destination, "The isolated dock must own its map slot");
    Require(traveler.TeleportTo(destination.GetId(), approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), approach.GetOrientation()),
        "The paid shipyard owner could not request the map transfer");
    WorldPackets::Movement::SuspendTokenResponse suspend{WorldPacket(CMSG_SUSPEND_TOKEN_RESPONSE)};
    traveler.GetSession()->HandleSuspendTokenResponse(suspend);
    WorldPackets::Movement::WorldPortResponse load{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    traveler.GetSession()->HandleWorldPortResponse(load);
    Require(traveler.IsInWorld() && traveler.GetMap() == &destination, "The native map transfer did not arrive at the shipyard");
}

void GiveVerifiedShipyard(LootPlayer& traveler, Shipyard const& shipyard)
{
    OwnSite(traveler, shipyard.HomeMap);
    auto tx = CharacterDatabase.BeginTransaction();
    Require(traveler.GetGarrison()->BuildShipyard(tx), "The prior paid construction could not be represented in the native garrison");
    traveler.SetRewardedQuest(shipyard.Quest);
    Require(OwnsShipyard(traveler, shipyard), "The real build and previous quest receipt must both be present");
}

using DockCheck = void (*)(LootPlayer&, Creature&, bool);

void CheckFaction(Shipyard const& shipyard, bool horde, DockCheck check = nullptr)
{
    uint32 const character = 360540 + 4 * uint32(horde);
    Position const origin = horde ? Position{5286.50f,5005.39f,5.0227f} : Position{2204.82f,419.55f,5.9669f};
    Map camp(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map dock(shipyard.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(shipyard.DockMap), "The native trial needs isolated map slots");
    maps.at(DraenorMap) = &camp;
    maps.at(shipyard.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 DockMap;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(DockMap) = nullptr; }
    } detach{maps, shipyard.DockMap};

    camp.LoadGrid(TrailCamp.GetPositionX(), TrailCamp.GetPositionY());
    auto* scout = camp.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DraenorMap, BladefuryInfiltration::Khadgar, BladefuryInfiltration::KhadgarSpawn));
    Require(scout != nullptr, "The original Bladefury Khadgar must be present");
    dock.LoadGrid(origin.GetPositionX(), origin.GetPositionY());
    auto* receiver = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(shipyard.DockMap, DockKhadgar, horde ? FrostwallKhadgarSpawn : LunarfallKhadgarSpawn));
    LootPlayer traveler(KeepSession(camp, "Final Assault participant"), camp, character, TrailCamp);
    PrepareVisitor(traveler, horde ? RACE_ORC : RACE_HUMAN);
    traveler.SetLevel(100);
    traveler.GetSession()->SetServerControlledPlayer();
    Accept(traveler, *scout, FinalAssault);
    Require(!traveler.IsActiveQuest(FinalAssault), "Infiltration must be rewarded before The Final Assault starts");
    traveler.SetRewardedQuest(InsideJob);

    if (!std::getenv("LEGION_FINAL_ASSAULT_UPDATE"))
    {
        Accept(traveler, *scout, FinalAssault);
        Require(!traveler.IsActiveQuest(FinalAssault) && !scout->hasQuest(FinalAssault) && !receiver,
            "The stock missing offer and dock Khadgar did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL missing camp offer and dock Khadgar for " << shipyard.DockMap << '\n';
        return;
    }

    Require(receiver && receiver->hasInvolvedQuest(FinalAssault) && scout->hasQuest(FinalAssault), "Both original stages of the quest must be available");
    Require(std::abs(dock.GetHeight(origin.GetPositionX(), origin.GetPositionY(), origin.GetPositionZ()) - origin.GetPositionZ()) < 0.3f &&
        receiver->GetAreaId() == shipyard.DockArea, "The genuine receiver must stand on the measured deck");
    Accept(traveler, *scout, FinalAssault);
    Require(traveler.GetQuestStatus(FinalAssault) == QUEST_STATUS_INCOMPLETE && !traveler.GetQuestObjectiveData(FinalAssault, ShipyardCredit),
        "An unfinished shipyard completed the quest on acceptance");
    traveler.KilledMonsterCredit(ShipyardCredit);
    Require(traveler.GetQuestStatus(FinalAssault) == QUEST_STATUS_INCOMPLETE && !traveler.GetQuestObjectiveData(FinalAssault, ShipyardCredit) &&
        !traveler.CanRewardQuest(sQuestDataStore->GetQuestTemplate(FinalAssault), false),
        "A bare credit completed the quest before genuine construction");

    if (horde)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(FinalAssault);
        traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(!traveler.IsActiveQuest(FinalAssault), "The prior attempt must be abandoned before the paid reacceptance");
    }
    GiveVerifiedShipyard(traveler, shipyard);
    if (horde)
        Accept(traveler, *scout, FinalAssault);
    else
        traveler.KilledMonsterCredit(ShipyardCredit, ObjectGuid::Empty, shipyard.ConstructionSpell);
    Require(traveler.GetQuestStatus(FinalAssault) == QUEST_STATUS_COMPLETE && traveler.GetQuestObjectiveData(FinalAssault, ShipyardCredit) == 1,
        "The native dispatch or paid reacceptance did not record the one original objective");
    auto const* quest = sQuestDataStore->GetQuestTemplate(FinalAssault);
    traveler.RewardQuest(quest, 0, scout);
    Require(!traveler.GetQuestRewardStatus(FinalAssault), "The Bladefury scout awarded a dock-only turn-in");
    PortToDock(traveler, dock, Position{origin.GetPositionX() - 2.f,origin.GetPositionY(),origin.GetPositionZ()});
    traveler.SetQuestObjectiveData(quest, &quest->GetObjectives().front(), 0);
    traveler.PrepareQuestMenu(receiver->GetGUID());
    Require(traveler.GetQuestStatus(FinalAssault) == QUEST_STATUS_COMPLETE && traveler.GetQuestObjectiveData(FinalAssault, ShipyardCredit) == 1,
        "The real dock receiver did not recover a paid old character's missing objective");
    if (check)
        check(traveler, *receiver, false);
    TurnInCouncil(traveler, *receiver, FinalAssault);
    TurnInCouncil(traveler, *receiver, FinalAssault);
    Require(traveler.GetQuestRewardStatus(FinalAssault) && !traveler.IsActiveQuest(FinalAssault), "The verified dock turn-in did not finish normally");
    if (check)
        check(traveler, *receiver, true);
    std::cout << "PASS Native Final Assault camp offer, actual shipyard, recovery and faction dock reward " << shipyard.DockMap << '\n';
}

void CheckFinalAssault()
{
    LoadFinalAssault();
    CheckFaction(AllianceShipyard, false);
    CheckFaction(HordeShipyard, true);
}
}

#ifndef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFinalAssault, false); }
#endif
