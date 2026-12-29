#define BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY
#include "NativeToGuldan.cpp"
#undef BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "GameTime.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

struct TrainScriptsTag
{
    using Type = void (Map::*)();
    friend Type Access(TrainScriptsTag);
};
template struct FixtureAccess<TrainScriptsTag, &Map::ScriptsProcess>;

namespace
{
struct Train
{
    uint32 Quest, PreviousQuest, Giver, GiverSpawn, Detonator, DetonatorSpawn, RoarkSpawn, RoarkPhase, Next;
};

constexpr Train AllianceTrain{38255, 38254, 90177, 11039621, 240525, 25145617, 11039626, 3888, 38256};
constexpr Train HordeTrain{38571, 38570, 92401, 11039618, 241428, 25145616, 11039625, 3884, 38572};
constexpr uint32 IronDocks = 7520, Roark = 91242, RoarkCredit = 91333;

struct Explosive
{
    uint32 Actor, Spawn;
};

constexpr Explosive Placements[] = {{93199, 11039623}, {93209, 11039622}, {93210, 11039624}};

void LoadTrain()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid BETWEEN 11039618 AND 11039627");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(117211,25145616,25145617)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(240414,240525,241428)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38255,38256,38571,38572)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38255,38256,38571,38572)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6721 AND entry BETWEEN 58 AND 64");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=6721 AND SourceEntry BETWEEN 58 AND 64");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(93199,93209,93210)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts SELECT * FROM legion_world.event_scripts WHERE id=44220");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene SELECT * FROM legion_world.spell_scene WHERE MiscValue=974");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=974");
    for (char const* table : {"creature", "gameobject", "gameobject_template", "phase_definitions", "conditions", "npc_spellclick_spells",
        "event_scripts", "spell_scene", "spell_scene_event"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The train fixture requires isolated data");
    }
    ApplyMigration(std::getenv("LEGION_SHIPWRIGHT_TRAIN_UPDATE"));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38254,38255,38256,38258,38570,38571,38572,38573)");
    LoadBarrensQuests(sql.c_str(), 8);
    auto predecessors = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(38255,38256,38571,38572)");
    Require(predecessors && predecessors->GetRowCount() == 4, "The original train prerequisites are missing");
    do
    {
        auto* fields = predecessors->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->prevQuests.push_back(fields[1].GetUInt32());
    } while (predecessors->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360480);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11039700);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25145650);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellScene();
    sScriptDataStore->LoadEventScripts();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{MapId, {}}});
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

void DockPosition(Map& map, LootPlayer& player, Position const& point)
{
    MoveVisitor(map, player, point);
    player.GetZoneAndAreaId(player.m_zoneId, player.m_areaId);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

Creature& TrainActor(LootPlayer& player, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->areaId == IronDocks, "A native train actor is missing");
    Map& map = *player.GetMap();
    DockPosition(map, player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(actor, "The native train actor did not load");
    return *actor;
}

void StartTrain(Train const& route, LootPlayer& player)
{
    player.SetRewardedQuest(route.PreviousQuest);
    auto& giver = TrainActor(player, route.Giver, route.GiverSpawn);
    Accept(player, giver, route.Quest);
    Require(player.IsActiveQuest(route.Quest), "The Train Gang could not start after Derailment");
}

constexpr unsigned AllCharges = (1u << std::size(Placements)) - 1;

void PlantCharges(Train const& route, LootPlayer& player, unsigned charges = AllCharges)
{
    for (std::size_t index = 0; index < std::size(Placements); ++index)
    {
        auto const& placement = Placements[index];
        if (!(charges & (1u << index)))
        {
            Require(!player.GetQuestObjectiveData(route.Quest, placement.Actor), "A different planting spell credited an unplanted charge");
            continue;
        }
        auto& charge = TrainActor(player, placement.Actor, placement.Spawn);
        Require(player.GetPhases().count(3882) && player.InSamePhase(&charge), "The native charge is outside the player's train phase");
        WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
        click.SpellClickUnitGuid = charge.GetGUID();
        player.GetSession()->HandleSpellClick(click);
        Tick(player, 10000);
        Require(player.GetQuestObjectiveData(route.Quest, placement.Actor) == 1, "The native planting spell did not credit its charge");
    }

    for (std::size_t index = 0; index < std::size(Placements); ++index)
        Require(player.GetQuestObjectiveData(route.Quest, Placements[index].Actor) == ((charges >> index) & 1u),
            "The native planting spells did not preserve the exact set of planted charges");
}

GameObject& ClickDetonator(Train const& route, LootPlayer& player, bool reportUse = false)
{
    auto const* detonator = sObjectMgr->GetGOData(route.DetonatorSpawn);
    Require(detonator && detonator->id == route.Detonator && detonator->areaId == IronDocks, "The faction detonator is missing");
    Map& map = *player.GetMap();
    DockPosition(map, player, {detonator->posX, detonator->posY, detonator->posZ, detonator->orientation});
    auto* lever = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, route.Detonator, route.DetonatorSpawn));
    Require(lever && player.InSamePhase(lever), "The detonator did not appear after planting the explosives");
    lever->Update(100);
    if (reportUse)
    {
        WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        report.Guid = lever->GetGUID();
        player.GetSession()->HandleGameobjectReportUse(report);
    }
    else
    {
        WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
        use.Guid = lever->GetGUID();
        player.GetSession()->HandleGameObjectUse(use);
    }
    return *lever;
}

void AdvanceTrainEvent(LootPlayer& player)
{
    auto const deadline = GameTime::GetGameTime() + 30;
    while (GameTime::GetGameTime() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        GameTime::UpdateGameTimers();
        (player.GetMap()->*Access(TrainScriptsTag{}))();
        Tick(player, 200);
    }
}

void CheckTrain(Train const& route, LootPlayer& player)
{
    uint32 const quest = route.Quest;
    StartTrain(route, player);
    PlantCharges(route, player);
    Map& map = *player.GetMap();
    GameObject* cargo = nullptr;
    if (quest == HordeTrain.Quest)
    {
        cargo = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, 240414, 117211));
        Require(cargo, "The original cargo car did not load");
        cargo->Update(5000);
        Require(cargo->getLootState() == GO_READY, "The loaded cargo door did not initialize");
    }
    GameObject& lever = ClickDetonator(route, player);
    std::cout << "POINT train " << quest << " just used detonator Roark "
        << player.GetQuestObjectiveData(quest, RoarkCredit) << " spell " << lever.GetGOInfo()->goober.spell << '\n';
    Tick(player, 5000);
    Require(player.GetQuestObjectiveData(quest, route.Detonator) == 1, "The actual detonator use did not credit the train explosion");
    if (quest == HordeTrain.Quest)
    {
        Require(!player.GetQuestObjectiveData(quest, RoarkCredit), "The Horde event skipped its native delay");
        Require(player.HasAura(183148), "The Horde detonator did not start its real scene aura");
        Require(cargo->GetGoState() == GO_STATE_ACTIVE, "The original Horde event did not open the real cargo car");
        AdvanceTrainEvent(player);
        Require(!player.HasAura(183148), "The original Horde cleanup did not remove the scene aura");
    }

    auto& roark = TrainActor(player, Roark, route.RoarkSpawn);
    std::cout << "POINT train " << quest << " Roark phase " << player.GetPhases().count(route.RoarkPhase)
        << " objective " << player.GetQuestObjectiveData(quest, RoarkCredit) << '\n';
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = roark.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    Tick(player, 5000);
    std::cout << "POINT train " << quest << " after Roark gossip objective " << player.GetQuestObjectiveData(quest, RoarkCredit) << '\n';
    Require(player.GetQuestObjectiveData(quest, RoarkCredit) == 1 && player.GetPhases().count(route.RoarkPhase) &&
        player.GetNPCIfCanInteractWith(roark.GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == &roark, "The genuine Roark is not available after the train event");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = roark.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest), "The real Roark did not accept the completed Train Gang quest");
    Accept(player, roark, route.Next);
    Require(player.IsActiveQuest(route.Next), "The real Roark did not offer Hook, Line, and... Sink Him");
    std::cout << "PASS train " << quest << " through native detonator, real Roark reward and next quest\n";
}

void CheckTrainRoutes()
{
    LoadTrain();
    GameTime::UpdateGameTimers();
    Map map(MapId, 340, 0, DIFFICULTY_NONE);
    Position const origin{8653.f, 426.f, 12.5f};
    LootPlayer alliance(KeepSession(map, "Alliance train guest"), map, 360475, origin);
    LootPlayer horde(KeepSession(map, "Horde train guest"), map, 360476, origin);
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    alliance.SetLevel(100);
    horde.SetLevel(100);
    CheckTrain(AllianceTrain, alliance);
    CheckTrain(HordeTrain, horde);
}

void CheckIncompleteChargeSets(Train const& route, LootPlayer& player)
{
    for (unsigned charges = 0; charges < AllCharges; ++charges)
    {
        StartTrain(route, player);
        PlantCharges(route, player, charges);
        ClickDetonator(route, player);
        ClickDetonator(route, player, true);
        Require(!player.GetQuestObjectiveData(route.Quest, route.Detonator) &&
            !player.GetQuestObjectiveData(route.Quest, RoarkCredit) && !player.HasAura(183148),
            "The faction detonator fired without all three planted charges");

        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(route.Quest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "Abandoning the partial charge set did not clear the quest");
    }
    std::cout << "PASS train " << route.Quest << " rejects all seven incomplete charge sets on both detonator packet paths\n";
}

void CheckTrainAdmission()
{
    LoadTrain();
    GameTime::UpdateGameTimers();
    Position const origin{8653.f, 426.f, 12.5f};
    Map earlyMap(MapId, 340, 0, DIFFICULTY_NONE);
    LootPlayer alliance(KeepSession(earlyMap, "Alliance partial train"), earlyMap, 360477, origin);
    LootPlayer horde(KeepSession(earlyMap, "Horde partial train"), earlyMap, 360473, origin);
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    alliance.SetLevel(100);
    horde.SetLevel(100);
    CheckIncompleteChargeSets(AllianceTrain, alliance);
    CheckIncompleteChargeSets(HordeTrain, horde);

    Map sharedMap(MapId, 341, 0, DIFFICULTY_NONE);
    LootPlayer first(KeepSession(sharedMap, "First ready train guest"), sharedMap, 360478, origin);
    LootPlayer second(KeepSession(sharedMap, "Second ready train guest"), sharedMap, 360479, origin);
    for (auto* player : {&first, &second})
    {
        PrepareVisitor(*player, RACE_HUMAN);
        player->SetLevel(100);
        StartTrain(AllianceTrain, *player);
        PlantCharges(AllianceTrain, *player);
    }
    ClickDetonator(AllianceTrain, first);
    ClickDetonator(AllianceTrain, second, true);
    ClickDetonator(AllianceTrain, first, true);
    for (auto* player : {&first, &second})
        Require(player->GetQuestObjectiveData(AllianceTrain.Quest, AllianceTrain.Detonator) == 1 &&
            player->GetQuestObjectiveData(AllianceTrain.Quest, RoarkCredit) == 1,
            "Neither ready player should block the other at the original detonator");
    std::cout << "PASS concurrent Alliance detonator use and duplicate click on both packet paths\n";
}

void CheckTrainRetry()
{
    LoadTrain();
    GameTime::UpdateGameTimers();
    Position const origin{8653.f, 426.f, 12.5f};
    Map map(MapId, 342, 0, DIFFICULTY_NONE);
    LootPlayer horde(KeepSession(map, "Horde train retry"), map, 360474, origin);
    PrepareVisitor(horde, RACE_ORC);
    horde.SetLevel(100);
    StartTrain(HordeTrain, horde);
    ClickDetonator(HordeTrain, horde, true);
    Require(!horde.GetQuestObjectiveData(HordeTrain.Quest, HordeTrain.Detonator) && !horde.HasAura(183148),
        "A Horde detonator started before the actual explosives");
    PlantCharges(HordeTrain, horde);
    ClickDetonator(HordeTrain, horde);
    Require(horde.HasAura(183148), "The abandoned attempt did not start its real Horde scene");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(HordeTrain.Quest);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!horde.HasAura(183148), "Abandonment retained the old Horde scene aura");
    StartTrain(HordeTrain, horde);
    Require(!horde.GetQuestObjectiveData(HordeTrain.Quest, HordeTrain.Detonator), "The replacement attempt already has a detonator receipt");
    AdvanceTrainEvent(horde);
    Require(!horde.GetQuestObjectiveData(HordeTrain.Quest, RoarkCredit) && !horde.HasAura(183148),
        "The old native event credited a separate quest attempt");
    PlantCharges(HordeTrain, horde);
    ClickDetonator(HordeTrain, horde);
    Require(horde.HasAura(183148), "The legitimate retry could not start the original Horde scene");
    AdvanceTrainEvent(horde);
    Require(horde.GetQuestObjectiveData(HordeTrain.Quest, RoarkCredit) == 1 && !horde.HasAura(183148),
        "The legitimate retry did not finish and clean up its original event");
    std::cout << "PASS Horde abandonment, stale event rejection, and the complete replacement train event\n";
}
}

int main(int argc, char** argv)
{
    auto action = CheckTrainRoutes;
    if (std::getenv("LEGION_SHIPWRIGHT_TRAIN_ADMISSION"))
        action = CheckTrainAdmission;
    if (std::getenv("LEGION_SHIPWRIGHT_TRAIN_RETRY"))
        action = CheckTrainRetry;
    return RunBarrensNativeProbe(argc, argv, action, false);
}
