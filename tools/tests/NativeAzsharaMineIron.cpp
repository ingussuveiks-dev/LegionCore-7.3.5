#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Quota = 14197;
constexpr uint32 Iron = 48128;
constexpr uint32 Stockpile = 195447;
constexpr uint32 Ingot = 195448;

void LoadIron(char const* migration)
{
    std::string const quests = "(14197,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid=250491");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND zoneId=16 AND id IN(195447,195448)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195447,195448)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(27445,27446)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration requires a shadow quest table");
        std::ifstream input(migration);
        Require(bool(input), "The staged iron migration is required");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 8);
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sQuestDataStore->LoadGameObjectForQuests();
}

GameObject& MineSource(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->areaId == 4744, "The original mine ore placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(source && source->IsInWorld(), "The mine ore must be present");
    return *source;
}

bool OpenOre(LootPlayer& player, GameObject& source)
{
    VisitMulgore(player, source);
    source.Update(10000);
    auto const* lock = sLockStore.LookupEntry(source.GetGOInfo()->GetLockId());
    Require(lock && source.GetGOInfo()->GetLockId() == 43, "The original iron lock must exist");
    for (uint8 index = 0; index < MAX_LOCK_CASE; ++index)
        if (lock->Type[index] == LOCK_KEY_SKILL)
        {
            uint32 const opening = lock->Index[index] == LOCKTYPE_OPEN ? 3365 :
                lock->Index[index] == LOCKTYPE_OPEN_KNEELING ? 6478 : lock->Index[index] == LOCKTYPE_CLOSE ? 6477 : 0;
            Require(opening, "The original iron lock requires a known opening action");
            player.CastSpell(&source, opening, false);
            Tick(player, 6000);
            return player.GetLootGUID() == source.GetGUID();
        }
    throw std::runtime_error("The original iron lock has no native opening action");
}

void ReleaseOre(LootPlayer& player, GameObject const& source)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void RespawnOre(GameObject& source)
{
    source.Update(10000);
    source.Respawn();
    source.Update(10000);
    Require(source.isSpawned() && source.getLootState() == GO_READY, "The original ore must respawn after its ordinary shared cooldown");
}

void TakeOre(LootPlayer& player, GameObject& source)
{
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "Native iron loot is missing");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& item) { return item.Loot.ItemID == Iron; });
    Require(slot != response.Items.end(), "The eligible ore source must contain its real quest item");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
}

void GatherOre(LootPlayer& player, GameObject& source)
{
    uint32 const prior = player.GetItemCount(Iron);
    Require(source.ActivateToQuest(&player) && OpenOre(player, source), "The active quest must admit interaction with the original iron source");
    TakeOre(player, source);
    auto const gathered = player.GetItemCount(Iron) - prior;
    Require(gathered >= 1 && gathered <= (source.GetEntry() == Stockpile ? 5 : 1), "The original loot amount must match the source");
    ReleaseOre(player, source);
}

void CheckIron()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_IRON_MIGRATION");
    LoadIron(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& fisk = *Spawn(map, 35085, 250491);
    auto& stockpile = MineSource(map, Stockpile, 34653);
    auto& ingot = MineSource(map, Ingot, 34649);
    LootPlayer player(KeepSession(map, "Mountainfoot iron collector"), map, 361447, fisk.GetPosition());
    LootPlayer visitor(KeepSession(map, "Mountainfoot mine visitor"), map, 361448, fisk.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(22);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }

    uint8 openedWithoutQuest = 0;
    for (auto* source : {&stockpile, &ingot})
    {
        Require(!source->ActivateToQuest(&visitor), "The inactive visitor must not see the quest activation marker");
        if (OpenOre(visitor, *source))
        {
            ++openedWithoutQuest;
            ReleaseOre(visitor, *source);
            RespawnOre(*source);
        }
        Require(!visitor.GetItemCount(Iron), "A visitor without the quest cannot obtain iron");
    }
    std::cout << "POINT Iron sources opened by inactive visitor=" << unsigned(openedWithoutQuest) << std::endl;

    VisitMulgore(player, fisk);
    Accept(player, fisk, Quota);
    Require(player.GetQuestStatus(Quota) == QUEST_STATUS_INCOMPLETE, "Fisk must offer A Quota to Meet");
    FillCoinBags(player);
    Require(OpenOre(player, ingot), "A player with the quest must be able to open the ingot with a full backpack");
    TakeOre(player, ingot);
    Require(!player.GetItemCount(Iron), "A full backpack must not silently award or remove the displayed iron");
    player.DestroyItemCount(25, 1, true);
    TakeOre(player, ingot);
    Require(player.GetItemCount(Iron) == 1, "The same loot slot must be collectable after a bag slot is freed");
    ReleaseOre(player, ingot);
    player.DestroyItemCount(25, 200, true);
    GatherOre(player, stockpile);
    auto const partial = player.GetItemCount(Iron);
    Abandon(player, Quota);
    auto const remaining = player.GetItemCount(Iron);
    std::cout << "POINT Mountainfoot Iron after abandoning=" << remaining << std::endl;
    if (!migration)
    {
        Require(remaining == partial && openedWithoutQuest == 2, "Starting data must reproduce the abandoned stack and both empty open windows");
        std::cout << "EXPECTED COUNTERFACTUAL Original A Quota to Meet retains gathered iron after abandonment\n";
        return;
    }
    Require(!remaining && !openedWithoutQuest, "Abandoning must remove iron and the inactive visitor must leave both sources usable");
    RespawnOre(ingot);
    RespawnOre(stockpile);
    Require(!OpenOre(player, ingot) && !OpenOre(player, stockpile), "An abandoned quest must not open either source");
    VisitMulgore(player, fisk);
    Accept(player, fisk, Quota);
    Require(player.GetQuestStatus(Quota) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(Iron), "Fisk must reissue a fresh attempt");

    RespawnOre(ingot);
    VisitMulgore(visitor, fisk);
    Accept(visitor, fisk, Quota);
    GatherOre(player, ingot);
    ingot.Update(10000);
    VisitMulgore(visitor, ingot);
    Require(ingot.IsInvisibleDueToDespawn() && !visitor.canSeeOrDetect(&ingot),
        "A second eligible player must see the shared depletion until the source respawns");
    RespawnOre(ingot);
    GatherOre(visitor, ingot);
    Require(player.GetItemCount(Iron) == 1 && visitor.GetItemCount(Iron) == 1, "The respawned source must credit only the successful collector");
    Abandon(visitor, Quota);

    for (uint32 count = 0; count < 20 && player.GetQuestStatus(Quota) == QUEST_STATUS_INCOMPLETE; ++count)
    {
        RespawnOre(stockpile);
        GatherOre(player, stockpile);
    }
    Require(player.GetQuestStatus(Quota) == QUEST_STATUS_COMPLETE && player.GetItemCount(Iron) >= 20 && player.GetItemCount(Iron) <= 24,
        "Original source amounts must fulfill the twenty-item objective and allow the last stack");
    RespawnOre(ingot);
    RespawnOre(stockpile);
    Require(!OpenOre(player, ingot) && !OpenOre(player, stockpile), "Neither source may be depleted by its completed player");
    VisitMulgore(player, fisk);
    Reward(player, fisk, Quota);
    Require(player.GetQuestRewardStatus(Quota) && !player.GetItemCount(Iron), "Fisk must reward the native objective and consume the entire stack");
    Require(!OpenOre(player, ingot) && !OpenOre(player, stockpile), "A rewarded player cannot take new iron");
    std::cout << "PASS Iron sources, inactive and completed admission, full bag retry, shared depletion, abandonment and Fisk reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckIron, false); }
