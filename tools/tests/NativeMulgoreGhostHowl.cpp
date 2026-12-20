#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 CloakQuest = 770, Cloak = 4854, GhostHowl = 3056, Skorn = 3052;
constexpr Material GhostCloak = {GhostHowl, 258056, Cloak, 1};

void CheckGhostHowl()
{
    std::string const quests = "(770,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(258055,258056)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId=19 AND SourceEntry=770) OR (SourceTypeOrReferenceId=1 AND SourceGroup=3056)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3056");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 6);
    LoadMulgoreActors();
    // Keep the real loot data while removing its random roll from this route check.
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.1f);

    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* ghost = Spawn(map, GhostHowl, GhostCloak.Spawn);
    auto* skorn = Spawn(map, Skorn, 258055);
    Require(ghost->GetCreatureTemplate()->Classification == CREATURE_CLASSIFICATION_NORMAL,
        "Local Legion creature metadata must agree with the ordinary Ghost Howl classification");
    LootPlayer player(KeepSession(map, "Mulgore Ghost Howl"), map, 361412, ghost->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();

    VisitMulgore(player, *skorn);
    Accept(player, *skorn, CloakQuest);
    Require(!player.IsActiveQuest(CloakQuest), "Skorn is the original receiver of an item-started quest");
    VisitMulgore(player, *ghost);
    auto const* templateItem = sObjectMgr->GetItemTemplate(Cloak);
    Require(templateItem && templateItem->GetStartQuestID() == CloakQuest, "The original cloak starter template must load");
    double const health = double(ghost->GetHealth(&player));
    uint32 const damage = uint32(std::ceil(health * std::max(1.0f, ghost->GetHealthMultiplierForTarget(&player)))) + 1;
    player.DealDamage(ghost, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    auto* ghostLoot = player.GetPersonalLoot(ghost->GetGUID());
    Require(!ghost->IsAlive() && ghostLoot, "Ghost Howl must have actual personal loot after defeat");
    Advance(player, 200);
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = ghost->GetGUID();
    player.GetSession()->HandleLootUnit(open);
    WorldPackets::Loot::LootResponse response;
    ghostLoot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto drop = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& entry) { return entry.Loot.ItemID == Cloak; });
    Require(drop != response.Items.end(), "Ghost Howl must show the original cloak to its eligible looter");
    Require(ghostLoot->isOpen && player.GetLootGUID() == ghost->GetGUID(), "The corpse must be open for its original looter");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(ghostLoot->GetGUID(), drop->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(ghost->GetGUID());
    Require(player.GetQuestStatus(CloakQuest) == QUEST_STATUS_COMPLETE && !player.GetItemCount(Cloak),
        "The original pickup must start the quest and consume its starter through the existing item path");
    VisitMulgore(player, *skorn);
    Reward(player, *skorn, CloakQuest);
    Require(player.GetQuestRewardStatus(CloakQuest), "Skorn must accept the original cloak route");
    std::cout << "PASS Demon Scarred Cloak from actual Ghost Howl loot through item admission and Skorn's reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGhostHowl, false); }
