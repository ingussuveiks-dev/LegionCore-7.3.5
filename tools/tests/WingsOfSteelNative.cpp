#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_azshara();
void AddSC_boss_the_lich_king();

namespace
{
constexpr uint32 Wings = 37139;
constexpr uint32 Gyrocopter = 37145;
constexpr uint32 SlowFall = 12438;
constexpr uint32 Eject = 68576;
constexpr uint32 Spawns[] = {101057, 100004};

struct FlightActor : Creature
{
    FlightActor() : Creature(false) { }
    ~FlightActor()
    {
        if (IsInWorld())
        {
            if (auto* vehicle = GetVehicleKit())
                vehicle->RemoveAllPassengers();
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

void LoadFlights()
{
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(101057,100004)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid IN(101057,100004)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(37139,37145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(37139,37145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(37139,37145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN(37139,37145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=37139");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    if (WorldDatabase.Query("SELECT 1 FROM creature_addon LIMIT 1"))
        sObjectMgr->LoadCreatureAddons();
    if (WorldDatabase.Query("SELECT 1 FROM creature_template_addon LIMIT 1"))
        sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadNPCSpellClickSpells();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckFlights(bool migrated)
{
    auto* wingsRoute = sSmartWaypointMgr->GetPath(Wings);
    auto* gyroRoute = sSmartWaypointMgr->GetPath(Gyrocopter);
    Require(wingsRoute && wingsRoute->size() == 17 && gyroRoute && gyroRoute->size() == 15,
        "The original flight paths did not load");
    WayPoint const& finish = *wingsRoute->at(17);
    Require(finish.id == 17, "The native route ending changed");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    for (uint32 guid : Spawns)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn, "Missing an original flight placement");
        sObjectMgr->RemoveCreatureFromGrid(guid, spawn);
    }
    for (uint32 guid : Spawns)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        map.LoadGrid(spawn->posX, spawn->posY);
    }
    FlightActor wings, gyro;
    Require(wings.LoadCreatureFromDB(Spawns[0], &map, true) && gyro.LoadCreatureFromDB(Spawns[1], &map, true),
        "Could not load both native vehicles");
    auto* wingsAI = CAST_AI(SmartAI, wings.AI());
    Require(wingsAI && wings.GetVehicleKit() && wings.GetVehicleKit()->GetVehicleInfo()->ID == 490 &&
        wings.GetVehicleKit()->GetVehicleInfo()->SeatID[0] == 5466 && gyro.GetVehicleKit() &&
        gyro.GetVehicleKit()->GetVehicleInfo()->ID == 564, "The native flight seats did not load");
    auto* seat = sVehicleSeatStore.LookupEntry(5466);
    Require(seat && !(seat->Flags & VEHICLE_SEAT_FLAG_CAN_CONTROL) && wings.GetVehicleKit()->Seats.size() == 1 &&
        wings.GetVehicleKit()->Seats.count(0) == 1,
        "Wings of Steel must retain the non-controlling passenger seat");

    auto session = [] { return new WorldSession(0, "Wings of Steel native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto const start = wings.GetNearPosition(2.0f, 0.0f);
    LootPlayer first(session(), map, 3713901, start), second(session(), map, 3713902, start);
    for (auto player : {&first, &second})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(16);
        player->InitDisplayIds();
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto click = [](LootPlayer& player, Creature& target)
    {
        WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
        packet.SpellClickUnitGuid = target.GetGUID();
        player.GetSession()->HandleSpellClick(packet);
        Tick(player, 300);
    };
    auto move = [&](LootPlayer& player, Position const& pos)
    {
        map.PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    };
    auto aboard = [&](LootPlayer& rider) { return rider.GetVehicleBase() == &wings && wings.GetVehicleKit()->GetPassenger(0) == &rider; };
    auto tick = [&](uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 50)
        {
            wings.Update(50);
            first.Unit::Update(50);
            second.Unit::Update(50);
            map.MoveAllCreaturesInMoveList();
        }
    };

    wingsAI->MovementInform(POINT_MOTION_TYPE, finish.id);
    click(first, wings);
    Require(aboard(first) && !wings.GetAnyOwner() && wingsAI->GetScript()->GetPathId() == Wings && !first.HasAura(SlowFall),
        "The real boarding did not start the original flight on the non-owner seat");
    LootPlayer* rider = &first;
    if (migrated)
    {
        click(second, wings);
        Require(aboard(first) && !second.GetVehicle(), "A competing click displaced the seated rider");
        first.ExitVehicle();
        Require(!first.GetVehicle() && !first.HasAura(SlowFall), "An early voluntary exit unexpectedly granted the landing aura");
        click(second, wings);
        Require(aboard(second), "A new rider could not enter after a voluntary exit");
        rider = &second;
        rider->ApplySpellImmune(0, IMMUNITY_ID, SlowFall, true);
    }

    for (uint32 elapsed = 0; elapsed < 900000 && aboard(*rider) && wingsAI->GetScript()->GetPathId() == Wings; elapsed += 50)
        tick(50);
    Require(wings.GetExactDist2d(finish.x, finish.y) < 2.0f, "Native motion did not arrive at the authored endpoint");
    if (!migrated)
    {
        Require(!aboard(*rider) && !rider->HasAura(SlowFall), "The old native arrival did not exhibit ejection without Slow Fall");
        throw std::runtime_error("COUNTERFACTUAL: the authored landing ejected the actual seated rider without Slow Fall");
    }

    Require(aboard(*rider) && !rider->HasAura(SlowFall), "A rejected Slow Fall allowed unsafe ejection");
    first.StopMoving();
    move(first, Position(finish.x + 2.0f, finish.y, finish.z, 0.0f));
    Require(first.IsWithinDistInMap(&wings, 6.0f), "The bystander fixture did not reach the landing position");
    click(first, wings);
    Require(aboard(*rider) && !first.GetVehicle(), "A landing-state click displaced the actual rider");
    rider->ApplySpellImmune(0, IMMUNITY_ID, SlowFall, false);
    tick(700);
    Require(!rider->GetVehicle() && !wings.GetVehicleKit()->GetPassenger(0) &&
        rider->HasAura(SlowFall, rider->GetGUID()) && !first.HasAura(SlowFall),
        "The retry did not apply self-cast Slow Fall and natively eject only the actual rider");
    click(first, wings);
    Require(!first.GetVehicle() && !first.HasAura(SlowFall), "Reboarding was allowed during end-of-flight cleanup");
    Require(first.CastSpell(&wings, 46598, true) == SPELL_CAST_OK, "The native ride cast for the late join was rejected");
    Tick(first, 300);
    Require(aboard(first), "The direct native late join did not enter the now-empty seat");
    Require(!wingsAI->GetScript()->GetPathId(), "A native boarding callback after arrival restarted the route");
    tick(500);
    Require(!first.GetVehicle() && first.HasAura(SlowFall, first.GetGUID()),
        "The late native seat join was removed without its own Slow Fall");
    first.RemoveAurasDueToSpell(SlowFall);
    tick(8500);
    Require(wings.IsDespawn(), "The original delayed return did not run after ejection");

    wings.Respawn(false);
    tick(500);
    move(first, start);
    click(first, wings);
    Require(aboard(first) && wingsAI->GetScript()->GetPathId() == Wings, "The native respawn did not restore a new departure");
    first.ExitVehicle();
    move(first, gyro.GetNearPosition(2.0f, 0.0f));
    click(first, gyro);
    Require(first.GetVehicleBase() == &gyro && gyro.GetVehicleKit()->GetPassenger(0) == &first, "The unrelated gyrocopter's native entry changed");
    Require(gyro.CastSpell(&gyro, Eject, true) == SPELL_CAST_OK && !first.GetVehicle() && !first.HasAura(SlowFall),
        "The shared ejection affected the gyrocopter's unrelated behavior");
    std::cout << "PASS native route, real seat, rejected aura hold and retry, actual ejection, competing click, return/respawn and shared ejection.\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int result = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto characters = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            characters.substr(characters.find_last_of(';') + 1) == "fixture_char", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        CharacterDatabase.SetConnectionInfo(characters, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        bool const migrated = sObjectMgr->GetScriptId("npc_wings_of_steel") != 0;
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_boss_the_lich_king();
        if (migrated)
            AddSC_azshara();
        sScriptMgr->SwapScriptContext(true);
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadFlights();
        CheckFlights(migrated);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return result;
}
