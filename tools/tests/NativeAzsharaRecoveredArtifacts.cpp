#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Stories = 14201;
constexpr uint32 Artifact = 48525;
constexpr uint32 Pile = 195455;

void LoadArtifacts()
{
    std::string const quests = "(14201,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid=250492");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND zoneId=16 AND id=195455");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195455");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=195455");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=4 AND SourceGroup=195455) OR (SourceTypeOrReferenceId=19 AND SourceEntry=14201)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 8);
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sQuestDataStore->LoadGameObjectForQuests();
}

void OpenPile(LootPlayer& player, GameObject& pile)
{
    VisitMulgore(player, pile);
    pile.Update(10000);
    auto const* lock = sLockStore.LookupEntry(pile.GetGOInfo()->GetLockId());
    Require(lock, "The original Ancient Debris Pile lock record must exist");
    for (uint8 index = 0; index < MAX_LOCK_CASE; ++index)
        if (lock->Type[index] == LOCK_KEY_SKILL && (lock->Index[index] == LOCKTYPE_OPEN || lock->Index[index] == LOCKTYPE_OPEN_KNEELING))
        {
            player.CastSpell(&pile, lock->Index[index] == LOCKTYPE_OPEN ? 3365 : 6478, false);
            Tick(player, 6000);
            return;
        }
    throw std::runtime_error("The original debris lock needs a different opening protocol");
}

void ClosePile(LootPlayer& player, GameObject const& pile)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = pile.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void CollectArtifact(LootPlayer& player, GameObject& pile)
{
    Require(pile.ActivateToQuest(&player), "An active quest with remaining objectives must mark the original debris");
    OpenPile(player, pile);
    Require(player.GetLootGUID() == pile.GetGUID(), "The original debris must open native quest loot");
    auto* loot = pile.IsPersonal() ? player.GetPersonalLoot(pile.GetGUID()) : &pile.loot;
    Require(loot, "Native debris loot was not generated");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto found = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& row) { return row.Loot.ItemID == Artifact; });
    Require(found != response.Items.end(), "The original debris must contain the artifact");
    auto const before = player.GetItemCount(Artifact);
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), found->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Artifact) == before + 1, "A real debris pile must yield exactly one artifact");
    ClosePile(player, pile);
}

void CheckArtifacts()
{
    LoadArtifacts();
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& malynea = *Spawn(map, 35087, 250492);
    LootPlayer player(KeepSession(map, "Mennar artifact collector"), map, 361421, malynea.GetPosition());
    LootPlayer visitor(KeepSession(map, "Mennar visitor"), map, 361422, malynea.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(18);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    auto rows = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=195455 AND map=1 AND areaId=1234 ORDER BY guid LIMIT 8");
    Require(rows && rows->GetRowCount() == 8, "Eight real Ancient Debris Pile placements are required");
    std::vector<GameObject*> piles;
    do
    {
        uint32 const spawn = rows->Fetch()[0].GetUInt32();
        auto const* location = sObjectMgr->GetGOData(spawn);
        Require(location && location->id == Pile, "The original debris placement must load");
        map.LoadGrid(location->posX, location->posY);
        auto* pile = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Pile, spawn));
        Require(pile && pile->IsInWorld(), "The original debris must be present in the map");
        piles.push_back(pile);
    } while (rows->NextRow());

    VisitMulgore(player, malynea);
    Accept(player, malynea, Stories);
    Require(player.GetQuestStatus(Stories) == QUEST_STATUS_INCOMPLETE, "Malynea must offer the native artifact quest");
    Require(!piles[0]->ActivateToQuest(&visitor), "A visitor without the quest must not see the quest activation marker");
    OpenPile(visitor, *piles[0]);
    Require(!visitor.GetItemCount(Artifact), "The inactive player must never receive an artifact");
    bool const visitorOpened = visitor.GetLootGUID() == piles[0]->GetGUID();
    ClosePile(visitor, *piles[0]);

    CollectArtifact(player, *piles[1]);
    CollectArtifact(player, *piles[2]);
    Abandon(player, Stories);
    if (std::getenv("LEGION_AZSHARA_ARTIFACTS_BASELINE"))
    {
        Require(player.GetItemCount(Artifact) == 2, "The old abandonment path must leave both artifacts behind");
        std::cout << "EXPECTED COUNTERFACTUAL Malynea artifacts remain on abandonment; visitor opened=" << visitorOpened << std::endl;
        return;
    }
    Require(!visitorOpened, "An inactive visitor must not empty a shared original debris pile");
    Require(!player.GetItemCount(Artifact), "Abandoning the quest must remove the two collected artifacts");
    VisitMulgore(player, malynea);
    Accept(player, malynea, Stories);
    for (auto* pile : std::span(piles).subspan(3, 5))
        CollectArtifact(player, *pile);
    Require(player.GetQuestStatus(Stories) == QUEST_STATUS_COMPLETE, "Five distinct artifact receipts must complete the original quest");
    VisitMulgore(player, malynea);
    Reward(player, malynea, Stories);
    Require(player.GetQuestRewardStatus(Stories) && !player.GetItemCount(Artifact), "Malynea must accept and consume all five artifacts");
    std::cout << "PASS Malynea artifact eligibility, abandonment, retry, and five-artifact reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckArtifacts, false); }
