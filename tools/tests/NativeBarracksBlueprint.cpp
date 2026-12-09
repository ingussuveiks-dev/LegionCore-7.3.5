#define GARRISON_RESOURCE_QUEST_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonResourceQuest.cpp"
#include "AchievementMgr.h"
#include "LootPackets.h"
#include "QuestLootChest.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 Blueprint = 111956, Learn = 161384, Opening = 6478;
struct BlueprintRoute
{
    uint32 MapId, Quest, Chest, FindTree, LearnTree, Giver, Previous;
    uint64 ChestSpawn, GiverSpawn;
    uint8 Race;
};
constexpr std::array<BlueprintRoute, 4> BlueprintRoutes{{
    {1152,34461,231012,39015,39012,78466,34822,25394100,344918,RACE_ORC},
    {1153,34461,231012,39015,39012,78466,34822,25394101,261233,RACE_ORC},
    {1330,34461,231012,39015,39012,78466,34822,25394102,347863,RACE_ORC},
    {1158,34587,231855,39422,36163,77209,0,133282,351727,RACE_HUMAN}
}};

void LoadBlueprintRoutes(bool construction = false)
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34461,34587,34822,34861)");
    LoadBarrensQuests(query.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(construction
        ? "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344918,261233,347863,351727,344883,261234,347857,351736,351768)"
        : "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344918,261233,347863,351727)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id IN(231012,231855)");
    if (!construction)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(231012,231855)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34461,34587)");
    if (construction)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34461,34587)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(34461,34587,34822,34861)");
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=161384");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    if (construction)
        sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    auto& loot = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    loot += " WHERE Entry=53300 AND Item=111956";
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original blueprint loot row did not load");
    sQuestDataStore->LoadGameObjectForQuests();
    sConditionMgr->LoadConditions();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1152, {}}, {1153, {}}, {1330, {}}, {1158, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void TakeBlueprint(LootPlayer& player, GameObject& source)
{
    Require(player.CastSpell(&source, Opening, false) == SPELL_CAST_OK, "Native blueprint opening did not start");
    for (unsigned tick = 0; tick < 40 && player.GetLootGUID() != source.GetGUID(); ++tick)
        player.Unit::Update(100);
    Require(player.GetLootGUID() == source.GetGUID() && source.loot.isOpen, "Native blueprint opening did not present loot");
    WorldPackets::Loot::LootResponse response;
    source.loot.BuildLootResponse(response, &player, OWNER_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Blueprint,
        "Original blueprint chest did not show its single blueprint");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({source.loot.GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(release);
    source.Update(5000);
    Tick(player, 200);
    Require(player.GetItemCount(Blueprint, false) == 1, "The blueprint pickup was absent or duplicated");
}

void UseBlueprint(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Blueprint);
    auto* spell = sSpellMgr->GetSpellInfo(Learn);
    Require(item && spell, "The original blueprint item and spell are required");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.itemGUID = item->GetGUID();
    use.Cast.SpellID = Learn;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(player.GetMapId(), Learn, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, spell->CalcCastTime(&player) + 1000);
}

void CheckBlueprint(BlueprintRoute const& route, bool baseline)
{
    auto const* placement = sObjectMgr->GetGOData(route.ChestSpawn);
    if (baseline && route.Race == RACE_ORC)
    {
        Require(!placement, "The missing Horde blueprint baseline was already repaired");
        std::cout << "EXPECTED COUNTERFACTUAL: no blueprint on original Frostwall map " << route.MapId << '\n';
        return;
    }
    Require(placement && placement->id == route.Chest && placement->mapid == route.MapId, "The original blueprint placement is absent");

    uint32 const playerId = 345870 + route.MapId;
    MapInstanced parent(route.MapId, 0);
    GarrisonMap home(route.MapId, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Barracks architect"), home, playerId, SpawnPoint(route.GiverSpawn));
    PrepareVisitor(player, route.Race);
    player.SetLevel(91);
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    auto& giver = FindActor(player, route.Giver, route.GiverSpawn);
    Position const site{placement->posX, placement->posY, placement->posZ, placement->orientation};
    Move(player, site);
    if (!placement->PhaseID.empty())
        player.SetPhaseId({*placement->PhaseID.begin()}, false);
    home.LoadGrid(site.GetPositionX(), site.GetPositionY());
    auto* source = player.FindNearestGameObject(route.Chest, 7.f);
    Require(source && source->GetDBTableGUIDLow() == route.ChestSpawn, "The actual blueprint object did not publish");
    source->Update(5000);
    if (!baseline)
    {
        Require(QuestLootChest::IsUnavailable(*source, &player) && !source->ActivateToQuest(&player), "An unaccepted blueprint could be opened");
        player.SendLoot(source->GetGUID(), LOOT_SKINNING);
        Require(player.GetLootGUID() != source->GetGUID(), "An unaccepted blueprint opened a loot window");
    }
    if (route.Previous)
        player.SetRewardedQuest(route.Previous);
    Move(player, giver.GetPosition());
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The starter did not offer Build Your Barracks");
    Move(player, site);

    if (!baseline)
    {
        LootPlayer visitor(KeepSession(home, "Visiting architect"), home, playerId + 2000, site);
        PrepareVisitor(visitor, route.Race);
        visitor.SetPhaseId(player.GetPhases(), false);
        visitor.SetQuestStatus(route.Quest, QUEST_STATUS_INCOMPLETE);
        visitor.SetQuestSlot(0, route.Quest);
        visitor.SendLoot(source->GetGUID(), LOOT_SKINNING);
        Require(QuestLootChest::IsUnavailable(*source, &visitor) && visitor.GetLootGUID() != source->GetGUID(),
            "The visitor could open another player's garrison blueprint");
        visitor.GetSession()->SetPlayer(nullptr);
        Require(source->ActivateToQuest(&player), "The admitted player's blueprint did not activate");
    }
    TakeBlueprint(player, *source);
    Require(player.GetQuestObjectiveData(route.Quest, route.FindTree) == 1 && !player.GetQuestObjectiveData(route.Quest, route.LearnTree),
        "The blueprint pickup did not credit just the native Find objective");
    if (!baseline)
    {
        Require(QuestLootChest::IsUnavailable(*source, &player), "The same blueprint can still be looted while carried");
        player.DestroyItemCount(Blueprint, 1, true);
        Require(source->ActivateToQuest(&player), "The quest cannot recover a lost, unlearned blueprint");
        TakeBlueprint(player, *source);
    }
    UseBlueprint(player);
    Require(player.GetQuestObjectiveData(route.Quest, route.LearnTree) == 1 && estate.GetCountOfBluePrints() == 1 &&
        player.GetItemCount(Blueprint, false) == 1, "Using the non-consumable blueprint did not learn the actual building or the native objective");
    if (!baseline)
    {
        player.DestroyItemCount(Blueprint, 1, true);
        Require(QuestLootChest::IsUnavailable(*source, &player), "A learned blueprint is still offered");
    }
    std::cout << "PASS original Barracks blueprint pickup and item learning on map " << route.MapId << '\n';
}

void CheckBlueprints()
{
    LoadBlueprintRoutes();
    bool const baseline = std::getenv("BARRACKS_BLUEPRINT_BASELINE");
    for (auto const& route : BlueprintRoutes)
        CheckBlueprint(route, baseline);
}
}

#ifndef BARRACKS_BLUEPRINT_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBlueprints, false); }
#endif
