#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 WasteOfThyme = 14263;
constexpr uint32 LegacyThyme = 14231;
constexpr uint32 Thyme = 49082;
constexpr uint32 ThymePlant = 195587;

void LoadThyme(char const* migration)
{
    std::string const quests = "(14231,14263,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid=99376");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND zoneId=16 AND id=195587");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195587");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=195587");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration requires a shadow quest table");
        std::ifstream input(migration);
        Require(bool(input), "The staged Waste of Thyme migration is required");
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
    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sQuestDataStore->LoadGameObjectForQuests();
}

GameObject& FindThymePlant(Map& map, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == ThymePlant && placement->zoneId == 16, "The original Nordressa thyme placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, ThymePlant, spawn));
    Require(source && source->IsInWorld(), "The placed thyme must be present");
    return *source;
}

bool OpenThyme(LootPlayer& player, GameObject& source)
{
    VisitMulgore(player, source);
    source.Update(10000);
    Require(source.GetGOInfo()->GetLockId() == 43 && source.isSpawned(), "The spawned thyme with its original lock is required");
    player.CastSpell(&source, 6478, false);
    Tick(player, 6000);
    return player.GetLootGUID() == source.GetGUID();
}

void ReleaseThyme(LootPlayer& player, GameObject const& source)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void GatherThyme(LootPlayer& player, GameObject& source)
{
    Require(source.ActivateToQuest(&player) && OpenThyme(player, source), "The eligible quest must open the original Living Ire Thyme");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "Native thyme loot is missing");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& item) { return item.Loot.ItemID == Thyme; });
    Require(slot != response.Items.end(), "The plant must contain its actual quest-only thyme");
    auto const count = player.GetItemCount(Thyme);
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Thyme) == count + 1, "A real plant must give one thyme bundle");
    ReleaseThyme(player, source);
}

void CheckWasteOfThyme()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_THYME_MIGRATION");
    LoadThyme(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& quarla = *Spawn(map, 35754, 99376);
    constexpr uint32 spawns[] = {35084,35085,35086,35087,35088,35090,35091,35093,35094,35095,35096,35097,
        35101,35102,35103,35104,35105,35106,35112,35117,35118,35119};
    std::vector<GameObject*> plants;
    for (auto spawn : spawns)
        plants.push_back(&FindThymePlant(map, spawn));
    LootPlayer player(KeepSession(map, "Nordressa thyme gatherer"), map, 361447, quarla.GetPosition());
    LootPlayer legacy(KeepSession(map, "Nordressa older quest log"), map, 361448, quarla.GetPosition());
    for (auto* actor : {&player, &legacy})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(22);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    Require(quarla.hasQuest(WasteOfThyme) && !quarla.hasQuest(LegacyThyme) && quarla.hasInvolvedQuest(LegacyThyme),
        "Quarla must only offer Waste of Thyme and retain the older reward relation");
    bool const openedWithoutQuest = OpenThyme(legacy, *plants[0]);
    if (openedWithoutQuest)
        ReleaseThyme(legacy, *plants[0]);
    Require(!legacy.GetItemCount(Thyme), "A visitor without either quest cannot obtain thyme");

    VisitMulgore(player, quarla);
    Accept(player, quarla, WasteOfThyme);
    Require(player.GetQuestStatus(WasteOfThyme) == QUEST_STATUS_INCOMPLETE, "Quarla must offer the original herb quest");
    GatherThyme(player, *plants[1]);
    GatherThyme(player, *plants[2]);
    Abandon(player, WasteOfThyme);
    auto const remaining = player.GetItemCount(Thyme);
    std::cout << "POINT Thyme opened without quest=" << openedWithoutQuest << " left after abandon=" << remaining << std::endl;
    if (!migration)
    {
        Require(remaining == 2 && openedWithoutQuest, "Starting data must reproduce the abandoned stack and the empty opening");
        std::cout << "EXPECTED COUNTERFACTUAL Original Waste of Thyme retains its herbs and opens plants without the quest\n";
        return;
    }
    Require(!remaining && !openedWithoutQuest, "The original herb must be protected and abandoning must remove the gathered thyme");
    Require(!OpenThyme(player, *plants[3]), "After abandonment a new plant must reject opening");
    VisitMulgore(player, quarla);
    Accept(player, quarla, WasteOfThyme);
    for (auto* plant : std::span(plants).subspan(3,8))
        GatherThyme(player, *plant);
    Require(player.GetQuestStatus(WasteOfThyme) == QUEST_STATUS_COMPLETE && !OpenThyme(player, *plants[11]),
        "Eight genuine bundles must complete the original quest and stop further opening");
    VisitMulgore(player, quarla);
    Reward(player, quarla, WasteOfThyme);
    Require(player.GetQuestRewardStatus(WasteOfThyme) && !player.GetItemCount(Thyme), "Quarla must consume the eight original herbs");

    VisitMulgore(legacy, quarla);
    Accept(legacy, quarla, WasteOfThyme);
    // Simulate an existing log entry without adding an offer for obsolete quest 14231.
    legacy.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(LegacyThyme), nullptr);
    GatherThyme(legacy, *plants[11]);
    Abandon(legacy, WasteOfThyme);
    Require(legacy.GetItemCount(Thyme) == 1 && legacy.GetQuestStatus(LegacyThyme) == QUEST_STATUS_INCOMPLETE,
        "Abandoning the offered quest must preserve thyme still used by the legacy log");
    for (auto* plant : std::span(plants).subspan(12,9))
        GatherThyme(legacy, *plant);
    Require(legacy.GetQuestStatus(LegacyThyme) == QUEST_STATUS_COMPLETE && !OpenThyme(legacy, *plants[21]),
        "The existing legacy log must collect ten genuine bundles and reject any more");
    VisitMulgore(legacy, quarla);
    Reward(legacy, quarla, LegacyThyme);
    Require(legacy.GetQuestRewardStatus(LegacyThyme) && !legacy.GetItemCount(Thyme), "Quarla must retain the existing legacy reward without issuing it");
    std::cout << "PASS Waste of Thyme admission, native plant loot, abandonment, retry, Quarla reward and legacy log\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWasteOfThyme, false); }
