#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "DisableMgr.h"

namespace
{
constexpr uint32 MortarThePoint = 14258;
constexpr uint32 MoreMortars = 14259;
constexpr uint32 Shell = 49062;
constexpr uint32 Signal = 49042;
constexpr uint32 ShellSource = 195623;

void LoadMortar(char const* migration)
{
    std::string const quests = "(14258,14259,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid=98697");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND zoneId=16 AND id=195623");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195623");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=195623");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry IN(14258,14259)");
    WorldDatabase.DirectExecute("ALTER TABLE disables ADD PRIMARY KEY (sourceType,entry)");
    if (migration)
    {
        for (auto const* name : {"quest_template", "disables"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration requires isolated quest and disable tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged Mortar the Point migration is required");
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
    DisableMgr::LoadDisables();
    LoadMulgoreQuestTemplates(quests, 9);
    DisableMgr::CheckQuestDisables();
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sQuestDataStore->LoadGameObjectForQuests();
}

GameObject& FindShell(Map& map, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == ShellSource && placement->areaId == 4829, "The original Secret Lab shell placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, ShellSource, spawn));
    Require(source && source->IsInWorld(), "The placed shell must be present");
    return *source;
}

bool OpenShell(LootPlayer& player, GameObject& source)
{
    VisitMulgore(player, source);
    source.Update(10000);
    Require(source.GetGOInfo()->GetLockId() == 43 && source.isSpawned(), "The spawned shell with its original lock is required");
    player.CastSpell(&source, 6478, false);
    Tick(player, 6000);
    return player.GetLootGUID() == source.GetGUID();
}

void ReleaseShell(LootPlayer& player, GameObject const& source)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void GatherShell(LootPlayer& player, GameObject& source)
{
    Require(source.ActivateToQuest(&player) && OpenShell(player, source), "The active quest must open a placed Goblin Mortar Shell");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "Native shell loot is missing");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& item) { return item.Loot.ItemID == Shell; });
    Require(slot != response.Items.end(), "The shell source must contain its actual quest-only item");
    auto const prior = player.GetItemCount(Shell);
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Shell) == prior + 1, "A real shell source must give exactly one shell");
    ReleaseShell(player, source);
}

void CheckMortar()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_MORTAR_MIGRATION");
    LoadMortar(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& smooks = *Spawn(map, 35817, 98697);
    std::vector<GameObject*> shells;
    for (uint32 spawn : {34709,34714,34715,34720,34721,34722,34727,34728,34731})
        shells.push_back(&FindShell(map, spawn));
    LootPlayer player(KeepSession(map, "Secret Lab shell collector"), map, 361447, smooks.GetPosition());
    player.SetClass(CLASS_HUNTER);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(22);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();

    Require(smooks.hasQuest(MortarThePoint) && !smooks.hasQuest(MoreMortars) && smooks.hasInvolvedQuest(MoreMortars),
        "Captain Smooks must offer the active route and retain the historical turn-in relation");
    auto const* obsolete = sQuestDataStore->GetQuestTemplate(MoreMortars);
    Require(obsolete && obsolete->HasFlag(QUEST_FLAGS_UNAVAILABLE), "The legacy template must still declare itself unavailable");
    auto const obsoleteDisabled = DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, MoreMortars, &player);
    Require(obsoleteDisabled == bool(migration), "Only the restored disable must explicitly disable More Mortars, More!");
    if (migration)
        Require(!player.CanTakeQuest(obsolete, false), "The retired mortar follow-up must fail native admission");

    bool const openedWithoutQuest = OpenShell(player, *shells[0]);
    if (openedWithoutQuest)
        ReleaseShell(player, *shells[0]);
    Require(!player.GetItemCount(Shell), "The quest-only shell cannot be looted before acceptance");
    VisitMulgore(player, smooks);
    Accept(player, smooks, MortarThePoint);
    Require(player.GetQuestStatus(MortarThePoint) == QUEST_STATUS_INCOMPLETE, "Captain Smooks must offer Mortar the Point");
    GatherShell(player, *shells[1]);
    GatherShell(player, *shells[2]);
    Abandon(player, MortarThePoint);
    auto const remaining = player.GetItemCount(Shell);
    std::cout << "POINT Shell opened without quest=" << openedWithoutQuest << " left after abandon=" << remaining << std::endl;
    if (!migration)
    {
        Require(remaining == 2 && openedWithoutQuest, "Starting data must reproduce the abandoned shells and empty opening");
        std::cout << "EXPECTED COUNTERFACTUAL Original Mortar the Point retains shells and opens shell sources without the quest\n";
        return;
    }
    Require(!remaining && !openedWithoutQuest && !OpenShell(player, *shells[3]), "Shell access and items must expire when their attempt is abandoned");
    VisitMulgore(player, smooks);
    Accept(player, smooks, MortarThePoint);
    Require(player.GetQuestStatus(MortarThePoint) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(Shell), "The retry needs a new set of shells");
    for (auto* source : std::span(shells).subspan(3,5))
        GatherShell(player, *source);
    Require(player.GetQuestStatus(MortarThePoint) == QUEST_STATUS_COMPLETE && !OpenShell(player, *shells[8]), "Five genuine shells must complete the original quest and stop looting");
    VisitMulgore(player, smooks);
    Reward(player, smooks, MortarThePoint);
    Require(player.GetQuestRewardStatus(MortarThePoint) && !player.GetItemCount(Shell) && player.GetItemCount(Signal) == 5,
        "Captain Smooks must consume the shells and grant the five original artillery signals");
    Require(!player.CanTakeQuest(obsolete, false) && !OpenShell(player, *shells[8]), "The reward must not revive the retired follow-up or reopen shell loot");
    std::cout << "PASS Mortar the Point admission, five real shells, abandonment, retry, artillery signals and deprecated follow-up\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMortar, false); }
