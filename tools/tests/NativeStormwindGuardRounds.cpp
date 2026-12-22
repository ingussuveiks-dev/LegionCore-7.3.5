#define IMPOSTER_RETURN_NATIVE_SUPPORT_ONLY
#include "NativeImposterReturn.cpp"
#include "ModelIgnoreFlags.h"
#include "WaypointManager.h"

void AddSC_guards();

namespace
{
struct GuardRound
{
    uint64 Spawn;
    uint32 Path;
    Position Home;
    uint32 SecondPause;
};

constexpr uint32 Entry = 68;
GuardRound const Rounds[] = {
    {265185, 3138550, {-8891.83f, 915.7f, 110.588f}, 38000},
    {265202, 3140150, {-8908.29f, 785.601f, 88.1807f}, 38000},
    {265901, 3143310, {-8640.46f, 479.21f, 102.553f}, 38000},
    {265910, 3142530, {-8698.25f, 476.49f, 95.4213f}, 0},
};
GuardRound const OuterRounds[] = {
    {265245, 3140480, {-8824.81f, 683.625f, 97.1527f}, 38000},
    {265335, 3137580, {-8653.88f, 846.043f, 97.0388f}, 38000},
    {265759, 3146300, {-8447.56f, 655.849f, 93.387f}, 0},
    {265787, 3144210, {-8510.24f, 525.635f, 98.3494f}, 0},
    {266033, 3141190, {-8738.67f, 580.521f, 97.6671f}, 0},
    {266160, 3140690, {-8664.26f, 739.443f, 96.9903f}, 38000},
};

void LoadRounds(char const* migration, bool outer)
{
    char const* spawns = outer ? "guid IN(265245,265335,265759,265787,266033,266160)" : "guid IN(265185,265202,265901,265910)";
    char const* paths = outer ? "id IN(265245,265335,265759,265787,266033,266160,3137580,3140480,3140690,3141190,3144210,3146300)"
        : "id IN(265185,265202,265901,265910,3138550,3140150,3142530,3143310)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", "entry IN(68,35190)");
    ShadowTable("creature", spawns);
    ShadowTable("creature_addon", spawns);
    ShadowTable("creature_template_addon", "entry=68");
    ShadowTable("waypoint_data", paths);
    ShadowTable("waypoint_data_script", "id<>0 ORDER BY id,point LIMIT 1");
    // The test snapshot predates this live registration in the shared guard loader.
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_orgrimmar_gatekeeper' WHERE entry=35190");
    if (migration)
    {
        ImposterReturnFixture::ReplayMigration(migration);
        ImposterReturnFixture::ReplayMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_guards();
    sScriptMgr->SwapScriptContext(true);
    DisableMgr::LoadDisables();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadCreatureTemplateAddons();
    sWaypointMgr->Load();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
}

void CheckRound(Map& map, GuardRound const& route, bool repaired)
{
    map.LoadGrid(route.Home.GetPositionX(), route.Home.GetPositionY());
    auto* guard = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Entry, route.Spawn));
    Require(guard && guard->AI() && guard->GetZoneId() == 1519 && guard->getFaction() == 11,
        "Expected the original Stormwind guard in its normal zone and faction");
    auto tick = [&]()
    {
        guard->Update(100);
        map.MoveAllCreaturesInMoveList();
    };
    if (!repaired)
    {
        Require(guard->GetWaypointPath() == 0, "The baseline already has a guard round");
        for (int step = 0; step < 100; ++step)
            tick();
        Require(guard->GetExactDist2d(&route.Home) < 0.1f, "The unbound baseline did not remain stationary");
        std::cout << "COUNTERFACTUAL guard " << route.Spawn << " stays at its spawn\n";
        return;
    }

    auto const* points = sWaypointMgr->GetPath(route.Path);
    Require(points && points->size() == 4 && guard->GetWaypointPath() == route.Path &&
        guard->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE,
        "The restored guard did not select its archival route");
    WaypointData const& first = points->at(1);
    WaypointData const& second = points->at(3);
    Require(first.delay == 38000 && second.delay == route.SecondPause, "Unexpected archival pause at the guard stops");
    map.LoadGrid(first.x, first.y);
    map.LoadGrid(second.x, second.y);
    for (int step = 0; step <= 20; ++step)
    {
        float const fraction = step / 20.0f;
        float const x = first.x + (second.x - first.x) * fraction;
        float const y = first.y + (second.y - first.y) * fraction;
        float const z = first.z + (second.z - first.z) * fraction;
        float const floor = map.GetHeight({}, x, y, z + 2.0f, true, 6.0f);
        if (std::abs(floor - z) > 1.5f)
        {
            std::cout << "POINT guard " << route.Spawn << " segment=" << step << " pathZ=" << z << " floorZ=" << floor << '\n';
            Require(false, "The straight archival leg is not supported by the extracted 7.3.5 map");
        }
    }
    Require(map.isInLineOfSight(first.x, first.y, first.z + 1.5f, second.x, second.y, second.z + 1.5f, {},
        VMAP::ModelIgnoreFlags::Nothing), "The archival route crosses a solid obstacle");

    bool sawFirst = false;
    bool sawSecond = false;
    bool roundTrip = false;
    uint32 firstWait = 0;
    uint32 secondWait = 0;
    for (int step = 0; step < 1550 && !roundTrip; ++step)
    {
        tick();
        bool const atFirst = guard->GetExactDist(first.x, first.y, first.z) < 0.75f;
        bool const atSecond = guard->GetExactDist(second.x, second.y, second.z) < 0.75f;
        if (atFirst && guard->GetCurrentWaypointID() == 1)
        {
            if (sawSecond && firstWait >= 35000 && secondWait + 3000 >= route.SecondPause)
                roundTrip = true;
            sawFirst = true;
            firstWait += 100;
        }
        if (sawFirst && atSecond && guard->GetCurrentWaypointID() >= 2)
        {
            sawSecond = true;
            secondWait += 100;
        }
    }
    std::cout << "POINT guard " << route.Spawn << " firstWait=" << firstWait << " secondWait=" << secondWait
        << " returned=" << roundTrip << '\n';
    Require(roundTrip && !guard->getVictim(), "Guard failed to complete its movement round and archival pauses");
    std::cout << "PASS guard " << route.Spawn << " followed both stops and returned after its archival pauses\n";
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        SetUnhandledExceptionFilter(CrashTrace);
        auto const* migration = std::getenv("LEGION_STORMWIND_GUARD_ROUNDS_MIGRATION");
        bool const outer = std::getenv("LEGION_STORMWIND_OUTER_ROUNDS") != nullptr;
        LoadRounds(migration, outer);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        auto check = [&](auto const& routes)
        {
            for (auto const& route : routes)
                CheckRound(map, route, migration != nullptr);
        };
        if (outer)
            check(OuterRounds);
        else
            check(Rounds);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
