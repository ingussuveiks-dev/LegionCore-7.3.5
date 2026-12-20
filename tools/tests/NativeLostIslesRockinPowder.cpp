#define LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY
#include "NativeLostIslesToolCrates.cpp"
#undef LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 RockinPowder = 24946, Powder = 52024, PowderPile = 202351, VolcanoPhase = 72676;
constexpr uint32 Piles[] = {101437, 101440, 101442, 101445, 101447, 101449};

void LoadRockinPowder()
{
    std::string const quests = "(14245,24929,24940,24942,24945,24946,24952,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(241833,241835)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND id=202351");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=202351");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=202351");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=24946)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=72676");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The powder probe requires an isolated phase table");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=72676 AND quest_start=24929 AND quest_end=24958 AND quest_end_status=66");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 9);
    for (uint32 id : {24942u, 24945u, RockinPowder})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        Require(quest && quest->ExclusiveGroup == -24942, "The original three quests must share their required reward group");
        sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
    sSpellMgr->LoadSpellAreas();
}

void CheckRockinPowder()
{
    LoadRockinPowder();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& greely = *Spawn(map, 38124, 241833);
    LootPlayer player(KeepSession(map, "Lost Isles Rockin' Powder"), map, 361410, greely.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(24929);
    VisitMulgore(player, greely);
    Require(player.HasAura(VolcanoPhase) && greely.InSamePhase(&player), "The native Volcanoth phase must expose Assistant Greely");
    Accept(player, greely, RockinPowder);
    Require(!player.IsActiveQuest(RockinPowder), "Greely must require the original Oostan prerequisite");
    player.SetRewardedQuest(24940);
    Accept(player, greely, RockinPowder);
    Require(player.IsActiveQuest(RockinPowder), "Greely must offer Rockin' Powder after the prerequisite");
    LootQuestChestItem(player, FindLostIslesObject(map, PowderPile, Piles[0]), Powder);
    Abandon(player, RockinPowder);
    auto const* baseline = std::getenv("LEGION_LOST_ISLES_POWDER_BASELINE");
    if (baseline && std::string_view(baseline) == "1")
    {
        Require(player.GetItemCount(Powder) == 1, "The old abandonment must leave one looted scoop in the bag");
        std::cout << "EXPECTED COUNTERFACTUAL Quest 24946 retains the powder from the original quest pile" << std::endl;
        return;
    }
    Require(!player.GetItemCount(Powder), "Abandoning Rockin' Powder must remove the looted scoop");
    Require(!FindLostIslesObject(map, PowderPile, Piles[1]).ActivateToQuest(&player), "An inactive quest must not enable an unused quest pile");
    VisitMulgore(player, greely);
    Accept(player, greely, RockinPowder);
    for (auto spawn : std::span(Piles).subspan(1))
        LootQuestChestItem(player, FindLostIslesObject(map, PowderPile, spawn), Powder);
    Require(player.GetQuestStatus(RockinPowder) == QUEST_STATUS_COMPLETE, "Five scoops from the original piles must complete the quest");
    VisitMulgore(player, greely);
    Reward(player, greely, RockinPowder);
    Require(player.GetQuestRewardStatus(RockinPowder) && !player.GetItemCount(Powder), "Greely must take the five scoops and reward the quest");
    auto& coach = *Spawn(map, 38738, 241835);
    VisitMulgore(player, coach);
    Accept(player, coach, 24952);
    Require(!player.IsActiveQuest(24952), "Powder alone must not open the next quest");
    player.SetRewardedQuest(24942);
    player.SetRewardedQuest(24945);
    Accept(player, coach, 24952);
    Require(player.IsActiveQuest(24952), "Coach Crosscheck must offer the next quest once all three required quests are rewarded");
    std::cout << "PASS Quest 24946 original phase, six original piles, abandonment, reacceptance and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRockinPowder, false); }
