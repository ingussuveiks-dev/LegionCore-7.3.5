#define BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY
#include "NativeToGuldan.cpp"
#undef BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY

#include "DraenorShipwright.h"
#include "Garrison.h"
#include "GarrisonMap.h"
#include "SmartScriptMgr.h"
#include "SpellMgr.h"

struct TanaanCouncilSiteLevelsTag
{
    using Type = GarrSiteLevelEntry const* (Garrison::*)[GARRISON_TYPE_MAX];
    friend Type Access(TanaanCouncilSiteLevelsTag);
};
template struct FixtureAccess<TanaanCouncilSiteLevelsTag, &Garrison::_siteLevel>;

namespace
{
using DraenorShipwright::AllianceCouncil;
using DraenorShipwright::Council;
using DraenorShipwright::HordeCouncil;

void LoadCouncil(char const* update, char const* flight = nullptr, bool loadFlight = false)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(loadFlight ?
        "CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(38253,38254,38257,38567,38568,38570,40417,40418)" :
        "CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(38253,38257,38567,38568,40417,40418)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(197203,197204)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(261350,261238,261401,261212,301378,301077)");
    WorldDatabase.DirectExecute(loadFlight ?
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38254,38257,38568,38570)" :
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38257,38568)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38253,38257,38567,38568,40417,40418)");
    for (char const* table : {"quest_template", "spell_area", "creature", "creature_queststarter", "creature_questender"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Council requires isolated fixture tables");
    }
    ApplyMigration(update);
    if (loadFlight)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(16597,42010)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(16597,42010) AND OptionID=5");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts "
            "WHERE source_type=0 AND entryorguid IN(81103,79407) AND event_type=62 AND event_param2=5");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
            "WHERE (SourceTypeOrReferenceId=15 AND SourceGroup IN(16597,42010) AND SourceEntry=5) OR "
            "(SourceTypeOrReferenceId=22 AND SourceEntry IN(81103,79407) AND SourceGroup=4)");
        for (char const* table : {"creature_template", "gossip_menu", "gossip_menu_option", "smart_scripts", "conditions"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Shipwright transport requires isolated fixture tables");
        }
        // The private snapshot predates the released Dungar menu binding.
        WorldDatabase.DirectExecute("UPDATE creature_template SET gossip_menu_id=16597 WHERE entry=81103 AND gossip_menu_id=0");
        ApplyMigration(flight);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, loadFlight ?
        " WHERE ID IN(38253,38254,38257,38567,38568,38570,40417,40418)" : " WHERE ID IN(38253,38257,38567,38568,40417,40418)");
    LoadBarrensQuests(sql.c_str(), loadFlight ? 8 : 6);
    auto predecessors = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE ID IN(38253,38567,40417,40418)");
    Require(predecessors && predecessors->GetRowCount() == 4, "The original council predecessor rows are missing");
    do
    {
        auto* fields = predecessors->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[1].GetUInt32()))->prevQuests.push_back(fields[0].GetUInt32());
    } while (predecessors->NextRow());
    if (loadFlight)
    {
        auto docks = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(38254,38570)");
        Require(docks && docks->GetRowCount() == 2, "The original Iron Docks follow-up prerequisites are missing");
        do
        {
            auto* fields = docks->Fetch();
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->prevQuests.push_back(fields[1].GetUInt32());
        } while (docks->NextRow());
    }

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellAreas();
    if (loadFlight)
    {
        sObjectMgr->LoadInstanceTemplate();
        sGossipDataStore->LoadGossipMenu();
        sGossipDataStore->LoadGossipMenuItems();
        sConditionMgr->LoadConditions();
        sSmartScriptMgr->LoadSmartAIFromDB();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360480);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 302000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(301500);
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{1116, {}}, {1153, {}}, {1159, {}}});
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1116, {}}, {1153, {}}, {1159, {}}});
}

void OwnSite(LootPlayer& player, uint32 map)
{
    for (auto const* level : sGarrSiteLevelStore)
        if (level->MapID == map)
            (player.GetGarrison()->*Access(TanaanCouncilSiteLevelsTag{}))[GARRISON_TYPE_GARRISON] = level;
    Require(player.GetGarrison()->GetGarrisonMapID() == int32(map), "The matching garrison site level is required");
}

void TurnInCouncil(LootPlayer& player, Creature& leader, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = leader.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void EnterCouncilArea(LootPlayer& player)
{
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

Position CouncilTable(Council const& council)
{
    return council.Map == HordeCouncil.Map ? Position{5557.55f, 4610.41f, 141.8f} : Position{1945.88f, 327.188f, 90.3638f};
}

void AddSavedAlternate(LootPlayer& player, uint32 quest)
{
    uint16 const slot = player.FindQuestSlot(0);
    Require(slot < MAX_QUEST_LOG_SIZE, "The saved alternate fixture requires an empty quest slot");
    player.SetQuestStatus(quest, QUEST_STATUS_COMPLETE);
    player.SetQuestSlot(slot, quest);
}

void CheckFaction(Council const& council, bool fixed, bool legacy)
{
    bool const horde = council.Map == HordeCouncil.Map;
    uint32 const ownerId = 360430 + uint32(horde) + 2 * uint32(legacy);
    MapInstanced parent(council.Map, 300);
    GarrisonMap map(council.Map, 300, ownerId, &parent, ObjectGuid::Create<HighGuid::Player>(ownerId));
    Position const table = CouncilTable(council);
    LootPlayer owner(KeepSession(map, "Garrison council owner"), map, ownerId, table);
    LootPlayer visitor(KeepSession(map, "Garrison council visitor"), map, ownerId + 10, table);
    auto* leader = owner.FindNearestCreature(council.Leader, 6.0f);
    Require(leader && leader->GetDBTableGUIDLow() == (horde ? 261238 : 261350) &&
        leader->hasInvolvedQuest(council.Quest) && leader->hasInvolvedQuest(council.LegacyQuest) &&
        leader->hasQuest(council.ShipwrightQuest), "The actual faction leader must receive either council and offer the shipwright quest");
    for (auto* player : {&owner, &visitor})
    {
        PrepareVisitor(*player, horde ? RACE_ORC : RACE_HUMAN);
        OwnSite(*player, council.Map);
        Require(player->GetAreaId() == council.Area, "The faction Town Hall is not in the expected native area");
    }
    visitor.SetLevel(100);
    EnterCouncilArea(visitor);
    visitor.CastSpell(&visitor, council.Offer, true);
    Require(!visitor.IsActiveQuest(council.Quest) && !visitor.HasAura(council.Offer), "A visitor received a council quest or aura in someone else's garrison");

    owner.SetLevel(99);
    EnterCouncilArea(owner);
    owner.CastSpell(&owner, council.Offer, true);
    Require(!owner.IsActiveQuest(council.Quest) && !owner.HasAura(council.Offer), "The council quest or aura was offered below its native level");
    owner.SetLevel(100);
    if (legacy)
        owner.CastSpell(&owner, council.LegacyOffer, true);
    else
    {
        // Model the stale aura stored by a character before E150 could start a quest.
        owner.AddAura(council.Offer, &owner);
        Require(owner.HasAura(council.Offer), "The stale council aura fixture failed");
        EnterCouncilArea(owner);
    }

    if (!fixed)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(council.Quest);
        Require(quest && quest->LogTitle.empty(), "The historical blank council should reproduce");
        return;
    }

    uint32 const selected = legacy ? council.LegacyQuest : council.Quest;
    uint32 const other = legacy ? council.Quest : council.LegacyQuest;
    auto const* selectedQuest = sQuestDataStore->GetQuestTemplate(selected);
    auto const bounds = sSpellMgr->GetSpellAreaForAreaMapBounds(council.Area);
    for (auto it = bounds.first; it != bounds.second; ++it)
        std::cout << "POINT spell area " << it->second->spellId << " fit="
            << it->second->IsFitToRequirements(&owner, owner.GetZoneId(), owner.GetAreaId()) << " auto=" << it->second->autocast << '\n';
    std::cout << "POINT council " << selected << " owner=" << DraenorShipwright::AtOwnCouncil(owner, council)
        << " area=" << owner.GetAreaId() << " instance=" << owner.GetInstanceId()
        << " venue=" << owner.GetGarrison()->GetGarrisonMapID() << " quest=" << owner.GetQuestStatus(selected)
        << " alternate=" << owner.GetQuestStatus(other)
        << " canOpen=" << DraenorShipwright::CanOpenCouncil(owner, council, legacy ? council.LegacyOffer : council.Offer)
        << " canTake=" << owner.CanTakeQuest(selectedQuest, false) << " autoAccept=" << selectedQuest->IsAutoAccept()
        << " canAdd=" << owner.CanAddQuest(selectedQuest, false) << '\n';
    Require(owner.GetQuestStatus(selected) == QUEST_STATUS_COMPLETE && !owner.IsActiveQuest(other),
        "The original quest-start effect did not open exactly the selected council");
    EnterCouncilArea(owner);
    owner.CastSpell(&owner, legacy ? council.Offer : council.LegacyOffer, true);
    Require(!owner.IsActiveQuest(other), "The alternate council opened over an active route");
    Accept(owner, *leader, council.ShipwrightQuest);
    Require(!owner.IsActiveQuest(council.ShipwrightQuest), "The shipwright was offered before the council reward");

    // Older saved logs can contain both variants at the same time.
    AddSavedAlternate(owner, other);
    TurnInCouncil(owner, *leader, selected);
    Require(owner.GetQuestRewardStatus(selected), "The original faction leader did not accept the selected council");
    if (std::getenv("LEGION_TANAAN_COUNCIL_CHOICE_BASELINE"))
    {
        TurnInCouncil(owner, *leader, other);
        Require(owner.GetQuestRewardStatus(other), "The old build unexpectedly blocked the extra council reward");
        return;
    }
    Require(!owner.IsActiveQuest(other) && owner.FindQuestSlot(other) == MAX_QUEST_LOG_SIZE && !owner.GetQuestRewardStatus(other),
        "Choosing one council did not retire the saved alternate log entry");

    // The alternate can also have survived a previously recorded reward.
    AddSavedAlternate(owner, other);
    TurnInCouncil(owner, *leader, other);
    Require(!owner.GetQuestRewardStatus(other), "An already rewarded character claimed both councils");
    owner.RewardQuest(sQuestDataStore->GetQuestTemplate(other), 0, leader, false);
    Require(!owner.GetQuestRewardStatus(other), "The direct reward path bypassed the council choice");
    EnterCouncilArea(owner);
    Require(!owner.IsActiveQuest(other) && owner.FindQuestSlot(other) == MAX_QUEST_LOG_SIZE,
        "Returning to the own Town Hall did not clear the obsolete alternate log entry");
    owner.CastSpell(&owner, legacy ? council.Offer : council.LegacyOffer, true);
    Require(!owner.IsActiveQuest(other), "The alternate council opened after the completed branch");
    Accept(owner, *leader, council.ShipwrightQuest);
    Require(owner.IsActiveQuest(council.ShipwrightQuest), "The native faction leader did not open We Need a Shipwright");
}

void CheckCouncil()
{
    auto const* update = std::getenv("LEGION_TANAAN_COUNCIL_UPDATE");
    LoadCouncil(update);
    CheckFaction(AllianceCouncil, update, false);
    CheckFaction(HordeCouncil, update, false);
    if (!update)
    {
        std::cout << "EXPECTED COUNTERFACTUAL both current native council quests lack their display data\n";
        return;
    }
    CheckFaction(AllianceCouncil, true, true);
    CheckFaction(HordeCouncil, true, true);
    if (std::getenv("LEGION_TANAAN_COUNCIL_CHOICE_BASELINE"))
        std::cout << "EXPECTED COUNTERFACTUAL all four old saved alternate paths paid both council rewards\n";
    else
        std::cout << "PASS both native garrison councils and prior variants keep one reward and the faction shipwright offer\n";
}
}

#ifndef TANAAN_COUNCIL_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCouncil, false); }
#endif
