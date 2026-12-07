#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipDef.h"
#include "MoveSpline.h"
#include "TanaanSignalFlight.h"
#include "Vehicle.h"

void AddSC_wod_tanaan_jungle();

namespace
{
using namespace TanaanSignalFlight;

void LoadFlight()
{
    LoadBarrensQuests(
#include "NativeTanaanSignalFlight.inc"
        , 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(299486,910969)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original NPC text");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_tanaan_jungle();
    sScriptMgr->SwapScriptContext(true);
}

void OpenMachine(LootPlayer& player, Creature const& machine)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = machine.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void SelectFlight(LootPlayer& player, Creature const& machine)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = machine.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckRideCleanup(Map& map, ObjectGuid guid, LootPlayer& player)
{
    auto summons = player.GetSummonList(Ride);
    for (uint32 elapsed = 0; elapsed < 6000 && !summons->empty(); elapsed += 100)
    {
        if (auto ride = map.GetCreature(guid))
            ride->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
    Require(summons->empty() && !map.GetCreature(guid), "The flight retained the summoned machine after dismount");
}

void CheckFlight()
{
    LoadFlight();
    auto placement = sObjectMgr->GetCreatureData(ParkedSpawn);
    if (std::getenv("TANAAN_FLIGHT_BASELINE"))
    {
        auto templateIt = sObjectMgr->GetCreatureTemplate(Ride);
        Require(!placement && templateIt && !templateIt->VehicleId, "The missing parked machine and seat were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Lion's Watch had no parked machine and the native ride had no seat\n";
        return;
    }
    Require(placement && placement->id == ParkedMachine, "The parked machine placement is missing");
    Require(Path < sTaxiPathNodesByPath.size() && sTaxiPathNodesByPath[Path].size() == 7,
        "The native seven-point flight path is missing");
    auto const& path = sTaxiPathNodesByPath[Path];
    Require(sVehicleStore.LookupEntry(261), "The flight lost its original vehicle kit");

    Map map(MapId, 942, 0, DIFFICULTY_NONE);
    map.LoadGrid(placement->posX, placement->posY);
    auto machine = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, ParkedMachine, ParkedSpawn));
    Require(machine && machine->IsAlive(), "The parked machine did not publish");
    float z = map.GetHeight(machine->GetPositionX(), machine->GetPositionY(), machine->GetPositionZ() + 6.0f, true, 12.0f);
    std::cout << "SITE Lion's Watch floor " << z << ", machine height " << machine->GetPositionZ() << '\n';
    Require(std::abs(z - machine->GetPositionZ()) < 2.0f, "The parked machine is not at the ground surface");

    LootPlayer player(KeepSession(map, "Tanaan flight rider"), map, 2804400, machine->GetPosition());
    LootPlayer horde(KeepSession(map, "Tanaan flight outsider"), map, 2804401, machine->GetPosition());
    LootPlayer second(KeepSession(map, "Tanaan flight partner"), map, 2804402, machine->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(second, RACE_HUMAN);
    for (auto member : {&player, &horde, &second})
        member->SetLevel(100);

    OpenMachine(player, *machine);
    SelectFlight(player, *machine);
    Require(!player.canSeeOrDetect(machine) && player.GetSummonList(Ride)->empty(), "An unrewarded player could see or use the machine");
    for (auto member : {&player, &horde, &second})
        const_cast<RewardedQuestSet&>(member->getRewardedQuests()).insert(QuestId);
    OpenMachine(horde, *machine);
    SelectFlight(horde, *machine);
    Require(!horde.canSeeOrDetect(machine) && horde.GetSummonList(Ride)->empty(), "A Horde player could use the machine");

    SelectFlight(player, *machine);
    Require(player.GetSummonList(Ride)->empty(), "A selection without the machine menu started a flight");
    OpenMachine(player, *machine);
    Require(player.PlayerTalkClass->GetGossipOptionAction(0) == Board, "The machine did not offer its flight");
    Move(player, Position(machine->GetPositionX() + 40.0f, machine->GetPositionY(), machine->GetPositionZ()));
    SelectFlight(player, *machine);
    Require(player.GetSummonList(Ride)->empty(), "The flight started remotely");
    Move(player, machine->GetPosition());
    OpenMachine(player, *machine);
    SelectFlight(player, *machine);
    auto summons = player.GetSummonList(Ride);
    Require(summons->size() == 1, "The native summon did not create one personal flight");
    auto guid = summons->front();
    auto ride = map.GetCreature(guid);
    Require(ride && ride->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon && ride->GetVehicleKit(),
        "The summoned machine lost its native spell or vehicle kit");
    second.CastSpell(ride, Board, true);
    Require(!second.GetVehicleBase(), "Another Alliance player boarded the owner's flight");
    for (uint32 elapsed = 0; elapsed < 3000 && player.GetVehicleBase() != ride; elapsed += 100)
    {
        player.Unit::Update(100);
        ride->Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    Require(ride->GetVehicleKit()->GetPassenger(0) == &player && player.GetVehicleBase() == ride,
        "The native ride aura did not seat the owner");
    OpenMachine(player, *machine);
    SelectFlight(player, *machine);
    Require(summons->size() == 1, "A second selection duplicated the occupied ride");

    auto midpoint = path[3]->Loc;
    auto destination = path.back()->Loc;
    bool passedCenter = false;
    for (uint32 elapsed = 0; player.GetVehicleBase() == ride && elapsed < 120000; elapsed += 100)
    {
        player.Unit::Update(100);
        ride->Update(100);
        map.MoveAllCreaturesInMoveList();
        if (ride->GetExactDist(midpoint.X, midpoint.Y, midpoint.Z) < 8.0f)
            passedCenter = true;
    }
    std::cout << "SITE flight end ride=" << ride->GetPositionX() << ',' << ride->GetPositionY() << ',' << ride->GetPositionZ()
        << " rider dist=" << player.GetExactDist(destination.X, destination.Y, destination.Z)
        << " seated=" << bool(player.GetVehicleBase()) << " midpoint=" << passedCenter << '\n';
    Require(passedCenter && !player.GetVehicleBase() && player.GetExactDist(destination.X, destination.Y, destination.Z) < 4.0f,
        "The real flight did not follow its client path and dismount at the Throne");
    CheckRideCleanup(map, guid, player);

    for (uint32 attempt = 0; attempt < 2; ++attempt)
    {
        OpenMachine(second, *machine);
        SelectFlight(second, *machine);
        auto ownSummons = second.GetSummonList(Ride);
        Require(ownSummons->size() == 1, "A second eligible passenger could not start a flight");
        auto otherRide = map.GetCreature(ownSummons->front());
        Require(otherRide && otherRide->GetGUID() != guid, "The second passenger did not get a separate vehicle");
        for (uint32 elapsed = 0; elapsed < 3000 && second.GetVehicleBase() != otherRide; elapsed += 100)
        {
            second.Unit::Update(100);
            otherRide->Update(100);
            map.MoveAllCreaturesInMoveList();
        }
        Require(second.GetVehicleBase() == otherRide, "The second passenger's flight did not board");
        auto otherGuid = otherRide->GetGUID();
        second.ExitVehicle();
        CheckRideCleanup(map, otherGuid, second);
        Require(!second.GetVehicleBase() && second.GetExactDist(machine) < 5.0f,
            "Leaving the seat did not clean up at Lion's Watch for a retry");
    }
    std::cout << "PASS Alliance gossip, native summon and personal seat, seven-point flight and dismount at the Throne\n";
    std::cout << "PASS independent passenger, early dismount cleanup and retry at Lion's Watch\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFlight, false); }
