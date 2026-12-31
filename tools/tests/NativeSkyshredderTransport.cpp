#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "GameObjectModel.h"
#include "SpellPackets.h"
#include "Transport.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 Skyshredder = 207227, ShipPath = 2600, Deck = 765, Turret = 49135, OffTheWall = 28591;
constexpr uint32 AllianceCannon = 207277, CannonSpawn = 540902, ShipSpawn = 26;
constexpr uint64 FirstTurret = 11800235;

void LoadSkyshredder(char const* migration)
{
    std::string const quests = "(28589,28590,28591,28593,28594,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Skyshredder requires private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "map=765 OR guid IN(153270,153905,153906)");
    shadow("gameobject", "map=765 OR id=207277");
    shadow("gameobject_template", "entry IN(207227,207263,207277)");
    shadow("npc_spellclick_spells", "npc_entry=49135");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR "
        "(SourceTypeOrReferenceId=18 AND SourceGroup=49135 AND SourceEntry=57346)");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry=1554");
    shadow("transports", "entry=207227 OR guid=26");
    if (migration)
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged Skyshredder migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }

    // Transport-local coordinates have no standalone area. Supply the attack area's metadata
    // inside the private shadows so the test loaders can keep their read-only database session.
    WorldDatabase.DirectExecute("UPDATE creature SET zoneId=4922, areaId=5140 WHERE map=765");
    WorldDatabase.DirectExecute("UPDATE gameobject SET zoneId=4922, areaId=5140 WHERE map=765");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 16, 50242);
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {Deck, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    LoadMulgoreActors(false);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11800300);
    ObjectAccessor::SetGuidSize(HighGuid::Transport, ShipSpawn + 1);
    HashMapHolder<GameObject>::SetSize(25174000);
    sObjectMgr->LoadNPCSpellClickSpells();
    sConditionMgr->LoadConditions();
    sTransportMgr->LoadTransportTemplates();
}

void MoveOnSkyshredder(LootPlayer& player, Transport& ship, Position offset)
{
    auto movement = player.m_movementInfo;
    movement.Guid = player.GetGUID();
    movement.transport.Guid = ship.GetGUID();
    movement.transport.MoveTime = ship.GetPathProgress();
    float x = offset.GetPositionX(), y = offset.GetPositionY(), z = offset.GetPositionZ(), o = offset.GetOrientation();
    ship.CalculatePassengerPosition(x, y, z, &o);
    auto const floor = ship.m_model->getHeight(x, y, z + 1.0f, 4.0f, ship.GetPhases(), false);
    Require(std::isfinite(floor) && std::abs(floor - z) < 2.f, "The original collision shape must support a passenger at the deck entrance");
    Move(player, {x, y, floor + 1.f, o});
    movement.Pos.Relocate(x, y, floor, o);
    z = floor;
    ship.CalculatePassengerOffset(x, y, z, &o);
    movement.transport.Pos.Relocate(x, y, z, o);
    player.GetSession()->HandleMovementOpcode(CMSG_MOVE_HEARTBEAT, movement);
    Require(player.GetTransport() == &ship && ship.GetPassengers().count(&player), "The native movement packet must register the real deck");
}

void ClickTurret(LootPlayer& player, Creature& turret)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = turret.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    player.Unit::Update(200);
    turret.Update(200);
}

void CheckSkyshredder()
{
    char const* migration = std::getenv("LEGION_TWILIGHT_COLLECTION_MIGRATION");
    LoadSkyshredder(migration);
    auto const route = sTransportMgr->GetTransportTemplate(Skyshredder);
    Require(route && !route->inInstance && ShipPath < sTaxiPathNodesByPath.size() && sTaxiPathNodesByPath[ShipPath].size() == 12,
        "The moving Skyshredder must retain its authored 12-node world path");
    auto const row = WorldDatabase.Query("SELECT guid FROM transports WHERE entry=207227");
    if (!migration)
    {
        Require(!row && !sObjectMgr->GetGOData(CannonSpawn), "The baseline must lack both the moving transport and the original cannon");
        std::cout << "PASS expected counterfactual: native Skyshredder route had no moving spawn" << std::endl;
        return;
    }

    Require(row && row->GetRowCount() == 1 && row->Fetch()[0].GetUInt64() == ShipSpawn, "The original Skyshredder must spawn exactly once");
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& captain = *Spawn(map, 48993, 153270);
    auto& patchAtShore = *Spawn(map, 49000, 153906);
    auto& cannon = CollectionSource(map, CannonSpawn);
    Require(cannon.GetEntry() == AllianceCannon && cannon.GetAreaId() == 5140, "Fargo's original cannon must appear in Highbank");
    auto* ship = sTransportMgr->CreateTransport(Skyshredder, ShipSpawn, &map);
    Require(ship && ship->GetGOInfo()->GetSpawnMap() == Deck && ship->GetTransportPeriod() > 0 &&
        ship->m_model && ship->m_model->isCollisionEnabled(), "The real route must create its original moving deck geometry");
    map.LoadGrid(ship->GetPositionX(), ship->GetPositionY());
    if (ship->_staticPassengers.empty())
        ship->LoadStaticPassengers();
    map.Update(0);
    Require(ship->_staticPassengers.size() == 32, "All original deck actors, Patch and the crate must be on the transport");
    Creature* turret = nullptr;
    Creature* patch = nullptr;
    for (auto* object : ship->_staticPassengers)
        if (auto* creature = object->ToCreature())
        {
            if (creature->GetDBTableGUIDLow() == FirstTurret)
                turret = creature;
            if (creature->GetDBTableGUIDLow() == 153905)
                patch = creature;
        }
    Require(turret && turret->GetEntry() == Turret && turret->GetVehicleKit() && turret->GetTransport() == ship,
        "The original turret must ride the transport with its native vehicle");
    Require(patch && patch->GetEntry() == 49378 && patch->GetTransport() == ship && patch->hasInvolvedQuest(28590) &&
        patch->hasQuest(OffTheWall) && !patch->hasQuest(28593) && !patch->hasQuest(28594) &&
        patchAtShore.hasQuest(28593) && patchAtShore.hasQuest(28594),
        "Only the airborne Patch should handle Reprisal and the turret assignment");

    {
        LootPlayer horde(KeepSession(map, "Skyshredder gunner"), map, 361475, captain.GetPosition());
        LootPlayer alliance(KeepSession(map, "Skyshredder Alliance visitor"), map, 361476, captain.GetPosition());
        PrepareVisitor(horde, RACE_ORC);
        PrepareVisitor(alliance, RACE_HUMAN);
        for (auto* visitor : {&horde, &alliance})
        {
            visitor->SetLevel(85);
            visitor->GetSession()->SetServerControlledPlayer();
        }
        Position turretPosition = turret->m_movementInfo.transport.Pos;
        turretPosition.m_positionY -= 0.6f;
        MoveOnSkyshredder(alliance, *ship, turretPosition);
        ClickTurret(alliance, *turret);
        Require(!alliance.GetVehicle(), "The Alliance must not board the original Horde quest turret");
        MoveOnSkyshredder(horde, *ship, turretPosition);
        ClickTurret(horde, *turret);
        Require(!horde.GetVehicle(), "A Horde visitor without the actual quest must not board a turret");
        ship->RemovePassenger(&horde);
        horde.SetRewardedQuest(28589);
        VisitMulgore(horde, captain);
        Accept(horde, captain, 28590);
        Require(horde.GetQuestStatus(28590) == QUEST_STATUS_COMPLETE, "Captain Krazz must still offer the delivery to Patch");
        Reward(horde, *patch, 28590);
        Require(!horde.GetQuestRewardStatus(28590), "The distant deck receiver must not reward Reprisal");
        auto patchPosition = patch->m_movementInfo.transport.Pos;
        patchPosition.m_positionY -= 0.6f;
        MoveOnSkyshredder(horde, *ship, patchPosition);
        Reward(horde, *patch, 28590);
        Require(horde.GetQuestRewardStatus(28590), "The genuine deck receiver must reward Reprisal");
        Accept(horde, *patch, OffTheWall);
        Require(horde.IsActiveQuest(OffTheWall), "The original Off The Wall quest must be active");
        MoveOnSkyshredder(horde, *ship, turretPosition);
        ClickTurret(horde, *turret);
        Require(turret->GetVehicleKit()->GetPassenger(0) == &horde, "The actual deck turret must board an eligible quester");
        horde.ExitVehicle();
        ship->RemovePassenger(&horde);
        ship->RemovePassenger(&alliance);
    }
    ship->CleanupsBeforeDelete();
    map.RemoveAllObjectsInRemoveList();
    map.RemoveFromMap(ship, true);
    std::cout << "PASS repaired native moving Skyshredder, original cannon, deck collision, original passengers and turret admission" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSkyshredder, false); }
