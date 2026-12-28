#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "GroupMgr.h"
#include "KairozdormuTrail.h"
#ifdef KAIROZDORMU_POWER_PROBE
#include "ConditionMgr.h"
#endif
#include <fstream>

namespace KhadgarTask { void AddSC_talador_khadgar_task(); }
#ifndef KAIROZDORMU_BASELINE
namespace KairozdormuTrail { void AddSC_nagrand_kairozdormu_crossroads(); }
#endif
#if defined(KAIROZDORMU_TRAIL_PROBE) && !defined(KAIROZDORMU_TRAIL_BASELINE)
namespace KairozdormuTrail { void AddSC_nagrand_kairozdormu_trail(); }
#endif
#if defined(KAIROZDORMU_BRONZE_PROBE) && !defined(KAIROZDORMU_BRONZE_BASELINE)
namespace KairozdormuTrail { void AddSC_nagrand_tarnished_bronze(); }
#endif
#if defined(KAIROZDORMU_POWER_PROBE) && !defined(KAIROZDORMU_POWER_BASELINE)
namespace KairozdormuTrail { void AddSC_nagrand_power_unleashed(); }
#endif

namespace
{
namespace Trail = KairozdormuTrail;
constexpr uint32 Eyes = 35994, TarnishedBronze = 35995, TowerActor = 83823;
constexpr uint64 TowerSpawn = 14620011;

void ApplyUpdate(char const* variable)
{
    auto const* path = std::getenv(variable);
    Require(path, "The staged world migration path is required");
    std::ifstream input(path);
    Require(bool(input), "The staged world migration could not be opened");
    std::string statement((std::istreambuf_iterator<char>(input)), {});
    for (auto part = statement.find(';'); part != std::string::npos; part = statement.find(';'))
    {
        WorldDatabase.DirectExecute(statement.substr(0, part).c_str());
        statement.erase(0, part + 1);
    }
}

void LoadFugitiveDragon(bool loadTrail = false)
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    // The tower's shared gossip conditions also reference its later chapters.
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35989,35994,35995,36000,36004,36016,36206,37836)");
    LoadBarrensQuests(sql.c_str(), 8);
    auto links = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE ID IN(35994,35995,36000,36206)");
    Require(links && links->GetRowCount() == 4, "Missing native ring quest relations");
    do
    {
        if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(links->Fetch()[1].GetUInt32())))
            next->prevQuests.push_back(links->Fetch()[0].GetInt32());
    } while (links->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(315880,14620011) OR (map=1116 AND id IN(84702,84708))");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35994,35995,36000,36004,36206)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(35994,35995,36000,36004,36206)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=16796");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(825,840,841,876)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(167842,169319,169363,169470,169472,169473)");
    for (auto const* name : {"creature_template", "conditions", "spell_scene", "spell_script_names"})
    {
        auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Khadgar test requires isolated migration tables");
    }
    ApplyUpdate("LEGION_KHADGAR_TASK_UPDATE");
    ApplyUpdate("LEGION_KHADGAR_EYES_UPDATE");
    if (std::getenv("LEGION_TALADOR_RITUAL_SPELL_UPDATE"))
        ApplyUpdate("LEGION_TALADOR_RITUAL_SPELL_UPDATE");
#ifndef KAIROZDORMU_BASELINE
    ApplyUpdate("LEGION_NAGRAND_FUGITIVE_UPDATE");
    auto bindings = WorldDatabase.Query("SELECT COUNT(*) FROM creature_template WHERE entry IN(84702,84708) AND ScriptName='npc_nagrand_kairozdormu_crossroads'");
    Require(bindings && bindings->Fetch()[0].GetUInt32() == 2, "Both Nagrand actors must load their crossroads AI");
#endif
    if (loadTrail)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon "
            "WHERE entry IN(84702,84708,86100,86101,88585,86102,86103,86279,86302)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=86279");
#if defined(KAIROZDORMU_TRAIL_PROBE) && !defined(KAIROZDORMU_TRAIL_BASELINE)
        ApplyUpdate("LEGION_NAGRAND_TRAIL_UPDATE");
#endif
#if defined(KAIROZDORMU_BRONZE_PROBE) && !defined(KAIROZDORMU_BRONZE_BASELINE)
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts SELECT * FROM legion_world.areatrigger_scripts WHERE entry=8082");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template SELECT * FROM legion_world.areatrigger_template WHERE entry IN(3460,3510)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_data SELECT * FROM legion_world.areatrigger_data WHERE entry IN(3460,3510)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_actions SELECT * FROM legion_world.areatrigger_actions WHERE entry IN(3460,3510)");
    for (auto const* name : {"areatrigger_scripts", "areatrigger_actions"})
    {
        auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Tarnished Bronze requires isolated trigger data");
    }
    ApplyUpdate("LEGION_NAGRAND_BRONZE_UPDATE");
    if (std::getenv("LEGION_NAGRAND_BRONZE_BREATH_UPDATE"))
        ApplyUpdate("LEGION_NAGRAND_BRONZE_BREATH_UPDATE");
#endif
    }
#ifdef KAIROZDORMU_POWER_PROBE
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(230872,230874)");
#ifndef KAIROZDORMU_POWER_BASELINE
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts SELECT * FROM legion_world.areatrigger_scripts WHERE entry=7897");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template SELECT * FROM legion_world.areatrigger_template WHERE entry=3227");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_data SELECT * FROM legion_world.areatrigger_data WHERE entry=3227");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_actions SELECT * FROM legion_world.areatrigger_actions WHERE entry=3227");
    for (auto const* name : {"gameobject_template", "areatrigger_scripts", "areatrigger_actions"})
    {
        auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Power Unleashed requires isolated portal and trigger data");
    }
    ApplyUpdate("LEGION_NAGRAND_POWER_UPDATE");
#endif
#endif
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    KhadgarTask::AddSC_talador_khadgar_task();
#ifndef KAIROZDORMU_BASELINE
    Trail::AddSC_nagrand_kairozdormu_crossroads();
#endif
#if defined(KAIROZDORMU_BRONZE_PROBE) && !defined(KAIROZDORMU_BRONZE_BASELINE)
    Trail::AddSC_nagrand_tarnished_bronze();
#endif
#if defined(KAIROZDORMU_POWER_PROBE) && !defined(KAIROZDORMU_POWER_BASELINE)
    Trail::AddSC_nagrand_power_unleashed();
#endif
#if defined(KAIROZDORMU_TRAIL_PROBE) && !defined(KAIROZDORMU_TRAIL_BASELINE)
    if (loadTrail)
        Trail::AddSC_nagrand_kairozdormu_trail();
#endif
    sScriptMgr->SwapScriptContext(true);
#if (defined(KAIROZDORMU_BRONZE_PROBE) && !defined(KAIROZDORMU_BRONZE_BASELINE)) || \
    (defined(KAIROZDORMU_POWER_PROBE) && !defined(KAIROZDORMU_POWER_BASELINE))
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
#endif
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
#ifdef KAIROZDORMU_POWER_PROBE
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellScene();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 100000);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(360040000);
#endif
    if (loadTrail)
    {
        sObjectMgr->LoadCreatureTemplateAddons();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
        sAchievementMgr->LoadAchievementReferenceList();
        sAchievementMgr->LoadCriteriaList();
        sAchievementMgr->LoadAchievementCriteriaData();
        sAchievementMgr->LoadRewards();
        sAchievementMgr->LoadCompletedAchievements();
        LootIdSet lootIds;
        LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
    }
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360050);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, TowerSpawn + 64);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(TowerSpawn + 1);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Trail::MapId, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature* PersonalActor(Player& player, uint32 entry)
{
    Creature* result = nullptr;
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn())
        {
            Require(!result, "The crossroads created duplicate actors");
            result = creature;
        }
    return result;
}

void StartTravel(Player& player, Creature& tower)
{
    Accept(player, tower, Trail::FugitiveDragon);
    Require(player.GetQuestStatus(Trail::FugitiveDragon) == QUEST_STATUS_COMPLETE && !player.GetQuestRewardStatus(Trail::FugitiveDragon),
        "The original objective-free delivery must wait for its Nagrand receiver");
    Reward(player, tower, Trail::FugitiveDragon);
    Require(!player.GetQuestRewardStatus(Trail::FugitiveDragon), "Khadgar incorrectly submitted the delivery from the tower");
}

void CheckFugitiveDragon()
{
    LoadFugitiveDragon();
    auto const* placement = sObjectMgr->GetCreatureData(TowerSpawn);
    Require(placement, "Missing original tower actor");
    Map draenor(Trail::MapId, 326, 0, DIFFICULTY_NONE);
    draenor.LoadGrid(placement->posX, placement->posY);
    auto* tower = draenor.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Trail::MapId, TowerActor, TowerSpawn));
    Require(tower, "The matching Zangarra Khadgar did not publish");

    LootPlayer alliance(KeepSession(draenor, "Fugitive Dragon Alliance"), draenor, 360001, tower->GetPosition());
    LootPlayer horde(KeepSession(draenor, "Fugitive Dragon Horde"), draenor, 360002, tower->GetPosition());
    LootPlayer observer(KeepSession(draenor, "Nearby player without the travel quest"), draenor, 360003, Trail::Crossroads);
    PrepareVisitor(observer, RACE_HUMAN);
    observer.SetLevel(100);
    observer.SetRewardedQuest(Eyes);
    for (auto* traveler : {&alliance, &horde})
    {
        PrepareVisitor(*traveler, traveler == &alliance ? RACE_HUMAN : RACE_ORC);
        traveler->SetLevel(100);
        traveler->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        Accept(*traveler, *tower, Trail::FugitiveDragon);
        Require(!traveler->IsActiveQuest(Trail::FugitiveDragon), "The native quest must require the rewarded scrying chapter");
        traveler->SetRewardedQuest(Eyes);
        StartTravel(*traveler, *tower);
        sScriptMgr->OnUpdate(traveler, 1000);
        Require(!PersonalActor(*traveler, Trail::Khadgar), "Nagrand Khadgar spawned near the tower");
        Move(*traveler, Trail::Crossroads);
        sScriptMgr->OnUpdate(traveler, 1000);
    }
    sScriptMgr->OnUpdate(&observer, 1000);
    Require(!PersonalActor(observer, Trail::Khadgar), "A player without the travel quest spawned Khadgar");

#ifdef KAIROZDORMU_BASELINE
    auto found = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE map=1116 AND id=84702");
    Require(found && !found->Fetch()[0].GetUInt32() && !PersonalActor(alliance, Trail::Khadgar),
        "The prior inputs unexpectedly provided a Nagrand receiver");
    std::cout << "EXPECTED COUNTERFACTUAL the native Fugitive Dragon quest had no Nagrand receiver\n";
    return;
#endif

    auto* oldKhadgar = PersonalActor(horde, Trail::Khadgar);
    Require(oldKhadgar, "The Horde arrival actor did not publish");
    auto oldGuid = oldKhadgar->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandoned{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandoned.Entry = horde.FindQuestSlot(Trail::FugitiveDragon);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandoned);
    oldKhadgar->AI()->UpdateAI(1000);
    draenor.RemoveAllObjectsInRemoveList();
    Require(!draenor.GetCreature(oldGuid) && !PersonalActor(horde, Trail::Khadgar), "Abandoned travel left an active receiver");
    Move(horde, tower->GetPosition());
    StartTravel(horde, *tower);
    Move(horde, Trail::Crossroads);
    sScriptMgr->OnUpdate(&horde, 1000);

    auto* allianceKhadgar = PersonalActor(alliance, Trail::Khadgar);
    Require(allianceKhadgar, "The Alliance arrival actor did not publish");
    auto allianceGuid = allianceKhadgar->GetGUID();
    sScriptMgr->OnPlayerBeforeLogout(&alliance);
    draenor.RemoveAllObjectsInRemoveList();
    Require(!draenor.GetCreature(allianceGuid) && !PersonalActor(alliance, Trail::Chromie), "Logout left a previous crossroads pair");
    sScriptMgr->OnUpdate(&alliance, 1000);
    sScriptMgr->OnUpdate(&alliance, 1000);
    for (auto* traveler : {&alliance, &horde})
    {
        auto* khadgar = PersonalActor(*traveler, Trail::Khadgar);
        auto* chromie = PersonalActor(*traveler, Trail::Chromie);
        Require(khadgar && chromie && traveler->canSeeOrDetect(khadgar) && traveler->canSeeOrDetect(chromie),
            "The original rendezvous pair is missing or invisible");
        Require(!observer.canSeeOrDetect(khadgar) && !observer.GetNPCIfCanInteractWith(khadgar->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
            "A nearby player could see or use another player's questgiver");
        auto* otherTraveler = traveler == &alliance ? &horde : &alliance;
        Require(!otherTraveler->GetNPCIfCanInteractWith(khadgar->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
            "An independently eligible traveler could use another player's receiver");
        Accept(*traveler, *khadgar, Trail::DragonsTale);
        Require(!traveler->IsActiveQuest(Trail::DragonsTale), "The next quest opened before Fugitive Dragon was delivered");
        chromie->AI()->UpdateAI(1000);
        Reward(*traveler, *khadgar, Trail::FugitiveDragon);
        Reward(*traveler, *khadgar, Trail::FugitiveDragon);
        Require(traveler->GetQuestRewardStatus(Trail::FugitiveDragon), "The original receiver did not reward Fugitive Dragon");
        Accept(*traveler, *khadgar, Trail::DragonsTale);
        Require(traveler->GetQuestStatus(Trail::DragonsTale) == QUEST_STATUS_INCOMPLETE &&
            !traveler->GetQuestObjectiveData(Trail::DragonsTale, Trail::FirstClue), "The native follow-up must start with an untouched trail");
        Accept(*traveler, *khadgar, TarnishedBronze);
        Require(!traveler->IsActiveQuest(TarnishedBronze), "The following combat quest opened before the trail");
        auto guid = khadgar->GetGUID();
        Move(*traveler, {3579.0f, 4800.0f, 115.0f, 0.0f});
        khadgar->AI()->UpdateAI(1000);
        chromie->AI()->UpdateAI(1000);
        draenor.RemoveAllObjectsInRemoveList();
        Require(!draenor.GetCreature(guid) && !PersonalActor(*traveler, Trail::Chromie), "Departure left the crossroads pair active");
    }
    std::cout << "PASS Fugitive Dragon for both factions, native turn-in, private receivers, retry, cleanup and Dragon's Tale admission\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFugitiveDragon, false); }
