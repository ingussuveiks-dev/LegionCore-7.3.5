#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"
#include "NPCPackets.h"
#include "Opcodes.h"
#include "CreatureTextMgr.h"
#include "MovementPackets.h"
#include "SpellPackets.h"
#include "Vehicle.h"

#include <fstream>

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 31745, Previous = 30070, Rogers = 66292, Arrival = 67070;
constexpr uint64 LegacyRellSpawn = 369643, RogersSpawn = 19616246, TwinspireRellSpawn = 19616247;
constexpr uint32 Parked = 67067, Aircraft = 67068, Attacker = 67069, Parachute = 96038;
constexpr uint64 ParkedSpawn = 19616280;

void LoadPawdon(bool baseline)
{
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30070,31745) ORDER BY ID");
    LoadBarrensQuests(query.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pawdon_creature LIKE legion_world.creature");
    WorldDatabase.DirectExecute("INSERT INTO pawdon_creature SELECT * FROM legion_world.creature WHERE guid IN(19616246,19616247,369643)");
    WorldDatabase.DirectExecute("ALTER TABLE pawdon_creature RENAME TO creature");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=67067");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=67069");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template WHERE entry IN(66292,66581,67067,67068,67069) OR ScriptName LIKE 'npc_arboretum_%' OR ScriptName LIKE 'npc_jade_forest_%'");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE flight_spell_scripts LIKE legion_world.spell_script_names");
        WorldDatabase.DirectExecute("INSERT INTO flight_spell_scripts SELECT * FROM legion_world.spell_script_names "
            "WHERE ScriptName LIKE 'spell_jade_forest_%' OR ScriptName LIKE 'spell_arboretum_%'");
        WorldDatabase.DirectExecute("ALTER TABLE flight_spell_scripts RENAME TO spell_script_names");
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
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_the_jade_forest();
        sScriptMgr->SwapScriptContext(true);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTriggered();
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
    auto& rell = Actor(map, 66581, TwinspireRellSpawn);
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
        Require(!sObjectMgr->GetCreatureData(ParkedSpawn), "The original route already had the optional parked flight");
        std::cout << "EXPECTED COUNTERFACTUAL: Rell provides the quest but his aircraft is missing.\n";
        return;
    }

    auto& rogers = Actor(map, Rogers, RogersSpawn);
    Greet(player, rogers);
    Require(!player.GetQuestObjectiveData(QuestId, Arrival), "A remote gossip packet awarded Paw'don arrival");
    auto& source = Actor(map, Parked, ParkedSpawn);
    auto click = [&]
    {
        WorldPackets::Spells::SpellClick board{WorldPacket(CMSG_SPELL_CLICK)};
        board.SpellClickUnitGuid = source.GetGUID();
        session->HandleSpellClick(board);
    };
    click();
    Require(player.GetSummonList(Aircraft)->empty(), "A distant native click spawned the aircraft");
    Move(player, source.GetPosition());
    player.UpdateObjectVisibility(true);
    click();
    Tick(player, 1000);
    auto aircraft = player.GetVehicleCreatureBase();
    Require(aircraft && aircraft->GetEntry() == Aircraft && aircraft->GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetUnitBeingMoved() == &player, "The original click did not board the configured passenger seat");
    auto first = aircraft->GetGUID();
    player.ExitVehicle();
    Tick(player, 600);
    Require(player.IsBeingTeleportedNear() && !player.GetQuestObjectiveData(QuestId, Arrival),
        "An interrupted flight did not offer the return without granting progress");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    session->HandleMoveTeleportAck(ack);
    aircraft->Update(500);
    source.RemoveCreatureSpellCooldown(131866);
    click();
    Tick(player, 1000);
    aircraft = player.GetVehicleCreatureBase();
    Require(aircraft && aircraft->GetGUID() != first, "A fresh click after recovery could not board a new flight");
    bool sawAttacker = false, sawParachute = false;
    for (unsigned tick = 0; tick != 1500 && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; ++tick)
    {
        aircraft->Unit::Update(30);
        aircraft->AI()->UpdateAI(30);
        map.MoveAllCreaturesInMoveList();
        player.Unit::Update(30);
        sawAttacker |= !player.GetSummonList(Attacker)->empty();
        sawParachute |= player.HasAura(Parachute) && !player.GetVehicle();
        if (player.GetVehicle())
            Require(!player.GetQuestObjectiveData(QuestId, Arrival), "The aircraft awarded credit before landing");
    }
    Require(sawAttacker && sawParachute && !player.GetVehicle() && !player.HasAura(Parachute),
        "The original attacker, parachute and flight cleanup were not observed");
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Arrival) == 1,
        "The descent did not complete Onward and Inward upon reaching the landing");
    Move(player, rogers.GetPosition());
    Greet(player, rogers);
    Require(player.GetQuestObjectiveData(QuestId, Arrival) == 1, "A second greeting duplicated arrival credit");
    Reward(player, rogers, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "Rogers did not issue the normal reward");
    std::cout << "PASS Paw'don flight: actual launch click, passenger, native attacker and parachute, grounded receipt and Rogers reward.\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPawdon, false); }
