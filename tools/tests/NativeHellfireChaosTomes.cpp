#define HIGHMAUL_RING_NATIVE_SUPPORT_ONLY
#include "NativeHighmaulRingLoot.cpp"
#undef HIGHMAUL_RING_NATIVE_SUPPORT_ONLY

#include "HellfireCitadelAttunements.h"
#include "HellfireChaosTomes.h"
#include "CreatureAIRegistry.h"
#include "CreatureTextMgr.h"
#include "DraenorShipwright.h"
#include "GameTime.h"
#include "Memory.h"
#include "SmartScriptMgr.h"

void AddSC_instance_hellfire_citadel();

namespace
{
constexpr uint32 CitadelMap = HellfireCitadelAttunements::MapId;
constexpr uint32 ChaosQuest = HellfireChaosTomes::Quest, ChaosTome = HellfireChaosTomes::Tome;
using HellfireChaosTomes::CorpseSource;
static_assert(CitadelMap == HellfireChaosTomes::MapId);
constexpr CorpseSource ReaverSource{90284, 504072, 1785};
constexpr CorpseSource GorefiendSource{90199, 503866, 1783};

void RequireChaos(bool condition, char const* message)
{
    if (!condition)
        std::cerr << "Citadel Tome check failed: " << message << std::endl;
    Require(condition, message);
}

void LoadChaosTomes(bool councilProbe = false, bool assaultProbe = false, bool socretharProbe = false, bool darknessProbe = false,
    bool archimondeCombat = false)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(darknessProbe
        ? "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(25394107,25394108,504072,504707) OR id IN(96233,96234)"
        : socretharProbe
        ? "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(503186,503222) OR id IN(96233,96234)"
        : assaultProbe
        ? "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(503155,503158,503273,503294) OR id IN(96233,96234)"
        : "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(503821,503815,503866,504072,504160,504737,503799,504081,504735,504290,504707,504244) OR id IN(96233,96234)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(96233,96234)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_template_addon ADD PRIMARY KEY(entry)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoint_data_script SELECT * FROM legion_world.waypoint_data_script WHERE id IN(457700,457730)");
    WorldDatabase.DirectExecute("ALTER TABLE waypoint_data_script ADD PRIMARY KEY(id,point)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(189647,189665,183023,184053,190466)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    for (auto const* name : {"creature", "creature_template", "creature_template_addon", "waypoint_data_script", "spell_script_names"})
    {
        auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
        RequireChaos(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The released Citadel portal prerequisites require isolated tables");
    }
    auto const* shortcuts = std::getenv("LEGION_HFC_SHORTCUTS_UPDATE");
    RequireChaos(shortcuts, "The probe needs the released Citadel shortcut migration");
    ApplyHighmaulMigration(shortcuts);
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1448");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry IN(1777,1778,1783,1784,1785,1786,1787,1788,1794,1795,1798,1799,1800)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(89890,90199,90269,90284,90378,90435,90316,91349,91331,93068,92146,921420,921440)");
    if (auto const* update = std::getenv("LEGION_HFC_TOMES_UPDATE"))
    {
        auto table = WorldDatabase.PQuery("SHOW CREATE TABLE creature_loot_template");
        RequireChaos(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The Tome migration requires an isolated creature loot table");
        ApplyHighmaulMigration(update);
    }
    if (councilProbe)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_ai_instance SELECT * FROM legion_world.creature_ai_instance WHERE instanceId=1448 AND entry=92146");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_summon_groups SELECT * FROM legion_world.creature_summon_groups WHERE summonerId=92146 AND summonerType=0");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts (PRIMARY KEY(entryorguid,source_type,id,link)) "
            "SELECT * FROM legion_world.smart_scripts WHERE (source_type=0 AND entryorguid IN(92142,92144,92146,93270,93294)) "
            "OR (source_type=9 AND entryorguid=9214600)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry IN(92142,92144,92146)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1448 AND guid=145635 AND id=242457");
        for (auto const* name : {"creature_ai_instance", "creature_summon_groups", "smart_scripts", "conditions", "gameobject", "instance_encounters", "creature_loot_template"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            RequireChaos(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The High Council migration requires private fixture tables");
        }
        if (auto const* update = std::getenv("LEGION_HFC_COUNCIL_UPDATE"))
            ApplyHighmaulMigration(update);
    }
    if (assaultProbe)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_ai_instance SELECT * FROM legion_world.creature_ai_instance WHERE instanceId=1448 AND entry=93023");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_summon_groups SELECT * FROM legion_world.creature_summon_groups WHERE summonerId=93023 AND summonerType=0");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts (PRIMARY KEY(entryorguid,source_type,id,link)) "
            "SELECT * FROM legion_world.smart_scripts WHERE (source_type=0 AND entryorguid IN(90018,90019,93023,90610,90114,92911,90409,90410,90432,90485,93881,231043,231046)) "
            "OR (source_type=9 AND entryorguid BETWEEN 9302300 AND 9302303)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
            "WHERE (SourceTypeOrReferenceId=22 AND SourceEntry IN(90018,90019,93023,90610,90114,92911,90409,93881,231043,231046)) "
            "OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(180226,180230,180236,180247,185042,185044,186002)) "
            "OR (SourceTypeOrReferenceId=17 AND SourceEntry IN(180247,185042))");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1448 AND guid=145569 AND id=242464");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=243309");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=90610");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell SELECT * FROM legion_world.spell_linked_spell "
            "WHERE ABS(spell_trigger) IN(180079,180226,180230,180236,180247,185039,185042,185044,186002)");
        for (auto const* name : {"creature_ai_instance", "creature_summon_groups", "smart_scripts", "conditions", "gameobject",
            "instance_encounters", "creature_template", "gameobject_loot_template", "npc_spellclick_spells", "spell_linked_spell"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            RequireChaos(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Hellfire Assault migration requires private fixture tables");
        }
        if (auto const* update = std::getenv("LEGION_HFC_ASSAULT_UPDATE"))
            ApplyHighmaulMigration(update);
    }
    if (socretharProbe)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_ai_instance SELECT * FROM legion_world.creature_ai_instance WHERE instanceId=1448 AND entry=90296");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts (PRIMARY KEY(entryorguid,source_type,id,link)) "
            "SELECT * FROM legion_world.smart_scripts WHERE (source_type=0 AND entryorguid IN(90296,95795)) "
            "OR (source_type=9 AND entryorguid IN(9579500,9579501))");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
            "WHERE (SourceTypeOrReferenceId=22 AND SourceEntry IN(90296,95795)) OR "
            "(SourceTypeOrReferenceId=13 AND SourceEntry IN(183023,184053,190466))");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1448 AND guid IN(145596,145597)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=243568");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=90296");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell SELECT * FROM legion_world.spell_linked_spell "
            "WHERE ABS(spell_trigger) IN(180008,180221,182051,183023,184053,189541,190466)");
        for (auto const* name : {"creature_ai_instance", "smart_scripts", "conditions", "gameobject", "instance_encounters",
            "creature_template", "gameobject_loot_template", "npc_spellclick_spells", "spell_script_names"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            RequireChaos(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Socrethar migration requires isolated encounter inputs");
        }
        if (auto const* update = std::getenv("LEGION_HFC_SOCRETHAR_UPDATE"))
            ApplyHighmaulMigration(update);
    }
    if (!assaultProbe && std::getenv("LEGION_HFC_ASSAULT_BINDINGS"))
    {
        // Retained loot probes use only their own spawns, while script registration
        // still checks every binding that will be installed in this release.
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_assault_cannon' WHERE entry=90018");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_assault_gate' WHERE entry=90019");
    }
    if (!socretharProbe && std::getenv("LEGION_HFC_SOCRETHAR_BINDINGS"))
    {
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_socrethar_construct' WHERE entry=90296");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_socrethar_soul' WHERE entry=92330");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_socrethar_reinforcement' WHERE entry IN(91938,91941,92767,95101)");
        WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names(spell_id,ScriptName) VALUES "
            "(183023,'spell_hfc_socrethar_owned_soul'),(184053,'spell_hfc_socrethar_owned_soul'),"
            "(190466,'spell_hfc_socrethar_incomplete_binding')");
    }
    if (darknessProbe)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(37839,37840,39000,39004)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter (PRIMARY KEY(id,quest)) SELECT * FROM legion_world.creature_queststarter WHERE quest=39004");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=39004");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=39004");
        for (auto const* name : {"quest_template", "creature_queststarter", "creature_questender", "conditions"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            RequireChaos(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The optional raid quest needs isolated quest relations and conditions");
        }
        // The private snapshot predates the released dock placements and Library Card offer.
        WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) "
            "SELECT 25394107,92213,1473,6719,7706,1,1,'',2204.82,419.55,5.9669,3.96,120 WHERE NOT EXISTS (SELECT 1 FROM legion_world.creature WHERE guid=25394107)");
        WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) "
            "SELECT 25394108,92213,1474,6720,7703,1,1,'',5286.50,5005.39,5.0227,6.20,120 WHERE NOT EXISTS (SELECT 1 FROM legion_world.creature WHERE guid=25394108)");
        WorldDatabase.DirectExecute("INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (92213,39000)");
        if (auto const* update = std::getenv("LEGION_DARKNESS_INCARNATE_UPDATE"))
            ApplyHighmaulMigration(update);
    }
    if (archimondeCombat)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_ai_instance SELECT * FROM legion_world.creature_ai_instance WHERE instanceId=1448 AND entry=91331");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts "
            "WHERE (source_type=0 AND entryorguid IN(91331,-504707)) OR (source_type=9 AND entryorguid=9133100)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=91331");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, darknessProbe ? " WHERE ID IN(37839,37840,39000,39004)" : " WHERE ID=39000");
    LoadBarrensQuests(sql.c_str(), darknessProbe ? 4 : 1);
    auto const* quest = sQuestDataStore->GetQuestTemplate(ChaosQuest);
    RequireChaos(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].ObjectID == ChaosTome &&
        quest->GetObjectives()[0].Amount == 33, "The original legendary quest must require 33 actual Tomes");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons(true);
    sObjectMgr->LoadInstanceEncounters();
    LootIdSet used;
    LootTemplates_Creature.LoadAndCollectLootIds(used);
    if (assaultProbe || socretharProbe)
        LootTemplates_Gameobject.LoadAndCollectLootIds(used);

    if (socretharProbe)
        sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_hellfire_citadel();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Player, darknessProbe ? 361060 : socretharProbe ? 360980 : assaultProbe ? 360880 : councilProbe ? 360720 : 360660);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, darknessProbe ? 25394200 : 510000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 510000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(darknessProbe ? 25394190 : 510000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    if (archimondeCombat)
    {
        sObjectMgr->LoadCreatureAIInstance();
        sCreatureTextMgr->LoadCreatureTexts();
        sSmartScriptMgr->LoadSmartAIFromDB();
        AIRegistry::Initialize();
    }
    if (darknessProbe)
    {
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
        if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
            sConditionMgr->LoadConditions();
    }
    if (councilProbe || assaultProbe || socretharProbe)
    {
        sObjectMgr->LoadTempSummons();
        sObjectMgr->LoadCreatureAIInstance();
        sObjectMgr->LoadGameobjects();
        if (assaultProbe)
            sSmartWaypointMgr->LoadFromDB();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sConditionMgr->LoadConditions();
        if (assaultProbe || socretharProbe)
        {
            sObjectMgr->LoadNPCSpellClickSpells();
            sSpellMgr->LoadSpellLinked();
        }
        AIRegistry::Initialize();
    }
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {CitadelMap, {}}};
    if (darknessProbe)
    {
        maps.emplace(DraenorShipwright::DraenorMap, std::vector<uint32>{});
        maps.emplace(DraenorShipwright::AllianceShipyardMap, std::vector<uint32>{});
        maps.emplace(DraenorShipwright::HordeShipyardMap, std::vector<uint32>{});
    }
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 3 * DAY;
}

Creature& DefeatBoss(LootPlayer& player, InstanceMap& raid, CorpseSource const& source)
{
    auto* boss = player.FindNearestCreature(source.Entry, 15.f);
    RequireChaos(boss && boss->IsAlive() && boss->IsDungeonBoss() && boss->GetDBTableGUIDLow() == source.Spawn,
        "The original live raid boss must publish");
    boss->SetLootRecipient(&player);
    boss->LowerPlayerDamageReq(boss->GetHealth());
    if (source.Entry == GorefiendSource.Entry)
    {
        LootPet pet(player, raid);
        pet.*Access(CoinPetOwner{}) = true;
        RequireChaos(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Missing native pet ownership");
        pet.Kill(boss, false);
    }
    else
        player.Kill(boss, false);
    RequireChaos(!boss->IsAlive(), "The controlled native death must produce the boss corpse");
    auto const* record = sDungeonEncounterStore.LookupEntry(source.Encounter);
    RequireChaos(record && (raid.GetInstanceScript()->GetCompletedEncounterMask() & (1u << record->Bit)),
        "The normal native encounter completion must recognize the actual death");
    return *boss;
}

void CheckStockTomes(Difficulty mode, uint32 character, uint8 race)
{
    Map city(0, 320, 0, DIFFICULTY_NONE);
    MapInstanced host(CitadelMap, 320);
    InstanceMap raid(CitadelMap, 320, character * 10 + mode, mode, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(CitadelMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
    RequireChaos(save, "The real Citadel difficulty requires its own test instance save");
    raid.CreateInstanceData(save);
    RequireChaos(raid.GetInstanceScript() && raid.GetLootDifficulty() == mode,
        "The original raid script and loot difficulty must both load");

    Position const cityHome{-8949.f, -132.f, 83.f};
    LootPlayer player(KeepSession(city, "Citadel Tome candidate"), city, character, cityHome);
    PrepareHighmaul(player, race);
    player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(ChaosQuest), nullptr);
    RequireChaos(player.IsActiveQuest(ChaosQuest) && player.HasQuestForItem(ChaosTome), "The baseline needs an eligible active quest");
    auto const* reaver = sObjectMgr->GetCreatureData(ReaverSource.Spawn);
    RequireChaos(reaver && reaver->mapid == CitadelMap, "The native Iron Reaver location is required");
    Visit(player, raid, Location(*reaver));

    for (auto const source : {ReaverSource, GorefiendSource})
    {
        auto const* placement = sObjectMgr->GetCreatureData(source.Spawn);
        RequireChaos(placement && placement->mapid == CitadelMap, "The native boss placement is required");
        raid.LoadGrid(placement->posX, placement->posY);
        Move(player, Location(*placement));
        auto& boss = DefeatBoss(player, raid, source);
        RequireChaos(!ContainsQuestLoot(player, boss, ChaosTome) && !player.GetItemCount(ChaosTome),
            "The stock raid unexpectedly produced a Tome from an unconfigured source");
        std::cout << "EXPECTED COUNTERFACTUAL the native completed encounter " << source.Encounter
            << " has no Chaos Tome in mode " << unsigned(mode) << std::endl;
    }

    player.UnbindInstance(CitadelMap, mode, true);
    Visit(player, city, cityHome);
    if (player.GetMapRef().isValid())
        player.GetMapRef().unlink();
    player.GetSession()->SetPlayer(nullptr);
}

void CheckRepairedTomes(size_t modeIndex)
{
    Map city(0, 320, 0, DIFFICULTY_NONE);
    Position const cityHome{-8949.f, -132.f, 83.f};
    uint32 const character = 360630 + modeIndex * 4;
    LootPlayer leader(KeepSession(city, "Citadel Tome collector"), city, character, cityHome);
    LootPlayer member(KeepSession(city, "Citadel second collector"), city, character + 1, cityHome);
    LootPlayer late(KeepSession(city, "Citadel late acceptance"), city, character + 2, cityHome);
    LootPlayer outsider(KeepSession(city, "Citadel outsider"), city, character + 3, cityHome);
    LootPlayer* players[]{&leader, &member, &late, &outsider};
    for (auto* player : players)
    {
        PrepareHighmaul(*player, modeIndex % 2 ? RACE_ORC : RACE_HUMAN);
        if (player != &late)
            player->AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(ChaosQuest), nullptr);
    }
    RequireChaos(leader.AddItem(ChaosTome, 32) && leader.GetQuestStatus(ChaosQuest) == QUEST_STATUS_INCOMPLETE,
        "Thirty-two Tomes must not complete the collection");

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(character, 0);
    sGroupMgr->AddGroup(&party);
    auto detach = Trinity::make_unique_ptr_with_deleter(&party, [&players](Group* group) {
        for (auto* player : players)
        {
            player->SetGroup(nullptr, 0);
            if (player->GetMapRef().isValid())
                player->GetMapRef().unlink();
            player->GetSession()->SetPlayer(nullptr);
        }
        sGroupMgr->RemoveGroup(group);
    });
    party.ConvertToRaid(false);
    party.SetLootMethod(modeIndex % 2 ? GROUP_LOOT : PERSONAL_LOOT);
    for (auto* player : {&leader, &member, &late})
    {
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

    MapInstanced host(CitadelMap, 320);
    auto const firstMode = Difficulties[modeIndex];
    auto const repeatMode = Difficulties[(modeIndex + 1) % Difficulties.size()];
    struct RestoreClock
    {
        time_t Now = GameTime::GameTime;
        time_t Reset = sWorld->getNextInstanceWeeklyReset();
        ~RestoreClock()
        {
            GameTime::GameTime = Now;
            sWorld->*Access(HighmaulWeeklyResetTag{}) = Reset;
        }
    } clock;
    std::cout << "POINT prepared Citadel raid for mode " << unsigned(firstMode) << std::endl;
    bool reached33 = false;
    uint32 ownedRolls = 0, resetRolls = 0;
    for (unsigned pass = 0; pass < 3; ++pass)
    {
        bool const first = pass == 0;
        bool const newWeek = pass == 2;
        auto const mode = first ? firstMode : repeatMode;
        if (!first)
            GameTime::GameTime = clock.Reset - (newWeek ? 0 : 1);
        if (newWeek)
            sWorld->*Access(HighmaulWeeklyResetTag{}) = clock.Reset + WEEK;
        InstanceMap raid(CitadelMap, 320, character * 10 + mode + (newWeek ? 10000000 : 0), mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(CitadelMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
        RequireChaos(save, "Missing private Citadel raid save");
        raid.CreateInstanceData(save);
        RequireChaos(raid.GetInstanceScript() && raid.GetLootDifficulty() == mode, "Original Citadel difficulty did not load");
        RaidVisit visit{raid, city, cityHome, players};
        for (auto const& source : HellfireChaosTomes::CorpseSources)
        {
            auto const* placement = sObjectMgr->GetCreatureData(source.Spawn);
            RequireChaos(placement && placement->mapid == CitadelMap, "The original Citadel boss placement is required");
            raid.LoadGrid(placement->posX, placement->posY);
            for (auto* player : players)
                Visit(*player, raid, Location(*placement));

            uint32 const before = leader.GetItemCount(ChaosTome);
            std::cout << "POINT mode " << unsigned(mode) << " boss " << source.Entry << " before defeat" << std::endl;
            auto& boss = DefeatBoss(leader, raid, source);
            std::cout << "POINT mode " << unsigned(mode) << " boss " << source.Entry << " before loot" << std::endl;
            RequireChaos(leader.GetItemCount(ChaosTome) == before, "The encounter must leave the Tome in native corpse loot");
            RequireChaos(!ContainsQuestLoot(outsider, boss, ChaosTome) && !outsider.IsPlayerLootCooldown(source.Entry, TYPE_CREATURE, mode),
                "An untapped outsider received a Tome or weekly receipt");
            if (!newWeek)
                RequireChaos(!ContainsQuestLoot(late, boss, ChaosTome), "A late quest acceptance opened an old Tome chance");
            if (first)
            {
                if (!reached33 && ContainsQuestLoot(leader, boss, ChaosTome, true))
                {
                    RequireChaos(leader.GetItemCount(ChaosTome) == 33 && leader.GetQuestStatus(ChaosQuest) == QUEST_STATUS_COMPLETE,
                        "The real thirty-third Tome must complete the original quest");
                    reached33 = true;
                }
                else if (reached33)
                    RequireChaos(!ContainsQuestLoot(leader, boss, ChaosTome), "Completed collection generated an extra Tome");
                std::cout << "POINT mode " << unsigned(mode) << " boss " << source.Entry << " after leader loot" << std::endl;
                if (ContainsQuestLoot(member, boss, ChaosTome, true, ownedRolls == 0))
                    ++ownedRolls;
                for (auto* participant : {&leader, &member, &late})
                    RequireChaos(participant->IsPlayerLootCooldown(source.Entry, TYPE_CREATURE, mode),
                        "A tapped raid member lost their first-kill receipt");
            }
            else if (!newWeek)
            {
                RequireChaos(!ContainsQuestLoot(member, boss, ChaosTome), "Changing difficulty allowed a second weekly Tome roll");
                RequireChaos(late.IsPlayerLootCooldown(source.Entry, TYPE_CREATURE, firstMode),
                    "The reloaded receipt must still apply just before the weekly reset");
                RequireChaos(!member.IsPlayerLootCooldown(source.Entry, TYPE_CREATURE, mode),
                    "Changing difficulty consumed another Tome receipt");
            }
            else
            {
                RequireChaos(!late.IsPlayerLootCooldown(source.Entry, TYPE_CREATURE, firstMode) &&
                    late.IsPlayerLootCooldown(source.Entry, TYPE_CREATURE, mode),
                    "At the weekly boundary a fresh kill must replace the expired eligibility with a new receipt");
                resetRolls += ContainsQuestLoot(late, boss, ChaosTome, true);
            }
        }
        visit.Leave();
        if (first)
        {
            late.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(ChaosQuest), nullptr);
            ReloadSavedRaidLockouts(late);
        }
        else if (newWeek)
        {
            ReloadSavedRaidLockouts(late);
            for (auto const& source : HellfireChaosTomes::CorpseSources)
                RequireChaos(late.IsPlayerLootCooldown(source.Entry, TYPE_CREATURE, mode),
                    "Login must restore every new-week receipt even if the Tome did not drop");
        }
    }
    RequireChaos(reached33 && ownedRolls && resetRolls, "The independent corpse rolls did not yield real loot in both weeks");
    std::cout << "PASS all ten authentic bosses, saved cross-mode weekly lock and reset in mode "
        << unsigned(firstMode) << " with " << ownedRolls << " first-week and " << resetRolls << " new-week member Tomes" << std::endl;
}

void CheckChaosTomes()
{
    LoadChaosTomes();
    if (std::getenv("LEGION_HFC_TOMES_UPDATE"))
        for (size_t mode = 0; mode < Difficulties.size(); ++mode)
            CheckRepairedTomes(mode);
    else
    {
        CheckStockTomes(DIFFICULTY_NORMAL_RAID, 360625, RACE_HUMAN);
        CheckStockTomes(DIFFICULTY_LFR_RAID, 360626, RACE_ORC);
    }
}
}

#ifndef HFC_CHAOS_TOME_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckChaosTomes, false); }
#endif
