#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY

#include "ScenePackets.h"
#include "ConversationData.h"
#include "TanaanInvasion.h"

struct InvasionScenesTag
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(InvasionScenesTag);
};
template struct FixtureAccess<InvasionScenesTag, &Player::m_sceneInstanceID>;

template <unsigned Index>
struct InvasionQuestLoadTag
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(InvasionQuestLoadTag<Index>);
};
template struct FixtureAccess<InvasionQuestLoadTag<0>, &Player::_LoadQuestStatus>;
template struct FixtureAccess<InvasionQuestLoadTag<1>, &Player::_LoadQuestStatusObjectives>;
template struct FixtureAccess<InvasionQuestLoadTag<2>, &Player::_LoadQuestStatusRewarded>;

namespace
{
Position const LunarfallDeparture{2202.f, 420.f, 5.96687f};
Position const FrostwallDeparture{5285.f, 5017.f, 5.03045f};
Position const LunarfallWorkshopPosition{2182.49f, 270.14f, 1.05436f};
Position const FrostwallWorkshopPosition{5410.85f, 5017.62f, 3.1248f};
Position const Landing{3435.36f, -2150.52f, 7.3651f, 0.24288f};
Position const LandingCaptain{3444.35f, -2146.33f, 7.46564f};

void LoadInvasion(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid BETWEEN 25394107 AND 25394115 OR guid IN(11317729,11317730)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37889,37890,38435,38436,37841,39054,39082,39236,39241,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37889,37890,38435,38436,37841,39054,39082,39236,39241,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(37841,37889,37890,38259,38435,38436,38574,39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(37841,37889,37890,38259,38435,38436,38574,39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(37841,37889,37890,38259,38435,38436,38574,39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(39054,39082,39236,39241,39276,37889,38435)) OR (SourceTypeOrReferenceId=23 AND SourceGroup=6723 AND SourceEntry IN(4,9)) OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup=18490)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=18490");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=18490");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6723 AND entry IN(4,9)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(91242,9124200,89822,91913,-11317729,-11317730)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(1012,1032)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(1012,1032)");
    for (char const* table : {"creature", "creature_template", "creature_queststarter", "creature_questender", "quest_template", "quest_template_addon",
        "quest_objectives", "conditions", "gossip_menu", "gossip_menu_option", "phase_definitions", "smart_scripts", "spell_scene", "spell_scene_event"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The invasion probe needs isolated world data");
    }
    for (char const* name : {"LEGION_FINAL_ASSAULT_UPDATE", "LEGION_DRY_DOCK_UPDATE", "LEGION_STRANGE_TOOLS_UPDATE"})
    {
        auto const* prerequisite = std::getenv(name);
        Require(prerequisite, "The isolated stock data needs the released dock handoffs");
        ApplyMigration(prerequisite);
    }
    ApplyMigration(update);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37841,37889,37890,38259,38435,38436,38574,39054,39055,39082,39236,39241,39242,39276)");
    LoadBarrensQuests(sql.c_str(), 14);

    sObjectMgr->LoadScriptNames();
    if (update)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        TanaanInvasion::RegisterScripts();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sConversationDataStore->LoadConversationData();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPhaseDefinitions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellScene();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360595);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25394200);
    ObjectAccessor::SetGuidSize(HighGuid::Conversation, 20000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(25394150);
    sObjectMgr->LoadCreatures();

    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}, {TanaanInvasion::Map, {}}};
    std::unordered_map<uint32, uint32> const parents{{AllianceShipyardMap, DraenorMap}, {HordeShipyardMap, DraenorMap}, {TanaanInvasion::Map, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

uint32 ActiveDepartureScene(Player const& player, TanaanInvasion::Route const& route)
{
    auto const& scenes = player.*Access(InvasionScenesTag{});
    uint32 latest = 0;
    for (auto const& [instance, misc] : scenes)
        if (misc == route.DepartureScene)
            latest = std::max(instance, latest);
    return latest;
}

void OpenCaptain(LootPlayer& player, Creature const& captain)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = captain.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void SelectDeparture(LootPlayer& player, Creature const& captain)
{
    OpenCaptain(player, captain);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == TanaanInvasion::DepartureGossip && menu.GetItem(0), "The original Let us begin the invasion choice is absent");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = captain.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void FinishWorldPort(LootPlayer& player)
{
    WorldPackets::Movement::SuspendTokenResponse suspend{WorldPacket(CMSG_SUSPEND_TOKEN_RESPONSE)};
    player.GetSession()->HandleSuspendTokenResponse(suspend);
    WorldPackets::Movement::WorldPortResponse load{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    player.GetSession()->HandleWorldPortResponse(load);
}

PreparedQueryResult ReadInvasionQuestRows(Player const& player, CharacterDatabaseStatements id)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(id);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    PreparedQueryResult result;
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback(
        [&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading the isolated voyage quest rows");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return result;
}

void SaveInvasionQuestRows(Player& player)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    player.SaveGarrisonQuestProgress(transaction);
    auto commit = CharacterDatabase.AsyncCommitTransaction(transaction);
    Require(commit.m_future.wait_for(std::chrono::seconds(5)) == std::future_status::ready && commit.m_future.get(),
        "The isolated voyage quest rows could not be saved");
}

void CheckInvasion(TanaanInvasion::Route const& route, Shipyard const& shipyard, ShipwrightWorkshop const& workshop,
    Position const& approach, Position const& embarkation, bool horde, bool fixed)
{
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map dock(shipyard.DockMap, 348, 0, DIFFICULTY_NONE);
    Map jungle(TanaanInvasion::Map, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(dock.GetId()) && !maps.at(jungle.GetId()), "The native invasion maps must be isolated");
    maps.at(DraenorMap) = &mainland;
    maps.at(dock.GetId()) = &dock;
    maps.at(jungle.GetId()) = &jungle;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 DockMap;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(DockMap) = Maps.at(TanaanInvasion::Map) = nullptr; }
    } detach{maps, dock.GetId()};

    dock.LoadGrid(approach.GetPositionX(), approach.GetPositionY());
    dock.LoadGrid(embarkation.GetPositionX(), embarkation.GetPositionY());
    jungle.LoadGrid(LandingCaptain.GetPositionX(), LandingCaptain.GetPositionY());
    auto* shipwright = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), workshop.Starter, workshop.Spawn));
    auto* captain = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), route.Captain, route.DockSpawn));
    auto* receiver = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(jungle.GetId(), route.Captain, route.ArrivalSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(shipwright && receiver && quest && receiver->hasInvolvedQuest(route.Quest), "The original shipwright or actual Tanaan receiver is missing");

    if (!fixed)
    {
        auto oldPort = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=9124200 AND action_type=62 AND action_param1=1464");
        Require(!shipwright->hasQuest(route.Quest) && !captain && oldPort && oldPort->Fetch()[0].GetUInt64() == 1,
            "The stock coastal timer and missing faction handoff did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL native shipwright offer and departure captain absent, stock acceptance uses delayed port " << route.Quest << '\n';
        return;
    }
    Require(captain && shipwright->hasQuest(route.Quest) && !captain->hasQuest(route.Quest), "The correct native Invasion route did not load");

    uint32 const character = 360581 + uint32(horde);
    auto current = std::make_unique<LootPlayer>(KeepSession(mainland, "Tanaan invasion scout"), mainland, character, TrailCamp);
    LootPlayer& player = *current;
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, shipyard);
    player.GetSession()->SetServerControlledPlayer();
    PortToDock(player, dock, approach);
    Require(!player.CanTakeQuest(quest, false), "Invasion opened before the real first-transport route completed");
    player.GetGarrison()->SetBuildingData(GarrisonConst::Globals::ShipyardBuildingType, BUILDING_DATA_FIRST_TRANSPORT, 1);
    player.SetRewardedQuest(workshop.Quest);
    Accept(player, *shipwright, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.HasPendingTeleport() &&
        !player.GetQuestObjectiveData(route.Quest, TanaanInvasion::MeetCredit), "Acceptance alone advanced the invasion");

    PortToDock(player, jungle, Landing);
    player.Update(100);
    Require(!player.GetQuestObjectiveData(route.Quest, TanaanInvasion::ArrivalCredit) && !player.CanRewardQuest(quest, false),
        "A bare transfer with no selected departure earned invasion credit");
    PortToDock(player, dock, embarkation);
    player.Update(100);
    Require(TanaanInvasion::CanCreditKhadgar(player, route) && player.GetQuestObjectiveData(route.Quest, TanaanInvasion::MeetCredit) == 1,
        "The original nearby Khadgar interaction did not dispatch the meeting credit");

    SelectDeparture(player, *captain);
    uint32 const canceled = ActiveDepartureScene(player, route);
    Require(canceled && !player.HasPendingTeleport(), "The selected departure did not publish its original scene without porting early");
    SaveInvasionQuestRows(player);
    auto requested = ReadInvasionQuestRows(player, CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES);
    Require(bool(requested), "The saved meeting objective is missing while departure is requested");
    do
    {
        auto* row = requested->Fetch();
        Require(row[0].GetUInt32() != route.Quest || row[1].GetInt8() != TanaanInvasion::SaveSlot || row[2].GetInt32() == 0,
            "An unacknowledged departure was saved as an accepted voyage");
    } while (requested->NextRow());
    WorldPackets::Scene::SceneTriggerEvent imitation{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    imitation.SceneInstanceID = canceled;
    imitation.Event = "complete";
    player.GetSession()->HandleSceneTriggerEvent(imitation);
    Require(!player.HasPendingTeleport(), "A scripted trigger string wrongly acted as native scene completion");
    WorldPackets::Scene::SceneInstance cancel{WorldPacket(CMSG_SCENE_PLAYBACK_CANCELED)};
    cancel.SceneInstanceID = canceled;
    player.GetSession()->HandleScenePlaybackCanceled(cancel);
    Require(!player.HasPendingTeleport() && !ActiveDepartureScene(player, route), "Canceling the departure advanced the trip or left a stale scene");

    SelectDeparture(player, *captain);
    uint32 const abandoned = ActiveDepartureScene(player, route);
    Require(abandoned > canceled && player.HasAura(route.DepartureSpell), "The abandonment trial requires a live departure scene");
    uint16 const slot = player.FindQuestSlot(route.Quest);
    Require(slot < MAX_QUEST_LOG_SIZE, "The active invasion quest slot is missing");
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = uint8(slot);
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
    Require(!player.IsActiveQuest(route.Quest) && !player.HasAura(route.DepartureSpell) && !ActiveDepartureScene(player, route),
        "Abandoning left the departure aura or client scene live");
    MoveVisitor(dock, player, approach);
    Accept(player, *shipwright, route.Quest);
    MoveVisitor(dock, player, embarkation);
    player.Update(100);

    SelectDeparture(player, *captain);
    uint32 const actual = ActiveDepartureScene(player, route);
    Require(actual > abandoned && !player.HasPendingTeleport(), "A real retry did not publish a fresh departure scene");
    WorldPackets::Scene::SceneInstance complete{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    complete.SceneInstanceID = abandoned;
    player.GetSession()->HandleScenePlaybackComplete(complete);
    Require(!player.HasPendingTeleport(), "A stale scene instance transferred the traveler");
    complete.SceneInstanceID = actual;
    player.GetSession()->HandleScenePlaybackComplete(complete);
    Require(player.HasPendingTeleport() && !player.GetQuestObjectiveData(route.Quest, TanaanInvasion::ArrivalCredit),
        "The selected native scene must request travel before the second objective");
    SaveInvasionQuestRows(player);
    FinishWorldPort(player);
    Require(player.GetMap() == &jungle && player.GetAreaId() == TanaanInvasion::LandingArea, "The native far transfer did not arrive at the original landing");
    Position const arrival = player.GetPosition();
    player.GetSession()->SetPlayer(nullptr);
    current.reset();

    LootPlayer returned(KeepSession(jungle, "Returning Tanaan invasion scout"), jungle, character, arrival);
    PrepareVisitor(returned, horde ? RACE_ORC : RACE_HUMAN);
    returned.SetLevel(100);
    returned.GetSession()->SetServerControlledPlayer();
    returned.GetSession()->SetMap(&jungle);
    GiveVerifiedShipyard(returned, shipyard);
    returned.GetGarrison()->SetBuildingData(GarrisonConst::Globals::ShipyardBuildingType, BUILDING_DATA_FIRST_TRANSPORT, 1);
    (returned.*Access(InvasionQuestLoadTag<0>{}))(ReadInvasionQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUS));
    (returned.*Access(InvasionQuestLoadTag<1>{}))(ReadInvasionQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES));
    (returned.*Access(InvasionQuestLoadTag<2>{}))(ReadInvasionQuestRows(returned, CHAR_SEL_CHARACTER_QUESTSTATUSREW));
    auto const* voyage = returned.getQuestStatus(route.Quest);
    Require(voyage && voyage->Status == QUEST_STATUS_INCOMPLETE && voyage->SavedScriptData == TanaanInvasion::TransferAccepted &&
        returned.GetQuestRewardStatus(workshop.Quest) && returned.GetQuestObjectiveData(route.Quest, TanaanInvasion::MeetCredit) == 1 &&
        !returned.GetQuestObjectiveData(route.Quest, TanaanInvasion::ArrivalCredit),
        "The fresh session did not restore the accepted voyage and its pending arrival objective");
    returned.GetZoneAndAreaId(returned.m_zoneId, returned.m_areaId);
    returned.GetPhaseMgr().Recalculate();
    returned.GetPhaseMgr().Update();
    returned.GetAchievementMgr()->CheckAllAchievementCriteria(&returned);
    sScriptMgr->OnPlayerLogin(&returned);
    Require(!returned.HasPendingTeleport() && !ActiveDepartureScene(returned, route), "The restored voyage replayed its departure");

    for (uint32 elapsed = 0; elapsed < 3000 && returned.GetQuestStatus(route.Quest) != QUEST_STATUS_COMPLETE; elapsed += 100)
        returned.Update(100);
    Require(returned.GetQuestObjectiveData(route.Quest, TanaanInvasion::ArrivalCredit) == 1 && returned.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The physical landing and actual faction captain did not credit the second objective");
    MoveVisitor(jungle, returned, LandingCaptain);
    TurnInCouncil(returned, *receiver, route.Quest);
    TurnInCouncil(returned, *receiver, route.Quest);
    Require(returned.GetQuestRewardStatus(route.Quest) && !returned.IsActiveQuest(route.Quest) && receiver->hasQuest(horde ? 37890 : 38436),
        "The real landing receiver did not pay the quest and retain the original Obstacle Course offer");
    std::cout << "PASS Native invasion gossip, cancel/abandon/retry, WorldPort, voyage reload, arrival and reward " << route.Quest << std::endl;
}

void RunInvasion()
{
    auto const* update = std::getenv("LEGION_TANAAN_INVASION_UPDATE");
    LoadInvasion(update);
    CheckInvasion(TanaanInvasion::Alliance, AllianceShipyard, LunarfallWorkshop, LunarfallWorkshopPosition, LunarfallDeparture, false, update != nullptr);
    CheckInvasion(TanaanInvasion::Horde, HordeShipyard, FrostwallWorkshop, FrostwallWorkshopPosition, FrostwallDeparture, true, update != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, RunInvasion, false); }
