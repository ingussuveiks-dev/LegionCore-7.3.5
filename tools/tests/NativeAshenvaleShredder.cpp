#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "Spell.h"
#include "Vehicle.h"

void AddSC_generic_spell_scripts();

namespace
{
constexpr uint32 Shredding = 13698;
constexpr uint32 Sabotage = 26457;
constexpr uint32 Shredder = 33706;
constexpr uint32 Explosives = 194482;
constexpr uint32 Board = 63517;
constexpr uint32 Saw = 63520;
constexpr uint32 ReturnCredit = 33709;

void LoadShredder(char const* migration)
{
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(9518,13698,26457)");
    LoadBarrensQuests(query.c_str(), 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=111464 OR (map=1 AND areaId=437 AND id=33706)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND areaId=437 AND id=194482");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13698,26457)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(13698,26457)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(63517,63520,63555,63600,63602,63603)");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) VALUES(63471,'spell_spawn_blood_pool')");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts SELECT * FROM legion_world.areatrigger_scripts WHERE entry<>9756");
    WorldDatabase.DirectExecute("INSERT INTO areatrigger_scripts (entry,ScriptName) VALUES(9756,'areatrigger_gen_foxflower_scraps')");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=33706) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(63517,63520,63555,63600,63602,63603))");
    if (migration && *migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE conditions");
        Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Shredder gating requires connection-local conditions");
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_generic_spell_scripts();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
}

void UpdateRide(LootPlayer& player, Creature& vehicle, uint32 duration)
{
    auto& map = *player.GetMap();
    for (uint32 time = 0; time < duration; time += 100)
    {
        player.Unit::Update(100);
        if (vehicle.IsInWorld())
            vehicle.Update(100);
        map.MoveAllCreaturesInMoveList();
    }
}

bool BoardShredder(LootPlayer& player, Creature& vehicle)
{
    Move(player, vehicle.GetPosition());
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = vehicle.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    UpdateRide(player, vehicle, 700);
    return player.GetVehicleCreatureBase() == &vehicle && player.GetUnitBeingMoved() == &vehicle;
}

void MoveRide(LootPlayer& player, Creature& vehicle, Position const& position)
{
    auto& map = *player.GetMap();
    Move(player, position);
    map.CreatureRelocation(&vehicle, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    map.MoveAllCreaturesInMoveList();
}

void UseSaw(LootPlayer& player, Creature& vehicle, GameObject& object)
{
    MoveRide(player, vehicle, object.GetPosition());
    vehicle.RemoveCreatureSpellCooldown(Saw);
    vehicle.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Saw));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = Saw;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Saw,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    packet.Cast.Target.Unit = object.GetGUID();
    player.GetSession()->HandleCastSpellOpcode(packet);
    UpdateRide(player, vehicle, 1000);
    object.Update(1000);
}

void CheckShredder()
{
    char const* migration = std::getenv("LEGION_ASHENVALE_SHREDDER_MIGRATION");
    LoadShredder(migration);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto& sentinel = Actor(map, 17287, 111464);
    auto& first = Actor(map, Shredder, 111929);
    Require(first.GetVehicleKit() && first.HasSpell(Saw), "The original Warsong Shredder lacks a vehicle or its native saw");
    LootPlayer player(KeepSession(map, "Ashenvale Shredder operator"), map, 6601996, sentinel.GetPosition());
    PrepareVisitor(player, RACE_NIGHTELF);
    player.SetLevel(24);

    bool const boardedBeforeQuest = BoardShredder(player, first);
    std::cout << "POINT Shredder before quest=" << boardedBeforeQuest << " seat=" << bool(first.GetVehicleKit()->GetPassenger(0)) << '\n';
    if (migration)
        Require(!boardedBeforeQuest, "The shared Shredder accepted a driver without the quest");
    if (boardedBeforeQuest)
        player.ExitVehicle();
    Move(player, sentinel.GetPosition());
    Accept(player, sentinel, Shredding);
    Require(!player.IsActiveQuest(Shredding), "Luciel offered Explosives Shredding before Agents of Destruction");
    player.SetRewardedQuest(Sabotage);
    Accept(player, sentinel, Shredding);
    Require(player.GetQuestStatus(Shredding) == QUEST_STATUS_INCOMPLETE, "Luciel did not offer Shredding after the active predecessor");
    Require(BoardShredder(player, first), "The accepted player could not operate the original Shredder through spell click");
    if (migration)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(Shredding);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        UpdateRide(player, first, 2600);
        map.RemoveAllObjectsInRemoveList();
        Require(!player.IsActiveQuest(Shredding) && !player.GetVehicle() && player.GetUnitBeingMoved() == &player,
            "The abandoned ride retained the old quest or driver controls");
        Move(player, sentinel.GetPosition());
        Accept(player, sentinel, Shredding);
        Require(player.GetQuestStatus(Shredding) == QUEST_STATUS_INCOMPLETE && BoardShredder(player, Actor(map, Shredder, 111930)),
            "The new accepted attempt could not board a different genuine Shredder");
    }
    auto& vehicle = *player.GetVehicleCreatureBase();
    MoveRide(player, vehicle, sentinel.GetPosition());
    UpdateRide(player, vehicle, 2200);
    Require(player.GetVehicleCreatureBase() == &vehicle && !player.GetQuestObjectiveData(Shredding, ReturnCredit),
        "A visit before destroying eight explosives prematurely ended the ride");
    auto placements = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=194482 AND areaId=437 ORDER BY guid");
    Require(placements && placements->GetRowCount() >= 8, "The area lacks eight original explosives");
    do
    {
        uint64 const guid = placements->Fetch()[0].GetUInt64();
        auto placement = sObjectMgr->GetGOData(guid);
        Require(placement, "An original Horde explosive has no placement");
        map.LoadGrid(placement->posX, placement->posY);
        auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Explosives, guid));
        Require(object && object->isSpawned(), "An original Horde explosive did not publish");
        for (uint32 time = 0; object->getLootState() == GO_NOT_READY && time < 30000; time += 1000)
            object->Update(1000);
        uint32 const before = player.GetQuestObjectiveData(Shredding, Explosives);
        UseSaw(player, vehicle, *object);
        uint32 const after = player.GetQuestObjectiveData(Shredding, Explosives);
        std::cout << "POINT Shredder box " << guid << " count=" << before << " to " << after << " state=" << uint32(object->GetGoState()) << '\n';
        if (after > before && before == 0)
        {
            UseSaw(player, vehicle, *object);
            Require(player.GetQuestObjectiveData(Shredding, Explosives) == after, "The same explosive credited twice in one destructive activation");
        }
    } while (player.GetQuestObjectiveData(Shredding, Explosives) < 8 && placements->NextRow());
    Require(player.GetQuestObjectiveData(Shredding, Explosives) == 8 && !player.GetQuestObjectiveData(Shredding, ReturnCredit),
        "The original saw did not credit eight explosives independently of the actual return");

    player.ExitVehicle();
    Move(player, sentinel.GetPosition());
    Reward(player, sentinel, Shredding);
    Require(!player.GetQuestRewardStatus(Shredding) && player.GetQuestObjectiveData(Shredding, Explosives) == 8,
        "The sentinel awarded a return on foot or removed legitimate progress after exiting");
    auto& returning = Actor(map, Shredder, 111932);
    Require(BoardShredder(player, returning), "The driver could not continue the return with a fresh Shredder");
    MoveRide(player, returning, sentinel.GetPosition());
    UpdateRide(player, returning, 2500);
    Require(player.GetQuestStatus(Shredding) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Shredding, ReturnCredit) == 1,
        "The original Shredder did not credit its real return to Luciel");
    map.RemoveAllObjectsInRemoveList();
    Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player, "The real return did not release the vehicle seat and mover");
    Reward(player, sentinel, Shredding);
    Require(player.GetQuestRewardStatus(Shredding), "The original Sentinel did not grant the actual Shredding reward");
    if (migration)
        Require(!BoardShredder(player, Actor(map, Shredder, 111931)), "A rewarded quest continued to admit a new Shredder driver");
    player.GetSession()->SetPlayer(nullptr);
    if (!migration && boardedBeforeQuest)
        std::cout << "EXPECTED COUNTERFACTUAL the stock Shredder admitted a player without the quest\n";
    else
        std::cout << "PASS Ashenvale Shredder boarding, native saw, eight objects and Luciel return and reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShredder, false); }
