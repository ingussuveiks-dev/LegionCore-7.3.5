#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"
#include "SpellPackets.h"
#include "Vehicle.h"

#include <fstream>

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 29827, Kiryn = 55180, Source = 55674, VehicleEntry = 55676;
constexpr uint64 KirynSpawn = 369648, SourceSpawn = 14672490;
constexpr uint32 Nibstabber = 55701, Gutripper = 55707;

void LoadAcidRain(bool baseline)
{
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29815,29827) ORDER BY ID");
    LoadBarrensQuests(query.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE acid_rain_creature LIKE legion_world.creature");
    WorldDatabase.DirectExecute("INSERT INTO acid_rain_creature SELECT * FROM legion_world.creature WHERE guid IN(369648,14672490)");
    WorldDatabase.DirectExecute("ALTER TABLE acid_rain_creature RENAME TO creature");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=29827");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=29827");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=55676");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template WHERE entry=55676 OR ScriptName LIKE 'npc_arboretum_%'");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(55674,55676)");
        WorldDatabase.DirectExecute("ALTER TABLE npc_spellclick_spells ADD PRIMARY KEY(npc_entry,spell_id)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(104364,104464,104527) OR ScriptName LIKE 'spell_arboretum_%'");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "Expected the actual Acid Rain migration");
        std::string sql, line;
        while (std::getline(input, line))
            if (line.rfind("--", 0) != 0)
                sql += line + '\n';
        for (unsigned pass = 0; pass < 2; ++pass)
        {
            std::istringstream commands(sql);
            for (std::string command; std::getline(commands, command, ';');)
                if (command.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(command.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    if (!baseline)
    {
        using ScriptNames = std::remove_const_t<std::remove_reference_t<decltype(sObjectMgr->GetAllScriptNames())>>;
        const_cast<ScriptNames&>(sObjectMgr->GetAllScriptNames()).clear();
        sObjectMgr->LoadScriptNames();
        sObjectMgr->LoadCreatureTemplates();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_the_jade_forest();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    auto largestGuid = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
    Require(bool(largestGuid), "The Acid Rain creature GUID range is missing");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, largestGuid->Fetch()[0].GetUInt64() + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
}

Creature& PlacedActor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Wrong Jade Forest creature placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    if (!actor)
    {
        auto cell = Trinity::ComputeCellCoord(placement->posX, placement->posY);
        auto ids = sObjectMgr->GetCellObjectGuids(map.GetId(), map.GetSpawnMode(), cell.GetId());
        std::cerr << "Missing entry=" << entry << " spawn=" << spawn << " at " << placement->posX << ' ' << placement->posY
            << " indexed=" << (ids && ids->creatures.count(spawn)) << " mask=" << placement->spawnMask
            << " teeming=" << placement->isTeemingSpawn << " pool=" << placement->pool << " event=" << placement->gameEvent << '\n';
    }
    Require(actor, "The actor did not enter its original grid");
    return *actor;
}

void CheckAcidRain()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    LoadAcidRain(baseline);
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto& kiryn = PlacedActor(map, Kiryn, KirynSpawn);
    auto& source = PlacedActor(map, Source, SourceSpawn);
    auto session = new WorldSession(0, "Acid Rain probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2877131, kiryn.GetPosition());
    player.GetMotionMaster()->Initialize();
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(80);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(29815);
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    player.SetPhaseId({819}, true);

    auto click = [&]
    {
        Move(player, source.GetPosition());
        WorldPackets::Spells::SpellClick board{WorldPacket(CMSG_SPELL_CLICK)};
        board.SpellClickUnitGuid = source.GetGUID();
        session->HandleSpellClick(board);
        Tick(player, 500);
    };
    click();
    Require(!player.GetVehicle(), "The gyrocopter admitted a player without an active quest");
    Move(player, kiryn.GetPosition());
    Accept(player, kiryn, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Kiryn's original quest offer failed");
    click();
    auto flight = player.GetVehicleCreatureBase();
    if (baseline)
    {
        Require(!flight, "The original gyrocopter unexpectedly boarded the player");
        std::cout << "EXPECTED COUNTERFACTUAL: parked gyrocopter does not board after real quest acceptance.\n";
        return;
    }
    Require(flight && flight->GetEntry() == VehicleEntry && flight->GetVehicleKit()->GetPassenger(1) == &player &&
        flight->HasQuestObjectScope() && flight->HasSpell(104463) && flight->HasSpell(104527),
        "The original takeoff did not issue a scoped flight and both vehicle spells");
    Require(player.GetUnitBeingMoved() == flight, "The original seat did not give the rider the vehicle cast bar");
    flight->AI()->UpdateAI(1500);
    Require(!flight->movespline->Finalized(), "Boarding did not start its flight movement");

    auto hit = [&](Creature& target, uint32 barSpell)
    {
        Position const next = target.GetNearPosition(7.f, 0.f);
        map.CreatureRelocation(flight, next.GetPositionX(), next.GetPositionY(), next.GetPositionZ() + 8.f, next.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        flight->GetVehicleKit()->RelocatePassengers();
        if (barSpell)
        {
            WorldPackets::Spells::CastSpell weapon{WorldPacket(CMSG_CAST_SPELL)};
            weapon.Cast.SpellID = barSpell;
            if (barSpell == 104463)
            {
                weapon.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
                weapon.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target.GetPosition()};
            }
            session->HandleCastSpellOpcode(weapon);
        }
        else
            Require(player.CastSpell(target.GetPosition(), 104464, true) == SPELL_CAST_OK, "The original weapon impact cast failed");

        for (unsigned tick = 0; tick != 100 && target.IsAlive(); ++tick)
        {
            flight->Unit::Update(30);
            player.Unit::Update(30);
        }
        if (target.IsAlive())
            std::cerr << "Hit failure entry=" << target.GetEntry() << " spawn=" << target.GetDBTableGUIDLow() << " spell=" << barSpell
                << " health=" << target.GetHealth() << " dist=" << flight->GetExactDist(&target) << " los=" << flight->IsWithinLOSInMap(&target)
                << " pilot=" << (flight->GetVehicleKit()->GetPassenger(1) == &player) << '\n';
        Require(!target.IsAlive(), "The actual weapon effect did not kill a valid Hozen target");
        Tick(player, 100);
    };

    auto collect = [&](uint32 entry)
    {
        auto placements = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=870 AND id=%u ORDER BY guid", entry);
        Require(bool(placements), "No matching live Hozen placements");
        uint32 count = 0;
        std::vector<uint64> spawns;
        do { spawns.push_back(placements->Fetch()[0].GetUInt64()); } while (placements->NextRow());
        std::vector<Creature*> targets;
        for (auto spawn : spawns)
            targets.push_back(&PlacedActor(map, entry, spawn));
        for (; count < 25; ++count)
        {
            auto& target = *targets[count % targets.size()];
            if (!target.IsAlive())
            {
                // Skip the elapsed wait while retaining the creature's native corpse and respawn transitions.
                target.Respawn(true, 0);
                target.Respawn(false);
            }
            Require(target.IsAlive(), "A target did not respawn in the test");
            hit(target, count == 0 && entry == Gutripper ? 104463 : count == 24 && entry == Nibstabber ? 104527 : 0);
            Require(player.GetQuestObjectiveData(QuestId, entry) == int32(count + 1), "An actual Hozen death did not award one correct credit");
        }
    };
    collect(Gutripper);
    collect(Nibstabber);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The two real 25-kill objectives did not complete Acid Rain");
    for (unsigned tick = 0; tick != 1500 && player.GetVehicle(); ++tick)
    {
        flight->Unit::Update(30);
        flight->AI()->UpdateAI(30);
        map.MoveAllCreaturesInMoveList();
        player.Unit::Update(30);
    }
    Require(!player.GetVehicle() && !player.HasAura(104364), "The flight did not clear the rider and its visual aura");
    Move(player, kiryn.GetPosition());
    Reward(player, kiryn, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "Kiryn did not issue the ordinary quest reward");
    std::cout << "PASS Acid Rain: native boarding, both vehicle spells, real Hozen deaths and Kiryn reward.\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAcidRain, false); }
