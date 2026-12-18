#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectPackets.h"
#include "MapManager.h"
#include <fstream>

void AddSC_krasarang_ogudei();

namespace
{
constexpr uint32 TakingAdvantage = 32118, Prelude = 32449, Followup = 32120;
constexpr uint32 Pandaria = 870, Ruins = 1062, Belloc = 67847, Kaelis = 68274;

void LoadOgudei()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(245714,367099,259809,260343) OR id=67880",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(99026,76951)",
        "ALTER TABLE gameobject ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(216491,216492)",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(134550,134562)",
        "CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID IN(134550,134562)",
        "ALTER TABLE spell_target_position ADD PRIMARY KEY(ID)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32118,32120,32449)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(32118,32120,32449)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(32118,32120)",
        "CREATE TEMPORARY TABLE game_graveyard_zone SELECT * FROM legion_world.game_graveyard_zone WHERE ghost_zone=6134"})
        WorldDatabase.DirectExecute(statement);

    auto* updatePath = std::getenv("LEGION_OGUDEI_UPDATE");
    Require(updatePath, "Missing staged Ogudei update");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(updatePath);
        Require(bool(update), "Unreadable Ogudei update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32118,32120,32342,32343,32344,32345,32348,32449)");
    LoadBarrensQuests(query.c_str(), 8);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadInstanceTemplate();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_krasarang_ogudei();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGraveyardZones();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    sConditionMgr->LoadConditions();

    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{Pandaria, {}}, {Ruins, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria, {}}, {Ruins, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 202612191);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 99027);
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
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing world actor placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "World actor did not load");
    return *actor;
}

GameObject& Gate(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing original portal placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* gate = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(gate && gate->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER, "Original portal did not load");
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

void Arrive(LootPlayer& traveler, Map& destination)
{
    Require(traveler.IsBeingTeleportedFar() && traveler.GetTeleportDest().GetMapId() == destination.GetId(),
        "Native click did not request its expected portal destination");
    traveler.GetSession()->HandleWorldPortAck();
    Require(traveler.IsInWorld() && traveler.GetMap() == &destination && !traveler.HasPendingTeleport(), "Worldport acknowledgement failed");
    float const floor = destination.GetHeight({}, traveler.GetPositionX(), traveler.GetPositionY(), traveler.GetPositionZ() + 1.f, true, 6.f);
    Require(std::abs(floor - traveler.GetPositionZ()) < .3f, "Portal arrival was not on the walking surface");
    traveler.UpdateZone(traveler.GetZoneId(), traveler.GetAreaId());
}

void TestOgudei()
{
    LoadOgudei();
    auto& outside = LoadMap(Pandaria);
    auto& inside = LoadMap(Ruins);
    auto spawn = WorldDatabase.Query("SELECT guid FROM creature WHERE map=870 AND id=67880");
    Require(spawn && spawn->GetRowCount() == 1, "Missing Blood Guard Gro'tash");
    auto& guard = Actor(outside, 67880, spawn->Fetch()[0].GetUInt64());
    auto& belloc = Actor(outside, Belloc, 245714);
    auto& kaelis = Actor(inside, Kaelis, 202612188);
    auto& approach = Gate(outside, 216491, 99026);
    auto& exit = Gate(inside, 216492, 76951);
    Position const outsidePortal{-1171.2f, -625.2f, 22.1103f};
    LootPlayer traveler(KeepSession(outside, "Ogudei Horde"), outside, 3211801, outsidePortal);
    LootPlayer alliance(KeepSession(outside, "Ogudei Alliance"), outside, 3211802, outsidePortal);
    PrepareVisitor(traveler, RACE_ORC);
    PrepareVisitor(alliance, RACE_HUMAN);
    traveler.SetLevel(90);
    alliance.SetLevel(90);
    auto* session = traveler.GetSession();
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    Require(sessions.emplace(session->GetAccountId(), WorldSessionPtr(session, [](WorldSession*) {})).second,
        "Could not register the isolated portal session");

    Use(traveler, approach);
    Use(alliance, approach);
    Require(!traveler.HasPendingTeleport() && !alliance.HasPendingTeleport(), "The outpost accepted an unqualified traveler");
    Move(traveler, belloc.GetPosition());
    Accept(traveler, belloc, TakingAdvantage);
    Require(!traveler.IsActiveQuest(TakingAdvantage), "Belloc offered Taking Advantage before the prerequisite");
    Move(traveler, guard.GetPosition());
    Accept(traveler, guard, Prelude);
    Require(traveler.IsActiveQuest(Prelude), "Blood Guard Gro'tash did not offer the original prerequisite");
    Move(traveler, belloc.GetPosition());
    Reward(traveler, belloc, Prelude);
    Require(traveler.IsQuestDailyRewarded(Prelude), "Belloc did not record the actual prerequisite reward");
    Accept(traveler, belloc, TakingAdvantage);
    Require(traveler.IsActiveQuest(TakingAdvantage), "Belloc did not offer Taking Advantage after the prelude");
    Move(traveler, Position{-1193.f, -625.f, 24.f});
    Use(traveler, approach);
    Require(!traveler.HasPendingTeleport(), "The portal accepted a remote use");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = traveler.FindQuestSlot(TakingAdvantage);
    session->HandleQuestLogRemoveQuest(abandon);
    Move(traveler, outsidePortal);
    Use(traveler, approach);
    Require(!traveler.HasPendingTeleport(), "The portal accepted an abandoned quest");
    Move(traveler, belloc.GetPosition());
    Accept(traveler, belloc, TakingAdvantage);
    Move(traveler, outsidePortal);
    Use(traveler, approach);
    Arrive(traveler, inside);

    Require(traveler.GetAreaId() == 6609 && traveler.canSeeOrDetect(&kaelis) && traveler.IsWithinLOSInMap(&kaelis),
        "The original grotto does not give the traveler access to Kaelis");
    auto const* next = sQuestDataStore->GetQuestTemplate(Followup);
    Require(next && !traveler.CanTakeQuest(next, false), "A daily was available before Kaelis received Taking Advantage");
    auto const* grave = sObjectMgr->GetClosestGraveYard(traveler.GetPositionX(), traveler.GetPositionY(), traveler.GetPositionZ(), Ruins, HORDE);
    Require(grave && grave->ID == 4427 && grave->MapID == Ruins, "A death in the ruins selected another map's cemetery");
    auto& healer = Actor(inside, 6491, 367099);
    Require(healer.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPIRITHEALER), "The native cemetery lacks its spirit healer");
    Require(Actor(inside, 68074, 259809).GetAreaId() == 6609 && Actor(inside, 68126, 260343).GetAreaId() == 6609,
        "The original cave actors no longer share the playable terrain");

    Move(traveler, kaelis.GetPosition());
    auto const money = traveler.GetMoney();
    Reward(traveler, kaelis, TakingAdvantage);
    Require(traveler.IsQuestDailyRewarded(TakingAdvantage) && traveler.GetMoney() > money, "Kaelis did not deliver the original daily reward");
    auto const paid = traveler.GetMoney();
    Reward(traveler, kaelis, TakingAdvantage);
    Require(traveler.GetMoney() == paid, "Taking Advantage was rewarded twice");
    Accept(traveler, kaelis, Followup);
    Require(traveler.IsActiveQuest(Followup), "The daily follow-up did not open after the reward");

    Move(traveler, Position{-685.f, -876.f, -84.4432f});
    Use(traveler, exit);
    Arrive(traveler, outside);
    Use(traveler, approach);
    Arrive(traveler, inside);
    Require(traveler.IsActiveQuest(Followup), "Re-entry lost the active Ogudei daily");
    Move(traveler, Position{-685.f, -876.f, -84.4432f});
    Use(traveler, exit);
    Arrive(traveler, outside);

    for (auto* map : {&inside, &outside})
    {
        WorldSessionPtr queued;
        while (map->addSessQueue.next(queued))
            queued.reset();
        map->m_sessions.erase(session->GetAccountId());
    }
    sessions.erase(session->GetAccountId());
    session->SetMap(nullptr);
    session->SetPlayer(nullptr);
    alliance.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original Ogudei portals and worldport acknowledgements, lawful retry, one daily reward, follow-up, and return after reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestOgudei, false); }
