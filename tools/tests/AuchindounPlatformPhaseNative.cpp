#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#undef DataHeader
#include "../../src/server/scripts/Draenor/Auchindoun/auchindoun.hpp"
#include "CellImpl.h"

void AddSC_instance_auchindoun();

namespace
{
constexpr uint32 AuchindounMap = 1182;
constexpr std::array<uint32, 7> PlatformSpawns{146900165, 146900167, 146900168, 146900169, 146900170, 146900171, 146900174};
constexpr uint32 DuragSpawn = 146900166;

struct FindSpawn
{
    uint32 Spawn;
    Creature* Actor = nullptr;

    void Visit(CreatureMapType& creatures)
    {
        for (Creature* creature : creatures)
            if (creature->GetDBTableGUIDLow() == Spawn)
                Actor = creature;
    }

    template <class Other> void Visit(Other&) {}
};

Creature& LoadActor(InstanceMap& map, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == map.GetId(), "Missing Auchindoun fixture placement");
    map.LoadGrid(placement->posX, placement->posY);
    FindSpawn finder{spawn};
    map.VisitGrid(placement->posX, placement->posY, 8.f, finder);
    Require(finder.Actor, "Auchindoun actor did not load from the original placement");
    return *finder.Actor;
}

void CheckPlatform(Difficulty difficulty)
{
    uint32 const instanceId = 9905060 + 2 * uint32(difficulty);
    std::string completed;
    {
        MapInstanced parent(AuchindounMap, 300);
        InstanceMap map(AuchindounMap, 300, instanceId, difficulty, &parent);
        map.CreateInstanceData(nullptr);
        InstanceScript* script = map.GetInstanceScript();
        Require(script && script->GetBossState(DataBossAzzakael) == NOT_STARTED, "The real Auchindoun instance was not initialized");
        Creature const& durag = LoadActor(map, DuragSpawn);
        auto checkPhase = [&](bool visible)
        {
            Require(durag.GetPhaseMask() == PHASEMASK_NORMAL, "The existing first-platform actor changed phase");
            for (auto spawn : PlatformSpawns)
                Require(durag.InSamePhase(&LoadActor(map, spawn)) == visible, "The final platform has the wrong phase for the encounter state");
        };
        checkPhase(false);
        Require(script->SetBossState(DataBossAzzakael, IN_PROGRESS), "Azzakel could not enter combat");
        Require(script->SetBossState(DataBossAzzakael, FAIL), "Azzakel could not reset after a wipe");
        checkPhase(false);
        Require(script->SetBossState(DataBossAzzakael, IN_PROGRESS), "Azzakel could not start a second attempt");
        Require(script->SetBossState(DataBossAzzakael, DONE), "The Azzakel completion was refused");
        checkPhase(true);
        Require(!script->SetBossState(DataBossAzzakael, DONE), "Repeated completion unexpectedly changed the encounter");
        completed = script->GetSaveData();
    }

    MapInstanced parent(AuchindounMap, 300);
    InstanceMap reloaded(AuchindounMap, 300, instanceId + 1, difficulty, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(AuchindounMap, instanceId + 1, difficulty, 0, completed, 0, true, true);
    Require(save, "The disposable instance save failed");
    reloaded.CreateInstanceData(save);
    InstanceScript* script = reloaded.GetInstanceScript();
    Require(script, "The reloaded Auchindoun script was absent");
    Require(script->GetBossState(DataBossAzzakael) == DONE, "The saved Azzakel completion was lost");
    Creature const& durag = LoadActor(reloaded, DuragSpawn);
    for (auto spawn : PlatformSpawns)
        Require(durag.InSamePhase(&LoadActor(reloaded, spawn)), "A late grid load hid an unlocked platform actor");
    std::cout << "PASS Auchindoun platform phase before Azzakel, after a failed attempt, after victory and after reload, mode "
        << uint32(difficulty) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_instance_auchindoun();
        sScriptMgr->SwapScriptContext(true);
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid BETWEEN 146900165 AND 146900174");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatures();
        std::unordered_map<uint32, std::vector<uint32>> maps{{AuchindounMap, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        for (auto difficulty : {DIFFICULTY_NORMAL, DIFFICULTY_HEROIC, DIFFICULTY_MYTHIC_DUNGEON})
            CheckPlatform(difficulty);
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
