#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DB2Stores.h"
#include "TanaanPlanningMap.h"

void AddSC_wod_tanaan_jungle();

namespace
{
constexpr uint32 Tanaan = 1464, Proxy = 96044;
constexpr uint64 AllianceGiver = 299512, HordeGiver = 299612;
constexpr uint64 TempleWolf = 298720, TempleSecondWolf = 298747, ThroneFiend = 299928, OutsideWolf = 299721;

struct AssaultPet : LootPet
{
    AssaultPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadAssaults()
{
    LoadBarrensQuests(
#include "NativeTanaanPressingTheAttack.inc"
        , 10);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(299512,299612,298720,298747,299928,299721)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(39526,39574)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(39526,39574)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original quest giver text");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry IN(90517,92082)";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original bonus actors did not load corpse loot");
    loot = original;
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Tanaan,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Tanaan,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_tanaan_jungle();
    sScriptMgr->SwapScriptContext(true);
}

Creature& Actor(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->zoneId == 6723, "An original Tanaan placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Tanaan, placement->id, spawn));
    Require(actor && actor->IsAlive(), "An original Tanaan actor did not publish");
    return *actor;
}

void FinishArea(LootPlayer& player, Creature& enemy, uint32 quest, uint32 credit, bool pet = false)
{
    Move(player, enemy.GetPosition());
    auto task = sQuestDataStore->GetQuestTemplate(quest);
    Require(task && task->Type == QUEST_TYPE_TASK, "Missing native Tanaan bonus task");
    auto const& objectives = task->GetObjectives();
    auto const barCredit = std::find_if(objectives.begin(), objectives.end(), [credit](QuestObjective const& objective)
    {
        return objective.ObjectID == int32(credit) && (objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) && objective.TaskStep == 1.0f;
    });
    Require(barCredit != objectives.end(), "The original task no longer has the expected weighted progress objective");
    player.AddQuest(task, nullptr);
    player.SetQuestObjectiveData(task, &*barCredit, 99);
    Require(!player.CanCompleteQuest(quest) && !player.IsQuestRewarded(quest), "The seeded task completed without its last native kill");
    if (pet)
    {
        AssaultPet hunterPet(player, *player.GetMap());
        hunterPet.setFaction(player.getFaction());
        hunterPet.DealDamage(&enemy, std::max(enemy.GetHealth(), enemy.GetHealth(&hunterPet)));
    }
    else
        player.DealDamage(&enemy, std::max(enemy.GetHealth(), enemy.GetHealth(&player)));
    Advance(player, 150);
    Require(!enemy.IsAlive() && player.IsQuestRewarded(quest), "The native final kill did not finish and reward the actual bonus task");
}

void CheckPressingTheAttack()
{
    LoadAssaults();
    bool const counterfactual = sConfigMgr->GetBoolDefault("NativeTanaanPressingTheAttack.Baseline", false);
    for (bool horde : {false, true})
    {
        Map map(Tanaan, horde ? 377 : 376, 0, DIFFICULTY_NONE);
        auto& giver = Actor(map, horde ? HordeGiver : AllianceGiver);
        uint32 const daily = horde ? 39526 : 39574;
        uint32 const chapter = horde ? 38020 : 37966;
        uint32 const temple = horde ? 39450 : 39449;
        uint32 const throne = horde ? 39454 : 39453;
        LootPlayer player(KeepSession(map, "Pressing the Attack"), map, horde ? 997 : 996, giver.GetPosition());
        PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
        player.SetLevel(100);
        if (!counterfactual)
            player.SetDailyQuestStatus(TanaanPlanningMap::Assaults[0].Oil[horde]);
        Accept(player, giver, daily);
        Require(player.GetQuestStatus(daily) == QUEST_STATUS_INCOMPLETE, "The original faction giver did not offer Pressing the Attack");
        auto count = [&]() { return player.GetQuestObjectiveData(daily, Proxy); };

        // A task reward outside the task's DB2 area must not advance the daily.
        auto& outside = Actor(map, OutsideWolf);
        Move(player, outside.GetPosition());
        sScriptMgr->OnPlayerQuestReward(&player, sQuestDataStore->GetQuestTemplate(temple));
        Require(!count(), "The Temple receipt was accepted outside the Temple");

        uint32 const firstTask = counterfactual ? chapter : temple;
        FinishArea(player, Actor(map, TempleWolf), firstTask, 90478, true);
        Require(count() == (counterfactual ? 0 : 1), "The chapter bonus completion gave the wrong daily credit");
        if (counterfactual)
            FinishArea(player, Actor(map, TempleSecondWolf), temple, 90478);
        else
            sScriptMgr->OnPlayerQuestReward(&player, sQuestDataStore->GetQuestTemplate(temple));
        Require(count() == (counterfactual ? 0 : 1), "A second quest variant from the same area granted duplicate credit");

        auto& fiend = Actor(map, ThroneFiend);
        Move(player, fiend.GetPosition());
        sScriptMgr->OnPlayerQuestReward(&player, sQuestDataStore->GetQuestTemplate(horde ? 39453 : 39454));
        Require(count() == (counterfactual ? 0 : 1), "A bonus reward for the opposite faction advanced the daily");
        FinishArea(player, fiend, throne, 92082);
        if (counterfactual)
        {
            Require(!count() && player.GetQuestStatus(daily) == QUEST_STATUS_INCOMPLETE,
                "The prior build unexpectedly counted completed bonus areas");
            continue;
        }
        Require(count() == 2 && player.GetQuestStatus(daily) == QUEST_STATUS_COMPLETE,
            "Completing a second actual bonus area did not finish the daily");
        Move(player, giver.GetPosition());
        Reward(player, giver, daily);
        Require(player.IsQuestDailyRewarded(daily), "The original giver did not reward Pressing the Attack");
    }
    std::cout << (counterfactual ? "EXPECTED COUNTERFACTUAL: completed bonus tasks did not count\n" :
        "PASS Tanaan Pressing the Attack: chapter and bonus tasks, one credit per area, both faction rewards\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckPressingTheAttack, false);
}
