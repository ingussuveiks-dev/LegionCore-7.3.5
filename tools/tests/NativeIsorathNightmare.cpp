#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MapManager.h"
#include "PhaseMgr.h"
#include <fstream>

void AddSC_isorath_nightmare();

namespace
{
constexpr uint32 Devoured = 27377, Worldbreaker = 27378, Terrors = 27379;
constexpr uint32 Stomach = 0, Maelstrom = 730, Yevaa = 47991, AwakenedYevaa = 48059, Thrall = 48051, Deathwing = 48005;
constexpr uint32 Blood = 47994, DevouredCredit = 48108, NightmareCredit = 48161;

void LoadNightmare()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(250646,189396)",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map IN(0,730)",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(89470,89471,89627,89657,89659)",
        "CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID IN(89471,89651,89659)",
        "ALTER TABLE spell_target_position ADD PRIMARY KEY(ID)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27377,27378,27379)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(27377,27378,27379)"})
        WorldDatabase.DirectExecute(statement);

    auto* path = std::getenv("LEGION_ISORATH_NIGHTMARE_UPDATE");
    Require(path, "Missing staged Iso'rath update");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Iso'rath update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27376,27377,27378,27379)");
    LoadBarrensQuests(query.c_str(), 4);
    for (uint32 id : {Devoured, Worldbreaker})
    {
        auto data = WorldDatabase.PQuery("SELECT NextQuestID FROM quest_template_addon WHERE ID=%u", id);
        Require(data && data->Fetch()[0].GetUInt32() == id + 1, "Missing original next quest relation");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->NextQuestID = data->Fetch()[0].GetUInt32();
    }
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sObjectMgr->LoadInstanceTemplate();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_isorath_nightmare();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{Stomach, {}}, {Maelstrom, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Stomach, {}}, {Maelstrom, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616942);
    sObjectMgr->LoadCreatures();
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

Creature& FindActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original Iso'rath placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "The original Iso'rath actor did not load");
    return *actor;
}

void Travel(LootPlayer& player, Map& destination)
{
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == destination.GetId(),
        "The original nightmare spell did not request the expected transfer");
    player.GetSession()->HandleWorldPortAck();
    Require(player.IsInWorld() && player.GetMap() == &destination && !player.HasPendingTeleport(), "The real worldport acknowledgement failed");
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
}

void AdvanceNightmare(LootPlayer& player, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time && !player.HasPendingTeleport(); elapsed += 100)
    {
        player.Unit::Update(100);
        for (uint32 entry : {Thrall, Deathwing, Blood, 48076u, 48079u, 48084u})
            for (auto const& guid : GuidList(*player.GetSummonList(entry)))
                if (auto* actor = player.GetMap()->GetCreature(guid); actor && !actor->IsDespawn())
                    actor->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void CheckRoute(Map& stomach, Map& maelstrom, uint8 race, uint64 seed)
{
    auto& guide = FindActor(stomach, Yevaa, 250646);
    auto& greeter = FindActor(maelstrom, Thrall, 189396);
    auto& receiver = FindActor(stomach, AwakenedYevaa, 19616941);
    LootPlayer traveler(KeepSession(stomach, "Iso'rath traveler"), stomach, seed, guide.GetPosition());
    LootPlayer visitor(KeepSession(maelstrom, "Iso'rath bystander"), maelstrom, seed + 1, greeter.GetPosition());
    PrepareVisitor(traveler, race);
    PrepareVisitor(visitor, race);
    traveler.SetLevel(85);
    traveler.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(traveler.getLevel()));
    visitor.SetLevel(85);
    traveler.SetRewardedQuest(27376);
    traveler.UpdateZone(traveler.GetZoneId(), traveler.GetAreaId());
    visitor.UpdateZone(visitor.GetZoneId(), visitor.GetAreaId());
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    auto* session = traveler.GetSession();
    Require(sessions.emplace(session->GetAccountId(), WorldSessionPtr(session, [](WorldSession*) {})).second,
        "The native session failed to register for worldport acknowledgement");

    greeter.AI()->MoveInLineOfSight_Safe(&visitor);
    Require(!Owned(visitor, Thrall) && !receiver.AI()->CanBeVisibleFor(&traveler), "The nightmare admitted an unrelated traveler");
    Accept(traveler, guide, Devoured);
    Require(traveler.GetQuestStatus(Devoured) == QUEST_STATUS_INCOMPLETE, "Yevaa did not accept the original prelude");
    guide.AI()->MoveInLineOfSight_Safe(&traveler);
    Require(traveler.HasAura(89444) && Owned(traveler, Blood) && !traveler.GetQuestObjectiveData(Devoured, DevouredCredit),
        "The prelude did not publish actual scoped defenders without early credit");
    auto* attacker = Owned(traveler, Blood);
    Require(attacker && !visitor.canSeeOrDetect(attacker), "The personal defense wave leaked");
    traveler.SetHealth(1);
    attacker->DealDamage(&traveler, 10, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(traveler.IsAlive() && traveler.HasAura(89458), "The actual lethal defender hit did not trigger fake death");
    AdvanceNightmare(traveler, 500);
    Require(traveler.IsAlive() && traveler.GetQuestObjectiveData(Devoured, DevouredCredit) == 1,
        "The original fake-death trigger did not deliver the prelude credit");
    AdvanceNightmare(traveler, 15000);
    Travel(traveler, maelstrom);
    Move(traveler, greeter.GetPosition());
    auto const beforePrelude = traveler.GetMoney();
    Reward(traveler, greeter, Devoured);
    Require(traveler.GetQuestRewardStatus(Devoured) && traveler.GetMoney() > beforePrelude && traveler.IsActiveQuest(Worldbreaker),
        "Thrall did not reward the prelude and admit the original auto-accept");
    Reward(traveler, greeter, Devoured);
    greeter.AI()->UpdateAI(2500);
    greeter.AI()->MoveInLineOfSight_Safe(&traveler);
    auto* personalThrall = Owned(traveler, Thrall);
    auto* dragon = Owned(traveler, Deathwing);
    Require(personalThrall && dragon && !visitor.canSeeOrDetect(personalThrall) && !visitor.canSeeOrDetect(dragon) &&
        !greeter.AI()->CanBeVisibleFor(&traveler), "Personal nightmare actors leaked or duplicated Thrall");
    AdvanceNightmare(traveler, 1500);
    Require(!traveler.GetQuestObjectiveData(Worldbreaker, NightmareCredit), "The nightmare awarded credit before the actual ending");
    Require(traveler.CastSpell(&traveler, 89657, true) != SPELL_CAST_OK && visitor.CastSpell(&visitor, 89659, true) != SPELL_CAST_OK,
        "A stray native transition awarded credit or transferred a bystander");
    if (race == RACE_ORC)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(Worldbreaker);
        session->HandleQuestLogRemoveQuest(abandon);
        AdvanceNightmare(traveler, 1200);
        Require(!traveler.IsActiveQuest(Worldbreaker) && !Owned(traveler, Thrall) && !Owned(traveler, Deathwing),
            "Abandonment retained the previous nightmare attempt");
        Accept(traveler, greeter, Worldbreaker);
        Require(traveler.IsActiveQuest(Worldbreaker), "Thrall did not allow legitimate nightmare re-entry");
        greeter.AI()->UpdateAI(2500);
        greeter.AI()->MoveInLineOfSight_Safe(&traveler);
        personalThrall = Owned(traveler, Thrall);
        Require(personalThrall && Owned(traveler, Deathwing), "The genuine retry did not publish a new nightmare");
    }
    AdvanceNightmare(traveler, 130000);
    Require(traveler.IsAlive() && traveler.GetQuestObjectiveData(Worldbreaker, NightmareCredit) == 1,
        "Deathwing's actual staged encounter did not reach the native wake-up credit");
    Travel(traveler, stomach);
    AdvanceNightmare(traveler, 300);
    personalThrall->AI()->UpdateAI(100);
    maelstrom.RemoveAllObjectsInRemoveList();
    Require(traveler.HasAura(89206) && receiver.AI()->CanBeVisibleFor(&traveler), "The real awakening did not reveal Yevaa");

    Move(traveler, receiver.GetPosition());
    auto const before = traveler.GetMoney();
    Reward(traveler, receiver, Worldbreaker);
    Require(traveler.GetQuestRewardStatus(Worldbreaker) && traveler.GetMoney() > before, "The real Yevaa did not pay the reward");
    auto const paid = traveler.GetMoney();
    Reward(traveler, receiver, Worldbreaker);
    Require(traveler.GetMoney() == paid, "The nightmare reward repeated");
    Accept(traveler, receiver, Terrors);
    Require(traveler.IsActiveQuest(Terrors), "Yevaa did not offer The Terrors of Iso'rath");

    for (auto* map : {&stomach, &maelstrom})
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
    std::cout << "SITE race=" << unsigned(race) << " real defense, Deathwing, waking and quest reward\n";
}

void TestNightmare()
{
    LoadNightmare();
    auto& stomach = LoadMap(Stomach);
    auto& maelstrom = LoadMap(Maelstrom);
    CheckRoute(stomach, maelstrom, RACE_HUMAN, 2737801);
    CheckRoute(stomach, maelstrom, RACE_ORC, 2737803);
    std::cout << "PASS both factions earned the original reward from the actual nightmare and return\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestNightmare, false); }
