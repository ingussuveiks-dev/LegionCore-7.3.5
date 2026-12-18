#define main ClutchLootProbeMain
#include "NativeClutchAndRavasaurLoot.cpp"
#undef main
#include "CreatureTextMgr.h"
#include "GameObjectModel.h"

void AddSC_zone_vashjir();

namespace
{
constexpr uint32 Abscess = 203309;
constexpr uint32 Rack = 203373;
constexpr uint32 Polearm = 56185;
constexpr uint32 Pearl = 56194;

void ApplyUpperFixture(char const* migration)
{
    std::ifstream contents(migration);
    Require(bool(contents), "The upper chamber migration file could not be opened");
    for (std::string statement; std::getline(contents, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadUpper(char const* migration, char const* encounter = nullptr)
{
    std::string const quests = "(25917,25918,25919,25920,25921,25922,25991,25992,25993,25994,25995,25996)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 12);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=0 AND areaId=4962 "
        "AND id IN(41531,41540,41541,41607,41608,41731,41795,41802,41810,41811,41813)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template WHERE "
        "entry IN(39397,40161,40162,40163,40398,41520,41531,41540,41541,41579,41607,41608,41731,41795,41802,41810,41811,41813,42013)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=17 AND SourceEntry=75342)").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=0 AND areaId=4962 AND id IN(203309,203373)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(203309,203373)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(41607,41608)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=203373");
    if (migration || encounter)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE conditions");
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0, "The upper chamber probe only writes its local conditions");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
            "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        if (migration)
            ApplyUpperFixture(migration);
    }
    if (encounter)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(41731,41795)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=41731");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
        for (char const* table : {"creature", "creature_template", "smart_scripts", "creature_text", "spell_script_names"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0, "The encounter probe requires connection-local tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY(entryorguid,source_type,id,link)");
        WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID,Text(64))");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName=CASE entry "
            "WHEN 39397 THEN 'npc_vashjir_damplight_attacker' WHEN 40162 THEN 'npc_vashjir_damplight_attacker' "
            "WHEN 40161 THEN 'npc_vashjir_damplight_fathom_lord' WHEN 40163 THEN 'npc_vashjir_damplight_defense' "
            "WHEN 40398 THEN 'npc_vashjir_gadra_spirit' WHEN 42013 THEN 'npc_vashjir_dominated_shark' "
            "WHEN 41520 THEN 'npc_vashjir_deepseeker_crab' WHEN 41531 THEN 'npc_vashjir_earthmender_duarn' END "
            "WHERE entry IN(39397,40161,40162,40163,40398,41520,41531,42013)");
        WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES "
            "(75312,'spell_vashjir_damplight_tsunami'),(77682,'spell_vashjir_hurl_crab_net'),(78287,'spell_vashjir_orb_of_suggestion'),"
            "(78296,'spell_vashjir_eat_naga'),(78297,'spell_vashjir_shark_return')");
        ApplyUpperFixture(encounter);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellLinked();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 250000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    if (encounter)
    {
        sCreatureTextMgr->LoadCreatureTexts();
        sSmartScriptMgr->LoadSmartAIFromDB();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id<>77897");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_zone_vashjir();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

GameObject& UpperObject(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "An original Nespirah object is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(object, "The original Nespirah object did not load onto the map");
    object->Update(1000);
    return *object;
}

void MoveAbove(LootPlayer& player, WorldObject const& object)
{
    Position position = object.GetPosition();
    position.m_positionZ += 1.f;
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void AttackAbscess(LootPlayer& player, GameObject& source)
{
    MoveAbove(player, source);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = source.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    for (uint32 elapsed = 0; elapsed < 4000; elapsed += 100)
        player.Unit::Update(100);
}

void TakePolearm(LootPlayer& player, GameObject& rack)
{
    MoveAbove(player, rack);
    rack.Update(5000);
    Require(rack.getLootState() == GO_READY, "The real rack did not finish its native ready update");
    auto const* lock = sLockStore.LookupEntry(rack.GetGOInfo()->GetLockId());
    Require(lock, "The original weapon rack has no 7.3.5 lock");
    bool tinkering = false;
    for (uint8 slot = 0; slot < MAX_LOCK_CASE; ++slot)
        tinkering |= lock->Type[slot] == LOCK_KEY_SKILL && lock->Index[slot] == LOCKTYPE_OPEN_TINKERING;
    Require(tinkering && player.CastSpell(&rack, 6477, false) == SPELL_CAST_OK, "The real rack refused its native Open Tinkering spell");
    for (uint32 elapsed = 0; elapsed < 6500 && player.GetLootGUID() != rack.GetGUID(); elapsed += 100)
        player.Unit::Update(100);
    std::cout << "POINT rack " << rack.GetDBTableGUIDLow() << " active item=" << player.HasQuestForItem(Polearm)
        << " loot=" << rack.GetGOInfo()->GetLootId() << " loaded=" << bool(LootTemplates_Gameobject.GetLootFor(rack.GetGOInfo()->GetLootId()))
        << " open=" << (player.GetLootGUID() == rack.GetGUID()) << " quest items=" << rack.loot.quest_items.size()
        << " distance=" << rack.GetExactDist(&player) << '\n';
    if (player.GetLootGUID() != rack.GetGUID())
        return;
    for (Loot* loot : {&rack.loot, player.GetPersonalLoot(rack.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& item) { return item.Loot.ItemID == Polearm; });
            if (slot != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                break;
            }
        }
    player.GetSession()->DoLootRelease(rack.GetGUID());
}

void CheckUpper()
{
    char const* migration = std::getenv("LEGION_NESPIRAH_UPPER_MIGRATION");
    bool const fixed = migration && *migration;
    LoadUpper(fixed ? migration : nullptr);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto& officer = horde ? Actor(map, 41810, 162005) : Actor(map, 41540, 164198);
    uint32 const entrance = horde ? 25991 : 25917;
    uint32 const gear = horde ? 25992 : 25918;
    uint32 const body = horde ? 25993 : 25919;
    uint32 const pearls = horde ? 25994 : 25920;
    uint32 const overseer = horde ? 25995 : 25921;
    auto const* battle = sQuestDataStore->GetQuestTemplate(overseer);

    LootPlayer player(KeepSession(map, "Nespirah upper chamber"), map, 6601996, officer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    player.SetClientControl(&player, true);
    player.SetInWater(true);
    player.SetSwim(true);
    player.SetRewardedQuest(entrance);
    if (!fixed)
    {
        Accept(player, officer, overseer);
        Require(player.IsActiveQuest(overseer), "The baseline should expose Overseer Idra'kess before the three survivor jobs");
        std::cout << "EXPECTED COUNTERFACTUAL the native officer accepted Overseer Idra'kess before any survivor reward\n";
    }
    else
        Require(!player.CanTakeQuest(battle, false), "Overseer Idra'kess opened before the survivor jobs");

    if (std::getenv("LEGION_NESPIRAH_ADMISSION_ONLY"))
    {
        if (fixed)
        {
            for (uint32 missing : {body, gear, pearls})
            {
                for (uint32 required : {body, gear, pearls})
                    if (required == missing)
                        player.RemoveRewardedQuest(required);
                    else
                        player.SetRewardedQuest(required);
                Require(!player.CanTakeQuest(battle, false), "A missing survivor reward allowed the real offer");
            }
            player.SetRewardedQuest(pearls);
            Accept(player, officer, overseer);
            Require(player.IsActiveQuest(overseer), "The officer refused after all three survivor rewards");
            std::cout << "PASS the original officer requires all three rewards and accepts Overseer Idra'kess afterwards\n";
        }
        player.GetSession()->SetPlayer(nullptr);
        return;
    }

    auto gearGiver = WorldDatabase.PQuery("SELECT c.guid,c.id FROM creature c JOIN creature_queststarter r ON c.id=r.id WHERE r.quest=%u", gear);
    auto pearlGiver = WorldDatabase.PQuery("SELECT c.guid,c.id FROM creature c JOIN creature_queststarter r ON c.id=r.id WHERE r.quest=%u", pearls);
    Require(gearGiver && pearlGiver, "The original survivor questgivers were absent");
    auto& admiral = Actor(map, gearGiver->Fetch()[1].GetUInt32(), gearGiver->Fetch()[0].GetUInt64());
    auto& speaker = Actor(map, pearlGiver->Fetch()[1].GetUInt32(), pearlGiver->Fetch()[0].GetUInt64());
    for (auto [questId, giver] : {std::pair{body, &officer}, std::pair{gear, &admiral}, std::pair{pearls, &speaker}})
    {
        MoveAbove(player, *giver);
        Accept(player, *giver, questId);
        Require(player.IsActiveQuest(questId), "An original survivor did not offer their upper chamber job");
    }

    for (uint64 spawn = 106365; spawn <= 106371; ++spawn)
    {
        auto& object = UpperObject(map, Abscess, spawn);
        AttackAbscess(player, object);
        Require(player.GetQuestObjectiveData(body, Abscess) == spawn - 106364, "A distinct authentic abscess did not credit Body Blows");
    }
    MoveAbove(player, officer);
    Reward(player, officer, body);
    Require(player.GetQuestRewardStatus(body), "The officer did not reward seven genuine abscesses");
    std::cout << "PASS seven actual abscesses and the original Body Blows reward\n";
    auto racks = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=203373 ORDER BY guid");
    Require(bool(racks), "The original weapon racks are missing");
    do
        TakePolearm(player, UpperObject(map, Rack, racks->Fetch()[0].GetUInt64()));
    while (player.GetItemCount(Polearm) < 4 && racks->NextRow());
    Require(player.GetItemCount(Polearm) == 4, "Four original racks did not provide the native polearms");

    auto naga = WorldDatabase.Query("SELECT guid,id FROM creature WHERE id IN(41607,41608) ORDER BY guid");
    Require(bool(naga), "The original pearl sources are missing");
    uint32 killed = 0;
    do
    {
        auto& target = Actor(map, naga->Fetch()[1].GetUInt32(), naga->Fetch()[0].GetUInt64());
        if (++killed % 2)
        {
            CollectionPet pet(player, map);
            KillAndTake(player, pet, target, Pearl);
        }
        else
            KillAndTake(player, player, target, Pearl);
    } while (player.GetItemCount(Pearl) < 5 && naga->NextRow());
    Require(player.GetItemCount(Pearl) == 5, "The native loot sources did not provide five of Nespirah's pearls");

    for (auto [questId, giver] : {std::pair{gear, &admiral}, std::pair{pearls, &speaker}})
    {
        if (fixed)
            Require(!player.CanTakeQuest(battle, false), "Overseer Idra'kess opened before the last survivor reward");
        MoveAbove(player, *giver);
        Reward(player, *giver, questId);
        Require(player.GetQuestRewardStatus(questId), "The original survivor did not reward their completed job");
    }
    if (fixed)
    {
        MoveAbove(player, officer);
        Accept(player, officer, overseer);
        Require(player.IsActiveQuest(overseer), "The three native survivor rewards did not open Overseer Idra'kess");
    }
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS seven actual abscesses, four rack polearms, five pearls from player and pet kills, three native rewards and the Overseer offer\n";
}
}

#ifndef NESPIRAH_UPPER_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckUpper, false); }
#endif
