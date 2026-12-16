#define main CloudSerpentEggReferenceMain
#define Hatching FixtureHatching
#define Growing FixtureGrowing
#define GrowthScene FixtureGrowthScene
#define GrowthInstructor FixtureGrowthInstructor
#define AdultPooped FixtureAdultPooped
#include "NativeCloudSerpentEgg.cpp"
#undef AdultPooped
#undef GrowthInstructor
#undef GrowthScene
#undef Growing
#undef Hatching
#undef main
#include "../../src/server/scripts/Pandaria/zone_the_jade_forest.cpp"

namespace
{
void GatherScales(LootPlayer& player, Map& map)
{
    uint32 const pile = 214844, scale = 88895;
    auto placements = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=214844 ORDER BY guid");
    Require(bool(placements), "The original Serpent's Scale piles are missing");
    do
    {
        uint64 const guid = placements->Fetch()[0].GetUInt64();
        auto const* data = sObjectMgr->GetGOData(guid);
        Require(data && data->id == pile && data->mapid == map.GetId(), "The original scale placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), pile, guid));
        Require(source, "The original scale pile did not publish");
        Move(player, source->GetPosition());
        for (uint32 elapsed = 0; source->getLootState() == GO_NOT_READY && elapsed < 20000; elapsed += 500)
            source->Update(500);
        Require(source->ActivateToQuest(&player), "The original scale pile was not available during the quest");
        Require(player.CastSpell(source, 3365, false) == SPELL_CAST_OK, "The original pile opening cast failed");
        Tick(player, 6000);
        Require(player.GetLootGUID() == source->GetGUID(), "Opening the scale pile did not create an actual loot session");
        WorldPackets::Loot::LootResponse response;
        source->loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == scale, "The original pile gave the wrong loot");
        auto const before = player.GetItemCount(scale);
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(source->loot.GetGUID(), response.Items.front().LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.GetItemCount(scale) == before + response.Items.front().Quantity, "A scale loot packet failed or paid twice");
        player.GetSession()->DoLootRelease(source->GetGUID());
    } while (player.GetItemCount(scale) < 25 && placements->NextRow());
}

void CheckGatheringQuest(LootPlayer& player, Map& map, Creature& giver, Creature& receiver,
    uint32 quest, uint32 item, uint32 entry, uint32 amount)
{
    Move(player, giver.GetPosition());
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original gathering daily was not offered");
    if (entry)
        CollectFieldLoot(player, map, item, entry, amount);
    else
        GatherScales(player, map);
    Require(player.GetItemCount(item) >= amount && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "Original world loot did not complete the gathering objective");
    auto const before = player.GetItemCount(item);
    Move(player, receiver.GetPosition());
    Reward(player, receiver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_REWARDED && player.GetItemCount(item) == before - amount &&
        !player.SatisfyQuestDay(sQuestDataStore->GetQuestTemplate(quest), false), "The original reward did not consume the quest items and lock the daily");
    std::cout << "PASS Arboretum gathering and reward " << quest << " race " << uint32(player.getRace()) << '\n';
}

void LoadGathering()
{
    std::string quests =
#include "NativeCloudSerpentEgg.inc"
        ;
    quests.replace(quests.find(" WHERE ID BETWEEN"), std::string::npos, " WHERE ID BETWEEN 30135 AND 30143 OR ID IN(30150,30154,31708,31710)");
    LoadBarrensQuests(quests.c_str(), 13);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(226380,226427,261578) OR guid BETWEEN 400820 AND 400824");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30150,30154,31708,31710)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(30150,30154,31708,31710)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE (Entry=58363 AND Item=79030) OR (Entry=63537 AND Item=85282) OR (Entry=65658 AND Item=88907)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=214844 AND Item=88895");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=214844 AND map=870 ORDER BY guid LIMIT 30");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTriggered();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 3 &&
        (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original gathering sources did not load");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400825);
    auto largest = WorldDatabase.Query("SELECT MAX(guid) FROM gameobject");
    Require(bool(largest), "The original scale placement GUIDs are missing");
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, largest->Fetch()[0].GetUInt64() + 1);
    HashMapHolder<Pet>::SetSize(10000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    RegisterCreatureAI(npc_arboretum_pen_serpent);
    sScriptMgr->SwapScriptContext(true);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{870, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{870, {}}});
    for (uint8 color = 0; color < Journey.size(); ++color)
    {
        Map map(870, 403, 0, DIFFICULTY_NONE);
        auto* serpent = FindPenSerpent(map, PenAdult[color]);
        auto* anli = FindActor(map, 58564, 226427);
        auto* instructor = FindActor(map, 58511, 226380);
        LootPlayer player(KeepSession(map, "Arboretum gathering"), map, 3170800 + color, serpent->GetPosition());
        PrepareVisitor(player, color == 1 ? RACE_ORC : RACE_HUMAN);
        player.SetLevel(90);
        player.SetRewardedQuest(Hatching);
        player.SetRewardedQuest(Journey[color]);
        player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(1271), 21000);
        auto* hatchling = FindPenSerpent(map, PenHatchling[color]);
        CheckGatheringQuest(player, map, *hatchling, *hatchling, 30150, 79030, 58363, 30);
        CheckGatheringQuest(player, map, *hatchling, *anli, 30154, 85282, 63537, 5);
        player.SetRewardedQuest(Growing);
        CheckGatheringQuest(player, map, *instructor, *serpent, 31708, 88895, 0, 25);
        CheckGatheringQuest(player, map, *serpent, *serpent, 31710, 88907, 65658, 100);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, LoadGathering, false); }
