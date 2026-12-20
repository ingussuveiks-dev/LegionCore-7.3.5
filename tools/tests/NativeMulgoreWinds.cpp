#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "SmartScriptMgr.h"

void AddSC_mulgore();

namespace
{
constexpr uint32 Earthmother = 23733, Winds = 24215;
constexpr uint32 Water = 49652, SummonEagle = 69340, Eagle = 36790;
constexpr uint32 WindsFocus = 201750, WindsFocusSpawn = 25658792;
constexpr Well Mesa{Winds, Water, SummonEagle, WindsFocus, WindsFocusSpawn, 0};

void LoadWinds(char const* migration)
{
    std::string const quests = "(23733,24215,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(169378,93439)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=25658792");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(201750,202112)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry=69340)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(2940,2956)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(2995,36790) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints SELECT * FROM legion_world.waypoints WHERE entry=36790");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=36790");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(42222,71898)");
    if (migration)
    {
        for (auto const* name : {"creature_template", "gameobject", "gameobject_template", "smart_scripts", "spell_script_names"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Eagle Spirit regression requires isolated world tables");
        }
        // Retain the already installed zone bindings missing from the private snapshot.
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_mulgore_chief_hawkwind' WHERE entry=2981 AND ScriptName=''");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_mulgore_captured_brave' WHERE entry=38345 AND ScriptName=''");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_mulgore_orno_war_dance' WHERE entry=36931 AND ScriptName=''");
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName='go_mulgore_quilboar_cage' WHERE entry=202112 AND ScriptName=''");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 42222,'spell_kyle_lunch' WHERE NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=42222 AND ScriptName='spell_kyle_lunch')");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 71898,'spell_mulgore_funeral_offering' WHERE NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=71898 AND ScriptName='spell_mulgore_funeral_offering')");
        std::ifstream input(migration);
        Require(bool(input), "The staged Winds migration is missing");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 7);
    LoadMulgoreActors();
    HashMapHolder<GameObject>::SetSize(25660000);
    sObjectMgr->LoadNPCSpellClickSpells();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (migration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_mulgore();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

void UpdateFlight(LootPlayer& rider, Map& map, ObjectGuid eagleGuid, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time && map.GetCreature(eagleGuid); elapsed += 100)
    {
        rider.Unit::Update(100);
        if (auto* active = map.GetCreature(eagleGuid))
            active->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void CheckWindsRetry(Map& map, Creature& dyami, Creature& ahmo, GameObject& focus)
{
    LootPlayer rider(KeepSession(map, "Mulgore eagle retry"), map, 361413, dyami.GetPosition());
    PrepareVisitor(rider, RACE_TAUREN);
    rider.SetLevel(6);
    rider.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    rider.GetSession()->SetServerControlledPlayer();
    rider.SetRewardedQuest(Earthmother);
    VisitMulgore(rider, dyami);
    Accept(rider, dyami, Winds);
    VisitMulgore(rider, focus);
    UseTotem(rider, Mesa);
    auto* first = Owned(rider, Eagle);
    Require(first && rider.GetVehicleBase() == first, "The retry fixture must board its own eagle");
    ObjectGuid const firstGuid = first->GetGUID();
    rider.ExitVehicle();
    UpdateFlight(rider, map, firstGuid, 2000);
    Require(!rider.GetVehicleBase() && !Owned(rider, Eagle) && !map.GetCreature(firstGuid), "An interrupted eagle must despawn and relinquish its passenger");

    Abandon(rider, Winds);
    VisitMulgore(rider, dyami);
    Accept(rider, dyami, Winds);
    Require(rider.GetItemCount(Water) == 1, "A fresh accepted attempt must provide a fresh original Water of Vision");
    VisitMulgore(rider, focus);
    UseTotem(rider, Mesa);
    auto* second = Owned(rider, Eagle);
    Require(second && second->GetGUID() != firstGuid && rider.GetVehicleBase() == second, "A reaccepted attempt must board an independent eagle");
    ObjectGuid const secondGuid = second->GetGUID();
    rider.ExitVehicle();
    UpdateFlight(rider, map, secondGuid, 2000);
    Require(!Owned(rider, Eagle) && !rider.GetVehicleBase(), "The second early exit must also leave no owned vehicle");
    VisitMulgore(rider, ahmo);
    Reward(rider, ahmo, Winds);
    Require(rider.GetQuestRewardStatus(Winds), "Ahmo must still accept the original objective-free quest after a player travels on foot");
    std::cout << "PASS interrupted ride cleanup, independent retry and existing on-foot hand-in" << std::endl;
}

void CheckWinds()
{
    char const* migration = std::getenv("LEGION_MULGORE_WINDS_UPDATE");
    LoadWinds(migration);
    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* dyami = Spawn(map, 36803, 169378);
    auto* ahmo = Spawn(map, 36644, 93439);
    auto& focus = FindWell(map, Mesa);

    LootPlayer player(KeepSession(map, "Mulgore eagle rider"), map, 361412, dyami->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(6);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(Earthmother);
    VisitMulgore(player, *dyami);
    Accept(player, *dyami, Winds);
    Require(player.IsActiveQuest(Winds) && player.GetItemCount(Water) == 1, "Dyami must supply the original jar to the accepted rite");
    VisitMulgore(player, *ahmo);
    UseTotem(player, Mesa);
    Require(player.GetItemCount(Water) == 1 && !player.GetVehicleBase(), "Drinking far from the original focus must preserve the jar");
    VisitMulgore(player, focus);
    UseTotem(player, Mesa);
    auto* eagle = Owned(player, Eagle);
    Require(eagle && player.GetVehicleBase() == eagle && eagle->GetVehicleKit()->GetPassenger(0) == &player && !player.GetItemCount(Water),
        "The original summon and seat must carry the actual owner after the original jar was used");
    ObjectGuid const eagleGuid = eagle->GetGUID();
    if (migration)
        Require(focus.isSpawned() && eagle->HasAura(69324), "The placed focus and Spirit Form must accompany the real flight");

    UpdateFlight(player, map, eagleGuid, 180000);
    if (!migration)
    {
        std::cout << "EXPECTED COUNTERFACTUAL the earlier eagle attempted its configured spell zero; after 180 seconds the rider is "
                  << player.GetDistance(ahmo) << " yards from Ahmo, vehicle=" << bool(player.GetVehicleBase()) << std::endl;
        if (player.GetVehicleBase())
            player.ExitVehicle();
        return;
    }
    Require(!player.GetVehicleBase() && !Owned(player, Eagle) && player.GetUnitBeingMoved() == &player && player.GetDistance(ahmo) < 18.0f,
        "The native Eagle Spirit must deliver its actual passenger to Bloodhoof Village and dismount them");
    VisitMulgore(player, *ahmo);
    Reward(player, *ahmo, Winds);
    Require(player.GetQuestRewardStatus(Winds), "Ahmo must issue the reward at the real destination");
    std::cout << "PASS original eagle ride, safe dismount and Ahmo reward" << std::endl;
    CheckWindsRetry(map, *dyami, *ahmo, focus);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWinds, false); }
