#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipData.h"
#include "MoveSpline.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "PathGenerator.h"
#include "SmartScriptMgr.h"
#include "Vehicle.h"
#include <fstream>

void AddSC_krasarang_campaign_kites();

namespace
{
constexpr uint32 Pandaria = 870;

struct Route
{
    uint32 Quest;
    uint32 Followup;
    uint32 Kite;
    uint32 Path;
    uint32 Receiver;
    uint64 ReceiverSpawn;
    uint8 Race;
};

constexpr std::array<Route, 6> Routes{{
    {32256, 32242, 68719, 3635, 67840, 202612198, RACE_ORC},
    {32190, 0, 68721, 3637, 67581, 202612199, RACE_ORC},
    {32351, 32352, 68723, 3639, 68287, 202612200, RACE_ORC},
    {32193, 0, 68743, 3648, 67682, 202612201, RACE_HUMAN},
    {32315, 32316, 68744, 3649, 67948, 202612202, RACE_HUMAN},
    {32355, 32321, 68747, 3651, 68004, 202612203, RACE_HUMAN},
}};

void LoadCampaign()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(204108,204114,202377,202363)",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(135336,135365,135367,135390,135391,135394)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32256,32190,32351,32193,32315,32355,32242,32352,32316,32321)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(32256,32190,32351,32193,32315,32355,32242,32352,32316,32321)",
        "CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=68741",
        "CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=68741"})
        WorldDatabase.DirectExecute(statement);

    auto* updatePath = std::getenv("LEGION_KRASARANG_KITES_UPDATE");
    auto* bainePath = std::getenv("LEGION_KRASARANG_BAINE_UPDATE");
    Require(updatePath && bainePath, "Missing Krasarang campaign kite updates");
    for (unsigned pass = 0; pass < 2; ++pass)
        for (auto* migration : {updatePath, bainePath})
        {
            std::ifstream update(migration);
            Require(bool(update), "Unreadable Krasarang campaign kite update");
            for (std::string statement; std::getline(update, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos,
        " WHERE ID IN(32256,32190,32351,32193,32315,32355,32242,32352,32316,32321)");
    LoadBarrensQuests(query.c_str(), 10);
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_krasarang_campaign_kites();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{Pandaria, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 202612204);
    sObjectMgr->LoadCreatures();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing historical actor placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "Historical actor did not load");
    return *actor;
}

bool Talk(LootPlayer& player, Creature& guide, uint32 action, bool select)
{
    Move(player, guide.GetPosition());
    player.UpdateObjectVisibility(true);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    for (uint32 index = 0; index < 60; ++index)
        if (auto const* item = menu.GetItem(index); item && item->Action == action)
        {
            if (select)
            {
                WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
                packet.GossipUnit = guide.GetGUID();
                packet.GossipID = menu.GetMenuId();
                packet.GossipIndex = index;
                player.GetSession()->HandleGossipSelectOption(packet);
            }
            return true;
        }
    return false;
}

void Advance(LootPlayer& player, Route const& route, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time; elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto* kite = Owned(player, route.Kite); kite && kite->IsInWorld())
            kite->Update(100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void TestRoute(Route const& route, Map& map, size_t index)
{
    bool const horde = route.Race == RACE_ORC;
    auto& guide = horde ? Actor(map, 68681, 204114) : Actor(map, 68741, 202363);
    auto& giver = horde ? Actor(map, 67939, 204108) : Actor(map, 67940, 202377);
    auto& receiver = Actor(map, route.Receiver, route.ReceiverSpawn);
    uint32 const action = 9320 + uint32(index);
    LootPlayer traveler(KeepSession(map, "Krasarang kite traveler"), map, route.Quest * 100 + 1, giver.GetPosition());
    LootPlayer visitor(KeepSession(map, "Krasarang opposite faction"), map, route.Quest * 100 + 2, guide.GetPosition());
    PrepareVisitor(traveler, route.Race);
    PrepareVisitor(visitor, horde ? RACE_HUMAN : RACE_ORC);
    traveler.SetLevel(90);
    visitor.SetLevel(90);

    Require(!Talk(traveler, guide, action, false) && !Talk(visitor, guide, action, false),
        "The flight was available without the matching quest and faction");
    Move(traveler, giver.GetPosition());
    Accept(traveler, giver, route.Quest);
    Require(traveler.IsActiveQuest(route.Quest), "The original officer could not offer the kite quest");

    if (index == 5)
    {
        Move(traveler, receiver.GetPosition());
        receiver.AI()->MoveInLineOfSight_Safe(&traveler);
        Require(traveler.GetQuestObjectiveData(route.Quest, route.Kite) == 1,
            "The real receiver did not count for a player who reached the tomb on foot");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(route.Quest);
        traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Move(traveler, giver.GetPosition());
        Accept(traveler, giver, route.Quest);
        Require(traveler.IsActiveQuest(route.Quest) && !traveler.GetQuestObjectiveData(route.Quest, route.Kite),
            "The fresh attempt inherited the abandoned walk-up objective");
    }

    if (index == 0 || index == 3)
    {
        Require(Talk(traveler, guide, action, true), "The interruption trial could not depart");
        Advance(traveler, route, 1500);
        Require(traveler.GetVehicle(), "The rider was absent at the time of interruption");
        if (index == 0)
            traveler.ExitVehicle();
        else
            sScriptMgr->OnPlayerBeforeLogout(&traveler);
        Advance(traveler, route, 1500);
        Require(!traveler.GetVehicle() && !Owned(traveler, route.Kite) && !traveler.GetQuestObjectiveData(route.Quest, route.Kite) &&
            traveler.GetExactDist(guide.GetPosition()) < 2.f, "An interrupted flight failed to return the rider safely without progress");
        std::cout << "SITE campaign " << route.Quest << (index == 0 ? " early exit" : " logout") << " cleanup and retry\n";
    }

    Require(Talk(traveler, guide, action, true), "The original kite rider did not offer this route");
    Advance(traveler, route, 1000);
    auto* kite = Owned(traveler, route.Kite);
    Require(kite && kite->HasQuestObjectScope() && kite->GetVehicleKit() && kite->GetVehicleKit()->GetPassenger(0) == &traveler &&
        !visitor.canSeeOrDetect(kite) && !traveler.GetQuestObjectiveData(route.Quest, route.Kite),
        "The original kite did not admit its own passenger or credited departure prematurely");
    std::cout << "SITE departure quest=" << route.Quest << " spline=" << kite->movespline->GetId() << '/' << kite->movespline->Finalized()
        << " position=" << kite->GetPosition().ToString() << " passenger=" << bool(traveler.GetVehicle()) << '\n';
    Require(!kite->movespline->Finalized(), "The kite never started its real flight spline");

    for (uint32 past = 0; past < 270000 && !traveler.GetQuestObjectiveData(route.Quest, route.Kite); past += 100)
        Advance(traveler, route, 100);
    Require(traveler.GetQuestObjectiveData(route.Quest, route.Kite) == 1 && !traveler.GetVehicle(),
        "The native kite did not land and credit its original arrival");
    Advance(traveler, route, 1000);
    auto const* last = sTaxiPathNodesByPath[route.Path].back();
    Require(traveler.GetExactDist2d(last->Loc.X, last->Loc.Y) < 3.f, "The rider dismounted somewhere other than the real taxi endpoint");
    auto const floor = map.GetHeight({}, traveler.GetPositionX(), traveler.GetPositionY(), traveler.GetPositionZ() + 1.f, true, 6.f);
    Require(std::abs(floor - traveler.GetPositionZ()) < .35f, "The rider was left above an unsafe landing surface");
    for (float part : {.25f, .5f, .75f})
        map.LoadGrid(traveler.GetPositionX() + (receiver.GetPositionX() - traveler.GetPositionX()) * part,
            traveler.GetPositionY() + (receiver.GetPositionY() - traveler.GetPositionY()) * part);
    PathGenerator walking(&traveler);
    walking.SetUseStraightPath(true);
    Require(walking.CalculatePath(receiver.GetPosition()), "The receiver's walking route could not be calculated");
    auto const end = walking.GetActualEndPosition();
    std::cout << "SITE walk quest=" << route.Quest << " path=" << walking.GetPathType() << " points=" << walking.GetPath().size()
        << " endpoint=" << end.x << '/' << end.y << '/' << end.z << " receiver=" << receiver.GetPosition().ToString() << '\n';
    Require((walking.GetPathType() & (PATHFIND_NORMAL | PATHFIND_INCOMPLETE)) && walking.GetPath().size() >= 2,
        "The landing site had no navigable path to the receiver");
    Move(traveler, Position(end.x, end.y, end.z));
    Require(traveler.IsWithinDistInMap(&receiver, INTERACTION_DISTANCE) && traveler.IsWithinLOSInMap(&receiver),
        "The navigable route stopped short of legal quest interaction");
    traveler.UpdateObjectVisibility(true);
    auto const money = traveler.GetMoney();
    Reward(traveler, receiver, route.Quest);
    Require(traveler.GetQuestRewardStatus(route.Quest) && traveler.GetMoney() > money, "The actual receiver did not award the finished quest");
    auto const paid = traveler.GetMoney();
    Reward(traveler, receiver, route.Quest);
    Require(traveler.GetMoney() == paid, "The flight quest reward was repeated");
    if (route.Followup)
    {
        Accept(traveler, receiver, route.Followup);
        Require(traveler.IsActiveQuest(route.Followup), "The receiver did not offer the original follow-up");
    }
    std::cout << "SITE campaign " << route.Quest << " path=" << route.Path << " native arrival and reward\n";
    traveler.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
}

void Test()
{
    LoadCampaign();
    Map map(Pandaria, 32190, 0, DIFFICULTY_NONE);
    for (size_t index = 0; index < Routes.size(); ++index)
        TestRoute(Routes[index], map, index);
    std::cout << "PASS all six campaign flights, original path endpoints and real receiver rewards\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Test, false); }
