#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectPackets.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "SpellPackets.h"
#include "Vehicle.h"

#include <fstream>

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Pandaria = 870, Report = 29730, Prerequisite = 31239, Riko = 55648, Gorrok = 55671;
constexpr uint32 Sign = 209615, Statue = 55378, Widow = 55381;
constexpr uint64 SignSpawn = 78983, RikoSpawn = 230927;

void LoadReport(bool baseline)
{
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29730,31239) ORDER BY ID");
    LoadBarrensQuests(query.c_str(), 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=230927");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=78983");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=29730");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=29730");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=55378");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template "
            "WHERE entry IN(55648,55671,55378,55381) OR ScriptName LIKE 'npc_arboretum_%' OR ScriptName LIKE 'npc_jade_forest_%'");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template "
            "WHERE entry=209615 OR ScriptName LIKE 'go_jade_forest_%'");
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "The Riko migration is missing");
        std::string sql;
        for (std::string line; std::getline(input, line);)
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
    Require(sObjectMgr->LoadTrinityStrings(), "Player strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTriggered();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, RikoSpawn + 1);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, SignSpawn + 1);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
}

void AcknowledgeTeleport(Player& player, char const* failure)
{
    Require(player.IsBeingTeleportedNear(), failure);
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.IsBeingTeleportedNear(), "The near teleport was not acknowledged");
}

void TalkTo(Player& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Select(Player& player, Creature const& actor, uint32 menu)
{
    WorldPackets::NPC::GossipSelectOption choose{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    choose.GossipUnit = actor.GetGUID();
    choose.GossipID = menu;
    choose.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(choose);
}

void UseSign(Player& player, GameObject const& sign)
{
    WorldPacket wire(CMSG_GAME_OBJ_USE);
    wire << sign.GetGUID();
    WorldPackets::GameObject::GameObjectUse use(std::move(wire));
    use.Read();
    player.GetSession()->HandleGameObjectUse(use);
}

void Inspect(Player& player, Creature const& statue)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = statue.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

Creature& ReportActor(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto actor = ObjectAccessor::GetCreature(player, guid); actor && actor->HasQuestObjectScope() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            return *actor;
    throw std::runtime_error("Missing native actor " + std::to_string(entry));
}

void CheckReport()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    LoadReport(baseline);
    Map map(Pandaria, 403, 0, DIFFICULTY_NONE);
    auto spawn = sObjectMgr->GetCreatureData(RikoSpawn);
    auto signSpawn = sObjectMgr->GetGOData(SignSpawn);
    Require(spawn && signSpawn, "The original report questgiver or sign was not loaded");
    map.LoadGrid(spawn->posX, spawn->posY);
    map.LoadGrid(signSpawn->posX, signSpawn->posY);
    auto riko = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, Riko, RikoSpawn));
    auto sign = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Pandaria, Sign, SignSpawn));
    Require(riko && sign, "The original report actors did not spawn");
    LootPlayer player(KeepSession(map, "Scouting report owner"), map, 787, riko->GetPosition());
    LootPlayer visitor(KeepSession(map, "Scouting report visitor"), map, 788, riko->GetPosition());
    for (auto subject : {&player, &visitor})
    {
        PrepareVisitor(*subject, RACE_ORC);
        subject->SetLevel(86);
        subject->GetMotionMaster()->Initialize();
        subject->SetRewardedQuest(Prerequisite);
        subject->UpdateZone(subject->GetZoneId(), subject->GetAreaId());
    }
    Accept(player, *riko, Report);
    Require(player.GetQuestStatus(Report) == QUEST_STATUS_INCOMPLETE, "Riko did not offer his original report");
    if (baseline)
    {
        Require(!player.IsBeingTeleported() && player.GetSummonList(Gorrok)->empty(), "The original report unexpectedly started");
        std::cout << "EXPECTED COUNTERFACTUAL: Riko can issue the report but never starts Gorrok's route\n";
        return;
    }
    AcknowledgeTeleport(player, "Initial transfer from Riko was not sent");
    auto& interrupted = ReportActor(player, Gorrok);
    interrupted.AI()->UpdateAI(100);
    Tick(player, 1000);
    Require(player.GetVehicleCreatureBase() == &interrupted, "The first attempt could not board Gorrok");
    auto oldVehicle = interrupted.GetGUID();
    player.ExitVehicle();
    Tick(player, 600);
    AcknowledgeTeleport(player, "Interrupted report did not request the return to Riko");
    interrupted.Update(500);
    Require(player.GetQuestStatus(Report) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(Report, Sign), "Exiting early awarded report progression");
    TalkTo(player, *riko);
    Require(player.PlayerTalkClass->GetGossipMenu().GetItem(0), "Riko did not expose a retry for an interrupted report");
    Select(player, *riko, Riko);
    AcknowledgeTeleport(player, "Riko retry did not issue the new transfer");
    auto& gorrok = ReportActor(player, Gorrok);
    Require(gorrok.GetGUID() != oldVehicle, "Retry selected the old Gorrok");
    gorrok.AI()->UpdateAI(100);
    Tick(player, 1000);
    Require(player.GetVehicleCreatureBase() == &gorrok && player.GetUnitBeingMoved() == &gorrok &&
        gorrok.GetVehicleKit()->GetPassenger(0) == &player, "The original Legion seat did not give control of Gorrok");
    auto& statue = ReportActor(player, Statue);
    auto& widow = ReportActor(player, Widow);
    auto visit = [&](Position const& position)
    {
        map.CreatureRelocation(&gorrok, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
        Move(player, position);
    };
    visit(statue.GetPosition());
    Inspect(player, statue);
    Require(!player.GetQuestObjectiveData(Report, Statue), "The statue accepted out of order");
    visit(widow.GetPosition());
    TalkTo(player, widow);
    Select(player, widow, Widow);
    Require(!player.GetQuestObjectiveData(Report, Widow), "The widow accepted out of order");
    visit(sign->GetPosition());
    Move(visitor, sign->GetPosition());
    UseSign(visitor, *sign);
    Require(!visitor.GetQuestObjectiveData(Report, Sign), "An unrelated visitor received sign credit");
    UseSign(player, *sign);
    UseSign(player, *sign);
    Require(player.GetQuestObjectiveData(Report, Sign) == 1, "The original sign did not credit exactly once");
    visit(statue.GetPosition());
    Inspect(player, statue);
    Inspect(player, statue);
    Require(player.GetQuestObjectiveData(Report, Statue) == 1, "The actual statue click did not credit exactly once");
    visit(widow.GetPosition());
    TalkTo(player, widow);
    Require(player.PlayerTalkClass->GetGossipMenu().GetItem(0), "The private widow did not offer the original conversation");
    Select(player, widow, Widow);
    Require(player.GetQuestObjectiveData(Report, Widow) == 1 && player.GetQuestStatus(Report) == QUEST_STATUS_COMPLETE,
        "The actual Widow choice did not complete the report");
    gorrok.AI()->UpdateAI(2500);
    Tick(player, 500);
    Require(!player.GetVehicle(), "The terminal report retained player control of Gorrok");
    AcknowledgeTeleport(player, "Finished report did not request the return to Riko");
    Require(player.IsWithinDistInMap(riko, INTERACTION_DISTANCE), "The finished episode did not return to Riko");
    Reward(player, *riko, Report);
    Require(player.GetQuestRewardStatus(Report), "Riko did not award the finished report");
    std::cout << "PASS native Riko offer, acknowledged transfer, controlled Gorrok seat, three ordered interactions, return and reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckReport);
}
