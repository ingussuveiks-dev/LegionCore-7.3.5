#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
struct FieldQuest
{
    uint32 Quest;
    uint32 Object;
    uint32 Item;
    uint32 Count;
    uint32 Lock;
};

constexpr FieldQuest Pumpkins{24975, 375, 2846, 10, 43};
constexpr FieldQuest DoomWeed{24994, 176753, 13702, 10, 259};
constexpr FieldQuest GloomWeed{25038, 175566, 12737, 3, 259};
constexpr uint32 OpenFieldObject = 6478;

void LoadFieldRoutes()
{
    std::string const quests = "(24975,24994,24995,25038,40705,41105,42120,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(134519,135417,134512,135377)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=0 AND zoneId=85 AND id IN(375,175566,176753)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(375,175566,176753)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=85) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(24975,24994,25038)) OR (SourceTypeOrReferenceId=4 AND SourceGroup IN(375,13364,176753))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=85");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=1554");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(375,13364,176753)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 12);
    LoadMulgoreActors();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    Require(used.size() == 3, "The original pumpkin and weed loot templates must load");
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 1.1f);
}

void UseFieldObject(LootPlayer& player, Map& map, FieldQuest const& route, uint32 guid)
{
    auto const* placement = sObjectMgr->GetGOData(guid);
    Require(placement && placement->id == route.Object, "The original placed quest object must exist");
    map.LoadGrid(placement->posX, placement->posY);
    auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), route.Object, guid));
    Require(source && source->GetGOInfo()->GetLockId() == route.Lock, "The original openable quest object must load");
    if (!source->isSpawned())
        source->Respawn();
    source->Update(10000);
    Require(source->isSpawned() && source->getLootState() == GO_READY,
        ("The placed chest " + std::to_string(guid) + " must reach its native ready state").c_str());
    VisitMulgore(player, *source);
    Require(player.CastSpell(source, OpenFieldObject, false) == SPELL_CAST_OK, "The matching native open spell must operate the object");
    Advance(player, 6000);
    if (player.GetLootGUID() != source->GetGUID())
        return;

    auto* loot = source->IsPersonal() ? player.GetPersonalLoot(source->GetGUID()) : &source->loot;
    Require(loot, "The open window must have a real object loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& entry : response.Items)
        if (entry.Loot.ItemID == route.Item)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.emplace_back(loot->GetGUID(), entry.LootListID);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    player.GetSession()->DoLootRelease(source->GetGUID());
    // Let the shared source process its ordinary depletion before a later retry.
    source->Update(10000);
}

void CheckFieldQuest(LootPlayer& player, Map& map, Creature& giver, Creature& receiver, FieldQuest const& route, bool fixed)
{
    auto placements = WorldDatabase.Query(("SELECT guid FROM gameobject WHERE id=" + std::to_string(route.Object) + " ORDER BY guid").c_str());
    Require(placements && placements->GetRowCount() >= route.Count, "Enough original field sources must be present");
    std::vector<uint32> spawns;
    do
        spawns.push_back(placements->Fetch()[0].GetUInt32());
    while (placements->NextRow());

    VisitMulgore(player, giver);
    Accept(player, giver, route.Quest);
    Require(player.IsActiveQuest(route.Quest), "The rightful field quest giver must open the original route");
    UseFieldObject(player, map, route, spawns.front());
    Require(player.GetItemCount(route.Item) == 1, "The original field object must supply one real quest item");
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Item) == (fixed ? 0u : 1u), "The original field item must follow the expected abandonment policy");
    if (!fixed)
        player.DestroyItemCount(route.Item, 1, true);

    VisitMulgore(player, giver);
    Accept(player, giver, route.Quest);
    for (uint32 guid : spawns)
    {
        if (player.GetItemCount(route.Item) == route.Count)
            break;
        UseFieldObject(player, map, route, guid);
    }
    Require(player.GetItemCount(route.Item) == route.Count && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The original field objectives must complete with real chest loot");
    VisitMulgore(player, receiver);
    Reward(player, receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(route.Item), "The rightful receiver must take the original materials");
    std::cout << (fixed ? "PASS repaired field materials and reward " : "EXPECTED COUNTERFACTUAL retained field materials ") << route.Quest << std::endl;
}

void CheckTirisfalFields()
{
    LoadFieldRoutes();
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* johaan = Spawn(map, 1518, 134519);
    auto* jerrod = Spawn(map, 38977, 135417);
    auto* gordo = Spawn(map, 10666, 134512);
    auto* holland = Spawn(map, 10665, 135377);
    LootPlayer player(KeepSession(map, "Tirisfal field objects"), map, 361413, gordo->GetPosition());
    PrepareVisitor(player, RACE_UNDEAD_PLAYER);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    bool const fixed = std::getenv("LEGION_TIRISFAL_FIELDS_FIXED") != nullptr;
    CheckFieldQuest(player, map, *johaan, *johaan, Pumpkins, fixed);
    VisitMulgore(player, *jerrod);
    Accept(player, *jerrod, 24995);
    Require(!player.IsActiveQuest(24995), "Off the Scales must wait for the real Doom Weed reward");
    CheckFieldQuest(player, map, *jerrod, *jerrod, DoomWeed, fixed);
    VisitMulgore(player, *jerrod);
    Accept(player, *jerrod, 24995);
    Require(player.IsActiveQuest(24995), "Jerrod must offer Off the Scales after the real Doom Weed reward");
    CheckFieldQuest(player, map, *gordo, *holland, GloomWeed, fixed);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTirisfalFields, false); }
