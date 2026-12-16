#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GroupMgr.h"
#include "GarrisonMap.h"
#include "GossipData.h"
#include "DB2Stores.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "MapInstanced.h"
#include "Scenario/ProvingGrounds/proving_grounds.h"

void AddSC_instance_proving_grounds();
void AddSC_proving_grounds();

struct ProvingGroupFlags { using Type = GroupFlags Group::*; friend Type Access(ProvingGroupFlags); };
template struct FixtureAccess<ProvingGroupFlags, &Group::m_groupFlags>;
struct ProvingSetDungeon
{
    using Type = void (lfg::LFGMgr::*)(ObjectGuid, uint32);
    friend Type Access(ProvingSetDungeon);
};
template struct FixtureAccess<ProvingSetDungeon, &lfg::LFGMgr::SetDungeon>;

namespace
{
constexpr uint32 Pandaria = 870, ProvingGrounds = 1148, ProvingQueue = 658, Arrival = 72319;

void LoadIntroductions()
{
    std::string quests =
#include "NativeProvingGroundsIntroduction.inc"
        ;
    quests.replace(quests.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(33248,33249,37433,37434)");
    LoadBarrensQuests(quests.c_str(), 4);
    auto nativeTrial = sLfgDungeonsStore.LookupEntry(ProvingQueue);
    auto nativeBasic = sLfgDungeonsStore.LookupEntry(640);
    for (auto entry : {nativeTrial, nativeBasic})
        if (entry)
            std::cout << "Local 26972 LFG " << entry->ID << ": map=" << entry->MapID << ", difficulty=" << uint32(entry->DifficultyID)
                << ", scenario=" << entry->ScenarioID << ", flags=" << entry->Flags << '\n';
    Require(nativeTrial && nativeTrial->MapID == ProvingGrounds && nativeTrial->DifficultyID == DIFFICULTY_N_SCENARIO &&
        nativeTrial->ScenarioID == 0 && nativeBasic && nativeBasic->MapID == ProvingGrounds &&
        nativeBasic->DifficultyID == DIFFICULTY_NORMAL && nativeBasic->ScenarioID == 237, "The local 26972 queue and difficulty data changed");
    auto scenario = WorldDatabase.Query("SELECT ScenarioID FROM scenario_data WHERE MapID=1148 AND DifficultyID=12 AND LfgDungeonID=658");
    Require(scenario && scenario->Fetch()[0].GetUInt32() == 248, "The existing scenario data does not resolve the trial queue to scenario 248");
    for (Difficulty mode : {DIFFICULTY_NORMAL, DIFFICULTY_N_SCENARIO})
    {
        auto difficulty = sDB2Manager.GetMapDifficultyData(ProvingGrounds, mode);
        Require(difficulty && difficulty->MaxPlayers == 1 && difficulty->LockID == 0 && difficulty->ResetInterval == 0,
            "The native map lookup did not expose the restored solo difficulty");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(231605,231127,261244,261340,147040003,147040006)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33248,33249,37433,37434)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33248,33249,37433,37434)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1148");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16450");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    Require(sObjectMgr->LoadTrinityStrings(), "The native instance system messages were not loaded");
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadCompletedAchievements();
    sAchievementMgr->LoadRewards();
    sGossipDataStore->LoadGossipMenuItems();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 147040007);
    std::unordered_map<uint32, std::vector<uint32>> maps{{Pandaria, {}}, {ProvingGrounds, {}}, {1153, {}}, {1159, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_proving_grounds();
    AddSC_instance_proving_grounds();
    sScriptMgr->SwapScriptContext(true);
}

Creature& Actor(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == map.GetId(), "A native Proving Grounds placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), placement->id, spawn));
    auto failure = "Native Proving Grounds spawn " + std::to_string(spawn) + " did not publish";
    Require(actor && actor->IsAlive(), failure.c_str());
    return *actor;
}

Creature& InteriorRotun(InstanceMap& trial)
{
    constexpr uint64 spawn = 147040003;
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == trial.GetId(), "The original interior Rotun placement is missing");
    trial.LoadGrid(placement->posX, placement->posY);
    auto rotun = trial.GetCreature(trial.GetInstanceScript()->GetGuidData(61636));
    Require(rotun && rotun->IsAlive() && rotun->GetDBTableGUIDLow() == spawn, "The original interior Rotun did not load from his difficulty grid");
    return *rotun;
}

void Arrive(LootPlayer& player, Map& destination, Position const& position)
{
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&destination);
    player.Relocate(position);
    destination.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(position.GetPositionX(), position.GetPositionY())));
}

void CheckIntroduction(uint32 quest, uint8 race, uint64 spawn)
{
    Map outdoor(Pandaria, 336, 0, DIFFICULTY_NONE);
    MapInstanced parent(ProvingGrounds, 336);
    InstanceMap trial(ProvingGrounds, 336, quest, DIFFICULTY_N_SCENARIO, &parent);
    trial.CreateInstanceData(nullptr);
    auto script = trial.GetInstanceScript();
    Require(script != nullptr, "The native Proving Grounds instance script was not created");
    Creature& giver = Actor(outdoor, spawn);
    Creature& rotun = InteriorRotun(trial);
    LootPlayer player(KeepSession(outdoor, "Proving Grounds introduction"), outdoor, 790, giver.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original faction introduction was not accepted");
    Arrive(player, trial, rotun.GetPosition());
    script->OnPlayerEnter(&player);
    Require(!player.GetQuestObjectiveData(quest, Arrival), "An unmatched arrival was treated as Rotun's queue");

    Group group;
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
    group.*Access(ProvingGroupFlags{}) = GROUP_FLAG_LFG;
    sGroupMgr->AddGroup(&group);
    player.SetGroup(&group, 0);
    auto detach = [&player](Group* linked)
    {
        player.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(linked);
    };
    auto ownership = std::unique_ptr<Group, decltype(detach)>(&group, detach);
    (sLFGMgr->*Access(ProvingSetDungeon{}))(group.GetGUID(), 1);
    script->OnPlayerEnter(&player);
    Require(!player.GetQuestObjectiveData(quest, Arrival), "A different queue received Proving Grounds credit");
    (sLFGMgr->*Access(ProvingSetDungeon{}))(group.GetGUID(), ProvingQueue);
    script->OnPlayerEnter(&player);
    script->OnPlayerEnter(&player);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, Arrival) == 1,
        "Native queue arrival failed or duplicated the Proving Grounds introduction");
    Reward(player, rotun, quest);
    Require(player.GetQuestRewardStatus(quest), "The original inside Rotun did not reward the introduction");
    script->OnPlayerEnter(&player);
    Require(player.GetQuestRewardStatus(quest), "Re-entry modified a previously rewarded introduction");
}

void CheckGarrisonTrial(uint32 quest, uint32 bronzeCriteria, uint8 race, uint32 home, uint64 spawn)
{
    MapInstanced garrisonParent(home, 336);
    GarrisonMap outdoor(home, 336, 0, &garrisonParent, ObjectGuid::Create<HighGuid::Player>(quest));
    MapInstanced parent(ProvingGrounds, 336);
    InstanceMap trial(ProvingGrounds, 336, quest, DIFFICULTY_N_SCENARIO, &parent);
    trial.CreateInstanceData(nullptr);
    auto* script = trial.GetInstanceScript();
    Creature& giver = Actor(outdoor, spawn);
    Creature& rotun = InteriorRotun(trial);
    auto const* placement = sObjectMgr->GetCreatureData(147040006);
    Require(placement, "The original trial controller placement is missing");
    trial.LoadGrid(placement->posX, placement->posY);
    Creature* activeController = trial.GetCreature(script->GetGuidData(NPC_PROVING_GROUNDS_2));
    Require(activeController && activeController->AI() && activeController->GetDBTableGUIDLow() == 147040006,
        "The real trial controller is missing");
    Creature& controller = *activeController;
    LootPlayer player(KeepSession(outdoor, "Garrison Proving Grounds"), outdoor, quest, giver.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(100);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The garrison trial quest could not be accepted");
    Require(sScriptMgr->OnGossipHello(&player, &giver) && !player.PlayerTalkClass->GetGossipMenu().Empty(),
        "The original garrison questgiver did not offer the arena queue");
    Arrive(player, trial, rotun.GetPosition());
    script->OnPlayerEnter(&player);
    Require(!player.GetQuestObjectiveData(quest, Arrival), "An unqueued garrison arrival granted credit");

    Group group;
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
    group.*Access(ProvingGroupFlags{}) = GROUP_FLAG_LFG;
    sGroupMgr->AddGroup(&group);
    player.SetGroup(&group, 0);
    auto detach = [&player](Group* linked)
    {
        player.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(linked);
    };
    auto ownership = std::unique_ptr<Group, decltype(detach)>(&group, detach);
    (sLFGMgr->*Access(ProvingSetDungeon{}))(group.GetGUID(), ProvingQueue);
    script->OnPlayerEnter(&player);
    script->OnPlayerEnter(&player);
    Require(player.GetQuestObjectiveData(quest, Arrival) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
        "The matching queue did not give one arrival objective before Bronze");
    controller.AI()->DoAction(ACTION_DD_BRONZE_TRIAL);
    controller.AI()->DoAction(ACTION_FAIL_TRIAL);
    Require(!player.GetQuestObjectiveData(quest, bronzeCriteria), "A failed Bronze trial gave victory credit");
    controller.AI()->DoAction(ACTION_DD_BRONZE_TRIAL);

    uint32 nextWaveMs = 10000;
    for (uint32 wave = 1; wave <= 5; ++wave)
    {
        controller.AI()->UpdateAI(nextWaveMs);
        Require(controller.AI()->GetData(WAVE_DATA) == wave, "The original Bronze wave did not start");
        std::set<Creature*> targets;
        auto const& entries = invBronzeTrial.at(wave);
        for (auto const& [entry, position] : entries)
        {
            std::list<Creature*> nearby;
            controller.GetCreatureListWithEntryInGrid(nearby, entry, 100.0f);
            for (auto* creature : nearby)
                if (creature->IsAlive() && creature->ToTempSummon() &&
                    creature->ToTempSummon()->GetSummonerGUID() == controller.GetGUID())
                    targets.insert(creature);
        }
        Require(targets.size() == entries.size(), "The original trial did not produce the authored wave");
        for (auto* target : targets)
            player.Kill(target);
        Require(!player.GetQuestObjectiveData(quest, bronzeCriteria), "An unfinished wave granted victory credit");
        nextWaveMs = (20 + wave * 10) * IN_MILLISECONDS;
    }

    controller.AI()->UpdateAI(nextWaveMs);
    player.Unit::Update(1500);
    Require(player.GetQuestObjectiveData(quest, bronzeCriteria) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "Five real Bronze waves did not give one native quest criterion");
    script->OnPlayerEnter(&player);
    Require(player.GetQuestObjectiveData(quest, bronzeCriteria) == 1, "Re-entering duplicated the Bronze criterion");
    ownership.reset();
    Arrive(player, outdoor, giver.GetPosition());
    Reward(player, giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original questgiver did not reward Bronze");
    std::cout << "PASS Garrison Proving Grounds " << quest << " real Bronze damage waves and original reward\n";
}

void CheckProvingGrounds()
{
    LoadIntroductions();
    {
        MapInstanced parent(ProvingGrounds, 336);
        InstanceMap basic(ProvingGrounds, 336, 790, DIFFICULTY_NORMAL, &parent);
        basic.CreateInstanceData(nullptr);
        Require(basic.GetInstanceScript() != nullptr, "The original basic mode instance could not start");
        InteriorRotun(basic);
    }
    CheckIntroduction(33248, RACE_HUMAN, 231605);
    CheckIntroduction(33249, RACE_ORC, 231127);
    std::cout << "PASS native Proving Grounds matched arrival, single credit and interior Rotun reward for both factions\n";
    CheckGarrisonTrial(AllianceProvingGroundsQuest, 40585, RACE_HUMAN, 1159, 261340);
    CheckGarrisonTrial(HordeProvingGroundsQuest, 40589, RACE_ORC, 1153, 261244);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckProvingGrounds, false);
}
