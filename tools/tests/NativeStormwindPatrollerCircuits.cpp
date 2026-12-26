#define IMPOSTER_RETURN_NATIVE_SUPPORT_ONLY
#include "NativeImposterReturn.cpp"
#include "ModelIgnoreFlags.h"
#include "MoveSpline.h"
#include "WaypointManager.h"

void AddSC_guards();

namespace
{
constexpr uint32 Entry = 1976;

struct Circuit
{
    uint64 Spawn;
    uint32 Path;
    Position Home;
    std::size_t PointCount;
    uint32 PauseTotal;
};

Circuit const Circuits[] = {
    {265133, 3138060, {-9034.1f, 807.434f, 138.393f}, 14, 32000},
    {265183, 3138400, {-8882.01f, 984.314f, 148.593f}, 12, 28000},
    {265741, 3145080, {-8417.32f, 715.094f, 115.029f}, 12, 36000},
    {266017, 3141220, {-8819.23f, 448.913f, 138.93f}, 12, 31000},
    {266119, 3143460, {-8284.35f, 802.997f, 126.24f}, 16, 11000},
};
Circuit const StairwayCircuit{265144, 3138730, {-9011.56f, 778.205f, 137.193f}, 18, 28000};

void LoadCircuits(char const* migration, bool stairway)
{
    char const* spawns = stairway ? "guid=265144" : "guid IN(265133,265183,265741,266017,266119)";
    char const* paths = stairway ? "id IN(265144,3138730)" :
        "id IN(265133,265183,265741,266017,266119,3138060,3138400,3145080,3141220,3143460)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", "entry IN(1976,35190)");
    ShadowTable("creature", spawns);
    ShadowTable("creature_addon", spawns);
    ShadowTable("creature_template_addon", "entry=1976");
    ShadowTable("waypoint_data", paths);
    ShadowTable("waypoint_data_script", "id<>0 ORDER BY id,point LIMIT 1");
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

void CheckStairwayStops(WaypointPath const& points)
{
    auto hasStop = [&](Position const& position, uint32 duration)
    {
        return std::any_of(points.begin(), points.end(), [&](WaypointData const& point)
        {
            return position.GetExactDist(point.x, point.y, point.z) < 0.02f &&
                std::abs(position.GetOrientation() - point.orientation) < 0.001f && point.delay == duration;
        });
    };
    Require(hasStop({-9016.52f, 790.815f, 138.004f, 5.14872f}, 11000) &&
        hasStop({-8969.11f, 747.618f, 126.193f, 2.87979f}, 17000),
        "The original upper and lower stops must retain their coordinates, facing and waits");
}

void CheckCircuit(Map& map, Circuit const& circuit, bool repaired)
{
    map.LoadGrid(circuit.Home.GetPositionX(), circuit.Home.GetPositionY());
    auto* guard = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Entry, circuit.Spawn));
    Require(guard && guard->AI() && guard->GetZoneId() == 1519 && guard->getFaction() == 11,
        "Expected the original Stormwind City Patroller");
    auto tick = [&]
    {
        guard->Update(100);
        map.MoveAllCreaturesInMoveList();
    };
    auto clearLeg = [&](float x, float y, float z, float nextX, float nextY, float nextZ)
    {
        return map.isInLineOfSight(x, y, z + 1.5f, nextX, nextY, nextZ + 1.5f, guard->GetPhases(), VMAP::ModelIgnoreFlags::Nothing);
    };
    if (circuit.Spawn == StairwayCircuit.Spawn)
    {
        map.LoadGrid(-9005.79f, 771.358f);
        map.LoadGrid(-8979.82f, 751.514f);
        Require(!clearLeg(-9005.79f, 771.358f, 134.272f, -8979.82f, 751.514f, 126.193f),
            "The original direct leg must reproduce the solid obstacle on the extracted map");
    }
    if (!repaired)
    {
        Require(guard->GetWaypointPath() == 0, "The original creature unexpectedly has a path");
        for (int step = 0; step < 100; ++step)
            tick();
        Require(guard->GetExactDist(&circuit.Home) < 0.1f, "The unbound patroller unexpectedly moved");
        std::cout << "COUNTERFACTUAL patroller " << circuit.Spawn << " remains at its spawn\n";
        return;
    }

    auto const* points = sWaypointMgr->GetPath(circuit.Path);
    Require(points && points->size() == circuit.PointCount && guard->GetWaypointPath() == circuit.Path &&
        guard->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE,
        "The original patroller did not load the complete archival path");
    if (circuit.Spawn == StairwayCircuit.Spawn)
        CheckStairwayStops(*points);
    auto const& first = points->front();
    Position const firstPosition{first.x, first.y, first.z};
    Require(circuit.Home.GetExactDist(&firstPosition) < 0.05f, "The rotated archival loop must start at the actual spawn");
    uint32 plannedWait = 0;
    for (auto const& point : *points)
        map.LoadGrid(point.x, point.y);
    for (std::size_t index = 0; index < points->size(); ++index)
    {
        auto const& point = points->at(index);
        auto const& next = points->at((index + 1) % points->size());
        if (!clearLeg(point.x, point.y, point.z, next.x, next.y, next.z))
            throw std::runtime_error("The archived route crosses a solid obstacle after point " + std::to_string(point.id));
        for (int step = 0; step <= 16; ++step)
        {
            float const fraction = step / 16.0f;
            float const x = point.x + (next.x - point.x) * fraction;
            float const y = point.y + (next.y - point.y) * fraction;
            float const z = point.z + (next.z - point.z) * fraction;
            float const floor = map.GetHeight(guard->GetPhases(), x, y, z + 2.0f, true, 6.0f);
            if (std::abs(floor - z) > 1.5f)
                std::cout << "Patroller " << circuit.Spawn << " leg " << point.id << " sample " << step << " z=" << z << " floor=" << floor << '\n';
            Require(std::abs(floor - z) <= 1.5f, "The 7.3.5 map floor must support the archived route");
        }
        plannedWait += point.delay;
    }
    Require(plannedWait == circuit.PauseTotal, "The authored pauses changed");

    std::size_t arrivalCount = 0;
    std::vector<uint32> observedWait(points->size());
    for (int step = 0; step < 3600 && arrivalCount <= points->size(); ++step)
    {
        tick();
        uint32 const index = guard->GetCurrentWaypointID();
        auto const& point = points->at(index);
        if (guard->GetExactDist(point.x, point.y, point.z) > 0.9f)
            continue;
        if (index == arrivalCount % points->size())
            ++arrivalCount;
        if (guard->movespline->Finalized())
            observedWait[index] += 100;
    }
    std::cout << "Patroller " << circuit.Spawn << " arrived at " << arrivalCount << " waypoints\n";
    Require(arrivalCount == points->size() + 1 && !guard->getVictim(), "The patroller must complete and repeat the original loop");
    for (std::size_t index = 0; index < points->size(); ++index)
        Require(observedWait[index] + 200 >= points->at(index).delay, "The patroller left an original stop too early");
    std::cout << "PASS patroller " << circuit.Spawn << " completed the full circuit and its pauses\n";
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* migration = std::getenv("LEGION_STORMWIND_GUARD_ROUNDS_MIGRATION");
        bool const stairway = std::getenv("LEGION_STORMWIND_PATROLLER_STAIRWAY") != nullptr;
        LoadCircuits(migration, stairway);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        if (stairway)
            CheckCircuit(map, StairwayCircuit, migration != nullptr);
        else
            for (auto const& circuit : Circuits)
                try { CheckCircuit(map, circuit, migration != nullptr); }
                catch (std::exception const& error) { std::cerr << "Patroller " << circuit.Spawn << ": " << error.what() << '\n'; status = EXIT_FAILURE; }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
