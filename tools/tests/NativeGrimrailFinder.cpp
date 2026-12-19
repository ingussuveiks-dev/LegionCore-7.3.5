#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "../../src/server/scripts/Draenor/GrimrailDepot/grimrail_depot.hpp"
#include <fstream>

void AddSC_instance_grimrail_depot();
void AddSC_boss_rocketspark_and_borka();
void AddSC_boss_nitrogg_thundertower();
void AddSC_boss_skylord_tovra();

namespace
{
constexpr uint32 Depot = 1208;
constexpr uint32 LegacyPairSlot = 1;

void LoadDepot(char const* migration)
{
    Require(bool(CharacterDatabase.Query("SELECT 1 WHERE DATABASE() = 'fixture_char'")), "Expected isolated Grimrail character schema");
    GameTime::UpdateGameTimers();
    sWorld->*Access(CoinResetClock{}) = GameTime::GetGameTime() + DAY;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37333,37334,37335,37336,38306,38344,38345,38346)");
    LoadBarrensQuests(sql.c_str(), 8);
    for (uint32 id : {37333, 37334, 37335, 37336})
    {
        auto flags = WorldDatabase.PQuery("SELECT SpecialFlags FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(flags), "Missing original Dungeon Finder reward flags");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(flags->Fetch()[0].GetUInt32());
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1208");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry IN(1715,1732,1736)");
    auto privateTable = WorldDatabase.Query("SHOW CREATE TABLE instance_encounters");
    Require(privateTable && privateTable->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Encounter changes require the temporary table");
    if (migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "Missing staged Grimrail encounter migration");
        std::string contents((std::istreambuf_iterator<char>(input)), {});
        for (unsigned repeat = 0; repeat < 2; ++repeat)
        {
            std::istringstream statements(contents);
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
            auto receipt = WorldDatabase.Query("SELECT COUNT(*) FROM instance_encounters WHERE entry=1715 AND creditType=2 AND creditEntry=77803");
            Require(receipt && receipt->Fetch()[0].GetUInt32() == 1, "Expected one precise pair binding after each run");
        }
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(82048,135693) OR "
        "(map=1208 AND id IN(77803,86226,79545,80005))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(25700068,25700069) AND map=1208");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(77803,79545,80005)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE lfg_dungeon_rewards SELECT * FROM legion_world.lfg_dungeon_rewards WHERE dungeonId IN(788,789)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38345,38346)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38345,38346)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->SetOptions(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER);
    sLFGMgr->LoadLFGDungeons(true);
    sLFGMgr->LoadRewards();
    sObjectMgr->LoadInstanceEncounters();
    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    new lfg::LFGGroupScript();
    AddSC_instance_grimrail_depot();
    AddSC_boss_rocketspark_and_borka();
    AddSC_boss_nitrogg_thundertower();
    AddSC_boss_skylord_tovra();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660199000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {Depot, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);

    for (auto [encounter, bit] : {std::pair{1715u, 0u}, {1732u, 1u}, {1736u, 2u}})
    {
        auto const* native = sDungeonEncounterStore.LookupEntry(encounter);
        Require(native && native->MapID == Depot && native->Bit == bit, "Incorrect native Grimrail encounter metadata");
    }
}

Creature& DepotBoss(InstanceMap& map, uint32 key, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == Depot, "Missing original Grimrail boss placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(map.GetInstanceScript()->GetGuidData(key));
    Require(actor && actor->GetDBTableGUIDLow() == spawn && actor->IsAIEnabled, "Missing original Grimrail boss or AI");
    return *actor;
}

GameObject& DepotGate(InstanceMap& map, uint32 key, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->mapid == Depot, "Missing original Grimrail gate placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* gate = map.GetGameObject(map.GetInstanceScript()->GetGuidData(key));
    Require(gate && gate->GetDBTableGUIDLow() == spawn, "The original Grimrail gate was not published");
    return *gate;
}

void KillDepotBoss(LootPlayer& player, Creature& boss, bool petFinisher = false)
{
    Require(boss.IsAlive(), "Expected living Grimrail boss");
    Move(player, boss.GetPosition());
    boss.LowerPlayerDamageReq(boss.GetHealth());
    if (petFinisher)
    {
        LootPet pet(player, *player.GetMap());
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(&boss, false);
    }
    else
        player.Kill(&boss, false);
    Require(!boss.IsAlive(), "Original Grimrail actor did not die through the native dispatcher");
}

void CheckDepot(Map& city, uint64 guid, uint8 race, bool heroic, bool fixed, bool reversed)
{
    Difficulty const mode = heroic ? DIFFICULTY_HEROIC : DIFFICULTY_NORMAL;
    uint32 const assigned = heroic ? 858 : 822;
    uint32 const random = heroic ? 789 : 788;
    MapInstanced parent(Depot, 320);
    InstanceMap map(Depot, 320, uint32(guid + 9100), mode, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(Depot, map.GetInstanceId(), mode, 0, {}, 0, true, true);
    Require(save, "Missing private Grimrail instance save");
    map.CreateInstanceData(save);
    auto* instance = map.GetInstanceScript();
    Require(instance, "Missing original Grimrail instance script");

    auto& curator = Curator(city, race);
    LootPlayer player(KeepSession(city, "Grimrail Depot participant"), city, guid, curator.GetPosition());
    struct Detach
    {
        LootPlayer& Player;
        Difficulty Mode;
        ~Detach()
        {
            if (auto* party = Player.GetGroup())
                party->Disband();
            Player.UnbindInstance(Depot, Mode, true);
            if (Player.GetMapRef().isValid())
                Player.GetMapRef().unlink();
            Player.GetSession()->SetPlayer(nullptr);
        }
    } detach{player, mode};
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.SetRewardedQuest(race == RACE_ORC ? 38306 : 38344);
    Accept(player, curator, race == RACE_ORC ? HordeQuest : AllianceQuest);
    Require(player.IsActiveQuest(race == RACE_ORC ? HordeQuest : AllianceQuest), "The original Numismatics quest did not accept");

    auto const* entry = sLFGMgr->GetLFGDungeon(assigned);
    Require(entry && entry->map == Depot && entry->difficulty == mode && entry->random_id == random, "Incorrect native Grimrail queue");
    Visit(player, map, {entry->x, entry->y, entry->z, entry->o});
    lfg::LfgProposal proposal(assigned);
    proposal.leader = player.GetGUID();
    proposal.queueId = random;
    proposal.players[proposal.leader].role = lfg::PLAYER_ROLE_TANK;
    proposal.players[proposal.leader].accept = lfg::LFG_ANSWER_AGREE;
    (sLFGMgr->*Access(CoinSelection{}))(proposal.leader, {random}, random);
    (sLFGMgr->*Access(CoinQueueState{}))(proposal.leader, lfg::LFG_STATE_DUNGEON, random);
    (sLFGMgr->*Access(CoinProposal{}))(proposal);
    Require(player.GetGroup() && player.GetGroup()->isLFGGroup(), "The native LFG proposal did not create its party");
    ObjectGuid const party = player.GetGroup()->GetGUID();
    auto expect = [&](uint32 mask, bool finished)
    {
        Tick(player, 200);
        Require(instance->GetCompletedEncounterMask() == mask, "The native Grimrail encounter mask changed at the wrong step");
        Require((sLFGMgr->GetState(party, random) == lfg::LFG_STATE_FINISHED_DUNGEON) == finished,
            "The native Dungeon Finder result changed at the wrong step");
        Require(player.IsQuestDFRewarded(heroic ? 37333 : 37335) == finished, "The standard Grimrail reward changed at the wrong step");
    };

    auto& rocketspark = DepotBoss(map, DataRocketspark, 147000136);
    auto& borka = DepotBoss(map, DataBorka, 147000182);
    auto& entrance = DepotGate(map, DataSpikedGateBoss1, 25700068);
    auto& exit = DepotGate(map, DataIronWroughtGate, 25700069);
    Require(entrance.GetGoState() == GO_STATE_ACTIVE && exit.GetGoState() == GO_STATE_READY, "The original gates were not in their initial states");
    auto& first = reversed ? borka : rocketspark;
    auto& second = reversed ? rocketspark : borka;
    Move(player, first.GetPosition());
    first.AI()->EnterCombat(&player);
    KillDepotBoss(player, first);
    if (!fixed)
    {
        Require(instance->GetBossState(LegacyPairSlot) == DONE && second.IsAlive() && exit.GetGoState() == GO_STATE_ACTIVE,
            "The old build did not reproduce the prematurely completed pair and open exit");
        expect(0, false);
        std::cout << "EXPECTED COUNTERFACTUAL one Grimrail boss completed the pair and opened the exit while its partner was alive\n";
        return;
    }

    Require(instance->GetBossState(EncounterRocketsparkAndBorka) == IN_PROGRESS && second.IsAlive() && exit.GetGoState() == GO_STATE_READY &&
        entrance.GetGoState() == GO_STATE_READY && !rocketspark.HasFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE),
        "The first pair death changed the original gates, loot or completion too early");
    expect(0, false);
    if (!reversed)
    {
        second.AI()->EnterEvadeMode();
        second.AI()->JustReachedHome();
        Require(first.IsAlive() && second.IsAlive() && entrance.GetGoState() == GO_STATE_ACTIVE && exit.GetGoState() == GO_STATE_READY,
            "Wiping after killing one boss did not restore both actors and the original gates");
        expect(0, false);
        first.AI()->EnterCombat(&player);
        KillDepotBoss(player, first);
    }
    KillDepotBoss(player, second, heroic);
    Require(instance->GetBossState(EncounterRocketsparkAndBorka) == DONE && exit.GetGoState() == GO_STATE_ACTIVE &&
        entrance.GetGoState() == GO_STATE_ACTIVE && rocketspark.HasFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE),
        "The actual second death did not publish the pair's victory, exits and loot");
    expect(1, false);

    KillDepotBoss(player, DepotBoss(map, DataNitroggThundertower, 147000133));
    expect(3, false);
    Require(instance->GetBossState(EncounterNitrogg) == DONE, "Nitrogg's native death did not update its own save slot");
    KillDepotBoss(player, DepotBoss(map, DataSkyLordTovra, 147000097), heroic);
    expect(7, true);
    Require(instance->GetBossState(EncounterTovra) == DONE && save->GetCompletedEncounterMask() == 7,
        "Tovra's native death did not persist the complete encounter mask and independent state");
    if (heroic)
        CheckIncrease(0, player);
    else
        Require(!player.GetItemCount(Coin), "Normal completion should keep the standard reward without Heroic coins");
    std::cout << "PASS Grimrail pair, real gates, final Dungeon Finder reward, coins=" << player.GetItemCount(Coin)
        << " difficulty=" << uint32(mode) << '\n';
}

void CheckGrimrailFinder()
{
    auto const* migration = std::getenv("LEGION_GRIMRAIL_MIGRATION");
    LoadDepot(migration);
    Map city(0, 320, 0, DIFFICULTY_NONE);
    CheckDepot(city, 6601991, RACE_HUMAN, true, migration != nullptr, false);
    if (migration)
    {
        CheckDepot(city, 6601992, RACE_ORC, true, true, true);
        CheckDepot(city, 6601996, RACE_HUMAN, false, true, true);

        MapInstanced parent(Depot, 320);
        InstanceMap reloaded(Depot, 320, 6611097, DIFFICULTY_HEROIC, &parent);
        auto* save = sInstanceSaveMgr->AddInstanceSave(Depot, reloaded.GetInstanceId(), DIFFICULTY_HEROIC, 2, "5 3 5 ", 0, true, true);
        Require(save, "Missing pre-fix private Grimrail save");
        reloaded.CreateInstanceData(save);
        auto* instance = reloaded.GetInstanceScript();
        Require(instance && instance->GetBossState(EncounterRocketsparkAndBorka) == NOT_STARTED && instance->GetBossState(EncounterNitrogg) == DONE &&
            instance->GetBossState(EncounterTovra) == NOT_STARTED && instance->GetCompletedEncounterMask() == 2,
            "Re-entry lost the real Nitrogg kill or carried forward the unsupported old pair flag");
        Require(DepotGate(reloaded, DataIronWroughtGate, 25700069).GetGoState() == GO_STATE_READY, "Legacy re-entry opened the unfinished pair exit");
        std::cout << "PASS pre-fix Grimrail re-entry keeps the genuine later encounter and allows the unfinished pair to be retried\n";
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGrimrailFinder, false); }
