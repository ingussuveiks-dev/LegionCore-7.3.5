#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "EventObjectData.h"
#include "MapManager.h"
#include "MovementPackets.h"

void AddSC_moonglade();

namespace
{
constexpr uint32 Moonglade = 1, Dreamway = 1540, TheDreamway = 40644, Journey = 40645;
constexpr uint32 Entrance = 2609, Portal = 248778, Malfurion = 103875;
constexpr uint64 EntranceSpawn = 410393, PortalSpawn = 202611276, MalfurionSpawn = 366016;

void LoadInputs(bool fullJourney = false)
{
    LoadBarrensQuests(
#include "NativeMoongladeDreamway.inc"
        , fullJourney ? 3 : 2);

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_moonglade();
    sScriptMgr->SwapScriptContext(true);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(fullJourney ?
        "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(366016,340035,340039)" :
        "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=366016");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=202611276");
    WorldDatabase.DirectExecute(fullJourney ?
        "CREATE TEMPORARY TABLE eventobject AS SELECT * FROM legion_world.eventobject WHERE guid IN(43,410393)" :
        "CREATE TEMPORARY TABLE eventobject AS SELECT * FROM legion_world.eventobject WHERE guid=410393");
    WorldDatabase.DirectExecute(fullJourney ?
        "CREATE TEMPORARY TABLE eventobject_template AS SELECT * FROM legion_world.eventobject_template WHERE entry IN(43,2609)" :
        "CREATE TEMPORARY TABLE eventobject_template AS SELECT * FROM legion_world.eventobject_template WHERE entry=2609");
    WorldDatabase.DirectExecute(fullJourney ?
        "CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN (40645,40646)" :
        "CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=40645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map IN(1,1540)");
    WorldDatabase.DirectExecute(fullJourney ?
        "CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN (200083,204983)" :
        "CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=200083");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sEventObjectDataStore->LoadEventObjectTemplates();
    sEventObjectDataStore->LoadEventObjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sSpellMgr->LoadSpellTargetPositions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, PortalSpawn + 1);
    ObjectAccessor::SetGuidSize(HighGuid::EventObject, EntranceSpawn + 1);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Moonglade,{}},{Dreamway,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Moonglade,{}},{Dreamway,{}}});
}

void PositionAt(LootPlayer& player, WorldObject& anchor)
{
    Move(player, anchor.GetPosition());
    player.SetPhaseId(anchor.GetPhases(), false);
}

struct TravelSession
{
    TravelSession(WorldSession& session, Map& source, uint32 destination = Dreamway)
        : Session(session), Destination(*sMapMgr->CreateBaseMap(destination))
    {
        Destination.SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[destination];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
        auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
        Require(sessions.emplace(Session.GetAccountId(), WorldSessionPtr(&Session, [](WorldSession*) {})).second,
            "The test world session was not registered");
        Session.SetMap(&source);
    }

    ~TravelSession()
    {
        WorldSessionPtr queued;
        while (Destination.addSessQueue.next(queued))
            queued.reset();
        Destination.m_sessions.erase(Session.GetAccountId());
        const_cast<SessionMap&>(sWorld->GetAllSessions()).erase(Session.GetAccountId());
        Session.SetMap(nullptr);
    }

    WorldSession& Session;
    Map& Destination;
};

void Travel(LootPlayer& player, EventObject& entrance)
{
    TravelSession session(*player.GetSession(), *player.GetMap());
    entrance.Update(100);
    Advance(player, 200);
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Dreamway,
        "Walking into the portal did not cast the normal Dreamway teleport");
    WorldPackets::Movement::WorldPortResponse arrival{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    player.GetSession()->HandleWorldPortResponse(arrival);
    Require(player.IsInWorld() && player.GetMapId() == Dreamway && !player.HasPendingTeleport() &&
        player.GetExactDist2d(1508.42f, 1650.51f) < 1.f, "The worldport acknowledgement did not land near the Moonglade portal in the Dreamway");
}

void CheckEntrance()
{
    LoadInputs();
    for (uint8 race : {RACE_NIGHTELF, RACE_TAUREN})
    {
        Map map(Moonglade, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(7559.42f, -2921.38f);
        map.LoadGrid(7564.84f, -2948.61f);
        auto malfurion = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Moonglade, Malfurion, MalfurionSpawn));
        auto entrance = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(Moonglade, Entrance, EntranceSpawn));
        auto visual = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Moonglade, Portal, PortalSpawn));
        Require(malfurion && entrance && visual && visual->InSamePhase(entrance) && visual->IsWithinDistInMap(entrance, 1.f),
            "Malfurion, the invisible trigger and the visible phased Dreamway portal must all publish");

        LootPlayer player(KeepSession(map, "Moonglade druid"), map, 406450 + race, malfurion->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
        PrepareVisitor(player, race);
        player.SetLevel(98);
        player.SetRewardedQuest(TheDreamway);
        PositionAt(player, *entrance);
        entrance->Update(100);
        Require(!player.HasPendingTeleport(), "An unaccepted quest consumed the portal");
        PositionAt(player, *malfurion);
        Accept(player, *malfurion, Journey);
        Require(player.GetQuestStatus(Journey) == QUEST_STATUS_COMPLETE || player.GetQuestStatus(Journey) == QUEST_STATUS_INCOMPLETE,
            "Malfurion did not offer his original Dreamgrove quest");
        entrance->Update(100);
        Require(!player.HasPendingTeleport(), "The portal activated while the druid was at Malfurion");
        PositionAt(player, *entrance);
        player.SetPhaseId({0}, false);
        entrance->Update(100);
        Require(!player.HasPendingTeleport(), "The portal accepted a druid in a different phase");
        PositionAt(player, *entrance);
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        entrance->Update(100);
        Require(!player.HasPendingTeleport(), "The Druid class portal accepted an ineligible class");
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
        Travel(player, *entrance);

        LootPlayer returning(KeepSession(map, "Moonglade returning druid"), map, 406460 + race, entrance->GetPosition());
        returning.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
        PrepareVisitor(returning, race);
        returning.SetLevel(110);
        returning.SetRewardedQuest(TheDreamway);
        returning.SetRewardedQuest(Journey);
        PositionAt(returning, *entrance);
        Travel(returning, *entrance);
    }
    std::cout << "PASS Moonglade Dreamway portal: real quest offer, class and phase admission, native cast and arrival for both factions\n";
}
}

#ifndef MOONGLADE_DREAMWAY_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEntrance, false); }
#endif
