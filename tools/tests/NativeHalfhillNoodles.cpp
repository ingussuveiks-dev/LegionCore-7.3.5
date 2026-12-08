#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AchievementMgr.h"
#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "LFGMgr.h"
#include "MapInstanced.h"
#include "NPCPackets.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptsData.h"
#include "SpellPackets.h"
#include "Vehicle.h"
#include "../../src/server/scripts/Scenario/NoodleTime/instance_noodle_time.cpp"

void AddSC_noodle_time();

namespace
{
using namespace HalfhillNoodles;
using Stand = instance_noodle_time::instance_noodle_time_InstanceMapScript;
constexpr uint32 IndoorSpawn = 146894915;
Position const Entry{-268.498f, 599.595f, 167.548f, 6.20845f};
Position const Outdoors{-244.863f, 575.955f, 167.548f, 2.0f};

struct Member
{
    LootPlayer& Player;
    Member(LootPlayer& player, Map& map) : Player(player) { Player.GetMapRef().link(&map, &Player); }
    ~Member() { Player.GetMapRef().unlink(); }
};

void LoadNoodleInputs(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33026,33027,33146,33358)");
    ShadowWorldTable("quest_template_addon", "ID IN(33026,33027,33146,33358)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33026,33027,33146,33358)");
    ShadowWorldTable("creature_queststarter", "id=64231 AND quest IN(33027,33146,33358)");
    ShadowWorldTable("creature_questender", "id=64231 AND quest IN(33027,33146,33358)");
    ShadowWorldTable("creature_template", "entry=64231 OR entry BETWEEN 72913 AND 72977 OR entry IN(73316,73365,73396,73416,73417,74052)");
    ShadowWorldTable("creature", "guid=146894915 AND map=1157");
    ShadowWorldTable("creature_template_spell", "entry=72952");
    ShadowWorldTable("creature_text", "CreatureID=73316");
    ShadowWorldTable("instance_template", "map=1157");
    ShadowWorldTable("scenario_data", "MapID=1157");
    ShadowWorldTable("spell_script_names", "spell_id IN(146421,146422,146423,146519,146521)");
    ShadowWorldTable("conditions", "SourceTypeOrReferenceId=19 AND SourceEntry IN(33026,33027,33146,33358)");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadBarrensQuests(
#include "NativeHalfhillQuests.inc"
        , 4);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadScenarioData();
    sObjectMgr->LoadScenarioSpellData();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    if (migration.empty())
        return;
    auto conditions = WorldDatabase.Query("SELECT COUNT(*) FROM conditions");
    Require(conditions && !conditions->Fetch()[0].GetUInt32(), "Unexpected additional quest admission conditions");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_noodle_time();
    AddSC_instance_noodle_time();
    sScriptMgr->SwapScriptContext(true);
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MAP_NOODLE_TIME,{}},{ValleyMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MAP_NOODLE_TIME,{}},{ValleyMap,{}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 33459);
}

void PrepareCook(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.GetAchievementMgr()->m_canUpdateAchiev = 1;
}

void Accept(LootPlayer& player, uint32 quest)
{
    player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(quest), nullptr);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Quest did not activate");
}

bool MenuContains(LootPlayer& player, Creature& actor, uint32 action)
{
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    for (auto const& option : player.PlayerTalkClass->GetGossipMenu().GetMenuItems())
        if (option.second.Action == action)
            return true;
    return false;
}

void Select(LootPlayer& player, Creature& actor, uint32 action)
{
    Require(sScriptMgr->OnGossipSelect(&player, &actor, GOSSIP_SENDER_MAIN, action), "Native gossip refused the selected Noodle Time action");
}

void Click(LootPlayer& player, Creature& target)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = target.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void TickCook(InstanceMap& map, Stand& controller, LootPlayer& player, uint32 diff)
{
    Advance(player, diff);
    if (auto* trolley = map.GetCreature(controller.NoodleStandGuid))
        trolley->Update(diff);
    if (auto* scenario = sScenarioMgr->GetScenario(map.GetInstanceId()))
        scenario->Update(diff);
    controller.Update(diff);
    map.MoveAllCreaturesInMoveList();
    map.RemoveAllObjectsInRemoveList();
}

void Serve(InstanceMap& map, Stand& controller, LootPlayer& player, uint32 customerNumber, bool match = true)
{
    Require(controller.Customers.size() == 1, "The next real customer did not arrive");
    auto const guid = controller.Customers.begin()->first;
    auto* customer = map.GetCreature(guid);
    auto* seat = map.GetCreature(controller.Seats[customerNumber % controller.Seats.size()]);
    auto* trolley = player.GetVehicleCreatureBase();
    Require(customer && seat && trolley, "The customer, seat or player-controlled trolley is missing");
    Click(player, *customer);
    if (!customerNumber)
    {
        Require(trolley->CastSpell(trolley, SPELL_DESELECT_CUSTOMER, true) == SPELL_CAST_OK, "Native deselect action failed to cast");
        TickCook(map, controller, player, 100);
        Require(controller.SelectedCustomer.IsEmpty() && controller.Customers.count(guid), "Deselect removed a waiting customer or left it selected");
        Click(player, *customer);
    }
    Click(player, *seat);
    Require(controller.Customers.at(guid).Seated, "Real SpellClick did not seat the selected customer");
    auto const preferred = GetPreferredFood(customer->GetEntry());
    uint32 const food = match ? preferred : (preferred == NPC_NOODLE_SOUP ? NPC_DRAGONS_NEST_NOODLE_SOUP : NPC_NOODLE_SOUP);
    uint32 const recipe = food == NPC_NOODLE_SOUP ? SPELL_MAKE_NOODLE_SOUP :
        food == NPC_DRAGONS_NEST_NOODLE_SOUP ? SPELL_MAKE_DRAGONS_NEST_SOUP : SPELL_MAKE_PANDAREN_TREASURES_SOUP;
    uint8 const servings = controller.Customers.at(guid).Hungry ? 2 : 1;
    for (uint8 serving = 0; serving < servings; ++serving)
    {
        Require(trolley->CastSpell(trolley, recipe, true) == SPELL_CAST_OK, "Native trolley action failed to cast");
        TickCook(map, controller, player, 100);
        Require(controller.FoodBowls.size() == 1, "Native cook spell did not summon the real serving");
        auto* bowl = map.GetCreature(*controller.FoodBowls.begin());
        Require(bowl && bowl->GetEntry() == food, "The cooked bowl did not match the requested recipe");
        Click(player, *bowl);
        Click(player, *customer);
    }
    Require(!controller.Customers.count(guid), "Customer remained after the final serving");
}

void CheckOutdoor()
{
    Map map(ValleyMap, 300, 330270, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(map, "Halfhill queue"), map, 330270, Outdoors);
    PrepareCook(player, RACE_HUMAN);
    auto* npc = map.SummonCreature(Sungshin, Outdoors);
    Require(npc && !MenuContains(player, *npc, GOSSIP_ACTION_INFO_DEF + 2), "Tutorial offered without acceptance");
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(ShiftQuest), false) &&
        !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(BonusQuest), false), "Early daily accepted before tutorial reward");
    Accept(player, TutorialQuest);
    Require(MenuContains(player, *npc, GOSSIP_ACTION_INFO_DEF + 2) &&
        !MenuContains(player, *npc, GOSSIP_ACTION_INFO_DEF + 3), "Outdoor Sungshin did not offer just the active tutorial");
    Select(player, *npc, GOSSIP_ACTION_INFO_DEF + 2);
    auto const queue = sLFGMgr->GetQueueId(TutorialDungeon);
    Require(sLFGMgr->GetSelectedDungeons(player.GetGUID(), queue).count(TutorialDungeon) == 1 &&
        player.GetQuestObjectiveData(TutorialQuest, TutorialQueued) == 0, "Sungshin did not select the native solo queue or granted credit before arrival");
    sLFGMgr->LeaveLfg(player.GetGUID(), queue);

    LootPlayer cook(KeepSession(map, "Halfhill repeat shift"), map, 330275, Outdoors);
    PrepareCook(cook, RACE_ORC);
    cook.SetRewardedQuest(TutorialQuest);
    Require(cook.CanTakeQuest(sQuestDataStore->GetQuestTemplate(ShiftQuest), false) &&
        cook.CanTakeQuest(sQuestDataStore->GetQuestTemplate(BonusQuest), false), "Dailies stayed locked after the tutorial reward");
    Accept(cook, BonusQuest);
    Require(!MenuContains(cook, *npc, GOSSIP_ACTION_INFO_DEF + 2) &&
        MenuContains(cook, *npc, GOSSIP_ACTION_INFO_DEF + 3), "Bonus-only daily did not offer just the repeat shift");
    Select(cook, *npc, GOSSIP_ACTION_INFO_DEF + 3);
    auto const shiftQueue = sLFGMgr->GetQueueId(ShiftDungeon);
    Require(sLFGMgr->GetSelectedDungeons(cook.GetGUID(), shiftQueue).count(ShiftDungeon) == 1 &&
        cook.GetQuestObjectiveData(BonusQuest, ShiftQueued) == 0, "The bonus-only quest did not select the original repeat shift");
    sLFGMgr->LeaveLfg(cook.GetGUID(), shiftQueue);
    std::cout << "PASS Halfhill outdoor admission, tutorial and bonus-only solo queues without premature credit\n";
}

void CheckScenario(bool tutorial, bool bonus)
{
    uint32 const id = tutorial ? 330271 : (bonus ? 333582 : 331461);
    uint32 const dungeonId = tutorial ? TutorialDungeon : ShiftDungeon;
    MapInstanced parent(MAP_NOODLE_TIME, 300);
    InstanceMap map(MAP_NOODLE_TIME, 300, id, tutorial ? DIFFICULTY_N_SCENARIO : DIFFICULTY_HC_SCENARIO, &parent);
    map.CreateInstanceData(nullptr);
    auto* controller = dynamic_cast<Stand*>(map.GetInstanceScript());
    Require(controller, "Halfhill instance script was not registered");
    auto const* nativeDungeon = sLFGMgr->GetLFGDungeon(dungeonId, ALLIANCE);
    Require(nativeDungeon && nativeDungeon->map == MAP_NOODLE_TIME && nativeDungeon->dbc->GetMaxGroupSize() == 1 &&
        nativeDungeon->difficulty == map.GetDifficultyID(), "Missing matching solo DB2 LFG slot");
    auto const* spawn = sObjectMgr->GetCreatureData(IndoorSpawn);
    Require(spawn && (spawn->spawnMask & (uint64(1) << map.GetDifficultyID())), "Indoor Sungshin has no spawn in the selected native difficulty");

    {
        LootPlayer owner(KeepSession(map, "Halfhill cook"), map, id, Entry);
        Member membership(owner, map);
        PrepareCook(owner, tutorial ? RACE_HUMAN : RACE_ORC);
        owner.SetScenarioId(tutorial ? SCENARIO_SECRET_INGREDIENT : SCENARIO_NOODLE_TIME);
        auto* scenario = sScenarioMgr->AddScenario(&map, nativeDungeon, &owner);
        Require(scenario && !owner.GetScenarioId(), "Original scenario constructor did not consume the transient selector");
        controller->OnPlayerEnter(&owner);
        Require(controller->OwnerGuid.IsEmpty(), "A player without the active quest claimed the stand");
        Accept(owner, tutorial ? TutorialQuest : ShiftQuest);
        if (!tutorial)
            Accept(owner, BonusQuest);
        controller->OnPlayerEnter(&owner);
        TickCook(map, *controller, owner, 300);
        Require(owner.GetVehicleCreatureBase() && owner.GetVehicleCreatureBase()->GetEntry() == NPC_NOODLE_STAND &&
            controller->GetGuidData(DATA_NOODLE_OWNER) == owner.GetGUID(), "Accepted player did not board the original trolley");
        Require(owner.GetQuestObjectiveData(tutorial ? TutorialQuest : ShiftQuest, tutorial ? TutorialQueued : ShiftQueued) == 1,
            "Actual arrival did not earn queue credit");
        for (auto const& seat : controller->Seats)
            Require(map.GetCreature(seat), "Original seat did not publish");

        if (tutorial)
        {
            LootPlayer visitor(KeepSession(map, "Unrelated cook"), map, id + 50, Entry);
            PrepareCook(visitor, RACE_HUMAN);
            Accept(visitor, TutorialQuest);
            controller->OnPlayerEnter(&visitor);
            auto* stand = owner.GetVehicleCreatureBase();
            Require(stand && !visitor.GetVehicle() && !visitor.GetQuestObjectiveData(TutorialQuest, TutorialQueued),
                "A second player received the stand or its quest credit");
            controller->OnPlayerLeave(&owner);
            Require(!owner.GetVehicle(), "Leaving an ongoing round retained vehicle control");
            controller->OnPlayerEnter(&owner);
            TickCook(map, *controller, owner, 300);
            Require(owner.GetVehicleCreatureBase() == stand && owner.GetQuestObjectiveData(TutorialQuest, TutorialQueued) == 1,
                "Re-entry lost the original trolley or repeated arrival credit");

            auto* sungshin = map.GetCreature(controller->SungshinGuid);
            Require(sungshin && sungshin->GetDBTableGUIDLow() == IndoorSpawn, "Indoor Sungshin did not spawn from the native grid");
            Require(MenuContains(owner, *sungshin, GOSSIP_ACTION_INFO_DEF + 1), "Original indoor tutorial gossip did not open from the stand");
            Select(owner, *sungshin, GOSSIP_ACTION_INFO_DEF + 1);
            Require(scenario->GetCurrentStep() == 1 && owner.GetQuestStatus(TutorialQuest) == QUEST_STATUS_INCOMPLETE, "Tutorial start lost the stage or skipped serving");
            TickCook(map, *controller, owner, 1000);
            for (uint32 customer = 0; customer < 5; ++customer)
            {
                if (customer)
                    TickCook(map, *controller, owner, 7000);
                Serve(map, *controller, owner, customer);
            }
            Require(scenario->IsCompleted(false) && owner.GetQuestStatus(TutorialQuest) == QUEST_STATUS_COMPLETE,
                "Serving five actual customers did not finish and credit the original tutorial");
            std::cout << "PASS Halfhill tutorial gossip, five real customers, native cooking, quest completion and exit seat\n";
        }
        else
        {
            TickCook(map, *controller, owner, 1200);
            TickCook(map, *controller, owner, 1000);
            for (uint32 customer = 0; customer < 45 && !controller->RoundComplete; ++customer)
            {
                if (customer)
                    TickCook(map, *controller, owner, 7000);
                if (!controller->RoundComplete)
                {
                    Require(owner.GetQuestStatus(ShiftQuest) == QUEST_STATUS_INCOMPLETE && owner.GetQuestStatus(BonusQuest) == QUEST_STATUS_INCOMPLETE,
                        "Daily credit arrived before the timer or the bonus score");
                    Serve(map, *controller, owner, customer, bonus);
                }
            }
            Require((controller->Score >= 30000) == bonus, "Native servings did not produce the targeted bonus bracket");
            auto const* nativeBonus = sCriteriaStore.LookupEntry(23873);
            std::cout << "DATA shift score " << controller->Score << " main status " << unsigned(owner.GetQuestStatus(ShiftQuest))
                << " bonus status " << unsigned(owner.GetQuestStatus(BonusQuest)) << " step " << scenario->GetCurrentStep()
                << " size " << unsigned(scenario->GetStepCount(true)) << " native bonus tree " << scenario->CanUpdateCriteria(33929)
                << " start event " << unsigned(nativeBonus->StartEvent) << " fail event " << unsigned(nativeBonus->FailEvent) << '\n';
            Require(owner.GetQuestStatus(ShiftQuest) == QUEST_STATUS_COMPLETE &&
                (owner.GetQuestStatus(BonusQuest) == QUEST_STATUS_COMPLETE) == bonus && scenario->IsCompleted(true) == bonus,
                "The native scenario and NPC quest credits did not agree with the 30,000 bonus threshold");
            std::cout << "PASS Halfhill daily shift with " << controller->Score << " points and bonus " << bonus << '\n';
        }
        Require(!owner.GetVehicle() && controller->RoundComplete && controller->Customers.empty() && controller->FoodBowls.empty(),
            "Completed round retained the trolley or stale actors");
        controller->OnPlayerEnter(&owner);
        Require(!owner.GetVehicle(), "A completed round re-equipped the trolley on entry");
    }
    sScenarioMgr->RemoveScenario(id);
}

void CheckNoodles()
{
    auto const migration = sConfigMgr->GetStringDefault("HalfhillNoodles.Migration", "");
    LoadNoodleInputs(migration);
    if (migration.empty())
    {
        auto const* sungshin = sObjectMgr->GetCreatureTemplate(Sungshin);
        auto const* spawn = sObjectMgr->GetCreatureData(IndoorSpawn);
        Require(sungshin && !sungshin->ScriptID && (!spawn || !spawn->spawnMask), "Original outdoor and indoor starter failure did not reproduce");
        std::cout << "BASELINE Halfhill had no solo queue dialogue or valid indoor starter spawn\n";
        return;
    }
    CheckOutdoor();
    CheckScenario(true, false);
    CheckScenario(false, false);
    CheckScenario(false, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckNoodles, false); }
