#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 PickMeUp = 14131, Plant = 195686, Bean = 49162;
constexpr uint32 PlantSpawns[] = {35160, 35161, 35164, 35165, 35166, 35167, 35169, 35170, 35171, 35173};

void LoadKawphi()
{
    std::string const quests = "(14130,14131,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid=99620");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND id=195686");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195686");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=195686");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=14131) OR (SourceTypeOrReferenceId=4 AND SourceGroup=195686) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry=66301)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
}

GameObject& FindPlant(Map& map, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Plant, "The Kawphi Plant must use its original Azshara placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Plant, spawn));
    Require(object && object->GetGOInfo()->GetLockId() == 43, "The plant must keep the original gathering lock");
    return *object;
}

void GatherBean(LootPlayer& player, GameObject& plant)
{
    VisitMulgore(player, plant);
    if (!plant.IsWithinDistInMap(&player, INTERACTION_DISTANCE))
        Move(player, plant.GetPosition());
    plant.Update(10000);
    Require(plant.isSpawned() && plant.getLootState() == GO_READY && player.HasQuestForItem(Bean) && plant.ActivateToQuest(&player),
        "The active collector must see the real ready plant as a quest source");
    Require(player.CastSpell(&plant, 6478, false) == SPELL_CAST_OK, "The real plant must open through the original 6478 kneeling spell");
    for (uint32 step = 0; step < 20; ++step)
        Tick(player, 250);
    Require(player.GetLootGUID() == plant.GetGUID(), "Kawphi Plant must open the native loot window");
    auto* loot = plant.IsPersonal() ? player.GetPersonalLoot(plant.GetGUID()) : &plant.loot;
    Require(loot, "Native bean loot must be present");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto entry = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& row) { return row.Loot.ItemID == Bean; });
    Require(entry != response.Items.end(), "The plant must have a real quest bean");
    auto const before = player.GetItemCount(Bean);
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), entry->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Bean) == before + 1, "A real loot packet must store one Kawphi Bean");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = plant.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckKawphi()
{
    LoadKawphi();
    Map map(1, 393, 0, DIFFICULTY_NONE);
    auto& ergll = *Spawn(map, 35142, 99620);
    LootPlayer player(KeepSession(map, "Kawphi collector"), map, 361414, ergll.GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(20);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(14130);

    auto& first = FindPlant(map, PlantSpawns[0]);
    VisitMulgore(player, first);
    Require(!player.HasQuestForItem(Bean) && !first.ActivateToQuest(&player), "An inactive visitor cannot activate the Kawphi plant as a quest source");

    VisitMulgore(player, ergll);
    Accept(player, ergll, PickMeUp);
    Require(player.GetQuestStatus(PickMeUp) == QUEST_STATUS_INCOMPLETE, "Ergll must offer the original gathering quest");
    GatherBean(player, first);
    Abandon(player, PickMeUp);
    Require(!player.GetItemCount(Bean) && !first.ActivateToQuest(&player), "Abandonment must remove the collected beans and deactivate the quest marker");

    VisitMulgore(player, ergll);
    Accept(player, ergll, PickMeUp);
    first.Update(10000);
    first.Respawn();
    for (uint32 spawn : PlantSpawns)
        GatherBean(player, FindPlant(map, spawn));
    Require(player.GetQuestStatus(PickMeUp) == QUEST_STATUS_COMPLETE, "Ten authentic plants must supply the required ten beans");
    VisitMulgore(player, ergll);
    Reward(player, ergll, PickMeUp);
    Require(player.GetQuestRewardStatus(PickMeUp) && !player.GetItemCount(Bean), "Ergll must accept the beans from the second attempt");
    std::cout << "PASS A Little Pick-me-up original plants, eligibility, abandonment, retry and Ergll reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKawphi, false); }
