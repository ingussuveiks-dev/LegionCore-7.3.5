#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"
#include "NPCPackets.h"
#include "Opcodes.h"

#include <fstream>

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 31152, StarterEntry = 63217, ReceiverEntry = 63307, Credit = 63305;
constexpr uint64 StarterSpawn = 369647, ReceiverSpawn = 372243;

void LoadEscort(bool baseline)
{
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=31152");
    LoadBarrensQuests(query.c_str(), 1);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(369647,372243)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31152");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31152");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template WHERE entry IN(63217,63307) OR ScriptName LIKE 'npc_arboretum_%' OR ScriptName LIKE 'npc_jade_forest_%'");
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "Expected the actual Cho escort migration");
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
        using ScriptNames = std::remove_const_t<std::remove_reference_t<decltype(sObjectMgr->GetAllScriptNames())>>;
        const_cast<ScriptNames&>(sObjectMgr->GetAllScriptNames()).clear();
        sObjectMgr->LoadScriptNames();
        sObjectMgr->LoadCreatureTemplates();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_the_jade_forest();
        sScriptMgr->SwapScriptContext(true);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
}

Creature& PlacedCho(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Wrong Cho placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor, "Cho did not enter his original grid");
    return *actor;
}

void Greet(LootPlayer& player, Creature& cho)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = cho.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

Creature* FindEscort(LootPlayer& owner)
{
    for (auto const& guid : *owner.GetSummonList(ReceiverEntry))
        if (auto cho = owner.GetMap()->GetCreature(guid); cho && !cho->IsQuestObjectExpired() && !cho->IsDespawn())
            return cho;
    return nullptr;
}

void CheckEscort()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    LoadEscort(baseline);
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto& starter = PlacedCho(map, StarterEntry, StarterSpawn);
    auto& receiver = PlacedCho(map, ReceiverEntry, ReceiverSpawn);
    auto session = new WorldSession(0, "Cho escort probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2877131, starter.GetPosition());
    player.GetMotionMaster()->Initialize();
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(85);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());

    Greet(player, starter);
    Require(!FindEscort(player), "Cho started without the quest");
    Accept(player, starter, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Cho's original quest offer failed");
    auto escort = FindEscort(player);
    if (baseline)
    {
        Require(!escort, "The original acceptance unexpectedly started Cho's route");
        std::cout << "EXPECTED COUNTERFACTUAL: Cho does not start the escort on quest acceptance.\n";
        return;
    }
    Require(escort && escort->HasQuestObjectScope(), "The normal quest acceptance did not start a private escort");
    Greet(player, starter);
    Require(FindEscort(player) == escort && player.GetSummonList(ReceiverEntry)->size() == 1, "Gossip started a duplicate escort");
    auto oldEscort = escort->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    session->HandleQuestLogRemoveQuest(abandon);
    Require(!FindEscort(player) && player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Abandoning left an active escort");
    Accept(player, starter, QuestId);
    escort = FindEscort(player);
    Require(escort && escort->GetGUID() != oldEscort, "A new attempt reused the abandoned escort");
    Move(player, receiver.GetPosition());
    Greet(player, receiver);
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "Direct travel to the receiver bypassed the escort");
    Move(player, starter.GetPosition());

    bool watchedTurtle = false;
    bool reachedCircle = false;
    for (unsigned tick = 0; tick != 4000; ++tick)
    {
        escort->AI()->UpdateAI(30);
        escort->Unit::Update(30);
        map.MoveAllCreaturesInMoveList();
        Move(player, escort->GetPosition());
        player.Unit::Update(30);
        Require(!escort->IsDespawn(), "The active escort stopped before reaching the Circle");
        watchedTurtle |= escort->HasAura(127295);
        if (watchedTurtle && escort->movespline->Finalized() && !escort->HasAura(127295) && escort->GetExactDist(&receiver) < 14.f)
        {
            escort->AI()->UpdateAI(30);
            Move(player, receiver.GetPosition());
            Greet(player, receiver);
            if (player.GetQuestObjectiveData(QuestId, Credit))
            {
                reachedCircle = true;
                break;
            }
        }
    }
    Require(watchedTurtle && reachedCircle && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The turtle journey, actual arrival, and receiver gossip did not complete the quest");
    Greet(player, receiver);
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 1, "The Circle awarded a duplicate credit");
    Reward(player, receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The receiver did not issue the ordinary quest reward");
    std::cout << "PASS Cho escort: normal acceptance, personal escort, spline arrival, receiver gossip and reward.\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEscort, false); }
