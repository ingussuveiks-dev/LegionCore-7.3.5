#define ROCKAWAY_NATIVE_SUPPORT_ONLY
#include "RockawayOffensiveNative.cpp"
#include "AreaTriggerData.h"
#include "LFGMgr.h"

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        sAreaTriggerDataStore->LoadAreaTriggerTeleports();
        sLFGMgr->LoadLFGDungeons();
        sObjectMgr->LoadScenarioData();

        struct Route
        {
            uint32 Dungeon;
            Team Faction;
            Difficulty Mode;
            uint32 Scenario;
        };

        Route const routes[] = {
            {588, ALLIANCE, DIFFICULTY_HC_SCENARIO, 182},
            {652, HORDE, DIFFICULTY_HC_SCENARIO, 239},
            {654, HORDE, DIFFICULTY_N_SCENARIO, 239},
            {655, ALLIANCE, DIFFICULTY_N_SCENARIO, 182},
            {800, ALLIANCE, DIFFICULTY_HC_SCENARIO, 182},
            {815, HORDE, DIFFICULTY_HC_SCENARIO, 239},
            {816, HORDE, DIFFICULTY_N_SCENARIO, 239},
            {817, ALLIANCE, DIFFICULTY_N_SCENARIO, 182},
        };

        bool const baseline = std::getenv("HIGH_SEAS_BASELINE");
        uint32 mismatches = 0;
        for (Route const& route : routes)
        {
            auto const* dungeon = sLFGMgr->GetLFGDungeon(route.Dungeon, route.Faction);
            Require(dungeon && dungeon->id == route.Dungeon && dungeon->map == 1099 && dungeon->difficulty == route.Mode &&
                dungeon->dbc->ScenarioID == route.Scenario && (dungeon->x || dungeon->y || dungeon->z),
                "Missing matching faction, difficulty or entrance in the loaded LFG data");

            auto const* scenario = sObjectMgr->GetScenarioOnMap(dungeon->map, dungeon->difficulty, route.Faction,
                CLASS_SHAMAN, dungeon->id);
            uint32 const effective = scenario ? scenario->ScenarioID : dungeon->dbc->ScenarioID;
            if (effective != route.Scenario)
                ++mismatches;
            std::cout << "LFG " << route.Dungeon << " scenario " << effective << " expected " << route.Scenario << '\n';
        }

        Require(baseline ? mismatches == 2 : mismatches == 0, "Unexpected faction route count");
        if (baseline)
            std::cout << "EXPECTED COUNTERFACTUAL two Heroic LFG entries resolve to the opposite faction\n";
        else
            std::cout << "PASS all eight faction/difficulty/LFG entry routes use their native scenario\n";
        WorldDatabase.Close();
        HotfixDatabase.Close();
        MySQL::Library_End();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
