#define GARRISON_RESOURCE_QUEST_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonResourceQuest.cpp"
#include "GameObjectModel.h"
#include "GarrisonMgr.h"
#include "GarrisonPackets.h"
#include "GossipData.h"
#include "MapManager.h"
#include "NPCPackets.h"
#include <fstream>

namespace
{
constexpr uint32 Credit = 91574;

struct TowerRoute
{
    uint32 Site, Quest, Receiver, Worker, Chest, Container, Shipment;
    uint8 Race;
};

constexpr TowerRoute AllianceTower{2, 38354, 77367, 91582, 240602, 101, 204, RACE_HUMAN};
constexpr TowerRoute HordeTower{71, 38351, 79836, 91577, 240601, 100, 203, RACE_ORC};

class TowerGarrison : public Garrison
{
public:
    explicit TowerGarrison(Player& owner) : Garrison(&owner) { }

    Plot& LoadPlot(GarrSiteLevelEntry const* site, uint32 plotId, uint32 buildingId)
    {
        _siteLevel[GARRISON_TYPE_GARRISON] = site;
        InitializePlots(GARRISON_TYPE_GARRISON);
        auto* plot = GetPlot(plotId);
        Require(plot, "The native medium plot is missing");
        WorldPackets::Garrison::GarrisonBuildingInfo info{};
        info.GarrPlotInstanceID = plotId;
        info.GarrBuildingID = buildingId;
        info.Active = true;
        plot->SetBuildingInfo(info, _owner);
        return *plot;
    }

    bool HasOrders() const
    {
        auto const found = _shipments.find(GARR_BTYPE_MAGETOWER);
        return found != _shipments.end() && !found->second.empty();
    }
};

void ApplyStagedData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_shipment SELECT * FROM legion_world.garrison_shipment WHERE ContainerID IN(100,101)");
    WorldDatabase.DirectExecute("ALTER TABLE garrison_shipment ADD PRIMARY KEY(NpcEntry, ContainerID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_creature SELECT * FROM legion_world.garrison_building_creature WHERE BuildID IN(37,38,39)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_gameobject SELECT * FROM legion_world.garrison_building_gameobject WHERE BuildID IN(37,38,39)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=17424");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=17424");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38351,38354)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38351,38354)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(38351,38354)");

    char const* file = std::getenv("LEGION_PORTABLE_PORTALS_UPDATE");
    Require(file, "Set the staged migration path for the native fixture");
    std::ifstream update(file);
    Require(bool(update), "The staged Portable Portals migration is missing");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.empty() || line.rfind("--", 0) == 0)
            continue;
        statement += line + '\n';
        if (line.back() == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "Incomplete Portable Portals test migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
}

void SelectWorkOrder(Player& player, Creature const& worker)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = worker.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == 17424 && menu.GetItem(0), "The worker did not show the native shipment option");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = worker.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Approach(Player& player, Creature const& actor)
{
    auto& map = *player.GetMap();
    for (unsigned side = 0; side < 8; ++side)
    {
        float const angle = side * 0.78539816f;
        float const x = actor.GetPositionX() + std::cos(angle) * 3.0f;
        float const y = actor.GetPositionY() + std::sin(angle) * 3.0f;
        float const z = map.GetHeight(player.GetPhases(), x, y, actor.GetPositionZ() + 2.0f, true, 5.0f, nullptr, &player);
        if (!std::isfinite(z) || std::abs(z - actor.GetPositionZ()) > 1.8f)
            continue;
        Move(player, Position(x, y, z));
        if (player.IsWithinLOSInMap(&actor) && player.GetNPCIfCanInteractWith(actor.GetGUID(), UNIT_NPC_FLAG_NONE))
            return;
    }
    Require(false, "The placed tower NPC cannot be reached from nearby terrain");
}

void CheckRoute(TowerRoute const& route, GarrSiteLevelEntry const* site, uint32 plotId, uint32 buildingId, uint32 playerId)
{
    MapInstanced parent(site->MapID, 0);
    GarrisonMap home(site->MapID, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    GameObjectsEntry const* nativePlot = sGarrisonMgr.GetPlotGameObject(site->MapID, plotId);
    Require(nativePlot, "The native plot position is missing");
    Position const arrival(nativePlot->Position.X, nativePlot->Position.Y, nativePlot->Position.Z);
    LootPlayer player(KeepSession(home, "Portable Portals owner"), home, playerId, arrival);
    PrepareVisitor(player, route.Race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    TowerGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        Player& Owner;
        ~Detach() { Owner.*Access(ResourceGarrisonTag{}) = nullptr; Owner.GetSession()->SetPlayer(nullptr); }
    } detach{player};

    auto& plot = estate.LoadPlot(site, plotId, buildingId);
    std::cout << "SITE check map=" << site->MapID << " plot=" << plotId << " build=" << buildingId << std::endl;
    plot.BuildingInfo.PacketInfo->Active = false;
    auto* construction = plot.CreateGameObject(&home, estate.GetFaction(), &estate);
    Require(construction && home.AddToMap(construction), "The native construction did not publish");
    for (auto const& guid : plot.BuildingInfo.Spawns)
        Require(guid.GetEntry() != route.Receiver && guid.GetEntry() != route.Worker && guid.GetEntry() != route.Chest,
            "An unfinished tower published its staff or work order chest");
    plot.DeleteGameObject(&home);
    home.RemoveAllObjectsInRemoveList();
    plot.BuildingInfo.PacketInfo->Active = true;
    auto* building = plot.CreateGameObject(&home, estate.GetFaction(), &estate);
    Require(building && home.AddToMap(building), "The native Mage Tower building did not publish");

    Creature* receiver = nullptr;
    Creature* worker = nullptr;
    GameObject* chest = nullptr;
    for (auto const& guid : plot.BuildingInfo.Spawns)
    {
        if (guid.IsCreature() && guid.GetEntry() == route.Receiver)
        {
            Require(!receiver, "The tower duplicated its questgiver");
            receiver = home.GetCreature(guid);
        }
        if (guid.IsCreature() && guid.GetEntry() == route.Worker)
        {
            Require(!worker, "The tower duplicated its work order NPC");
            worker = home.GetCreature(guid);
        }
        if (guid.IsGameObject() && guid.GetEntry() == route.Chest)
        {
            Require(!chest, "The tower duplicated its work order chest");
            chest = home.GetGameObject(guid);
        }
    }
    Require(receiver && worker && chest, "The active tower did not publish all three work order actors");
    Require(receiver->hasQuest(route.Quest) && receiver->hasInvolvedQuest(route.Quest) &&
        !worker->hasQuest(route.Quest), "The expected quest relations are missing");
    Require(chest->garrBuildingType == GARR_BTYPE_MAGETOWER &&
        chest->GetGOInfo()->garrisonShipment.ShipmentContainer == route.Container,
        "The native work order chest is for the wrong shipment container");
    auto const* shipment = sGarrisonMgr.GetGarrShipment(route.Worker, SHIPMENT_GET_BY_NPC, player.getClass());
    Require(shipment && shipment->ContainerID == route.Container && shipment->ShipmentID == route.Shipment,
        "The worker's order mismatches the native faction shipment");

    Approach(player, *worker);
    SelectWorkOrder(player, *worker);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && !estate.HasOrders(),
        "Work order gossip started an unaccepted quest or created a paid order");
    Approach(player, *receiver);
    Accept(player, *receiver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original giver could not start Portable Portals");
    Reward(player, *receiver, route.Quest);
    Require(!player.GetQuestRewardStatus(route.Quest), "Portable Portals rewarded before speaking to the apprentice");

    LootPlayer visitor(KeepSession(home, "Portable Portals visitor"), home, playerId + 100, worker->GetPosition());
    PrepareVisitor(visitor, route.Race);
    auto const workerGuid = worker->GetGUID();
    Require(!visitor.GetNPCIfCanInteractWith(workerGuid, UNIT_NPC_FLAG_GOSSIP), "A visitor could operate the owner's shipment NPC");
    visitor.GetSession()->SetPlayer(nullptr);
    Approach(player, *worker);
    Require(estate.canAddShipmentOrder(worker), "The real worker's shipment UI is unavailable");
    SelectWorkOrder(player, *worker);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(route.Quest, Credit) == 1,
        "The real work order gossip did not finish the Portable Portals objective");
    SelectWorkOrder(player, *worker);
    Require(!estate.HasOrders() && player.GetQuestObjectiveData(route.Quest, Credit) == 1,
        "Repeating gossip changed the quest counter or created an order");
    Approach(player, *receiver);
    Reward(player, *receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The actual tower questgiver did not award Portable Portals");
    auto const money = player.GetMoney();
    Reward(player, *receiver, route.Quest);
    Require(player.GetMoney() == money, "The Portable Portals reward duplicated");
    plot.DeleteGameObject(&home);
    home.RemoveAllObjectsInRemoveList();
    Require(!home.GetCreature(workerGuid) && !estate.OwnsMageTowerActor(workerGuid),
        "An old worker survived plot deletion or remained an accepted interaction source");
    auto* rebuilt = plot.CreateGameObject(&home, estate.GetFaction(), &estate);
    Require(rebuilt && home.AddToMap(rebuilt), "The same plot could not be loaded again");
    auto const workers = std::count_if(plot.BuildingInfo.Spawns.begin(), plot.BuildingInfo.Spawns.end(),
        [&route](ObjectGuid const& guid) { return guid.IsCreature() && guid.GetEntry() == route.Worker; });
    Require(workers == 1, "Rebuilding the plot added a duplicate worker or lost the existing one");
    std::cout << "PASS " << route.Quest << " on " << site->MapID << " plot " << plotId << " tier " << buildingId - 36
        << " through normal work order gossip and reward\n";
}

void CheckPortablePortals()
{
    ApplyStagedData();
    std::string sql =
#include "NativeGarrisonSmoke.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38351,38354)");
    LoadBarrensQuests(sql.c_str(), 2);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCText();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 914000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 914000);
    sGarrisonMgr.Initialize();
    LoadGameObjectModelList(sWorld->GetDataPath());
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}, {1152, {}}, {1153, {}}, {1330, {}}, {1158, {}}, {1159, {}}, {1331, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);

    uint32 player = 3835100;
    for (auto const& route : {HordeTower, AllianceTower})
        for (uint32 level : {2, 3})
        {
            auto const* site = sGarrisonMgr.GetGarrSiteLevelEntry(route.Site, level);
            Require(site, "The native faction garrison is missing");
            for (uint32 plot = 23; plot <= 22 + level - 1; ++plot)
                for (uint32 building = 37; building <= 39; ++building)
                    CheckRoute(route, site, plot, building, ++player);
        }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPortablePortals, false); }
