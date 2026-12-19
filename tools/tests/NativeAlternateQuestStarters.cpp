#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "../../src/server/scripts/EasternKingdoms/ZulAman/zulaman.h"

void AddSC_instance_zulaman();
void AddSC_boss_daakara();

namespace
{
constexpr uint32 Valley = 870, ZulAman = 568;
constexpr uint32 SnapJudgment = 29600, ZhangYue = 56802, Razorback = 56832;
constexpr uint32 WarlordOfTheAmani = 11196, Voljin = 52924, Daakara = 23863;

void LoadAlternateQuestStarters()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(11196,29600)");
    LoadBarrensQuests(sql.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE "
        "(map=870 AND id IN(56802,56832)) OR (map=568 AND id IN(52924,23863))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(11196,29600)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(11196,29600)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=568");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry BETWEEN 1189 AND 1194");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(23863,56832)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_zulaman();
    AddSC_boss_daakara();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadInstanceTemplate();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->SetOptions(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER);
    sLFGMgr->LoadLFGDungeons(true);
    sObjectMgr->LoadInstanceEncounters();
    LootIdSet loot;
    LootTemplates_Creature.LoadAndCollectLootIds(loot);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(100);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(296001000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Valley, {}}, {ZulAman, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Position SpawnPoint(uint64 spawn, uint32 entry, uint32 map)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map, "The original creature placement is missing");
    return {placement->posX, placement->posY, placement->posZ, placement->orientation};
}

Creature& FindSpawn(LootPlayer& player, uint64 spawn, uint32 entry)
{
    auto const site = SpawnPoint(spawn, entry, player.GetMapId());
    auto& map = *player.GetMap();
    map.PlayerRelocation(&player, site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), site.GetOrientation());
    std::list<Creature*> actors;
    player.GetCreatureListWithEntryInGrid(actors, entry, INTERACTION_DISTANCE);
    for (auto* creature : actors)
        if (creature->GetDBTableGUIDLow() == spawn)
            return *creature;
    throw std::runtime_error("Original creature was absent from its spawn grid");
}

void KillCreditable(LootPlayer& player, Creature& creature, bool petKill)
{
    Require(creature.IsAlive(), "The original combat objective requires a living creature");
    creature.SetLootRecipient(&player);
    creature.LowerPlayerDamageReq(uint32(creature.GetMaxHealth()));
    if (petKill)
    {
        LootPet pet(player, *player.GetMap());
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(&creature, false);
    }
    else
        player.Kill(&creature, false);
    Tick(player, 100);
    Require(!creature.IsAlive(), "The native kill did not resolve");
}

void CheckSnapJudgment(uint8 race)
{
    constexpr uint64 giverSpawn = 207424;
    Map valley(Valley, 320, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(valley, "Snap Judgment recipient"), valley, 2960000 + race, SpawnPoint(giverSpawn, ZhangYue, Valley));
    PrepareVisitor(player, race);
    player.SetLevel(87);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    auto& giver = FindSpawn(player, giverSpawn, ZhangYue);
    Accept(player, giver, SnapJudgment);
    Require(player.IsActiveQuest(SnapJudgment) && !player.HasItemCount(73058), "Zhang Yue should offer the quest without Mogu Pocket Lint");
    Reward(player, giver, SnapJudgment);
    Require(!player.GetQuestRewardStatus(SnapJudgment), "Zhang Yue must wait for all sixteen kills");

    auto sources = WorldDatabase.Query("SELECT guid FROM creature WHERE map=870 AND id=56832 ORDER BY guid");
    Require(sources && sources->GetRowCount() == 10, "The ten original Razorback Snapper placements changed");
    std::vector<uint64> spawns;
    do { spawns.push_back(sources->Fetch()[0].GetUInt64()); } while (sources->NextRow());
    for (uint32 kill = 0; kill < 16; ++kill)
    {
        auto& snapper = FindSpawn(player, spawns[kill % spawns.size()], Razorback);
        if (kill >= spawns.size())
        {
            snapper.Respawn(false, 0);
            snapper.Respawn(false, 0);
        }
        KillCreditable(player, snapper, (kill % 2) != 0);
        Require(player.GetQuestObjectiveData(SnapJudgment, Razorback) == kill + 1, "Each actual snapper death must count once");
    }

    auto& receiver = FindSpawn(player, giverSpawn, ZhangYue);
    Reward(player, receiver, SnapJudgment);
    auto const money = player.GetMoney();
    Reward(player, receiver, SnapJudgment);
    Require(player.GetQuestRewardStatus(SnapJudgment) && player.GetMoney() == money, "Zhang Yue must reward the quest exactly once");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS 29600 race=" << unsigned(race) << " direct quest offer, sixteen player/pet kills, one reward\n";
}

void CheckWarlordOfTheAmani(uint8 race)
{
    constexpr uint64 entrySpawn = 192922, receiverSpawn = 192885, bossSpawn = 192848;
    MapInstanced parent(ZulAman, 320);
    InstanceMap zulAman(ZulAman, 320, WarlordOfTheAmani * 100 + race, DIFFICULTY_HEROIC, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(ZulAman, zulAman.GetInstanceId(), DIFFICULTY_HEROIC, 0, {}, 0, true, true);
    Require(save, "Missing private Zul’Aman instance save");
    zulAman.CreateInstanceData(save);
    auto* instance = zulAman.GetInstanceScript();
    Require(instance, "Zul’Aman must use its actual instance factory");
    LootPlayer player(KeepSession(zulAman, "Warlord of the Amani recipient"), zulAman, 1119600 + race, SpawnPoint(entrySpawn, Voljin, ZulAman));
    struct Detach
    {
        LootPlayer& Player;
        ~Detach()
        {
            Player.UnbindInstance(ZulAman, DIFFICULTY_HEROIC);
            Player.GetMapRef().unlink();
            Player.GetSession()->SetPlayer(nullptr);
        }
    } detach{player};
    player.GetMapRef().link(&zulAman, &player);
    PrepareVisitor(player, race);
    player.SetLevel(85);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    auto& giver = FindSpawn(player, entrySpawn, Voljin);
    Accept(player, giver, WarlordOfTheAmani);
    Require(player.IsActiveQuest(WarlordOfTheAmani) && !player.HasItemCount(33102), "Vol’jin should offer the quest without Blood of Zul’jin");
    auto& boss = FindSpawn(player, bossSpawn, Daakara);
    KillCreditable(player, boss, race == RACE_ORC);
    Require(player.GetQuestObjectiveData(WarlordOfTheAmani, Daakara) == 1, "Daakara’s original death must credit the quest");
    auto& receiver = FindSpawn(player, receiverSpawn, Voljin);
    Reward(player, receiver, WarlordOfTheAmani);
    auto const money = player.GetMoney();
    Reward(player, receiver, WarlordOfTheAmani);
    Require(player.GetQuestRewardStatus(WarlordOfTheAmani) && player.GetMoney() == money, "Vol’jin must reward the quest exactly once");
    std::cout << "PASS 11196 race=" << unsigned(race) << " direct quest offer, actual Daakara death, one reward\n";
}

void CheckAll()
{
    LoadAlternateQuestStarters();
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        CheckSnapJudgment(race);
        CheckWarlordOfTheAmani(race);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAll, false); }
