#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "MovementPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "Vehicle.h"
#include "WolfKodoFable.h"

void AddSC_durotar();

namespace
{
namespace Fable = WolfKodoFable;
constexpr uint32 ShinSpawn = 79164;
Position const Finale{1337.27f, -4787.48f, 23.6356f, 0.536606f};

struct Guide : Creature
{
    Guide() : Creature(false) { }
    ~Guide()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

void LoadFable()
{
    auto row = WorldDatabase.Query(
#include "NativeWolfKodoFable.inc"
    );
    Require(row && row->GetRowCount() == 1, "Missing the fable quest template");
    auto* quest = new Quest(row->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[Fable::Quest] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(Fable::Quest, quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=25205");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Fable::Kodo &&
        objective->Fetch()[5].GetUInt32() == 1, "The original fable objective changed");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(79164,146730818,146730816)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(39380,39364,39365,-146730816)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(39364,39365)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void MakeRider(LootPlayer& player, bool accepted)
{
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    player.setFactionForRace(RACE_ORC);
    player.InitDisplayIds();
    player.SetLevel(12);
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    if (accepted)
    {
        player.SetQuestStatus(Fable::Quest, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, Fable::Quest);
    }
}

Creature* StartRide(LootPlayer& player, Creature& guide)
{
    guide.AI()->sGossipSelect(&player, 11209, 0);
    Tick(player, 1500);
    GuidList const owned = *player.GetSummonList(Fable::Wolf);
    if (owned.empty())
        return nullptr;
    Require(owned.size() == 1, "Fable spawned more than one wolf");
    Creature* wolf = player.GetMap()->GetCreature(owned.front());
    Require(wolf && wolf->GetVehicleKit() && wolf->GetVehicleKit()->GetPassenger(0) == &player &&
        wolf->HasQuestObjectScope(), "Native summon, scope or actual seat 0 boarding failed");
    return wolf;
}

void CheckFable()
{
    auto spawn = sObjectMgr->GetCreatureData(ShinSpawn);
    Require(spawn, "Missing Shin's real placement");
    sObjectMgr->RemoveCreatureFromGrid(ShinSpawn, spawn);
    Map map(Fable::MapId, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    Guide shin;
    Require(shin.LoadCreatureFromDB(ShinSpawn, &map, true) && shin.AI(), "Could not load Shin");
    auto session = [] { return new WorldSession(0, "Fable native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start = shin.GetNearPosition(2.0f, 0.0f);
    LootPlayer rejected(session(), map, 2520501, start), rider(session(), map, 2520502, start),
        bystander(session(), map, 2520503, Finale);
    MakeRider(rejected, false);
    MakeRider(rider, true);
    MakeRider(bystander, true);
    Require(!StartRide(rejected, shin), "A player without the quest started the fable");
    Creature* wolf = StartRide(rider, shin);
    Require(wolf && StartRide(rider, shin) == wolf, "Accepted rider or duplicate protection failed");
    wolf->AI()->UpdateAI(100);
    Require(rider.HasAura(Fable::Hunting, wolf->GetGUID()), "Native Hunting did not reach its rider");
    rider.ExitVehicle();
    wolf->AI()->UpdateAI(100);
    map.RemoveAllObjectsInRemoveList();
    Require(!rider.GetVehicle() && !rider.HasAura(Fable::Hunting) && rider.GetQuestStatus(Fable::Quest) == QUEST_STATUS_INCOMPLETE,
        "An early dismount awarded progression or kept control");

    wolf = StartRide(rider, shin);
    Require(wolf, "Early dismount prevented restarting");
    wolf->AI()->UpdateAI(100);
    map.CreatureRelocation(wolf, Finale.GetPositionX(), Finale.GetPositionY(), Finale.GetPositionZ(), Finale.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    wolf->AI()->UpdateAI(100);
    Require(rider.GetQuestStatus(Fable::Quest) == QUEST_STATUS_INCOMPLETE, "Arrival prematurely awarded credit");
    // Children can be ordinary temporary summons with no properties row. Query
    // the actual map actors and distinguish their inherited scope from the anchors.
    std::list<Creature*> actors;
    wolf->GetCreatureListWithEntryInGrid(actors, Fable::Kodo, 15.0f);
    uint32 scoped = 0;
    for (Creature* actor : actors)
        if (actor->HasQuestObjectScope())
        {
            Require(actor->GetQuestObjectScope().lock() == wolf->GetQuestObjectScope().lock() &&
                actor->CanTargetQuestObject(&rider) && !actor->CanTargetQuestObject(&bystander), "Kodo scope leaked to a bystander");
            ++scoped;
        }
    Require(scoped == 2, "Missing the two owned Kodos");

    wolf->AI()->UpdateAI(100);
    for (int i = 0; i < 4; ++i)
        wolf->AI()->UpdateAI(6000);
    Require(rider.GetQuestStatus(Fable::Quest) == QUEST_STATUS_INCOMPLETE && !rider.IsBeingTeleported(),
        "Morale or return was issued before the final line");
    wolf->AI()->UpdateAI(5000);
    Require(rider.GetQuestStatus(Fable::Quest) == QUEST_STATUS_COMPLETE && rider.IsBeingTeleportedNear() &&
        !rider.GetVehicle() && !bystander.IsBeingTeleported() && bystander.GetQuestStatus(Fable::Quest) == QUEST_STATUS_INCOMPLETE,
        "The completed story did not return and credit only the actual rider");

    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = rider.GetGUID();
    rider.GetSession()->HandleMoveTeleportAck(ack);
    Require(!rider.IsBeingTeleported() && rider.GetExactDist2d(&shin) < 6.0f, "Native return acknowledgment was not accepted at Shin");
    map.RemoveAllObjectsInRemoveList();
    Require(!StartRide(rider, shin), "A completed fable started again");
    std::cout << "PASS native fable spell, vehicle seat, dismount/retry, scoped Kodos, final narration, rider-only credit and return ACK.\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1, {}}});
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_durotar();
        sScriptMgr->SwapScriptContext(true);
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadFable();
        CheckFable();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
