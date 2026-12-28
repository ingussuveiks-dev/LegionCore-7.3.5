#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "../../src/server/scripts/Draenor/IronDocks/iron_docks.h"
#include <fstream>

void AddSC_instance_iron_docks();
void AddSC_boss_fleshrender_nokgar();
void AddSC_boss_grimrail_enforcers();
void AddSC_boss_oshir();
void AddSC_boss_skulloc();

namespace
{
constexpr uint32 DocksMap = 1195;
constexpr uint32 Nokgar = 81305;
constexpr uint32 NokgarBit = 1u << 1;
constexpr uint32 EnforcerBit = 1u;
constexpr uint32 OshirBit = 1u << 2;
constexpr uint32 SkullocBit = 1u << 3;

void LoadDocks(char const* migration)
{
    Require(bool(CharacterDatabase.Query("SELECT 1 WHERE DATABASE() = 'fixture_char'")), "Expected isolated Iron Docks character schema");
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
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1195");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry IN(1748,1749,1750,1754)");
    auto privateTable = WorldDatabase.Query("SHOW CREATE TABLE instance_encounters");
    Require(privateTable && privateTable->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Encounter changes require the temporary table");
    if (migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "Missing staged Iron Docks encounter migration");
        std::string contents((std::istreambuf_iterator<char>(input)), {});
        for (unsigned repeat = 0; repeat < 2; ++repeat)
        {
            std::istringstream statements(contents);
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
            auto receipt = WorldDatabase.Query("SELECT COUNT(*) FROM instance_encounters WHERE entry IN(1748,1754) AND creditType=2");
            Require(receipt && receipt->Fetch()[0].GetUInt32() == 2, "Expected two precise group encounter bindings after each run");
        }
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(82048,135693) OR "
        "(map=1195 AND id IN(81305,80805,80808,80816,79852,83612,83613,83616,84215))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(81305,80816,79852,83612)");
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
    AddSC_instance_iron_docks();
    AddSC_boss_fleshrender_nokgar();
    AddSC_boss_grimrail_enforcers();
    AddSC_boss_oshir();
    AddSC_boss_skulloc();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660199000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {DocksMap, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);

    for (auto [encounter, bit] : {std::pair{1748u, EnforcerBit}, {1749u, NokgarBit}, {1750u, OshirBit}, {1754u, SkullocBit}})
    {
        auto const* native = sDungeonEncounterStore.LookupEntry(encounter);
        Require(native && native->MapID == DocksMap && (1u << native->Bit) == bit, "Incorrect native Iron Docks encounter metadata");
    }
}

void KillDocksActor(LootPlayer& player, uint32 entry, uint64 spawn, bool petFinisher = false)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == DocksMap, "Missing original Iron Docks placement");
    player.GetMap()->LoadGrid(placement->posX, placement->posY);
    Move(player, Location(*placement));
    auto* actor = player.FindNearestCreature(entry, 20.0f);
    Require(actor && actor->GetDBTableGUIDLow() == spawn && actor->IsAIEnabled, "Missing original live Iron Docks actor or AI");
    actor->LowerPlayerDamageReq(actor->GetHealth());
    if (petFinisher)
    {
        LootPet pet(player, *player.GetMap());
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(actor, false);
    }
    else
        player.Kill(actor, false);
    Require(!actor->IsAlive(), "Original Iron Docks actor did not die through the native dispatcher");
}

void CheckDocks(Map& city, uint64 guid, uint8 race, bool heroic, bool fixed, bool reversed,
    void (*checkReward)(LootPlayer&, InstanceMap&, ObjectGuid) = nullptr)
{
    Difficulty const mode = heroic ? DIFFICULTY_HEROIC : DIFFICULTY_NORMAL;
    uint32 const assigned = heroic ? 857 : 821;
    uint32 const random = heroic ? 789 : 788;
    MapInstanced parent(DocksMap, 320);
    InstanceMap map(DocksMap, 320, uint32(guid + 9000), mode, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(DocksMap, map.GetInstanceId(), mode, 0, {}, 0, true, true);
    Require(save, "Missing private Iron Docks instance save");
    map.CreateInstanceData(save);
    auto* instance = map.GetInstanceScript();
    Require(instance, "Missing original Iron Docks instance script");

    auto& curator = Curator(city, race);
    LootPlayer player(KeepSession(city, "Iron Docks participant"), city, guid, curator.GetPosition());
    struct Detach
    {
        LootPlayer& Player;
        Difficulty Mode;
        ~Detach()
        {
            if (auto* party = Player.GetGroup())
                party->Disband();
            Player.UnbindInstance(DocksMap, Mode, true);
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
    Require(entry && entry->map == DocksMap && entry->difficulty == mode && entry->random_id == random, "Incorrect native Iron Docks queue");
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
        Require(instance->GetCompletedEncounterMask() == mask, "The native Iron Docks encounter mask changed at the wrong step");
        Require((sLFGMgr->GetState(party, random) == lfg::LFG_STATE_FINISHED_DUNGEON) == finished,
            "The native Dungeon Finder result changed at the wrong step");
        Require(player.IsQuestDFRewarded(heroic ? 37333 : 37335) == finished, "The standard reward changed at the wrong step");
    };

    KillDocksActor(player, Nokgar, 255472);
    expect(NokgarBit, false);
    KillDocksActor(player, reversed ? NPC_NEESA_NOX : NPC_AHRIOK_DUGRU, reversed ? 255787 : 255788);
    expect(NokgarBit, false);
    KillDocksActor(player, NPC_MAKOGG_EMBERBLADE, 255786);
    expect(NokgarBit, false);
    KillDocksActor(player, reversed ? NPC_AHRIOK_DUGRU : NPC_NEESA_NOX, reversed ? 255788 : 255787, heroic);
    uint32 const expected = NokgarBit | (fixed ? EnforcerBit : 0);
    Require(instance->GetBossState(DATA_G_ENFORCERS) == DONE, "The three native Enforcers did not complete their scripted encounter");
    expect(expected, false);

    KillDocksActor(player, NPC_OSHIR, 255627);
    expect(expected | OshirBit, false);
    KillDocksActor(player, reversed ? NPC_ZOGGOSH : NPC_SKULLOC, reversed ? 255508 : 255573);
    if (!fixed)
    {
        expect(expected | OshirBit | SkullocBit, true);
        Require(instance->GetBossState(DATA_SKULLOC) != DONE, "Counterfactual did not finish before all bosses went down");
        std::cout << "EXPECTED COUNTERFACTUAL Skulloc alone completed Dungeon Finder while both ship officers were alive\n";
        return;
    }
    expect(expected | OshirBit, false);
    KillDocksActor(player, NPC_KORAMAR, 255598);
    expect(expected | OshirBit, false);
    KillDocksActor(player, reversed ? NPC_SKULLOC : NPC_ZOGGOSH, reversed ? 255573 : 255508, heroic);
    expect(expected | OshirBit | SkullocBit, true);
    Require(instance->GetBossState(DATA_SKULLOC) == DONE && save->GetCompletedEncounterMask() == 15,
        "The real last officer did not persist the complete encounter mask");
    if (heroic)
        CheckIncrease(0, player);
    else
        Require(!player.GetItemCount(Coin), "Normal completion should keep the standard reward without Heroic coins");
    if (checkReward)
        checkReward(player, map, party);
    std::cout << "PASS all four Iron Docks encounters, standard reward and expected coins=" << player.GetItemCount(Coin)
        << " difficulty=" << uint32(mode) << '\n';
}

void CheckIronDocksFinder()
{
    auto const* migration = std::getenv("LEGION_IRON_DOCKS_MIGRATION");
    LoadDocks(migration);
    Map city(0, 320, 0, DIFFICULTY_NONE);
    CheckDocks(city, 6601991, RACE_HUMAN, true, migration != nullptr, false);
    if (migration)
    {
        CheckDocks(city, 6601992, RACE_ORC, true, true, true);
        CheckDocks(city, 6601996, RACE_HUMAN, false, true, true);

        MapInstanced parent(DocksMap, 320);
        InstanceMap reloaded(DocksMap, 320, 6610997, DIFFICULTY_HEROIC, &parent);
        auto* save = sInstanceSaveMgr->AddInstanceSave(DocksMap, reloaded.GetInstanceId(), DIFFICULTY_HEROIC,
            NokgarBit | OshirBit | SkullocBit, "I D 3 3 3 0 3 0 3 0 3 123 456", 0, true, true);
        Require(save, "Missing pre-fix private save");
        reloaded.CreateInstanceData(save);
        auto* instance = reloaded.GetInstanceScript();
        Require(instance, "Missing Iron Docks script on re-entry");
        if (instance->GetCompletedEncounterMask() != (NokgarBit | EnforcerBit | OshirBit))
            throw std::runtime_error("Re-entry produced encounter mask " + std::to_string(instance->GetCompletedEncounterMask()) +
                " from saved data " + save->GetData() + " with loaded state " + instance->GetSaveData());
        Require(instance->GetData(DATA_CAPTAIN_TEXT_1) == DONE && instance->GetData(DATA_CAPTAIN_TEXT_6) == DONE,
            "Re-entry lost the old authored dialogue flags");
        Require(instance->GetSaveData() == "I D 3 3 3 0 3 0 3 0 3 ", "The instance save did not serialize exactly its five dialogue flags");
        std::cout << "PASS pre-fix saved instance restores legitimate Enforcers and clears premature Skulloc credit\n";
    }
}
}

#ifndef IRON_DOCKS_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckIronDocksFinder, false); }
#endif
