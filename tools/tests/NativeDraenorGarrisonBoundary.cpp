#define main LegionBonusObjectiveMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "Garrison.h"
#include "GarrisonMap.h"
#include "MapManager.h"
#include "MovementPackets.h"

struct BoundaryMapsTag
{
    using Type = std::vector<Map*> MapManager::*;
    friend Type Access(BoundaryMapsTag);
};
template struct FixtureAccess<BoundaryMapsTag, &MapManager::i_maps>;

struct BoundarySiteLevelsTag
{
    using Type = GarrSiteLevelEntry const* (Garrison::*)[GARRISON_TYPE_MAX];
    friend Type Access(BoundarySiteLevelsTag);
};
template struct FixtureAccess<BoundarySiteLevelsTag, &Garrison::_siteLevel>;

namespace
{
constexpr uint32 Draenor = 1116;
struct Route
{
    uint32 Home;
    uint8 Race;
    float InsideX, OutsideX, Y;
};

constexpr std::array<Route, 6> Routes{{
    {1158, RACE_HUMAN, 1654.f, 1628.f, 133.f},
    {1159, RACE_HUMAN, 1654.f, 1628.f, 133.f},
    {1331, RACE_HUMAN, 1654.f, 1628.f, 133.f},
    {1152, RACE_ORC, 5781.f, 5808.f, 4483.f},
    {1153, RACE_ORC, 5781.f, 5808.f, 4483.f},
    {1330, RACE_ORC, 5781.f, 5808.f, 4483.f},
}};

class RegisteredMaps
{
public:
    RegisteredMaps(Map& world, MapInstanced& parent, GarrisonMap& home)
        : _maps(sMapMgr->*Access(BoundaryMapsTag{})), _parent(parent), _home(home)
    {
        Require(!_maps.at(Draenor) && !_maps.at(home.GetId()), "The test needs private map slots");
        _maps.at(Draenor) = &world;
        _maps.at(home.GetId()) = &parent;
        _parent.m_GarrisonedMaps.emplace(home.GetInstanceId(), &home);
    }

    ~RegisteredMaps()
    {
        _parent.m_GarrisonedMaps.erase(_home.GetInstanceId());
        _maps.at(_home.GetId()) = nullptr;
        _maps.at(Draenor) = nullptr;
    }

private:
    std::vector<Map*>& _maps;
    MapInstanced& _parent;
    GarrisonMap& _home;
};

Position Ground(Map& map, float x, float y)
{
    map.LoadGrid(x, y);
    float const z = map.GetGridMapHeigh(x, y);
    Require(z > INVALID_HEIGHT, "The original terrain tile did not load");
    return {x, y, z + 0.1f, 0.f};
}

uint32 Area(Map& map, Position const& point)
{
    return map.GetAreaId(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
}

void MoveAndTick(DungeonPlayer& player, Position const& point)
{
    if (player.GetExactDist(&point) > 0.001f)
        Require(player.UpdatePosition(point), "Native position update failed");
    player.Update(1000);
}

void RefreshZone(DungeonPlayer& player)
{
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void Acknowledge(DungeonPlayer& player, Map& destination)
{
    Require(player.IsBeingTeleportedSeamlessly() && player.GetTeleportDest().GetMapId() == destination.GetId(),
        "Crossing the parent terrain area did not request its native seamless transfer");
    Map* origin = player.GetMap();
    WorldPackets::Movement::SuspendTokenResponse response{WorldPacket(CMSG_SUSPEND_TOKEN_RESPONSE)};
    player.GetSession()->HandleSuspendTokenResponse(response);
    Require(!player.HasPendingTeleport() && player.IsInWorld() && player.GetMap() == &destination &&
        player.GetSession()->GetMap() == &destination && player.GetMapRef().getTarget() == &destination && origin != &destination,
        "The player, map reference and session did not finish their native transfer");
    RefreshZone(player);
    player.GetSession()->HandleSuspendTokenResponse(response);
    Require(player.GetMap() == &destination && !player.HasPendingTeleport(), "A repeated acknowledgement restarted the transfer");
}

void Check(Route const& route, bool baseline, bool ownsGarrison)
{
    uint32 const ownerId = 2851000 + route.Home + uint32(!ownsGarrison) * 10000;
    Map world(Draenor, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(route.Home, 300);
    GarrisonMap home(route.Home, 300, ownerId, &parent, ObjectGuid::Create<HighGuid::Player>(ownerId));
    RegisteredMaps registration(world, parent, home);
    DungeonPlayer player(world, route.Race, ownerId);
    Prepare(player);
    player.SetLevel(90);
    player.GetSession()->SetServerControlledPlayer();
    player.GetSession()->SetMap(&world);
    struct Detach
    {
        DungeonPlayer& Player;
        uint32 MapId;
        ~Detach()
        {
            Player.UnbindInstance(MapId, DIFFICULTY_NORMAL);
            sInstanceSaveMgr->UnloadInstanceSave(Player.GetGUIDLow());
        }
    } detach{player, route.Home};
    Garrison* estate = player.GetGarrisonPtr();
    Require(estate && home.GetParentMap() == Draenor, "The original garrison is not based on Draenor terrain");
    if (ownsGarrison)
    {
        for (auto const* level : sGarrSiteLevelStore)
            if (level->MapID == route.Home)
                (estate->*Access(BoundarySiteLevelsTag{}))[GARRISON_TYPE_GARRISON] = level;
        Require(estate->GetGarrisonMapID() == int32(route.Home), "The matching garrison site level is unavailable");
    }

    auto const outside = Ground(world, route.OutsideX, route.Y);
    auto const inside = Ground(world, route.InsideX, route.Y);
    Require(!Garrison::GetAreaIdForTeam(player.GetTeam(), sAreaTableStore.LookupEntry(Area(world, outside))) &&
        Garrison::GetAreaIdForTeam(player.GetTeam(), sAreaTableStore.LookupEntry(Area(world, inside))),
        "The original Draenor terrain no longer crosses the faction's garrison boundary at this position");
    world.PlayerRelocation(&player, outside.GetPositionX(), outside.GetPositionY(), outside.GetPositionZ(), outside.GetOrientation());
    RefreshZone(player);
    Require(!player.HasPendingTeleport(), "Moving on the outside of the garrison requested a transfer");
    MoveAndTick(player, inside);
    if (!ownsGarrison)
    {
        Require(!player.HasPendingTeleport(), "An unbuilt garrison was entered");
        std::cout << "PASS unbuilt garrison on Draenor for faction " << player.GetTeam() << '\n';
        return;
    }
    Acknowledge(player, home);
    Require(home.GetGarrison() == estate, "The destination was not the player's own garrison");

    auto const homeInside = Ground(home, route.InsideX, route.Y);
    auto const homeOutside = Ground(home, route.OutsideX, route.Y);
    Require(player.IsWithinLOS(homeOutside.GetPositionX(), homeOutside.GetPositionY(), homeOutside.GetPositionZ() + 1.f),
        "The selected movement crosses solid geometry");
    MoveAndTick(player, homeInside);
    Require(!player.HasPendingTeleport(), "The owned interior requested an unnecessary transfer");
    MoveAndTick(player, homeOutside);
    if (baseline && (route.Home == 1330 || route.Home == 1331))
    {
        Require(Area(home, homeInside) == Area(home, homeOutside) && !player.HasPendingTeleport() && player.GetMap() == &home,
            "The original level-three area did not reproduce the blocked departure");
        std::cout << "EXPECTED COUNTERFACTUAL map " << route.Home << " retains area " << Area(home, homeOutside)
            << " beyond the Draenor boundary\n";
        return;
    }
    Acknowledge(player, world);
    MoveAndTick(player, inside);
    Acknowledge(player, home);
    Require(home.GetGarrison() == estate, "Re-entry changed the owner or the site level");
    std::cout << "PASS map " << route.Home << " entered, left and re-entered the owner's garrison through native movement\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character schema");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        std::unordered_map<uint32, std::vector<uint32>> mapTiles{{Draenor, {}}};
        for (auto const& route : Routes)
            mapTiles.emplace(route.Home, std::vector<uint32>{});
        static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(mapTiles);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(mapTiles);
        bool const baseline = std::getenv("LEGION_GARRISON_BOUNDARY_BASELINE") != nullptr;
        for (auto const& route : Routes)
            Check(route, baseline, true);
        Check(Routes.front(), baseline, false);
        Check(Routes.back(), baseline, false);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
