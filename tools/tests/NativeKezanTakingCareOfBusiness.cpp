#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 TakingCare = 14138, Incentive = 60203, GoodHelp = 14069;
constexpr uint32 Sassy = 34668, Dampwick = 34872, Kezan = 648;

void LoadTakingCare()
{
    std::string const quests = "(14069,14138,25473)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND guid IN(189797,190817)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND guid=63249");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195488,195493)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4737) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(14138,14069)) OR (SourceTypeOrReferenceId=13 AND SourceEntry=66301)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id=14138");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_end_scripts SELECT * FROM legion_world.quest_end_scripts WHERE id=14138");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 3);
    LoadMulgoreActors();
    sScriptDataStore->LoadQuestStartScripts();
    sScriptDataStore->LoadQuestEndScripts();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Kezan, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Kezan, {}}});
}

void CheckTakingCare()
{
    LoadTakingCare();
    Map map(Kezan, 390, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, Sassy, 189797);
    auto& dampwick = *Spawn(map, Dampwick, 190817);
    LootPlayer player(KeepSession(map, "Kezan new delivery"), map, 361416, sassy.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(1);
    player.GetSession()->SetServerControlledPlayer();

    VisitMulgore(player, dampwick);
    Accept(player, dampwick, GoodHelp);
    Require(!player.IsActiveQuest(GoodHelp), "Dampwick must wait for his actual Incentive delivery");

    VisitMulgore(player, sassy);
    Accept(player, sassy, TakingCare);
    Require(player.GetQuestStatus(TakingCare) == QUEST_STATUS_COMPLETE && player.GetItemCount(Incentive) == 1,
        "Sassy must provide the original Incentive and complete the delivery objective");

    Abandon(player, TakingCare);
    Require(!player.GetItemCount(Incentive, true), "Abandoning the delivery must remove the Incentive");
    Accept(player, sassy, TakingCare);
    Require(player.GetQuestStatus(TakingCare) == QUEST_STATUS_COMPLETE && player.GetItemCount(Incentive) == 1,
        "Accepting the delivery again must provide exactly one Incentive");

    VisitMulgore(player, dampwick);
    Reward(player, dampwick, TakingCare);
    Require(player.GetQuestRewardStatus(TakingCare) && !player.GetItemCount(Incentive, true),
        "The original Dampwick must reward the delivery and consume the Incentive");
    Accept(player, dampwick, GoodHelp);
    Require(player.IsActiveQuest(GoodHelp), "Rewarding the delivery must unlock Good Help is Hard to Find");
    std::cout << "PASS Taking Care of Business native offer, item cleanup, retry, Dampwick reward and follow-up" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTakingCare, false); }
