#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "Transport.h"

namespace
{
constexpr uint32 Deepholm = 646, PassengerMap = 747, Gunship = 204018, Path = 2222;
constexpr uint32 CaptainLog = 26246, Diplomacy = 26247, Crew = 26248, Cabin = 26249, Prisoner = 26250, Saboteurs = 26251;
constexpr uint32 Maruut = 43065, Mylra = 42684;
constexpr ObjectGuid::LowType ShipSpawn = 27, MaruutSpawn = 154607, MylraSpawn = 354084;

void CheckGunshipPath()
{
    Require(Path < sTaxiPathNodesByPath.size(), "The native taxi catalog lacks path 2222");
    auto const& path = sTaxiPathNodesByPath[Path];
    Require(path.size() == 18 && std::all_of(path.begin(), path.end(), [](auto node)
        { return node && node->ContinentID == Deepholm; }), "Gunship route 2222 did not match the Legion client");
}

void CheckDeckPosition(Transport& ship, Creature& passenger)
{
    auto offset = passenger.m_movementInfo.transport.Pos;
    float x = offset.GetPositionX(), y = offset.GetPositionY(), z = offset.GetPositionZ(), o = offset.GetOrientation();
    ship.CalculatePassengerPosition(x, y, z, &o);
    Require(passenger.GetTransport() == &ship && passenger.m_movementInfo.transport.Guid == ship.GetGUID() &&
        passenger.GetExactDist(x, y, z) < .05f && passenger.GetHomePosition().GetExactDist(x, y, z) < .05f,
        "The NPC or its home position was not transformed from the deck to the world");
}

void MoveOnDeck(LootPlayer& player, Transport& ship, Position const& offset)
{
    auto movement = player.m_movementInfo;
    movement.Guid = player.GetGUID();
    movement.transport.Guid = ship.GetGUID();
    movement.transport.Pos = offset;
    movement.transport.MoveTime = ship.GetPathProgress();
    float x = offset.GetPositionX(), y = offset.GetPositionY(), z = offset.GetPositionZ(), o = offset.GetOrientation();
    ship.CalculatePassengerPosition(x, y, z, &o);
    Require(ship.m_model && ship.m_model->isCollisionEnabled(), "The original gunship collision model was missing");
    float floor = ship.m_model->getHeight(x, y, z + 1.f, 3.f, ship.GetPhases(), false);
    Require(std::isfinite(floor) && std::abs(floor - z) < 1.f, "The original upper deck did not support Mylra's visitor");
    movement.Pos.Relocate(x, y, floor, o);
    z = floor;
    ship.CalculatePassengerOffset(x, y, z, &o);
    movement.transport.Pos.Relocate(x, y, z, o);
    player.GetSession()->HandleMovementOpcode(CMSG_MOVE_HEARTBEAT, movement);
    Require(player.GetTransport() == &ship && ship.GetPassengers().count(&player) && player.GetExactDist(movement.Pos) < .05f,
        "The original movement handler did not board the player");
}

void CheckDiplomacy()
{
    auto spawn = WorldDatabase.PQuery("SELECT guid FROM transports WHERE entry=%u", Gunship);
    auto passenger = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=%u AND id=%u", PassengerMap, Mylra);
    if (std::getenv("JEWEL_ORDER_BASELINE"))
    {
        Require(!spawn && !passenger, "The original gunship or its quest receiver unexpectedly existed");
        std::cout << "EXPECTED COUNTERFACTUAL: no continent gunship placement and no Mylra on map 747\n";
        return;
    }
    Require(spawn && spawn->GetRowCount() == 1 && spawn->Fetch()[0].GetUInt64() == ShipSpawn &&
        passenger && passenger->GetRowCount() == 1 && passenger->Fetch()[0].GetUInt64() == MylraSpawn,
        "The gunship must have one continent placement and one original Mylra");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID BETWEEN 26246 AND 26251");
    LoadBarrensQuests(sql.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(154607,354084)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 26246 AND 26251");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 26246 AND 26251");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146900000);
    ObjectAccessor::SetGuidSize(HighGuid::Transport, ShipSpawn + 1);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    CheckGunshipPath();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=204018");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sTransportMgr->LoadTransportTemplates();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Deepholm,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    LoadGameObjectModelList(sWorld->GetDataPath());
    auto map = std::make_unique<Map>(Deepholm, 422, 0, DIFFICULTY_NONE);
    auto maruutSpawn = sObjectMgr->GetCreatureData(MaruutSpawn);
    Require(maruutSpawn && maruutSpawn->id == Maruut, "The original Maruut spawn was missing");
    map->LoadGrid(maruutSpawn->posX, maruutSpawn->posY);
    auto maruut = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(Deepholm, Maruut, MaruutSpawn));
    Require(maruut, "The Temple could not load Maruut");

    auto ship = sTransportMgr->CreateTransport(Gunship, ShipSpawn, map.get());
    Require(ship && ship->GetGOInfo()->GetSpawnMap() == PassengerMap && ship->GetTransportPeriod() > 0 &&
        map->GetTransport(ship->GetGUID()) == ship, "The native continent transport factory did not create the ship");
    map->LoadGrid(ship->GetPositionX(), ship->GetPositionY());
    if (ship->_staticPassengers.empty())
        ship->LoadStaticPassengers();
    Require(ship->_staticPassengers.size() == 1, "The ship could not load its database-owned passenger");
    auto mylra = (*ship->_staticPassengers.begin())->ToCreature();
    Require(mylra && mylra->GetDBTableGUIDLow() == MylraSpawn && mylra->GetEntry() == Mylra,
        "The ship did not load Stormcaller Mylra");
    if (std::getenv("OPTIONAL_OBJECTIVES_GEOMETRY"))
    {
        Require(mylra->GetExactDist2d(ship) > 400.f, "The original transport unexpectedly transformed the NPC before publication");
        std::cout << "EXPECTED COUNTERFACTUAL: transport NPC initially placed at deck-relative world coordinates\n";
        map->Update(0);
        ship->CleanupsBeforeDelete();
        map->RemoveAllObjectsInRemoveList();
        map->RemoveFromMap(ship, true);
        return;
    }
    CheckDeckPosition(*ship, *mylra);
    map->Update(0);
    Require(mylra->IsInWorld(), "The queued NPC was not published on deck");

    {
        LootPlayer alliance(KeepSession(*map, "Diplomacy Alliance"), *map, 81, maruut->GetPosition());
        LootPlayer horde(KeepSession(*map, "Diplomacy Horde"), *map, 82, maruut->GetPosition());
        PrepareVisitor(alliance, RACE_HUMAN);
        PrepareVisitor(horde, RACE_ORC);
        for (auto player : {&alliance, &horde})
        {
            player->SetLevel(90);
            player->SetPhaseId({1000}, false); // The shared Deepholm phase, without Legion class-hall phasing.
            Accept(*player, *maruut, Diplomacy);
            Require(!player->IsActiveQuest(Diplomacy), "Maruut skipped the Captain's Log requirement");
            const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(CaptainLog);
            Accept(*player, *maruut, Diplomacy);
            Require(player->GetQuestStatus(Diplomacy) == QUEST_STATUS_COMPLETE, "The original objective-free handoff could not start");
            Reward(*player, *mylra, Diplomacy);
            Require(!player->GetQuestRewardStatus(Diplomacy), "Mylra accepted a turn-in from the Temple");

            // The test starts the movement packet on final approach. The game client still supplies the flight and landing.
            Position approach = mylra->GetPosition();
            approach.m_positionZ += 3.f;
            Move(*player, approach);
            Position deck = mylra->m_movementInfo.transport.Pos;
            deck.m_positionX -= 2.f;
            MoveOnDeck(*player, *ship, deck);
            Require(player->canSeeOrDetect(mylra) && player->GetNPCIfCanInteractWith(mylra->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
                "A legitimate passenger could not see or interact with Mylra");
            Accept(*player, *mylra, Crew);
            Accept(*player, *mylra, Cabin);
            Require(!player->IsActiveQuest(Crew) && !player->IsActiveQuest(Cabin), "The ship investigations opened before the handoff");
        }
        auto start = ship->GetPosition();
        for (unsigned i = 0; i < 10; ++i)
        {
            ship->Update(200);
            map->MoveAllCreaturesInMoveList();
        }
        Require(ship->GetExactDist2d(start) > 1.f, "The real gunship did not move along path 2222");
        CheckDeckPosition(*ship, *mylra);
        for (auto player : {&alliance, &horde})
        {
            Require(player->IsWithinDist(mylra, INTERACTION_DISTANCE), "The ship left its rider behind while moving");
            Reward(*player, *mylra, Diplomacy);
            Reward(*player, *mylra, Diplomacy);
            Accept(*player, *mylra, Prisoner);
            Accept(*player, *mylra, Saboteurs);
            Require(!player->IsActiveQuest(Prisoner) && !player->IsActiveQuest(Saboteurs), "Later encounters opened before the crew quest");
            Accept(*player, *mylra, Crew);
            Accept(*player, *mylra, Cabin);
            Require(player->GetQuestRewardStatus(Diplomacy) && player->IsActiveQuest(Crew) && player->IsActiveQuest(Cabin),
                "Mylra did not complete the handoff and admit the next investigations");
            auto movement = player->m_movementInfo;
            movement.transport.Reset();
            player->GetSession()->HandleMovementOpcode(CMSG_MOVE_HEARTBEAT, movement);
            Require(!player->GetTransport() && !ship->GetPassengers().count(player), "Leaving the ship kept a passenger attached");
        }
    }
    ship->UnloadStaticPassengers();
    map->RemoveAllObjectsInRemoveList();
    Require(ship->_staticPassengers.empty(), "The ship still owned a passenger after grid cleanup");
    ship->LoadStaticPassengers();
    Require(ship->_staticPassengers.size() == 1, "The docked passenger did not reload exactly once");
    CheckDeckPosition(*ship, *(*ship->_staticPassengers.begin())->ToCreature());
    map->Update(0);
    ship->CleanupsBeforeDelete();
    map->RemoveAllObjectsInRemoveList();
    map->RemoveFromMap(ship, true);
    std::cout << "PASS original flying gunship, deck passenger placement, real movement and both faction turn-ins\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDiplomacy, false); }
