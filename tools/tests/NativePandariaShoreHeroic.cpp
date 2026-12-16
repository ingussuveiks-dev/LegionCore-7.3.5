#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AchievementMgr.h"
#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "GameObjectModel.h"
#include "GameObjectPackets.h"
#include "LFGMgr.h"
#include "LootMgr.h"
#include "MapInstanced.h"
#include "MiscPackets.h"
#include "MovementPackets.h"
#include "ScenarioMgr.h"
#include "Transport.h"
#include "TransportMgr.h"
#include "../../src/server/scripts/Scenario/ABrewingStorm/a_brewing_storm.h"
namespace CryptData
{
#include "../../src/server/scripts/Scenario/CryptOfForgottenKings/crypt_of_forgotten_kings.h"
}
namespace BloodData
{
#include "../../src/server/scripts/Scenario/BloodInTheSnow/blood_in_the_snow.h"
}
namespace RagefireData
{
#include "../../src/server/scripts/Scenario/TheSecretsOfRagefire/the_secrets_of_ragefire.h"
}

void AddSC_a_brewing_storm();
void AddSC_instance_a_brewing_storm();
void AddSC_crypt_of_forgotten_kings();
void AddSC_instance_crypt_of_forgotten_kings();
void AddSC_blood_in_the_snow();
void AddSC_instance_blood_in_the_snow();
void AddSC_the_secrets_of_ragefire();
void AddSC_instance_the_secrets_of_ragefire();

struct PandariaCreditQueue
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(PandariaCreditQueue);
};
template struct FixtureAccess<PandariaCreditQueue, &Unit::m_Functions>;

namespace
{
constexpr uint32 Pandaria = 870, Isle = 1064, ShipMap = 1133, Ship = 218815;
constexpr uint32 Orders = 218084, OrdersItem = 95371, Uzan = 69272, Tukwa = 69201;
constexpr uint32 Taoshi = 69413, HeroicCredit = 71496, BrewingStorm = 1005;
constexpr uint32 BossGuid = 147001043, Crypt = 1030, AbominationGuid = 147003086;
constexpr uint32 CryptChamberTrigger = 8340, DestroyTheSha = 3;
constexpr uint32 BloodInTheSnow = 1130, HekimaGuid = 147014080, MoiraGuid = 147014081;
constexpr uint32 Ragefire = 1131, ElagloGuid = 147015038;

struct Route
{
    uint8 Race;
    uint32 ShoreQuest, Receiver, ReceiverGuid, Captain, CaptainGuid, DeedsQuest, DeedsNpc, DeedsGuid;
};

constexpr Route Alliance{RACE_HUMAN, 32607, 67992, 220693, Uzan, 25312740, 32900, 64101, 231605};
constexpr Route Horde{RACE_ORC, 32676, 67990, 216822, Tukwa, 25312741, 32901, 66998, 231127};

class RoutePet : public LootPet
{
public:
    RoutePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        setFaction(owner.getFaction());
        m_ControlledByPlayer = true;
    }
};

struct MapMember
{
    LootPlayer& Player;
    MapMember(LootPlayer& player, Map& map) : Player(player) { Player.GetMapRef().link(&map, &Player); }
    ~MapMember() { Player.GetMapRef().unlink(); }
};

void LoadPandaria()
{
    auto characterDb = CharacterDatabase.Query("SELECT @@port, DATABASE()");
    auto worldDb = WorldDatabase.Query("SELECT @@port, DATABASE()");
    Require(characterDb && worldDb && characterDb->Fetch()[1].GetString() == "fixture_char" &&
        worldDb->Fetch()[1].GetString() == "legion_world" && worldDb->Fetch()[0].GetUInt32() != 3306 &&
        characterDb->Fetch()[0].GetUInt32() == worldDb->Fetch()[0].GetUInt32(),
        "The probe requires the disposable loopback database");

    LoadBarrensQuests(
#include "NativePandariaShoreHeroicQuest.inc"
        , 4);
    for (uint32 id : {Alliance.ShoreQuest, Horde.ShoreQuest, Alliance.DeedsQuest, Horde.DeedsQuest})
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        auto row = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", id);
        Require(quest && row, "Missing quest template or native addon");
        quest->LoadQuestTemplateAddon(row->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
        if (id == Alliance.ShoreQuest || id == Horde.ShoreQuest)
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map IN(1005,1030,1130,1131) OR guid IN(220068,220693,216822,25312740,25312741,231605,231127)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map IN(1005,1030,1130,1131) OR guid=100102");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(218084,218815) OR entry IN(SELECT DISTINCT id FROM gameobject)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32607,32676,32900,32901)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(32607,32676,32900,32901)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map IN(1005,1030,1130,1131)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(58739,58740,61707,61766,61783) OR CreatureID IN(SELECT DISTINCT id FROM creature WHERE map IN(1130,1131))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(69201,69272)");

    std::unordered_map<uint32, std::vector<uint32>> maps{{Pandaria,{}},{Isle,{}},{BrewingStorm,{}},{ShipMap,{}},{Crypt,{}},{BloodInTheSnow,{}},{Ragefire,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);

    for (uint32 map : {1005u, 1030u, 1099u, 1130u, 1131u, 1144u})
        for (auto difficulty : {DIFFICULTY_HC_SCENARIO, DIFFICULTY_N_SCENARIO})
        {
            auto const* entry = sDB2Manager.GetMapDifficultyData(map, difficulty);
            Require(entry && entry->MaxPlayers == 3, "A native three-player scenario mode is missing");
        }

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    LootIdSet captainLoot;
    LootTemplates_Creature.LoadAndCollectLootIds(captainLoot);
    Require(captainLoot.count(Uzan) && captainLoot.count(Tukwa), "The native captain loot templates did not load");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadScenarioData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sCreatureTextMgr->LoadCreatureTexts();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadCompletedAchievements();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sTransportMgr->LoadTransportTemplates();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_a_brewing_storm();
    AddSC_instance_a_brewing_storm();
    AddSC_crypt_of_forgotten_kings();
    AddSC_instance_crypt_of_forgotten_kings();
    AddSC_blood_in_the_snow();
    AddSC_instance_blood_in_the_snow();
    AddSC_the_secrets_of_ragefire();
    AddSC_instance_the_secrets_of_ragefire();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Player, 705);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ElagloGuid);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 147030000);
}

Creature& LoadActor(Map& map, uint32 entry, uint32 guid)
{
    auto const* spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == map.GetId(), "Missing actual actor placement");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "Actual actor did not publish");
    return *actor;
}

void Ready(LootPlayer& player, uint8 race)
{
    player.SetRace(race);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.SetLevel(90);
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetReputationMgr().LoadFromDB({});
    player.GetMotionMaster()->Initialize();
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void FlushCredit(LootPlayer& player)
{
    (player.*Access(PandariaCreditQueue{})).Update(300);
}

void ClickOrders(LootPlayer& player, GameObject const& orders)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = orders.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    for (uint32 elapsed = 0; elapsed < 3000; elapsed += 100)
        player.Unit::Update(100);
}

void CheckShore(Route const& route, Route const& other)
{
    Map map(Isle, 300, 0, DIFFICULTY_NONE);
    auto const authored = WorldDatabase.Query("SELECT guid FROM transports WHERE entry=218815");
    Require(authored && authored->GetRowCount() == 1, "The native outside ship has no startup row");
    auto& taoshi = LoadActor(map, Taoshi, 220068);
    LootPlayer player(KeepSession(map, "Shore leave"), map, 700, taoshi.GetPosition());
    Ready(player, route.Race);
    auto const* ordersSpawn = sObjectMgr->GetGOData(100102);
    Require(ordersSpawn && ordersSpawn->id == Orders, "Workshop Orders must use the actual outside object");
    map.LoadGrid(ordersSpawn->posX, ordersSpawn->posY);
    auto* orders = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Isle, Orders, 100102));
    Require(orders && orders->isSpawned(), "Workshop Orders did not load");
    Move(player, orders->GetPosition());
    ClickOrders(player, *orders);
    Require(!player.GetItemByEntry(OrdersItem), "Orders leaked to a visitor without a quest");
    Move(player, taoshi.GetPosition());
    Accept(player, taoshi, other.ShoreQuest);
    Require(!player.IsActiveQuest(other.ShoreQuest), "Taoshi showed the other faction's quest");
    Accept(player, taoshi, route.ShoreQuest);
    Require(player.IsActiveQuest(route.ShoreQuest), "Taoshi did not start Extended Shore Leave");
    ClickOrders(player, *orders);
    Require(!player.GetItemByEntry(OrdersItem), "A distant click gave Workshop Orders");
    Move(player, orders->GetPosition());
    ClickOrders(player, *orders);
    ClickOrders(player, *orders);
    Require(player.GetItemCount(OrdersItem) == 1 && player.IsActiveQuest(route.ShoreQuest),
        "The existing object spell should create one set of orders and wait for the real captain death");

    auto* ship = sTransportMgr->CreateTransport(Ship, authored->Fetch()[0].GetUInt64(), &map);
    Require(ship && ship->GetGOInfo()->GetSpawnMap() == ShipMap && ship->m_model, "The outdoor ship or its collision could not load");
    auto const& frames = ship->GetKeyFrames();
    auto dock = std::find_if(frames.begin(), frames.end(), [](auto const& frame) { return frame.Node->ID == 75933; });
    Require(dock != frames.end() && dock->DepartureTime - dock->ArriveTime == 10000,
        "The native Stormsea dock and dwell period are missing");
    auto const& at = dock->Node->Loc;
    map.LoadGrid(at.X, at.Y);
    ship->Update(dock->ArriveTime + 200);
    Require(ship->GetExactDist2d(at.X, at.Y) < 0.1f, "The original transport did not arrive at Stormsea Landing");
    if (ship->_staticPassengers.empty())
        ship->LoadStaticPassengers();
    map.Update(10);
    ship->Update(200);
    map.MoveAllCreaturesInMoveList();

    Creature* captain = nullptr;
    for (auto* object : ship->_staticPassengers)
        if (auto* actor = object->ToCreature(); actor && actor->GetEntry() == route.Captain && actor->GetDBTableGUIDLow() == route.CaptainGuid)
            captain = actor;
    Require(captain && captain->IsInWorld() && captain->IsAlive() && captain->GetTransport() == ship,
        "The captain is not a real moving passenger");
    float const floor = ship->m_model->getHeight(captain->GetPositionX(), captain->GetPositionY(),
        captain->GetPositionZ() + 0.1f, 1.0f, ship->GetPhases(), false);
    Require(std::abs(floor - captain->GetPositionZ()) < 0.15f, "The captain stands off the native deck");

    Move(player, captain->GetPosition());
    ship->AddPassenger(&player);
    Require(player.IsValidAttackTarget(captain), "The live captain must be hostile to the quest faction");
    if (route.Race == RACE_ORC)
    {
        RoutePet pet(player, map);
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Missing owner for the pet final blow");
        pet.DealDamage(captain, 1000000000);
    }
    else
        player.DealDamage(captain, 1000000000);
    FlushCredit(player);
    Require(!captain->IsAlive() && player.GetQuestStatus(route.ShoreQuest) == QUEST_STATUS_COMPLETE,
        "The actual captain death or native Tuk'wa alias did not complete the quest");
    ship->RemovePassenger(&player);
    auto& receiver = LoadActor(map, route.Receiver, route.ReceiverGuid);
    Move(player, receiver.GetPosition());
    Reward(player, receiver, route.ShoreQuest);
    Require(player.GetQuestStatus(route.ShoreQuest) == QUEST_STATUS_REWARDED && !player.GetItemByEntry(OrdersItem),
        "The faction leader did not take the orders and pay the reward");
    ship->UnloadStaticPassengers();
    map.RemoveAllObjectsInRemoveList();
    map.RemoveFromMap<Transport>(ship, true);
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS quest " << route.ShoreQuest << " Taoshi, real orders, native dock and captain passenger death, faction reward\n";
}

void ChangeMap(LootPlayer& player, Map& destination, Position const& position)
{
    player.CombatStop(true);
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&destination);
    player.Relocate(position);
    destination.LoadGrid(position.GetPositionX(), position.GetPositionY());
    destination.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(position.GetPositionX(), position.GetPositionY())));
    player.Unit::AddToWorld();
}

void CheckDeeds(Route const& route, uint32 dungeonId, Difficulty difficulty, bool baseline)
{
    auto const* dungeon = sLFGMgr->GetLFGDungeon(dungeonId, route.Race == RACE_ORC ? HORDE : ALLIANCE);
    Require(dungeon && (dungeon->map == BrewingStorm || dungeon->map == Crypt) && dungeon->difficulty == difficulty,
        "The original LFG entrance is required");
    bool const crypt = dungeon->map == Crypt;
    uint32 const bossGuid = crypt ? AbominationGuid : BossGuid;
    uint32 const bossEntry = crypt ? uint32(CryptData::NPC_ABOMINATION_OF_ANGER) : uint32(NPC_BOROKHULA_THE_DESTROYER);
    Map shrines(Pandaria, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(dungeon->map, 300);
    InstanceMap scenarioMap(dungeon->map, 300, 329000 + route.Race + dungeonId, difficulty, &parent);
    scenarioMap.CreateInstanceData(nullptr);
    auto* instance = scenarioMap.GetInstanceScript();
    Require(instance, "The original instance controller is required");
    auto& giver = LoadActor(shrines, route.DeedsNpc, route.DeedsGuid);
    LootPlayer player(KeepSession(shrines, "Heroic Deeds"), shrines, 702, giver.GetPosition());
    Ready(player, route.Race);
    Accept(player, giver, route.DeedsQuest);
    Require(player.IsActiveQuest(route.DeedsQuest) && !player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit),
        "The original Heroic Deeds quest did not start incomplete");
    ChangeMap(player, scenarioMap, Position(dungeon->x, dungeon->y, dungeon->z, dungeon->o));
    {
        MapMember member(player, scenarioMap);
        auto* scenario = sScenarioMgr->AddScenario(&scenarioMap, dungeon, &player);
        Require(scenario && scenario->GetScenarioId() == (crypt ? 39u : 65u), "The actual scenario did not create its criteria");
        scenario->Reward(true, 0);
        Require(!player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit), "A bonus reward granted Heroic Deeds early");
        auto const* spawn = sObjectMgr->GetCreatureData(bossGuid);
        Require(spawn && spawn->id == bossEntry, "The original finale spawn is missing");
        if (crypt)
        {
            instance->SetData(CryptData::DATA_JIN_IRONFIST, DONE);
            instance->SetData(CryptData::DATA_POOL_OF_LIFE, DONE);
            Require(scenario->GetCurrentStep() == CryptData::DATA_ABOMINATION_OF_ANGER, "The pool must open Search the Crypt");
        }
        Move(player, Position(spawn->posX, spawn->posY, spawn->posZ, spawn->orientation));
        auto* boss = player.FindNearestCreature(bossEntry, INTERACTION_DISTANCE);
        Require(boss && boss->GetDBTableGUIDLow() == bossGuid, "The original finale actor did not publish in the instance grid");
        if (crypt)
        {
            WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
            packet.AreaTriggerID = CryptChamberTrigger;
            packet.Entered = true;
            Move(player, Position(spawn->posX, spawn->posY, spawn->posZ + 30.0f, spawn->orientation));
            player.GetSession()->HandleAreaTrigger(packet);
            Require(scenario->GetCurrentStep() == CryptData::DATA_ABOMINATION_OF_ANGER, "A player outside the chamber volume advanced the finale");
            Move(player, boss->GetPosition());
            player.GetSession()->HandleAreaTrigger(packet);
            player.GetSession()->HandleAreaTrigger(packet);
            Require(scenario->GetCurrentStep() == DestroyTheSha, "The native chamber entrance did not open Destroy the Sha");
        }
        else
        {
            instance->SetData(DATA_MAKE_BOOMERS_BREW, DONE);
            instance->SetData(DATA_ROAD_TO_THUNDERPAW, DONE);
            for (uint32 elapsed = 0; elapsed < 10000 && boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC); elapsed += 100)
            {
                boss->Unit::Update(100);
                scenarioMap.MoveAllCreaturesInMoveList();
            }
            Require(scenario->GetCurrentStep() == DATA_SAVE_THUNDERPAW_REFUGE, "The brewing finale step was not entered");
        }
        Require(!player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit), "The earlier stages wrongly finished Heroic Deeds");
        Move(player, boss->GetPosition());
        Require(!boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && player.IsValidAttackTarget(boss),
            "The boss did not become attackable after the native activation");
        if (route.Race == RACE_ORC)
        {
            RoutePet pet(player, scenarioMap);
            pet.DealDamage(boss, 1000000000);
        }
        else
            player.DealDamage(boss, 1000000000);
        FlushCredit(player);
        uint32 const expected = !baseline && difficulty == DIFFICULTY_HC_SCENARIO ? 1 : 0;
        uint32 const chapter = crypt ? uint32(CryptData::DATA_ABOMINATION_OF_ANGER) : uint32(DATA_SAVE_THUNDERPAW_REFUGE);
        Require(!boss->IsAlive() && instance->GetData(chapter) == DONE &&
            player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit) == expected,
            "Actual scenario finale did not respect the Heroic Deeds difficulty gate");
        scenario->Reward(false, crypt ? DestroyTheSha : uint32(DATA_SAVE_THUNDERPAW_REFUGE));
        Require(player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit) == expected, "A repeated finale changed Heroic Deeds credit");
        sScenarioMgr->RemoveScenario(scenarioMap.GetInstanceId());
    }
    ChangeMap(player, shrines, giver.GetPosition());
    if (!baseline && difficulty == DIFFICULTY_HC_SCENARIO)
    {
        Require(player.GetQuestStatus(route.DeedsQuest) == QUEST_STATUS_COMPLETE, "The quest is not ready for its original giver");
        Reward(player, giver, route.DeedsQuest);
        Require(player.GetQuestStatus(route.DeedsQuest) == QUEST_STATUS_REWARDED, "The original giver did not reward Heroic Deeds");
        std::cout << "PASS quest " << route.DeedsQuest << " in LFG " << dungeonId << " actual Heroic boss death, one completion receipt and original turn-in\n";
    }
    else
    {
        Require(player.GetQuestStatus(route.DeedsQuest) == QUEST_STATUS_INCOMPLETE, "The quest advanced without an eligible Heroic finish");
        std::cout << (baseline ? "EXPECTED COUNTERFACTUAL original Heroic boss gave no Deeds credit" :
            "PASS actual Normal boss gave no Deeds credit") << " in LFG " << dungeonId << '\n';
    }
}

void CheckBloodInTheSnow(Route const& route, uint32 dungeonId, Difficulty difficulty, bool bossFirst, bool baseline = false)
{
    using namespace BloodData;
    auto const* dungeon = sLFGMgr->GetLFGDungeon(dungeonId, route.Race == RACE_ORC ? HORDE : ALLIANCE);
    Require(dungeon && dungeon->map == BloodInTheSnow && dungeon->difficulty == difficulty, "The original Blood in the Snow queue is required");
    Map shrines(Pandaria, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(BloodInTheSnow, 300);
    InstanceMap scenarioMap(BloodInTheSnow, 300, 330000 + dungeonId, difficulty, &parent);
    scenarioMap.CreateInstanceData(nullptr);
    auto* instance = scenarioMap.GetInstanceScript();
    Require(instance, "The original Blood in the Snow instance controller is required");
    auto& giver = LoadActor(shrines, route.DeedsNpc, route.DeedsGuid);
    LootPlayer player(KeepSession(shrines, "Blood in the Snow"), shrines, 702, giver.GetPosition());
    Ready(player, route.Race);
    Accept(player, giver, route.DeedsQuest);
    Require(player.IsActiveQuest(route.DeedsQuest), "The original giver did not offer Heroic Deeds");
    ChangeMap(player, scenarioMap, Position(dungeon->x, dungeon->y, dungeon->z, dungeon->o));
    {
        MapMember member(player, scenarioMap);
        auto* scenario = sScenarioMgr->AddScenario(&scenarioMap, dungeon, &player);
        Require(scenario && scenario->GetScenarioId() == 210, "The native Blood in the Snow criteria were not selected");
        auto const* spawn = sObjectMgr->GetCreatureData(HekimaGuid);
        Require(spawn && spawn->id == NPC_HEKIMA_THE_WISE, "The actual Hekima spawn is missing");
        Move(player, Position(spawn->posX, spawn->posY, spawn->posZ, spawn->orientation));
        auto* boss = scenarioMap.GetCreature(instance->GetGuidData(NPC_HEKIMA_THE_WISE));
        auto* moira = scenarioMap.GetCreature(instance->GetGuidData(NPC_MOIRA_THAURISSAN + 1));
        Require(boss && boss->GetDBTableGUIDLow() == HekimaGuid && moira && moira->GetDBTableGUIDLow() == MoiraGuid,
            "The original Hekima and final Moira did not publish");
        instance->SetData(DATA_COLD_CAVE, DONE);
        Require(scenario->GetCurrentStep() == DATA_VICTORY_OF_DEATH && player.IsValidAttackTarget(boss),
            "Cold Cave did not open the actual finale");

        std::list<Creature*> trolls;
        for (auto entry : {NPC_FROSTMANE_SNOWSTALKER, NPC_FROSTMANE_BERSERKER, NPC_FROSTMANE_BONECHILLER})
            GetCreatureListWithEntryInGrid(trolls, moira, entry, 35.0f);
        Require(trolls.size() == 16 && std::all_of(trolls.begin(), trolls.end(), [](Creature* troll) { return troll->IsAlive(); }),
            "The actual sixteen trolls near Moira did not load");
        instance->Update(2000);
        Require(instance->GetData(DATA_VICTORY_OF_DEATH) == 0, "The troll poll completed with its targets alive");

        auto defeatBoss = [&]
        {
            Move(player, boss->GetPosition());
            uint64 const lowerHealth = boss->CountPctFromMaxHealth(60);
            if (!baseline)
            {
                moira->DealDamage(boss, uint32(boss->GetHealth()));
                Require(boss->IsAlive() && boss->GetHealth() == boss->CountPctFromMaxHealth(65),
                    "An NPC's large hit crossed the companion health floor");
            }
            player.DealDamage(boss, uint32(boss->GetHealth() - lowerHealth));
            Require(boss->GetHealth() == lowerHealth, "The player could not continue Hekima below 65 percent");
            moira->DealDamage(boss, uint32(boss->GetHealth()));
            Require(boss->GetHealth() == lowerHealth, "An NPC could finish Hekima below 65 percent");
            if (route.Race == RACE_ORC)
            {
                RoutePet pet(player, scenarioMap);
                pet.DealDamage(boss, uint32(boss->GetHealth()));
                if (baseline)
                {
                    Require(boss->GetHealth() == lowerHealth, "The prior script did not reproduce the pet blockage");
                    std::cout << "EXPECTED COUNTERFACTUAL Hekima rejected the player's pet below 65 percent\n";
                    player.DealDamage(boss, uint32(boss->GetHealth()));
                }
            }
            else
                player.DealDamage(boss, uint32(boss->GetHealth()));
            Require(!boss->IsAlive(), "The controlled unit failed to finish Hekima");
        };

        auto clearTrolls = [&]
        {
            std::set<uint32> petTargets;
            for (auto* troll : trolls)
            {
                Move(player, troll->GetPosition());
                Require(player.IsValidAttackTarget(troll), "A finale troll could not be attacked");
                uint32 const entry = troll->GetEntry();
                if (!baseline && route.Race == RACE_ORC &&
                    (entry == NPC_FROSTMANE_BERSERKER || entry == NPC_FROSTMANE_BONECHILLER) && petTargets.insert(entry).second)
                {
                    moira->DealDamage(troll, uint32(troll->GetHealth()));
                    Require(troll->IsAlive() && troll->GetHealth() == troll->CountPctFromMaxHealth(65),
                        "An NPC one-hit crossed the protected troll's health floor");
                    player.DealDamage(troll, uint32(troll->GetHealth() - troll->CountPctFromMaxHealth(60)));
                    RoutePet pet(player, scenarioMap);
                    pet.DealDamage(troll, uint32(troll->GetHealth()));
                }
                else
                    player.DealDamage(troll, uint32(troll->GetHealth()));
                Require(!troll->IsAlive(), "A finale troll survived the clear");
            }
            instance->Update(2000);
        };

        if (bossFirst)
            defeatBoss();
        else
            clearTrolls();
        FlushCredit(player);
        Require(instance->GetData(DATA_VICTORY_OF_DEATH) == (bossFirst ? 1u : 2u) &&
            !player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit), "One of the two objectives granted early credit");

        if (bossFirst)
            clearTrolls();
        else
            defeatBoss();
        FlushCredit(player);
        uint32 const expected = difficulty == DIFFICULTY_HC_SCENARIO ? 1 : 0;
        Require(instance->GetData(DATA_VICTORY_OF_DEATH) == DONE &&
            player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit) == expected, "Both objectives must complete together and credit only Heroic");
        instance->Update(4000);
        FlushCredit(player);
        Require(player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit) == expected, "The troll poll credited completion twice");
        sScenarioMgr->RemoveScenario(scenarioMap.GetInstanceId());
    }
    ChangeMap(player, shrines, giver.GetPosition());
    if (difficulty == DIFFICULTY_HC_SCENARIO)
    {
        Reward(player, giver, route.DeedsQuest);
        Require(player.GetQuestStatus(route.DeedsQuest) == QUEST_STATUS_REWARDED, "The original questgiver did not award Heroic Deeds");
    }
    else
        Require(player.GetQuestStatus(route.DeedsQuest) == QUEST_STATUS_INCOMPLETE, "Normal advanced Heroic Deeds");
    std::cout << "PASS Blood in the Snow LFG " << dungeonId << (bossFirst ? " Hekima first" : " trolls first")
        << " via original deaths, native troll poll and correct difficulty credit\n";
}

void CheckRagefire(Route const& route, uint32 dungeonId, Difficulty difficulty)
{
    using namespace RagefireData;
    auto const* dungeon = sLFGMgr->GetLFGDungeon(dungeonId, route.Race == RACE_ORC ? HORDE : ALLIANCE);
    Require(dungeon && dungeon->map == Ragefire && dungeon->difficulty == difficulty, "The original Ragefire queue is required");
    Map shrines(Pandaria, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(Ragefire, 300);
    InstanceMap scenarioMap(Ragefire, 300, 331000 + dungeonId, difficulty, &parent);
    scenarioMap.CreateInstanceData(nullptr);
    auto* instance = scenarioMap.GetInstanceScript();
    Require(instance, "The Ragefire instance controller is required");
    auto& giver = LoadActor(shrines, route.DeedsNpc, route.DeedsGuid);
    LootPlayer player(KeepSession(shrines, "The Secrets of Ragefire"), shrines, 702, giver.GetPosition());
    Ready(player, route.Race);
    Accept(player, giver, route.DeedsQuest);
    Require(player.IsActiveQuest(route.DeedsQuest), "The original giver did not offer Heroic Deeds");
    ChangeMap(player, scenarioMap, Position(dungeon->x, dungeon->y, dungeon->z, dungeon->o));
    {
        MapMember member(player, scenarioMap);
        auto* scenario = sScenarioMgr->AddScenario(&scenarioMap, dungeon, &player);
        Require(scenario && scenario->GetScenarioId() == 219, "The native Ragefire criteria were not selected");
        auto const* spawn = sObjectMgr->GetCreatureData(ElagloGuid);
        Require(spawn && spawn->id == NPC_OVERSEER_ELAGLO, "The actual Elaglo spawn is missing");
        Move(player, Position(spawn->posX, spawn->posY, spawn->posZ, spawn->orientation));
        auto* boss = scenarioMap.GetCreature(instance->GetGuidData(NPC_OVERSEER_ELAGLO));
        Require(boss && boss->GetDBTableGUIDLow() == ElagloGuid && !player.IsValidAttackTarget(boss),
            "Elaglo must remain protected before The Holdout");
        instance->SetData(DATA_SEALED_GATE, DONE);
        Require(scenario->GetCurrentStep() == DATA_HOLDOUT, "Sealed Gate did not open The Holdout");
        boss->AI()->DoAction(RagefireData::ACTION_START_INTRO);
        boss->AI()->UpdateAI(4000);
        Require(instance->GetData(DATA_HOLDOUT) == IN_PROGRESS, "Elaglo did not start the native waves");

        auto advanceJump = [&](Creature& actor)
        {
            for (uint32 ms = 0; ms < 8000 && actor.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC); ms += 100)
            {
                actor.Unit::Update(100);
                scenarioMap.MoveAllCreaturesInMoveList();
            }
        };

        for (size_t size : {invKorkronAssault1.size(), invKorkronAssault2.size(), invKorkronAssault3.size(), invKorkronAssault4.size()})
        {
            std::list<Creature*> enemies;
            for (auto entry : {NPC_FLAME_HOUND, NPC_KORKRON_DARK_SHAMAN, NPC_KORKRON_DIRE_SOLDER, NPC_KORKRON_EMBERGUARD, NPC_KORKRON_SHADOWBLADE})
                GetCreatureListWithEntryInGrid(enemies, boss, entry, 220.0f);
            enemies.remove_if([boss](Creature* enemy)
            {
                return !enemy->IsAlive() || !enemy->ToTempSummon() || enemy->ToTempSummon()->GetSummonerGUID() != boss->GetGUID();
            });
            Require(enemies.size() == size && boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC),
                "A native wave is missing or Elaglo became vulnerable early");
            for (auto* enemy : enemies)
            {
                advanceJump(*enemy);
                Move(player, enemy->GetPosition());
                Require(!enemy->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && player.IsValidAttackTarget(enemy),
                    "A wave member did not finish its entrance jump");
                player.DealDamage(enemy, uint32(enemy->GetHealth()));
                Require(!enemy->IsAlive(), "A wave member survived");
            }
            FlushCredit(player);
            Require(!player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit), "Clearing a wave granted premature credit");
        }

        advanceJump(*boss);
        Move(player, boss->GetPosition());
        Require(!boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && player.IsValidAttackTarget(boss),
            "Elaglo did not land and become attackable after all four waves");
        if (route.Race == RACE_ORC)
        {
            RoutePet pet(player, scenarioMap);
            pet.DealDamage(boss, uint32(boss->GetHealth()));
        }
        else
            player.DealDamage(boss, uint32(boss->GetHealth()));
        FlushCredit(player);
        uint32 const expected = difficulty == DIFFICULTY_HC_SCENARIO ? 1 : 0;
        Require(!boss->IsAlive() && instance->GetData(DATA_HOLDOUT) == DONE &&
            player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit) == expected, "Elaglo's actual death did not complete the eligible Heroic route");
        instance->SetData(DATA_HOLDOUT, DONE);
        FlushCredit(player);
        Require(player.GetQuestObjectiveData(route.DeedsQuest, HeroicCredit) == expected, "A repeat finale gave extra credit");
        sScenarioMgr->RemoveScenario(scenarioMap.GetInstanceId());
    }
    ChangeMap(player, shrines, giver.GetPosition());
    if (difficulty == DIFFICULTY_HC_SCENARIO)
    {
        Reward(player, giver, route.DeedsQuest);
        Require(player.GetQuestStatus(route.DeedsQuest) == QUEST_STATUS_REWARDED, "The original giver did not reward Heroic Deeds");
    }
    else
        Require(player.GetQuestStatus(route.DeedsQuest) == QUEST_STATUS_INCOMPLETE, "Normal Ragefire advanced Heroic Deeds");
    std::cout << "PASS Ragefire LFG " << dungeonId << " all four waves, actual Elaglo death and correct difficulty credit\n";
}

void CheckPandaria()
{
    LoadPandaria();
    if (std::getenv("PANDARIA_RAGEFIRE_ONLY"))
    {
        CheckRagefire(Alliance, 625, DIFFICULTY_HC_SCENARIO);
        CheckRagefire(Horde, 808, DIFFICULTY_HC_SCENARIO);
        CheckRagefire(Alliance, 649, DIFFICULTY_N_SCENARIO);
        return;
    }
    if (std::getenv("PANDARIA_SNOW_BASELINE"))
    {
        CheckBloodInTheSnow(Horde, 809, DIFFICULTY_HC_SCENARIO, false, true);
        return;
    }
    if (std::getenv("PANDARIA_DEEDS_BASELINE"))
    {
        CheckDeeds(Alliance, 639, DIFFICULTY_HC_SCENARIO, true);
        return;
    }
    CheckShore(Alliance, Horde);
    CheckShore(Horde, Alliance);
    CheckDeeds(Alliance, 517, DIFFICULTY_N_SCENARIO, false);
    CheckDeeds(Alliance, 639, DIFFICULTY_HC_SCENARIO, false);
    CheckDeeds(Horde, 810, DIFFICULTY_HC_SCENARIO, false);
    CheckDeeds(Alliance, 504, DIFFICULTY_N_SCENARIO, false);
    CheckDeeds(Alliance, 648, DIFFICULTY_HC_SCENARIO, false);
    CheckDeeds(Horde, 813, DIFFICULTY_HC_SCENARIO, false);
    CheckBloodInTheSnow(Alliance, 637, DIFFICULTY_HC_SCENARIO, true);
    CheckBloodInTheSnow(Horde, 809, DIFFICULTY_HC_SCENARIO, false);
    CheckBloodInTheSnow(Alliance, 646, DIFFICULTY_N_SCENARIO, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPandaria, false); }
