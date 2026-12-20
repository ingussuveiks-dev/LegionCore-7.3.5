#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "Item.h"

namespace
{
constexpr uint32 HauntedMills = 25030, Skull = 3082;
constexpr Material DargolsSkull{1658, 134720, Skull, 1};

void CheckHauntedMills()
{
    std::string const quests = "(25030,40705,41105,42120,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(134814,134720)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=2570");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=142075");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=85) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=25030) OR (SourceTypeOrReferenceId=1 AND SourceGroup=1658)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=85");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=1658");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    // Keep the original corpse loot and make its existing roll deterministic.
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.1f);

    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* coleman = Spawn(map, 1500, 134814);
    LootPlayer player(KeepSession(map, "Tirisfal Haunted Mills"), map, 361414, coleman->GetPosition());
    PrepareVisitor(player, RACE_UNDEAD_PLAYER);
    player.SetLevel(6);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();

    VisitMulgore(player, *coleman);
    Accept(player, *coleman, HauntedMills);
    Reward(player, *coleman, HauntedMills);
    Require(!player.IsActiveQuest(HauntedMills) && !player.GetQuestRewardStatus(HauntedMills) && !player.GetItemCount(Skull),
        "Coleman must not offer or reward the item-started quest before the real drop");

    auto const* itemTemplate = sObjectMgr->GetItemTemplate(Skull);
    Require(itemTemplate && itemTemplate->GetStartQuestID() == HauntedMills, "The original skull must start Haunted Mills");
    LootMaterial(player, map, DargolsSkull, 1);
    auto* skull = player.GetItemByEntry(Skull);
    Require(skull && player.GetQuestStatus(HauntedMills) == QUEST_STATUS_COMPLETE,
        "Native corpse pickup must admit the quest and leave the one required skull");
    ObjectGuid const skullGuid = skull->GetGUID();
    Abandon(player, HauntedMills);
    skull = player.GetItemByEntry(Skull);
    Require(skull && skull->GetGUID() == skullGuid && player.GetItemCount(Skull) == 1,
        "Abandonment must retain the original skull as the valid way to restart");

    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = skullGuid;
    accept.QuestID = HauntedMills;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    skull = player.GetItemByEntry(Skull);
    Require(player.GetQuestStatus(HauntedMills) == QUEST_STATUS_COMPLETE && skull && skull->GetGUID() == skullGuid && player.GetItemCount(Skull) == 1,
        "Reaccepting from the same real skull must neither replace it nor create a duplicate");

    VisitMulgore(player, *coleman);
    Reward(player, *coleman, HauntedMills);
    Reward(player, *coleman, HauntedMills);
    Require(player.GetQuestRewardStatus(HauntedMills) && !player.GetItemCount(Skull),
        "The original Coleman's reward must consume the skull once");
    std::cout << "PASS Haunted Mills through actual Dargol corpse loot, same-item reacceptance and Coleman's reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHauntedMills, false); }
