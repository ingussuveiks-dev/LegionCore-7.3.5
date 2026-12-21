#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Waltz = 14123, Disguise = 67435, Villa = 4768, MapId = 648;

struct HeistObject
{
    uint32 Entry;
    uint32 Spawn;
    uint32 Item;
};

constexpr HeistObject Artifacts[] = {{195515, 63309, 48937}, {195516, 63310, 48939}, {195518, 63311, 48941}};

void LoadWaltz()
{
    std::string const quests = "(14116,14120,14123,14125)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 AND guid=189800");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND guid IN(63309,63310,63311)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195515,195516,195518)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(195515,195516,195518)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4737) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=14123) OR (SourceTypeOrReferenceId=13 AND SourceEntry=66301)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(59087,67435,91551) AND area IN(4737,4768)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 4);
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sSpellMgr->LoadSpellAreas();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

GameObject& FindArtifact(Map& map, HeistObject const& artifact)
{
    auto const* placement = sObjectMgr->GetGOData(artifact.Spawn);
    Require(placement && placement->id == artifact.Entry, "The villa object must retain its original placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, artifact.Entry, artifact.Spawn));
    Require(object && object->GetGOInfo()->GetLockId() == 93, "The villa object must be reachable through the native quest lock");
    return *object;
}

void TakeArtifact(LootPlayer& player, GameObject& object, uint32 item)
{
    VisitMulgore(player, object);
    Tick(player, 200);
    Require(player.GetAreaId() == Villa && player.HasAura(Disguise), "An accepted Waltz must apply the original villa disguise");
    object.Update(10000);
    Require(object.InSamePhase(&player) && object.getLootState() == GO_READY, "The authentic art must be available to the disguised player");
    Require(player.CastSpell(&object, 6477, false) == SPELL_CAST_OK, "The original art lock must open through the native tinkering spell");
    for (uint32 step = 0; step < 10; ++step)
        Tick(player, 500);
    Require(player.GetLootGUID() == object.GetGUID(), "The villa object must open native loot for the player");
    auto* loot = object.IsPersonal() ? player.GetPersonalLoot(object.GetGUID()) : &object.loot;
    Require(loot, "Native villa loot must exist");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto entry = std::find_if(response.Items.begin(), response.Items.end(),
        [item](auto const& row) { return row.Loot.ItemID == item; });
    Require(entry != response.Items.end(), "The eligible player must see the real quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), entry->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(item) == 1, "The normal loot packet must store one original art object");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = object.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckWaltz()
{
    LoadWaltz();
    Map map(MapId, 395, 0, DIFFICULTY_NONE);
    auto& slinky = *Spawn(map, 34693, 189800);
    LootPlayer player(KeepSession(map, "Villa collector"), map, 361412, slinky.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(5);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    for (uint32 completed : {14116, 14120})
        player.SetRewardedQuest(completed);
    VisitMulgore(player, slinky);
    Require(player.InSamePhase(&slinky) && player.HasAura(59087) && slinky.hasQuest(Waltz), "Slinky must offer the native Waltz after A Bazillion Macaroons");
    Accept(player, slinky, Waltz);
    Require(player.GetQuestStatus(Waltz) == QUEST_STATUS_INCOMPLETE && !player.HasAura(Disguise), "The office offer must start Waltz without applying the villa disguise early");
    for (auto const& artifact : Artifacts)
        TakeArtifact(player, FindArtifact(map, artifact), artifact.Item);

    Require(player.GetQuestStatus(Waltz) == QUEST_STATUS_COMPLETE, "The three native objects must complete the original quest");
    Abandon(player, Waltz);
    for (auto const& artifact : Artifacts)
        Require(!player.GetItemCount(artifact.Item), "Abandoning Waltz must remove the corresponding villa loot");
    Tick(player, 200);
    Require(!player.HasAura(Disguise), "Abandoning inside the villa must remove the disguise");

    VisitMulgore(player, slinky);
    Accept(player, slinky, Waltz);
    Require(player.GetQuestStatus(Waltz) == QUEST_STATUS_INCOMPLETE, "A new acceptance must require all three artifacts again");
    for (auto const& artifact : Artifacts)
    {
        auto& object = FindArtifact(map, artifact);
        object.Update(10000);
        object.Respawn();
        TakeArtifact(player, object, artifact.Item);
    }
    VisitMulgore(player, slinky);
    Require(!player.HasAura(Disguise), "Leaving the villa for turn-in must remove the disguise");
    Reward(player, slinky, Waltz);
    Require(player.GetQuestRewardStatus(Waltz), "Slinky must accept the artifacts collected during the new quest attempt");
    for (auto const& artifact : Artifacts)
        Require(!player.GetItemCount(artifact.Item), "Reward must consume each original art object exactly once");
    std::cout << "PASS Waltz Right In original disguise, three native objects, abandonment, retry and Slinky reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWaltz, false); }
