#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 ManualLabor = 14230;
constexpr uint32 Manual = 49012;
constexpr uint32 ManualChest = 195584;
constexpr uint32 ManualSpawn = 35138;

void LoadManualLabor(char const* migration)
{
    std::string const quests = "(14230,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid=99378");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=35138");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195584");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=195584");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration requires a shadow quest table");
        std::ifstream input(migration);
        Require(bool(input), "The staged Manual Labor migration is required");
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

bool OpenManual(LootPlayer& player, GameObject& source)
{
    VisitMulgore(player, source);
    source.Update(10000);
    Require(source.GetGOInfo()->GetLockId() == 43 && source.isSpawned(), "The spawned manual with its original lock is required");
    player.CastSpell(&source, 6478, false);
    Tick(player, 6000);
    return player.GetLootGUID() == source.GetGUID();
}

void ReleaseManual(LootPlayer& player, GameObject const& source)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void RespawnManual(GameObject& source)
{
    source.Update(10000);
    source.Respawn();
    source.Update(10000);
    Require(source.isSpawned() && source.getLootState() == GO_READY, "The original manual must return through the native respawn");
}

void TakeManual(LootPlayer& player, GameObject& source)
{
    Require(source.ActivateToQuest(&player) && OpenManual(player, source), "The active quest must open the original Stolen Manual");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "Native manual loot is missing");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& item) { return item.Loot.ItemID == Manual; });
    Require(slot != response.Items.end(), "The real chest must contain the Abjurer's Manual");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Manual) == 1 && player.GetQuestStatus(ManualLabor) == QUEST_STATUS_COMPLETE,
        "The original loot slot must grant one manual and complete the objective");
    ReleaseManual(player, source);
}

void CheckManualLabor()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_MANUAL_MIGRATION");
    LoadManualLabor(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& teresa = *Spawn(map, 35756, 99378);
    auto const* placement = sObjectMgr->GetGOData(ManualSpawn);
    Require(placement && placement->id == ManualChest && placement->areaId == 1219, "The original Lagash camp placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, ManualChest, ManualSpawn));
    Require(source && source->IsInWorld() && source->GetGOInfo()->chest.questID == ManualLabor, "The original chest must declare Manual Labor");
    LootPlayer player(KeepSession(map, "Lagash manual collector"), map, 361447, teresa.GetPosition());
    player.SetClass(CLASS_HUNTER);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(22);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    Require(!source->ActivateToQuest(&player), "An inactive player must not receive the quest activation marker");
    bool const openedWithoutQuest = OpenManual(player, *source);
    if (openedWithoutQuest)
    {
        ReleaseManual(player, *source);
        RespawnManual(*source);
    }
    Require(!player.GetItemCount(Manual), "The non-quest opener cannot receive the quest item");
    std::cout << "POINT Stolen Manual opened without a quest=" << openedWithoutQuest << std::endl;

    VisitMulgore(player, teresa);
    Accept(player, teresa, ManualLabor);
    Require(player.GetQuestStatus(ManualLabor) == QUEST_STATUS_INCOMPLETE, "Teresa must offer the original Manual Labor");
    TakeManual(player, *source);
    Abandon(player, ManualLabor);
    auto const remaining = player.GetItemCount(Manual);
    std::cout << "POINT Abjurer's Manual after abandoning=" << remaining << std::endl;
    if (!migration)
    {
        Require(remaining == 1 && openedWithoutQuest, "Starting data must reproduce the abandoned manual and the empty opening");
        std::cout << "EXPECTED COUNTERFACTUAL Original Manual Labor retains the manual and opens its chest without the quest\n";
        return;
    }
    Require(!remaining && !openedWithoutQuest, "The original chest must be protected and abandoning must remove the manual");
    RespawnManual(*source);
    Require(!OpenManual(player, *source), "The respawned source cannot open after abandonment");
    VisitMulgore(player, teresa);
    Accept(player, teresa, ManualLabor);
    Require(player.GetQuestStatus(ManualLabor) == QUEST_STATUS_INCOMPLETE, "The retry must require a newly collected manual");
    TakeManual(player, *source);
    RespawnManual(*source);
    Require(!OpenManual(player, *source), "The completed player cannot empty the respawned source");
    VisitMulgore(player, teresa);
    Reward(player, teresa, ManualLabor);
    Require(player.GetQuestRewardStatus(ManualLabor) && !player.GetItemCount(Manual), "Teresa's normal reward must take the genuine manual");
    Require(!OpenManual(player, *source), "A rewarded player cannot open the source again");
    std::cout << "PASS Manual Labor admission, genuine loot, abandonment, retry and Teresa reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckManualLabor, false); }
