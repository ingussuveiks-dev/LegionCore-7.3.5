#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectPackets.h"
#include "MapManager.h"
#include "PathGenerator.h"
#include <fstream>

void AddSC_krasarang_campaign_portals();

namespace
{
constexpr uint32 Pandaria = 870, LionsLandingTerrain = 1062, Teldrassil = 1, DalaranStory = 1106;
constexpr uint32 SafetyBubble = 134079;

struct Route
{
    uint8 Race;
    uint32 Quest;
    uint32 Followup;
    uint32 Credit;
    uint32 Giver;
    uint64 GiverSpawn;
    uint32 Receiver;
    uint64 ReceiverSpawn;
    uint32 InPortal;
    uint64 InSpawn;
    uint32 OutPortal;
    uint64 OutSpawn;
    Position InPosition;
    Position OutPosition;
    Position Destination;
};

Route const Horde{RACE_ORC, 32326, 32327, 69046, 67939, 204108, 68077, 202612195, 216710, 202612191, 216780, 202612192,
    {-1777.f, 2488.f, 25.3303f}, {9877.f, 1880.f, 1324.40f}, {9871.f, 1884.f, 1325.86f}};
Route const Alliance{RACE_HUMAN, 32331, 32362, 68106, 67940, 202377, 68106, 202612196, 216420, 202612193, 216607, 202612194,
    {-1159.f, -1233.f, 29.5472f}, {5846.f, 866.f, 843.8f}, {5848.48f, 853.706f, 843.266f}};

void LoadCampaign()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(204108,202377)",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id IN (216710,216780,216420,216607)",
        "ALTER TABLE gameobject ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(216710,216780,216420,216607)",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(134619,134627,135109,135702)",
        "CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID IN(134619,134627,135109,135702)",
        "ALTER TABLE spell_target_position ADD PRIMARY KEY(ID)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32326,32327,32331,32362)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(32326,32327,32331,32362)"})
        WorldDatabase.DirectExecute(statement);

    auto* updatePath = std::getenv("LEGION_KRASARANG_PORTALS_UPDATE");
    Require(updatePath, "Missing staged Krasarang campaign portal update");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(updatePath);
        Require(bool(update), "Unreadable Krasarang campaign portal update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32326,32327,32331,32362)");
    LoadBarrensQuests(query.c_str(), 4);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadInstanceTemplate();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_krasarang_campaign_portals();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    std::unordered_map<uint32, std::vector<uint32>> const maps{{Pandaria, {}}, {Teldrassil, {}}, {DalaranStory, {}}, {LionsLandingTerrain, {}}};
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 202612198);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 202612195);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
}

Map& LoadMap(uint32 id)
{
    auto& map = *sMapMgr->CreateBaseMap(id);
    map.SetMapStop();
    auto*& thread = sMapMgr->_mapThreads[id];
    if (thread && thread->joinable())
        thread->join();
    delete thread;
    thread = nullptr;
    return map;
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

GameObject& Gate(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing original portal");
    map.LoadGrid(placement->posX, placement->posY);
    auto* gate = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(gate && gate->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER, "The original portal did not load");
    return *gate;
}

void Use(LootPlayer& traveler, GameObject const& gate)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = gate.GetGUID();
    traveler.GetSession()->HandleGameObjectUse(use);
    for (uint32 elapsed = 0; elapsed < 1000 && !traveler.HasPendingTeleport(); elapsed += 100)
        traveler.Unit::Update(100);
}

void Arrive(LootPlayer& traveler, Map& destination, Map& surface)
{
    Require(traveler.IsBeingTeleportedFar() && traveler.GetTeleportDest().GetMapId() == destination.GetId(),
        "The original portal did not request its expected destination");
    traveler.GetSession()->HandleWorldPortAck();
    Require(traveler.IsInWorld() && traveler.GetMap() == &destination && !traveler.HasPendingTeleport(), "Worldport acknowledgement failed");
    surface.LoadGrid(traveler.GetPositionX(), traveler.GetPositionY());
    auto const floor = surface.GetHeight({}, traveler.GetPositionX(), traveler.GetPositionY(), traveler.GetPositionZ() + 1.f, true, 6.f);
    Require(std::abs(floor - traveler.GetPositionZ()) < .3f, "The portal arrival is off the walking surface");
}

void TestRoute(Route const& route, Map& pandaria, Map& destination, Map& outsideSurface)
{
    auto& giver = Actor(pandaria, route.Giver, route.GiverSpawn);
    auto& to = Gate(pandaria, route.InPortal, route.InSpawn);
    auto& from = Gate(destination, route.OutPortal, route.OutSpawn);
    auto& receiver = Actor(destination, route.Receiver, route.ReceiverSpawn);
    LootPlayer traveler(KeepSession(pandaria, "Krasarang campaign traveler"), pandaria, route.Quest * 100 + 1, route.InPosition);
    LootPlayer visitor(KeepSession(pandaria, "Krasarang opposite faction"), pandaria, route.Quest * 100 + 2, route.InPosition);
    PrepareVisitor(traveler, route.Race);
    PrepareVisitor(visitor, route.Race == RACE_ORC ? RACE_HUMAN : RACE_ORC);
    traveler.SetLevel(90);
    visitor.SetLevel(90);
    auto* session = traveler.GetSession();
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    Require(sessions.emplace(session->GetAccountId(), WorldSessionPtr(session, [](WorldSession*) {})).second,
        "Could not register the isolated campaign session");

    Use(traveler, to);
    Use(visitor, to);
    Require(!traveler.HasPendingTeleport() && !visitor.HasPendingTeleport(), "The source admitted a visitor without the correct quest");
    Move(traveler, giver.GetPosition());
    Accept(traveler, giver, route.Quest);
    Require(traveler.IsActiveQuest(route.Quest), "The original officer could not offer the portal quest");

    if (route.Race == RACE_ORC)
    {
        Require(traveler.TeleportTo(destination.GetId(), &route.Destination), "The fixture could not simulate an unrelated teleport");
        Arrive(traveler, destination, destination);
        Require(!traveler.GetQuestObjectiveData(route.Quest, route.Credit) && !traveler.HasAura(SafetyBubble),
            "Arrival by another route awarded the Horde portal objective");
        Require(traveler.TeleportTo(Pandaria, &route.InPosition), "The fixture could not return after an unrelated teleport");
        Arrive(traveler, pandaria, outsideSurface);
    }

    Move(traveler, giver.GetPosition());
    Use(traveler, to);
    Require(!traveler.HasPendingTeleport(), "The portal admitted a remote use");
    Move(traveler, route.InPosition);
    Use(traveler, to);
    Require(!traveler.GetQuestObjectiveData(route.Quest, route.Credit), "Portal cast gave credit before the actual map transfer");
    Arrive(traveler, destination, destination);
    Require(traveler.GetQuestObjectiveData(route.Quest, route.Credit) == 1 && receiver.AI()->CanBeVisibleFor(&traveler) &&
        !receiver.AI()->CanBeVisibleFor(&visitor), "The real arrival did not present the original receiver and objective");
    if (route.Race == RACE_ORC)
        Require(traveler.HasAura(SafetyBubble), "The real Darnassus arrival did not apply the original safety phase aura");
    Require(MMAP::MMapFactory::createOrGetMMapManager()->loadMapInstance(sWorld->GetDataPath() + "mmaps/",
        destination.GetId(), destination.GetInstanceId()), "Missing destination navigation mesh");
    PathGenerator walking(&traveler);
    Require(walking.CalculatePath(receiver.GetPositionX(), receiver.GetPositionY(), receiver.GetPositionZ()) &&
        (walking.GetPathType() & PATHFIND_NORMAL), "The player cannot walk from the portal to the receiver");

    Move(traveler, receiver.GetPosition());
    traveler.UpdateObjectVisibility(true);
    auto const money = traveler.GetMoney();
    Reward(traveler, receiver, route.Quest);
    Require(traveler.GetQuestRewardStatus(route.Quest) && traveler.GetMoney() > money, "The actual receiver did not award the portal quest");
    auto const paid = traveler.GetMoney();
    Reward(traveler, receiver, route.Quest);
    Require(traveler.GetMoney() == paid, "Portal quest reward was repeated");
    Accept(traveler, receiver, route.Followup);
    Require(traveler.IsActiveQuest(route.Followup), "The original follow-up could not be accepted");
    Move(traveler, route.OutPosition);
    Use(traveler, from);
    Arrive(traveler, pandaria, outsideSurface);
    Require(!traveler.HasAura(SafetyBubble), "Leaving Darnassus retained its safety phase");
    Use(traveler, to);
    Arrive(traveler, destination, destination);
    Require(traveler.IsActiveQuest(route.Followup) && traveler.GetMoney() == paid, "Re-entry modified the reward or lost the next quest");

    for (auto* map : {&pandaria, &destination})
    {
        WorldSessionPtr queued;
        while (map->addSessQueue.next(queued))
            queued.reset();
        map->m_sessions.erase(session->GetAccountId());
    }
    sessions.erase(session->GetAccountId());
    session->SetMap(nullptr);
    session->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
}

void Test()
{
    LoadCampaign();
    auto& pandaria = LoadMap(Pandaria);
    auto& teldrassil = LoadMap(Teldrassil);
    auto& dalaran = LoadMap(DalaranStory);
    Map overlay(LionsLandingTerrain, 32331, 0, DIFFICULTY_NONE);
    TestRoute(Horde, pandaria, teldrassil, pandaria);
    TestRoute(Alliance, pandaria, dalaran, overlay);
    std::cout << "PASS both original campaign portals granted their objective only on native arrival, with original rewards and return portals\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Test, false); }
