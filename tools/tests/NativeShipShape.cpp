#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "GarrisonMgr.h"
#include "GossipData.h"

namespace
{
Position const YanasDock{2182.49f, 270.14f, 1.05436f};
Position const RoarkDock{5410.85f, 5017.62f, 3.1248f};

void LoadShipShape(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid BETWEEN 25394109 AND 25394113");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(38259,38574,39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(38259,38574,39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(39054,39055,39082,39236,39241,39242,39276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(18486,18567)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_shipment SELECT * FROM legion_world.garrison_shipment WHERE ContainerID=109");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(38259,38574,39054,39055,39082,39236,39241,39242,39276)");
    for (char const* table : {"creature", "creature_template", "creature_queststarter", "creature_questender", "quest_template",
        "quest_template_addon", "quest_objectives", "conditions", "gossip_menu_option", "garrison_shipment", "mission_quest_link"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Ship Shape requires isolated world data");
    }
    auto const* dryDocks = std::getenv("LEGION_DRY_DOCK_UPDATE");
    auto const* strangeTools = std::getenv("LEGION_STRANGE_TOOLS_UPDATE");
    Require(dryDocks && strangeTools, "The isolated stock data must include both released dry dock migrations");
    ApplyMigration(dryDocks);
    ApplyMigration(strangeTools);
    ApplyMigration(update);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38259,38574,39054,39055,39082,39236,39241,39242,39276)");
    LoadBarrensQuests(sql.c_str(), 9);
    auto const* shipment = sCharShipmentStore.LookupEntry(FirstTransportOrder);
    Require(shipment && shipment->Duration == 60 && shipment->ContainerID == FirstTransportContainer &&
        shipment->SpellID == FirstTransportStartSpell && shipment->OnCompleteSpellID == FirstTransportPickupSpell,
        "The fixture requires the original 7.3.5 tutorial shipment");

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
    sConditionMgr->LoadConditions();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sGarrisonMgr.Initialize();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360580);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25394200);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25394200);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(25394150);
    sObjectMgr->GetGenerator<HighGuid::GameObject>()->Set(25394150);
    sObjectMgr->LoadCreatures();

    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{AllianceShipyardMap, DraenorMap}, {HordeShipyardMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

void CreateTransportOrder(LootPlayer& player, ObjectGuid actor, uint32 count = 1)
{
    WorldPackets::Garrison::CreateShipment request{WorldPacket(CMSG_CREATE_SHIPMENT)};
    request.NpcGUID = actor;
    request.Count = count;
    player.GetSession()->HandleCreateShipment(request);
}

void UseTransport(LootPlayer& player, ObjectGuid ship, bool report = true)
{
    if (report)
    {
        WorldPackets::GameObject::GameObjReportUse request{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        request.Guid = ship;
        player.GetSession()->HandleGameobjectReportUse(request);
    }
    else
    {
        WorldPackets::GameObject::GameObjectUse request{WorldPacket(CMSG_GAME_OBJ_USE)};
        request.Guid = ship;
        player.GetSession()->HandleGameObjectUse(request);
    }
}

void AbandonShipShape(LootPlayer& player, uint32 quest)
{
    uint16 const slot = player.FindQuestSlot(quest);
    Require(slot < MAX_QUEST_LOG_SIZE, "The active Ship Shape slot is missing");
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = uint8(slot);
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
    Require(!player.IsActiveQuest(quest), "The native abandon packet did not remove Ship Shape");
}

void CheckWorkshop(Shipyard const& route, ShipwrightWorkshop const& workshop, Position const& approach, bool horde, bool fixed)
{
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map dock(route.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(route.DockMap), "The test requires isolated dock map slots");
    maps.at(DraenorMap) = &mainland;
    maps.at(route.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 DockMap;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(DockMap) = nullptr; }
    } detach{maps, dock.GetId()};
    dock.LoadGrid(approach.GetPositionX(), approach.GetPositionY());
    auto* actor = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), workshop.Starter, workshop.Spawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(workshop.Quest);
    Require(actor && quest && actor->hasInvolvedQuest(workshop.Quest), "The original dry dock workshop and its receiver relation are required");
    if (!fixed)
    {
        Require(!actor->hasQuest(workshop.Quest), "The missing first transport quest offer did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the native workshop cannot offer Ship Shape " << workshop.Quest << '\n';
        return;
    }

    uint32 const character = 360573 + uint32(horde);
    LootPlayer player(KeepSession(mainland, "First transport owner"), mainland, character, TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, route);
    player.GetSession()->SetServerControlledPlayer();
    PortToDock(player, dock, approach);
    auto* garrison = player.GetGarrison();
    Require(!player.CanTakeQuest(quest, false) && !garrison->canAddShipmentOrder(actor), "The shipwright opened before the predecessor");
    CreateTransportOrder(player, actor->GetGUID());
    player.SetRewardedQuest(horde ? 39241 : 39276);
    Accept(player, *actor, workshop.Quest);
    Require(player.GetQuestStatus(workshop.Quest) == QUEST_STATUS_INCOMPLETE && garrison->canAddShipmentOrder(actor), "The native workshop did not open for the real quest");

    player.CastSpell(&player, FirstTransportStartSpell, true);
    player.CastSpell(&player, FirstTransportPickupSpell, true);
    Require(!player.GetQuestObjectiveData(workshop.Quest, FirstTransportStarted) && !garrison->HasCollectedFirstTransport(), "A cast without the work order or ship earned a milestone");

    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor->GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == (horde ? 18567 : 18486) && menu.GetItem(5) && menu.GetItem(5)->OptionNpc == GossipOptionNpc::ShipmentCrafter,
        "The original workshop gossip did not expose the native shipment option");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor->GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 5;
    player.GetSession()->HandleGossipSelectOption(select);

    GameTime::UpdateGameTimers();
    time_t const start = GameTime::GetGameTime();
    CreateTransportOrder(player, actor->GetGUID(), 2);
    CreateTransportOrder(player, actor->GetGUID());
    Require(player.GetQuestObjectiveData(workshop.Quest, FirstTransportStarted) == 1 &&
        player.GetQuestStatus(workshop.Quest) == QUEST_STATUS_INCOMPLETE, "The real successful order did not record only the start objective");
    std::cout << "POINT placed native 60-second transport order " << workshop.Quest << std::endl;

    std::list<GameObject*> ships;
    player.GetGameObjectListWithEntryInGrid(ships, FirstTransportObject, 80.f);
    Require(ships.size() == 1, "A single scoped native ship must appear after the work order");
    auto* ship = ships.front();
    auto shipGuid = ship->GetGUID();
    Position const shipPosition{workshop.ShipX, workshop.ShipY, workshop.ShipZ, workshop.ShipOrientation};
    MoveVisitor(dock, player, shipPosition);
    UseTransport(player, shipGuid, false);
    Require(!garrison->HasCollectedFirstTransport() && garrison->GetFollowers(GARRISON_TYPE_GARRISON).empty(), "The ship was collected before the 60-second order matured");
    Require(!player.CanRewardQuest(quest, false), "Starting an order made Ship Shape rewardable without the actual transport");

    AbandonShipShape(player, workshop.Quest);
    Require(ship->IsQuestObjectExpired() && !ship->CanCollideWith(&player), "Abandoning left the old private ship active");
    MoveVisitor(dock, player, approach);
    Accept(player, *actor, workshop.Quest);
    garrison->Update(15000);
    ships.clear();
    player.GetGameObjectListWithEntryInGrid(ships, FirstTransportObject, 80.f);
    ships.remove_if([](GameObject const* object) { return object->IsQuestObjectExpired(); });
    Require(ships.size() == 1 && ships.front()->GetGUID() != shipGuid && player.GetQuestObjectiveData(workshop.Quest, FirstTransportStarted) == 1,
        "A renewed attempt did not resume the actual order with a new private object");
    ship = ships.front();
    shipGuid = ship->GetGUID();
    MoveVisitor(dock, player, shipPosition);

    LootPlayer visitor(KeepSession(mainland, "Another shipyard visitor"), mainland, 360575 + uint32(horde), TrailCamp);
    PrepareVisitor(visitor, horde ? RACE_ORC : RACE_HUMAN);
    visitor.SetLevel(100);
    GiveVerifiedShipyard(visitor, route);
    visitor.GetSession()->SetServerControlledPlayer();
    PortToDock(visitor, dock, shipPosition);
    Require(!visitor.canSeeOrDetect(ship) && player.canSeeOrDetect(ship) && !ship->CanCollideWith(&visitor) && ship->CanCollideWith(&player),
        "The ship must have owner-scoped visibility and collision on the shared dock");

    while (GameTime::GetGameTime() < start + 60)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        GameTime::UpdateGameTimers();
    }
    UseTransport(visitor, shipGuid);
    Require(!visitor.GetGarrison()->HasCollectedFirstTransport() && !garrison->HasCollectedFirstTransport(), "A nonowner collected the finished transport");
    UseTransport(player, shipGuid);
    UseTransport(player, shipGuid, false);
    Require(garrison->HasCollectedFirstTransport() && garrison->GetFollowers(GARRISON_TYPE_GARRISON).size() == 1 &&
        garrison->GetFollowers(GARRISON_TYPE_GARRISON).begin()->second.PacketInfo.GarrFollowerID == HungryRiverbeast &&
        player.GetQuestStatus(workshop.Quest) == QUEST_STATUS_COMPLETE,
        "The single real pickup did not add the named ship or complete the original quest");

    AbandonShipShape(player, workshop.Quest);
    MoveVisitor(dock, player, approach);
    Accept(player, *actor, workshop.Quest);
    garrison->Update(15000);
    Require(player.GetQuestStatus(workshop.Quest) == QUEST_STATUS_COMPLETE && garrison->GetFollowers(GARRISON_TYPE_GARRISON).size() == 1,
        "The collected order did not restore the renewed quest without provisioning another ship");
    TurnInCouncil(player, *actor, workshop.Quest);
    TurnInCouncil(player, *actor, workshop.Quest);
    Require(player.GetQuestRewardStatus(workshop.Quest) && !player.IsActiveQuest(workshop.Quest), "Only the actual workshop should pay the finished Ship Shape");
    std::cout << "PASS Native Ship Shape gossip, work order, elapsed construction, owned pickup, fleet reward and turn-in " << workshop.Quest << std::endl;
}

void CheckShipShape()
{
    auto const* update = std::getenv("LEGION_SHIP_SHAPE_UPDATE");
    LoadShipShape(update);
    CheckWorkshop(AllianceShipyard, LunarfallWorkshop, YanasDock, false, update != nullptr);
    CheckWorkshop(HordeShipyard, FrostwallWorkshop, RoarkDock, true, update != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShipShape, false); }
