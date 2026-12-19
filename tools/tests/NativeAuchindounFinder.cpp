#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "../../src/server/scripts/Draenor/Auchindoun/auchindoun.hpp"
#include <fstream>

void AddSC_instance_auchindoun();
void AddSC_boss_kaathar();
void AddSC_boss_nyami();
void AddSC_boss_azzakel();
void AddSC_boss_teronogor();

namespace
{
constexpr uint32 AuchindounMap = 1182;
constexpr std::array<uint32, 4> AuchindounEncounters{1686, 1685, 1678, 1714};
constexpr std::array<uint32, 4> AuchindounBosses{BossKaathar, BossNyami, BossAzaakel, BossTeronogor};

void ShadowAuchindoun(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1182");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters "
        "WHERE entry IN(1678,1685,1686,1701,1714)");
    auto privateTable = WorldDatabase.Query("SHOW CREATE TABLE instance_encounters");
    Require(privateTable && privateTable->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "Encounter fixture must shadow the world table");
    WorldDatabase.DirectExecute("DELETE FROM instance_encounters WHERE entry IN(1678,1685,1686,1714)");
    if (migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "Missing staged Auchindoun encounter migration");
        std::string sql((std::istreambuf_iterator<char>(input)), {});
        for (unsigned pass = 0; pass < 2; ++pass)
        {
            std::istringstream statements(sql);
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
            auto receipt = WorldDatabase.Query("SELECT COUNT(*) FROM instance_encounters WHERE entry IN(1678,1685,1686,1714)");
            Require(receipt && receipt->Fetch()[0].GetUInt32() == 4, "Expected four precise encounter bindings after either application");
        }
    }

    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(82048,135693,146900054,146900157,146900174) "
        "OR (map=1182 AND id=79248)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(75839,75927,76177,77734)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE lfg_dungeon_rewards SELECT * FROM legion_world.lfg_dungeon_rewards WHERE dungeonId IN(788,789)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38345,38346)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38345,38346)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
}

void LoadAuchindounFinder(char const* migration)
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The Auchindoun probe requires an isolated character schema");
    GameTime::UpdateGameTimers();
    sWorld->*Access(CoinResetClock{}) = GameTime::GetGameTime() + DAY;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos,
        " WHERE ID IN(37333,37334,37335,37336,38306,38344,38345,38346)");
    LoadBarrensQuests(sql.c_str(), 8);
    for (uint32 id : {37333,37334,37335,37336})
    {
        auto flags = WorldDatabase.PQuery("SELECT SpecialFlags FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(flags), "Missing authored Dungeon Finder reward flags");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(flags->Fetch()[0].GetUInt32());
    }

    ShadowAuchindoun(migration);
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
    AddSC_instance_auchindoun();
    AddSC_boss_kaathar();
    AddSC_boss_nyami();
    AddSC_boss_azzakel();
    AddSC_boss_teronogor();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660199000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {AuchindounMap, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& PlacedBoss(InstanceMap& map, uint64 spawn, uint32 instanceData)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == map.GetId(), "Missing original Auchindoun placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(map.GetInstanceScript()->GetGuidData(instanceData));
    Require(actor && actor->GetDBTableGUIDLow() == spawn, "Original Auchindoun actor failed to publish");
    return *actor;
}

void CheckAuchindoun(Map& city, uint64 guid, uint8 race, Difficulty difficulty, uint32 assigned, uint32 random, bool fixed, bool petFinisher)
{
    static uint32 mapInstanceId = 6609900;
    MapInstanced parent(AuchindounMap, 320);
    InstanceMap map(AuchindounMap, 320, ++mapInstanceId, difficulty, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(AuchindounMap, map.GetInstanceId(), difficulty, 0, {}, 0, true, true);
    Require(save, "Missing private Auchindoun instance save");
    map.CreateInstanceData(save);
    auto* instance = map.GetInstanceScript();
    Require(instance, "Missing original Auchindoun instance script");

    auto& curator = Curator(city, race);
    LootPlayer player(KeepSession(city, "Auchindoun Dungeon Finder participant"), city, guid, curator.GetPosition());
    struct Detach
    {
        LootPlayer& Player;
        Difficulty Mode;
        ~Detach()
        {
            if (auto* party = Player.GetGroup())
                party->Disband();
            Player.UnbindInstance(AuchindounMap, Mode, true);
            if (Player.GetMapRef().isValid())
                Player.GetMapRef().unlink();
            Player.GetSession()->SetPlayer(nullptr);
        }
    } detach{player, difficulty};
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    bool const horde = race == RACE_ORC;
    player.SetRewardedQuest(horde ? 38306 : 38344);
    Accept(player, curator, horde ? HordeQuest : AllianceQuest);
    Require(player.IsActiveQuest(horde ? HordeQuest : AllianceQuest), "The original coin quest did not accept");

    auto const* entry = sLFGMgr->GetLFGDungeon(assigned);
    Require(entry && entry->map == AuchindounMap && entry->difficulty == difficulty && entry->random_id == random,
        "The assigned native Auchindoun queue is incorrect");
    Visit(player, map, {entry->x, entry->y, entry->z, entry->o});
    lfg::LfgProposal proposal(assigned);
    proposal.leader = player.GetGUID();
    proposal.queueId = random;
    proposal.players[proposal.leader].role = lfg::PLAYER_ROLE_TANK;
    proposal.players[proposal.leader].accept = lfg::LFG_ANSWER_AGREE;
    (sLFGMgr->*Access(CoinSelection{}))(proposal.leader, {random}, random);
    (sLFGMgr->*Access(CoinQueueState{}))(proposal.leader, lfg::LFG_STATE_DUNGEON, random);
    (sLFGMgr->*Access(CoinProposal{}))(proposal);
    Require(player.GetGroup() && player.GetGroup()->isLFGGroup(), "The real LFG proposal did not create its party");
    auto party = player.GetGroup()->GetGUID();

    auto& kaathar = PlacedBoss(map, 146900054, DataBossKathaar);
    auto& controller = PlacedBoss(map, 146900157, DataTriggerAzzakelController);
    auto& teronogor = PlacedBoss(map, 146900174, DataBossTeronogor);
    uint32 expectedMask = 0;
    for (size_t step = 0; step < AuchindounBosses.size(); ++step)
    {
        auto const* native = sDungeonEncounterStore.LookupEntry(AuchindounEncounters[step]);
        Require(native && native->MapID == AuchindounMap, "The client encounter belongs to the wrong map");
        Creature* boss = nullptr;
        switch (step)
        {
            case 0: boss = &kaathar; break;
            case 1: boss = kaathar.SummonCreature(BossNyami, g_PositionNyamiSpawn, TEMPSUMMON_MANUAL_DESPAWN); break;
            case 2: boss = controller.SummonCreature(BossAzaakel, controller.GetPosition(), TEMPSUMMON_MANUAL_DESPAWN); break;
            case 3: boss = &teronogor; break;
        }
        Require(boss && boss->GetEntry() == AuchindounBosses[step] && boss->IsAIEnabled && boss->IsAlive(),
            "The original boss template or AI is missing");
        Move(player, boss->GetPosition());
        Require(player.InSamePhase(boss), "The original boss was still outside the player's phase");
        boss->LowerPlayerDamageReq(boss->GetHealth());
        if (step == 3 && petFinisher)
        {
            LootPet pet(player, map);
            pet.*Access(CoinPetOwner{}) = true;
            pet.Kill(boss, false);
        }
        else
            player.Kill(boss, false);
        Require(!boss->IsAlive(), "The original boss failed to die through the native dispatcher");
        expectedMask |= 1U << native->Bit;
        Require(instance->GetCompletedEncounterMask() == (fixed ? expectedMask : 0), "Native boss death produced the wrong Auchindoun encounter bits");
        if (step != 3)
            Require(sLFGMgr->GetState(party, random) == lfg::LFG_STATE_DUNGEON && !player.GetItemCount(Coin),
                "A prior encounter finished the dungeon early");
    }
    Tick(player, 200);
    bool const completed = sLFGMgr->GetState(party, random) == lfg::LFG_STATE_FINISHED_DUNGEON;
    Require(completed == fixed, "The native fourth encounter must determine LFG completion");
    if (fixed && difficulty == DIFFICULTY_HEROIC)
        CheckIncrease(0, player);
    else
        Require(!player.GetItemCount(Coin), "The uncompleted or non-Heroic dungeon gave coins");
    if (fixed)
        Require(player.IsQuestDFRewarded(difficulty == DIFFICULTY_HEROIC ? 37333 : 37335), "The ordinary Dungeon Finder reward was absent");
    std::cout << (fixed ? "PASS" : "EXPECTED COUNTERFACTUAL") << " Auchindoun LFG map=" << AuchindounMap
        << " difficulty=" << uint32(difficulty) << " credited mask=" << instance->GetCompletedEncounterMask() << " coins=" << player.GetItemCount(Coin) << '\n';
}

void CheckAuchindounFinder()
{
    auto const* migration = std::getenv("LEGION_AUCHINDOUN_ENCOUNTERS_MIGRATION");
    LoadAuchindounFinder(migration);
    Map city(0, 320, 0, DIFFICULTY_NONE);
    CheckAuchindoun(city, 6601991, RACE_HUMAN, DIFFICULTY_HEROIC, 845, 789, migration != nullptr, false);
    if (migration)
    {
        CheckAuchindoun(city, 6601992, RACE_ORC, DIFFICULTY_HEROIC, 845, 789, true, true);
        CheckAuchindoun(city, 6601996, RACE_HUMAN, DIFFICULTY_NORMAL, 820, 788, true, false);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAuchindounFinder, false); }
