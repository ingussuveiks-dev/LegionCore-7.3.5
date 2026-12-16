#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"
#include "NPCPackets.h"
#include "Opcodes.h"

#include <fstream>

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 31745, Previous = 30070, Rogers = 66292, Arrival = 67070;
constexpr uint64 LegacyRellSpawn = 369643, RogersSpawn = 19616246, TwinspireRellSpawn = 19616247;

void LoadPawdon(bool baseline)
{
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30070,31745) ORDER BY ID");
    LoadBarrensQuests(query.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pawdon_creature LIKE legion_world.creature");
    WorldDatabase.DirectExecute("INSERT INTO pawdon_creature SELECT * FROM legion_world.creature WHERE guid=369643");
    WorldDatabase.DirectExecute("ALTER TABLE pawdon_creature RENAME TO creature");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31745");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template WHERE entry IN(66292,66581) OR ScriptName LIKE 'npc_arboretum_%' OR ScriptName LIKE 'npc_jade_forest_%'");
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "Expected the actual Paw'don migration");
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
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    auto largestGuid = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
    Require(bool(largestGuid), "The Paw'don GUID range is missing");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, largestGuid->Fetch()[0].GetUInt64() + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Wrong Paw'don actor placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "A live Paw'don quest actor did not load");
    return *actor;
}

void Greet(LootPlayer& player, Creature& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckPawdon()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    LoadPawdon(baseline);
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto& rell = baseline ? Actor(map, 54617, LegacyRellSpawn) : Actor(map, 66581, TwinspireRellSpawn);
    auto session = new WorldSession(0, "Paw'don probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2877131, rell.GetPosition());
    player.GetMotionMaster()->Initialize();
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetLevel(85);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Previous);
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());

    Accept(player, rell, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original quest offer failed");
    if (baseline)
    {
        Require(!sObjectMgr->GetCreatureData(RogersSpawn), "The original route already had the restored receiver");
        std::cout << "EXPECTED COUNTERFACTUAL: Rell's quest does not have Sky Admiral Rogers in Paw'don.\n";
        return;
    }

    auto& rogers = Actor(map, Rogers, RogersSpawn);
    Greet(player, rogers);
    Require(!player.GetQuestObjectiveData(QuestId, Arrival), "A remote gossip packet awarded Paw'don arrival");
    Move(player, rogers.GetPosition());
    Greet(player, rogers);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Arrival) == 1,
        "An actual arrival and greeting at the Legion POI did not complete Onward and Inward");
    Greet(player, rogers);
    Require(player.GetQuestObjectiveData(QuestId, Arrival) == 1, "A second greeting duplicated arrival credit");
    Reward(player, rogers, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "Rogers did not issue the normal reward");
    std::cout << "PASS Paw'don: original quest offer, normal arrival at the Legion POI, exactly one objective and Rogers reward.\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPawdon, false); }
