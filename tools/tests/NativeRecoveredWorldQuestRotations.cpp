#define main RegionalBonusMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "ItemEnchantmentMgr.h"
#include "LootPackets.h"
#include "WorldStateMgr.h"

namespace
{
constexpr uint32 TwistedSouls = 42511, ShadowfenVillage = 42076, ShadowfenValuables = 136785;
constexpr uint32 VengefulSoulCredit = 107695, WormtalonCredit = 95322;

struct Route
{
    uint32 Quest, State, Area, Boss;
    ObjectGuid::LowType BossSpawn;
    uint32 KillCount = 0;
    uint32 StateValue = 1;
    std::array<std::pair<uint32, uint32>, 3> ExtraKills{};
};

constexpr Route Twisted{TwistedSouls, 11735, 7341, 107696, 269118};
constexpr Route Shadowfen{ShadowfenVillage, 11565, 7666, 95123, 285267};
constexpr Route ClearTheSkies{42151, 11624, 7844, 101900, 274842, 12};
constexpr Route WhereverIMayGloam{43758, 12319, 8368, 111459, 286191, 15};
constexpr Route WheresTheReef{43759, 12319, 8368, 111474, 286182, 15, 2};
constexpr Route TempleDefense{41980, 11517, 7667, 110896, 285804, 1, 1, {{{94204, 12}, {92794, 3}}}};
constexpr Route ReclaimingLlothien{42123, 11603, 7621, 90901, 267541, 1, 1, {{{90313, 10}}}};
constexpr Route HeadsOfTheFleet{42624, 11765, 8166, 108137, 271402, 1, 1, {{{108212, 1}, {108174, 1}, {108186, 1}}}};
constexpr Route NotOnMyWatch{42275, 11703, 8195, 107363, 269453, 0, 1, {{{107375, 12}}}};
// These routes satisfy the native progress bars with existing combat objectives.
constexpr Route Interlopers{42277, 11705, 8191, 113987, 269313, 0, 1, {{{107381, 3}, {107383, 8}}}};
constexpr Route PurgeOfTheNightmare{43336, 12173, 7702, 92383, 285304, 10, 1, {{{95951, 7}}}};
constexpr Route ShatteredLocus{42082, 11573, 8158, 105554, 273962, 9, 1, {{{105613, 4}}}};
constexpr Route FaronaarWhelps{42274, 11702, 8192, 107216, 269216, 1};
constexpr uint32 DimensionalAnchor = 250375;

void LoadRotation(Route const& route, char const* migration, char const* peerMigration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE recovered_rotation_structure LIKE legion_world.world_quest_update");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update LIKE recovered_rotation_structure");
    std::string credits = std::to_string(route.Boss);
    if (route.Quest == FaronaarWhelps.Quest)
        credits += ",107171";
    for (auto const& objective : route.ExtraKills)
        if (objective.first)
            credits += ',' + std::to_string(objective.first);
    std::string const matchingCredits = " IN(" + credits + ')';
    auto const entries = (route.KillCount || route.ExtraKills.front().first) ?
        "SELECT Entry FROM creature_template_wdb WHERE Entry" + matchingCredits + " OR KillCredit1" + matchingCredits +
            " OR KillCredit2" + matchingCredits :
        "95123,95138,95152,107624,107625,107628,107629,107696";
    std::string const creatures = "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1220 "
        "AND areaId=" + std::to_string(route.Area) + " AND id IN(" + entries + ')' + (route.KillCount ? " AND phaseId=''" : "");
    WorldDatabase.DirectExecute(creatures.c_str());
    if (route.Quest == NotOnMyWatch.Quest)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1220 AND areaId=8195 AND id=250375");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=250375");
    }
    if (route.Quest == FaronaarWhelps.Quest)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1220 AND areaId=8192 AND id IN(250265,250266)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(250265,250266)");
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(SELECT DISTINCT id FROM creature)");
    uint32 expectedRotations = 0;
    for (auto const* path : {migration, peerMigration})
    {
        if (!path)
            continue;
        std::ifstream input(path);
        Require(bool(input), "The archived rotation migration is unavailable");
        std::string const sql{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        WorldDatabase.DirectExecute(sql.c_str());
        WorldDatabase.DirectExecute(sql.c_str());
        ++expectedRotations;
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto const rows = WorldDatabase.Query("SELECT COUNT(*) FROM world_quest_update");
    Require(rows && rows->Fetch()[0].GetUInt32() == expectedRotations, "Unexpected scoped rotation row count");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE recovered_world_quest_structure LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE recovered_world_quest_structure");
    CharacterDatabase.Execute("CREATE TEMPORARY TABLE recovered_world_quest_structure LIKE world_quest");
    CharacterDatabase.Execute("CREATE TEMPORARY TABLE world_quest LIKE recovered_world_quest_structure");

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    if (route.Quest == NotOnMyWatch.Quest || route.Quest == FaronaarWhelps.Quest)
    {
        sObjectMgr->LoadGameObjectTemplate();
        sObjectMgr->LoadGameobjects();
    }
    (LootTemplates_Creature.*Access(BonusLootTableTag{}))();
    sQuestDataStore->LoadWorldQuestTemplates();
}

void ActivateForPlayer(Route const& route, DungeonPlayer& player, Map& map, Creature& boss)
{
    Approach(player, map, boss);
    Require(player.GetAreaId() == route.Area, "The original boss is outside the task's area");
    player.SetLevel(110);
    player.UpdateAreaQuestTasks(route.Area, 0);
    Require(!player.IsActiveQuest(route.Quest), "The world quest started without Uniting the Isles");
    uint32 const unlock = 41694;
    uint32 const bit = sDB2Manager.GetQuestUniqueBitFlag(unlock);
    Require(bit, "The original Uniting the Isles completion bit is missing");
    player.SetRewardedQuest(unlock);
    player.SetQuestCompletedBit(bit, true);
    player.SetLevel(109);
    player.UpdateAreaQuestTasks(route.Area, 0);
    Require(!player.IsActiveQuest(route.Quest), "The world quest started below level 110");
    player.SetLevel(110);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    player.UpdateAreaQuestTasks(quest->QuestSortID, 0);
    Require(!player.IsActiveQuest(route.Quest), "The task started from the enclosing zone rather than its area");
    player.UpdateAreaQuestTasks(route.Area, 0);
    Require(player.IsActiveQuest(route.Quest) && player.CanRewardWorldQuest(quest), "The restored rotation did not offer the world quest");
}

void CheckCombatObjective(Route const& route, DungeonPlayer& player, Map& map, bool usePet,
    uint32 credit, uint32 count, bool lastObjective)
{
    auto const spawns = WorldDatabase.PQuery("SELECT c.guid FROM creature c JOIN creature_template_wdb w ON w.Entry=c.id "
        "WHERE %u IN(w.Entry,w.KillCredit1,w.KillCredit2) ORDER BY ROW_NUMBER() OVER(PARTITION BY c.id ORDER BY c.guid), c.id", credit);
    Require(bool(spawns), "The original creature spawns are missing");

    uint32 kills = 0;
    std::set<uint32> creditedEntries;
    do
    {
        auto& enemy = FindEnemy(map, spawns->Fetch()[0].GetUInt64());
        if (enemy.GetAreaId() != route.Area)
            continue;
        Kill(player, map, enemy, usePet);
        creditedEntries.insert(enemy.GetEntry());
        ++kills;
        if (!lastObjective || kills < count)
            Require(player.GetQuestObjectiveData(route.Quest, credit) == kills && !player.WorldQuestCompleted(route.Quest),
                "A qualifying kill failed to grant one credit, or the reward triggered early");
    } while (kills < count && spawns->NextRow());

    Require(kills == count, "Not enough original creatures in the activity area");
    if (route.Quest == WhereverIMayGloam.Quest)
        Require(creditedEntries == std::set<uint32>{111459, 111460, 111461}, "Expected all three original Underlight variants");
}

void CheckDirectKills(Route const& route, DungeonPlayer& player, Map& map, bool usePet)
{
    std::vector<std::pair<uint32, uint32>> objectives;
    for (auto const& objective : route.ExtraKills)
        if (objective.first)
            objectives.push_back(objective);
    if (route.KillCount)
        objectives.emplace_back(route.Boss, route.KillCount);
    if (usePet)
        std::reverse(objectives.begin(), objectives.end());

    for (std::size_t i = 0; i < objectives.size(); ++i)
        CheckCombatObjective(route, player, map, usePet, objectives[i].first, objectives[i].second, i + 1 == objectives.size());
}

void CheckDimensionalAnchors(DungeonPlayer& player, Map& map, bool active)
{
    auto const spawns = WorldDatabase.Query("SELECT guid FROM gameobject ORDER BY guid");
    Require(bool(spawns), "The original dimensional anchors are missing");
    uint32 used = 0;
    do
    {
        auto const spawn = spawns->Fetch()[0].GetUInt64();
        auto const* placement = sObjectMgr->GetGOData(spawn);
        Require(placement, "A dimensional anchor did not load from its original spawn");
        map.LoadGrid(placement->posX, placement->posY);
        auto* anchor = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, DimensionalAnchor, spawn));
        Require(anchor && anchor->GetGoType() == GAMEOBJECT_TYPE_GOOBER && anchor->GetGOInfo()->goober.spell == 192511,
            "The original dimensional anchor or its interaction is missing");
        anchor->Update(5000);
        if (!active)
        {
            Approach(player, map, *anchor);
            Use(player, *anchor);
            Require(anchor->getLootState() == GO_READY, "An inactive player consumed an anchor");
            return;
        }
        Approach(player, map, *anchor, 30.f);
        Use(player, *anchor);
        Require(player.GetQuestObjectiveData(NotOnMyWatch.Quest, DimensionalAnchor) == used, "A distant anchor use gave credit");
        Approach(player, map, *anchor);
        Use(player, *anchor);
        Use(player, *anchor);
        Require(player.GetQuestObjectiveData(NotOnMyWatch.Quest, DimensionalAnchor) == ++used &&
            !player.WorldQuestCompleted(NotOnMyWatch.Quest), "A nearby original anchor did not give exactly one credit");
    } while (spawns->NextRow());
    Require(used == 4, "Expected four original dimensional anchors");
}

void CheckWhelpCages(DungeonPlayer& player, Map& map, bool active)
{
    auto const spawns = WorldDatabase.Query("SELECT id,guid FROM gameobject ORDER BY ROW_NUMBER() OVER(PARTITION BY id ORDER BY guid),id");
    Require(bool(spawns), "The original whelp cages are missing");

    uint32 released = 0;
    std::set<uint32> usedEntries;
    do
    {
        auto const entry = spawns->Fetch()[0].GetUInt32();
        auto const spawn = spawns->Fetch()[1].GetUInt64();
        auto const* placement = sObjectMgr->GetGOData(spawn);
        Require(placement, "A whelp cage did not load from its original spawn");
        map.LoadGrid(placement->posX, placement->posY);
        auto* cage = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, entry, spawn));
        Require(cage && cage->GetGoType() == GAMEOBJECT_TYPE_GOOBER && cage->GetGOInfo()->goober.spell == 212748 &&
            cage->GetAreaId() == FaronaarWhelps.Area, "A whelp cage or its original interaction is missing");
        cage->Update(5000);
        if (!active)
        {
            Approach(player, map, *cage);
            Use(player, *cage);
            Require(cage->getLootState() == GO_READY, "An inactive player consumed a whelp cage");
            return;
        }

        Approach(player, map, *cage, 30.f);
        Use(player, *cage);
        Require(cage->getLootState() == GO_READY && player.GetQuestObjectiveData(FaronaarWhelps.Quest, 107171) == released,
            "A distant player used a whelp cage");
        Approach(player, map, *cage);
        Use(player, *cage);
        Use(player, *cage);
        ++released;
        usedEntries.insert(entry);
        Require(player.GetQuestObjectiveData(FaronaarWhelps.Quest, 107171) == released &&
            !player.WorldQuestCompleted(FaronaarWhelps.Quest), "The native whelp spell did not give one rescue per cage");
    } while (released < 10 && spawns->NextRow());

    Require(released == 10 && usedEntries.size() == 2, "Expected ten rescues using both original cage templates");
}

void CheckTwistedSouls(DungeonPlayer& player, Map& map, Creature& boss, uint8 race)
{
    bool const bossFirst = race == RACE_ORC;
    if (bossFirst)
    {
        Kill(player, map, boss, true);
        Require(player.GetQuestObjectiveData(TwistedSouls, Twisted.Boss) == 1 && !player.WorldQuestCompleted(TwistedSouls),
            "Lord Tash'irel alone completed the world quest");
    }
    constexpr std::array<std::pair<uint32, uint32>, 4> Sources{{{107624, 5}, {107625, 1}, {107628, 5}, {107629, 1}}};
    uint32 souls = 0;
    for (auto const& [entry, required] : Sources)
    {
        auto spawns = WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid", entry);
        Require(bool(spawns), "A Vengeful Soul variant is missing");
        uint32 variantKills = 0;
        do
        {
            auto& soul = FindEnemy(map, spawns->Fetch()[0].GetUInt64());
            if (soul.GetAreaId() != Twisted.Area)
                continue;
            Kill(player, map, soul, bossFirst);
            ++variantKills;
            ++souls;
            if (!bossFirst || souls < 12)
                Require(player.GetQuestObjectiveData(TwistedSouls, VengefulSoulCredit) == souls &&
                    !player.WorldQuestCompleted(TwistedSouls), "A Vengeful Soul variant failed to grant one credit, or the reward triggered early");
        } while (variantKills < required && spawns->NextRow());
        Require(variantKills == required, "Not enough original Vengeful Soul spawns within the activity");
    }
    Require(souls == 12, "Expected twelve Vengeful Souls");
    if (!bossFirst)
        Kill(player, map, boss, false);
}

bool LootShadowfenValuable(DungeonPlayer& player, Creature& harpy)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = harpy.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    bool found = false;
    for (auto* loot : {&harpy.loot, player.GetPersonalLoot(harpy.GetGUID())})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, loot->personal ? ALL_PERMISSION : OWNER_PERMISSION);
        for (auto const& item : response.Items)
            if (item.Loot.ItemID == ShadowfenValuables)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({loot->GetGUID(), item.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                found = true;
            }
    }
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = harpy.GetGUID();
    player.GetSession()->HandleLootRelease(release);
    return found;
}

void CheckShadowfen(DungeonPlayer& player, Map& map, Creature& boss, uint8 race)
{
    // Keep Grelda alive while collecting the original, probabilistic corpse drops.
    uint32 valuables = 0, kills = 0;
    for (uint32 round = 0; round < 4 && valuables < 20; ++round)
    {
        auto spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE id IN(95138,95152) ORDER BY guid");
        Require(bool(spawns), "The original Wormtalon positions are missing");
        do
        {
            auto const spawn = spawns->Fetch()[0].GetUInt64();
            auto const* data = sObjectMgr->GetCreatureData(spawn);
            Require(data, "A Wormtalon did not load from its original spawn");
            map.LoadGrid(data->posX, data->posY);
            auto* harpy = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, data->id, spawn));
            Require(harpy, "The original Wormtalon was not published");
            if (!harpy->IsAlive())
            {
                if (harpy->getDeathState() == CORPSE)
                    harpy->RemoveCorpse(false);
                harpy->Respawn();
            }
            if (harpy->GetAreaId() != Shadowfen.Area)
                continue;
            Kill(player, map, *harpy, race == RACE_ORC);
            ++kills;
            if (LootShadowfenValuable(player, *harpy))
                ++valuables;
            Require(player.GetItemCount(ShadowfenValuables) == valuables && !player.WorldQuestCompleted(ShadowfenVillage) &&
                player.GetQuestObjectiveData(ShadowfenVillage, WormtalonCredit) == std::min(kills, 10u),
                "A Wormtalon kill or individual loot receipt gave unexpected progress");
        } while (valuables < 20 && spawns->NextRow());
    }
    bool const ready = valuables == 20 && kills >= 10 && !player.WorldQuestCompleted(ShadowfenVillage);
    if (!ready && valuables)
        player.DestroyItemCount(ShadowfenValuables, valuables, true);
    std::string const progress = "Expected twenty valuables before Grelda, got " + std::to_string(valuables) +
        " after " + std::to_string(kills) + " original Wormtalon kills";
    Require(ready, progress.c_str());
    Kill(player, map, boss, race == RACE_ORC);
    Require(player.GetItemCount(ShadowfenValuables) == 0, "The automatic reward did not consume the twenty original quest items");
    std::cout << "PASS Shadowfen Village collected twenty native Shadowfen Valuables from " << kills << " original kills, race "
        << unsigned(race) << '\n';
}

void CheckReward(Route const& route, WorldQuest const& rotation, uint8 race)
{
    Map map(Legion, route.Quest + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2458000 + route.Quest * 2 + race);
    Prepare(player);
    auto& boss = FindEnemy(map, route.BossSpawn);
    Require(boss.GetEntry() == route.Boss, "The original named enemy changed");
    if (route.Quest == NotOnMyWatch.Quest)
        CheckDimensionalAnchors(player, map, false);
    if (route.Quest == FaronaarWhelps.Quest && !std::getenv("LEGION_WHELP_CAGES_BASELINE"))
        CheckWhelpCages(player, map, false);
    ActivateForPlayer(route, player, map, boss);

    uint32 itemId = 0, itemCount = 0;
    for (uint8 classId : {uint8(CLASS_NONE), player.getClass()})
    {
        auto const& item = rotation.ItemList[classId];
        itemId = player.GetTeamId() == TEAM_HORDE ? item.ItemIDH : item.ItemIDA;
        if (itemId)
        {
            itemCount = item.ItemCount;
            break;
        }
    }
    uint64 const money = player.GetMoney();
    uint32 const baseCurrency = rotation.CurrencyID ? player.GetCurrency(rotation.CurrencyID) : 0;
    auto const hasReward = [&]()
    {
        if (itemId)
            return player.GetItemCount(itemId) == itemCount;
        if (rotation.CurrencyID)
            return player.GetCurrency(rotation.CurrencyID) == baseCurrency + rotation.CurrencyCount;
        return rotation.Gold > 0 && player.GetMoney() == money + rotation.Gold;
    };

    if (route.Quest == NotOnMyWatch.Quest)
    {
        CheckDimensionalAnchors(player, map, true);
        CheckDirectKills(route, player, map, race == RACE_ORC);
    }
    else if (route.Quest == FaronaarWhelps.Quest)
    {
        CheckWhelpCages(player, map, true);
        CheckDirectKills(route, player, map, race == RACE_ORC);
    }
    else if (route.KillCount || route.ExtraKills.front().first)
        CheckDirectKills(route, player, map, race == RACE_ORC);
    else if (route.Quest == TwistedSouls)
        CheckTwistedSouls(player, map, boss, race);
    else
        CheckShadowfen(player, map, boss, race);
    Require(player.WorldQuestCompleted(route.Quest) && player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE &&
        !player.CanRewardWorldQuest(rotation.quest) && hasReward(), "Full objective completion did not grant the selected native reward");
    player.UpdateAreaQuestTasks(route.Area, 0);
    player.CompleteQuest(route.Quest);
    Require(!player.IsActiveQuest(route.Quest) && hasReward(), "Re-entry repeated the world quest reward");
    if (itemId)
        player.DestroyItemCount(itemId, itemCount, true);
    std::cout << "PASS world quest " << route.Quest << " paid once through the original rotation and objectives, race "
        << unsigned(race) << ", native reward type " << rotation.typeReward << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto const fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        LoadRandomEnchantmentsTable();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        auto const* selected = std::getenv("LEGION_RECOVERED_QUEST");
        Require(selected, "Select a recovered rotation");
        auto const routes = {&Twisted, &Shadowfen, &ClearTheSkies, &WhereverIMayGloam, &WheresTheReef,
            &TempleDefense, &ReclaimingLlothien, &HeadsOfTheFleet, &NotOnMyWatch, &Interlopers, &PurgeOfTheNightmare, &ShatteredLocus,
            &FaronaarWhelps};
        auto const choice = std::find_if(routes.begin(), routes.end(),
            [selected](Route const* route) { return std::to_string(route->Quest) == selected; });
        Require(choice != routes.end(), "Unknown recovered rotation");
        Route const& route = **choice;
        auto const* migration = std::getenv("LEGION_RECOVERED_ROTATION_MIGRATION");
        auto const* peerMigration = std::getenv("LEGION_RECOVERED_PEER_MIGRATION");
        auto const* peer = peerMigration ?
            (route.Quest == WheresTheReef.Quest ? &WhereverIMayGloam : &WheresTheReef) : nullptr;
        Require(!peer || (migration && route.State == peer->State), "Peer migrations require the shared Gloaming Reef selector");
        LoadRotation(route, migration, peerMigration);
        auto const* rotation = sQuestDataStore->GenerateNewWorldQuest(route.Quest, route.State);
        if (!migration)
        {
            Require(!rotation, "The earlier data did not reproduce the missing rotation");
            std::cout << "EXPECTED COUNTERFACTUAL the earlier data cannot start world quest " << route.Quest << '\n';
        }
        else if (std::getenv("LEGION_RECOVERED_EXPECT_SELECTOR_OVERLAP"))
        {
            Require(peer && rotation, "The selector counterfactual requires both Gloaming Reef rotations");
            auto const* overlap = sQuestDataStore->GenerateNewWorldQuest(peer->Quest, peer->State);
            Require(overlap && sWorldStateMgr.GetWorldStateValue(route.State) == peer->StateValue,
                "The old selector did not reproduce the competing state");
            std::cout << "EXPECTED COUNTERFACTUAL the earlier selector allows both Reef rotations and overwrites their state\n";
        }
        else
        {
            auto const* tasks = sQuestDataStore->GetWorldQuestTask(route.Area);
            Require(rotation && rotation->Timer == 86400 && rotation->ResetTime - rotation->StartTime == 86400 &&
                sWorldStateMgr.GetWorldStateValue(route.State) == route.StateValue && tasks && tasks->count(rotation->quest),
                "The restored rotation failed to publish the historical state and area");
            if (peer)
            {
                Require(!sQuestDataStore->GenerateNewWorldQuest(peer->Quest, peer->State) &&
                    !tasks->count(sQuestDataStore->GetQuestTemplate(peer->Quest)) &&
                    sWorldStateMgr.GetWorldStateValue(route.State) == route.StateValue,
                    "The inactive Reef rotation displaced the live state or published its task");
            }
            dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion, {}}});
            MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion, {}}});
            CheckReward(route, *rotation, RACE_HUMAN);
            CheckReward(route, *rotation, RACE_ORC);
            sQuestDataStore->ResetWorldQuest(route.Quest);
            auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
            tasks = sQuestDataStore->GetWorldQuestTask(route.Area);
            Require(!sQuestDataStore->GetWorldQuest(quest) && (!tasks || !tasks->count(quest)) &&
                sWorldStateMgr.GetWorldStateValue(route.State) == 0, "The finished rotation left an offer or published state");
            std::cout << "PASS rotation expiry removed the area task and client state for " << route.Quest << '\n';
            if (peer)
            {
                auto const* successor = sQuestDataStore->GenerateNewWorldQuest(peer->Quest, peer->State);
                tasks = sQuestDataStore->GetWorldQuestTask(peer->Area);
                Require(successor && tasks && tasks->count(successor->quest) && !tasks->count(quest) &&
                    sWorldStateMgr.GetWorldStateValue(peer->State) == peer->StateValue,
                    "The other Reef rotation did not recover after the first ended");
                sQuestDataStore->ResetWorldQuest(peer->Quest);
                std::cout << "PASS Gloaming Reef state " << route.StateValue << " was exclusive and handed off to " << peer->StateValue << '\n';
            }
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
