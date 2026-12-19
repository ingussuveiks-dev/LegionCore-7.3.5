#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "ConditionMgr.h"
#include "GarrisonMap.h"
#include "../../src/server/scripts/Draenor/TheEverbloom/the_everbloom.h"
#include <fstream>

void AddSC_instance_the_everbloom();
void AddSC_boss_witherbark();
void AddSC_boss_ancient_protectors();
void AddSC_boss_archmage_sol();
void AddSC_boss_yalnu();

namespace
{
constexpr uint32 EverbloomMap = 1279;
constexpr uint32 Witherbark = 81522;
constexpr uint32 Sol = 82682;

struct GarrisonOffer
{
    uint32 Map, Quest, Giver, Receiver;
    uint64 GiverSpawn, ReceiverSpawn;
    uint8 Race;
};

constexpr GarrisonOffer Frostwall{1153, 37786, 91195, 78487, 25300920, 261202, RACE_ORC};
constexpr GarrisonOffer Lunarfall{1159, 37790, 89763, 81492, 261386, 261387, RACE_HUMAN};

void LoadEverbloom(char const* migration)
{
    Require(bool(CharacterDatabase.Query("SELECT 1 WHERE DATABASE() = 'fixture_char'")), "Expected isolated Everbloom character schema");
    GameTime::UpdateGameTimers();
    sWorld->*Access(CoinResetClock{}) = GameTime::GetGameTime() + DAY;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37333,37334,37335,37336,37786,37790,38306,38344,38345,38346)");
    LoadBarrensQuests(sql.c_str(), 10);
    for (uint32 id : {37333, 37334, 37335, 37336, 37786, 37790})
    {
        auto flags = WorldDatabase.PQuery("SELECT SpecialFlags FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(flags), "Missing actual instance or garrison quest flags");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(flags->Fetch()[0].GetUInt32());
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1279");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry IN(1746,1751,1752,1756,1757)");
    auto privateTable = WorldDatabase.Query("SHOW CREATE TABLE instance_encounters");
    Require(privateTable && privateTable->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Encounter changes require the temporary table");
    if (migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "Missing staged Everbloom encounter migration");
        std::string contents((std::istreambuf_iterator<char>(input)), {});
        for (unsigned repeat = 0; repeat < 2; ++repeat)
        {
            std::istringstream statements(contents);
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
            auto receipt = WorldDatabase.Query("SELECT COUNT(*) FROM instance_encounters WHERE entry=1752 AND creditType=2 AND creditEntry=83894");
            Require(receipt && receipt->Fetch()[0].GetUInt32() == 1, "Expected one required council binding after each migration run");
        }
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(37786,37790)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(82048,135693,25300920,261202,261386,261387) OR "
        "(map=1279 AND id IN(81522,82682,83892,83893,83894,83846))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(81522,82682,83894,83846)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE lfg_dungeon_rewards SELECT * FROM legion_world.lfg_dungeon_rewards WHERE dungeonId IN(788,789)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37786,37790,38345,38346)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37786,37790,38345,38346)");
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
    sConditionMgr->LoadConditions();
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
    AddSC_instance_the_everbloom();
    AddSC_boss_witherbark();
    AddSC_boss_ancient_protectors();
    AddSC_boss_archmage_sol();
    AddSC_boss_yalnu();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660199000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1116, {}}, {1153, {}}, {1159, {}}, {EverbloomMap, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);

    for (auto [encounter, bit] : {std::pair{1746u, 0u}, {1751u, 1u}, {1752u, 2u}, {1756u, 3u}, {1757u, 4u}})
    {
        auto const* native = sDungeonEncounterStore.LookupEntry(encounter);
        Require(native && native->MapID == EverbloomMap && native->Bit == bit, "Incorrect native Everbloom encounter metadata");
    }
}

Creature& OriginalActor(LootPlayer& player, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == player.GetMapId(), "Missing original Everbloom route actor placement");
    player.GetMap()->LoadGrid(placement->posX, placement->posY);
    Move(player, Location(*placement));
    auto* actor = player.FindNearestCreature(entry, 20.0f);
    if (!actor || actor->GetDBTableGUIDLow() != spawn)
        throw std::runtime_error("Failed to publish original Everbloom route actor " + std::to_string(entry));
    return *actor;
}

void KillEverbloomBoss(LootPlayer& player, uint32 entry, uint64 spawn, bool petFinisher = false)
{
    Creature& boss = OriginalActor(player, entry, spawn);
    Require(boss.IsAIEnabled, "Expected original Everbloom boss AI");
    boss.LowerPlayerDamageReq(boss.GetHealth());
    if (petFinisher)
    {
        LootPet pet(player, *player.GetMap());
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(&boss, false);
    }
    else
        player.Kill(&boss, false);
    Require(!boss.IsAlive(), "Original Everbloom actor did not die through the native dispatcher");
}

void CheckEverbloom(Map& city, GarrisonOffer const& offer, uint64 guid, bool heroic, bool fixed, bool reversed)
{
    Difficulty const mode = heroic ? DIFFICULTY_HEROIC : DIFFICULTY_NORMAL;
    uint32 const assigned = heroic ? 866 : 824;
    uint32 const random = heroic ? 789 : 788;
    MapInstanced parent(EverbloomMap, 320);
    InstanceMap map(EverbloomMap, 320, uint32(guid + 9200), mode, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(EverbloomMap, map.GetInstanceId(), mode, 0, {}, 0, true, true);
    Require(save, "Missing private Everbloom instance save");
    map.CreateInstanceData(save);
    auto* instance = map.GetInstanceScript();
    Require(instance, "Missing original Everbloom instance script");

    MapInstanced garrisonParent(offer.Map, 320);
    GarrisonMap garrison(offer.Map, 320, uint32(guid), &garrisonParent, ObjectGuid::Create<HighGuid::Player>(guid));
    auto const* origin = sObjectMgr->GetCreatureData(offer.GiverSpawn);
    Require(origin, "Missing actual garrison giver placement");
    garrison.LoadGrid(origin->posX, origin->posY);
    LootPlayer player(KeepSession(garrison, "Everbloom participant"), garrison, guid, Location(*origin));
    struct Detach
    {
        LootPlayer& Player;
        Difficulty Mode;
        ~Detach()
        {
            if (auto* party = Player.GetGroup())
                party->Disband();
            Player.UnbindInstance(EverbloomMap, Mode, true);
            if (Player.GetMapRef().isValid())
                Player.GetMapRef().unlink();
            Player.GetSession()->SetPlayer(nullptr);
        }
    } detach{player, mode};
    PrepareVisitor(player, offer.Race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    auto& giver = OriginalActor(player, offer.Giver, offer.GiverSpawn);
    Accept(player, giver, offer.Quest);
    Require(player.IsActiveQuest(offer.Quest), "The native Everbloom garrison offer did not accept");

    bool const horde = offer.Race == RACE_ORC;
    auto& curator = Curator(city, offer.Race);
    Visit(player, city, curator.GetPosition());
    player.SetRewardedQuest(horde ? 38306 : 38344);
    Accept(player, curator, horde ? HordeQuest : AllianceQuest);
    Require(player.IsActiveQuest(horde ? HordeQuest : AllianceQuest), "The original Numismatics quest did not accept");

    auto const* entry = sLFGMgr->GetLFGDungeon(assigned);
    Require(entry && entry->map == EverbloomMap && entry->difficulty == mode && entry->random_id == random, "Incorrect native Everbloom queue");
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
        Tick(player, 250);
        Require(instance->GetCompletedEncounterMask() == mask, "The native Everbloom encounter mask changed at the wrong step");
        Require((sLFGMgr->GetState(party, random) == lfg::LFG_STATE_FINISHED_DUNGEON) == finished,
            "The native Dungeon Finder result changed at the wrong step");
        Require(player.IsQuestDFRewarded(heroic ? 37333 : 37335) == finished, "The standard reward changed at the wrong step");
    };

    KillEverbloomBoss(player, Witherbark, 260071);
    expect(1, false);
    if (fixed)
    {
        KillEverbloomBoss(player, reversed ? NPC_LIFE_WARDEN_GOLA : NPC_DULHU, reversed ? 260149 : 260160);
        expect(1, false);
        KillEverbloomBoss(player, NPC_EARTHSHAPER_TELU, 260167);
        expect(1, false);
        KillEverbloomBoss(player, reversed ? NPC_DULHU : NPC_LIFE_WARDEN_GOLA, reversed ? 260160 : 260149, heroic);
        Require(instance->GetBossState(DATA_PROTECTORS) == DONE, "The last Ancient Protector did not complete the encounter");
        expect(5, false);
    }
    KillEverbloomBoss(player, Sol, 260059);
    expect(fixed ? 7 : 3, false);
    KillEverbloomBoss(player, NPC_YALNU, 261083, heroic);
    expect(fixed ? 15 : 11, true);
    Require(player.GetQuestStatus(offer.Quest) == QUEST_STATUS_COMPLETE, "The original Yalnu death did not complete the garrison quest");
    if (heroic)
        CheckIncrease(0, player);
    else
        Require(!player.GetItemCount(Coin), "Normal completion should keep the standard reward without Heroic coins");

    auto const* destination = sObjectMgr->GetCreatureData(offer.ReceiverSpawn);
    Require(destination, "Missing original Everbloom garrison receiver");
    Visit(player, garrison, Location(*destination));
    auto& receiver = OriginalActor(player, offer.Receiver, offer.ReceiverSpawn);
    uint32 const startingResources = player.GetCurrency(824);
    Reward(player, receiver, offer.Quest);
    Require(!player.IsActiveQuest(offer.Quest) && player.GetCurrency(824) == startingResources + 175,
        "The original garrison turn-in did not pay its 175 resources");
    if (fixed)
        std::cout << "PASS Everbloom council and final Dungeon Finder reward with the real garrison quest " << offer.Quest
            << " at difficulty=" << uint32(mode) << '\n';
    else
        std::cout << "EXPECTED COUNTERFACTUAL Dungeon Finder paid without any Ancient Protector deaths; original garrison quest was already functional\n";
}

void CheckEverbloomFinder()
{
    auto const* migration = std::getenv("LEGION_EVERBLOOM_MIGRATION");
    LoadEverbloom(migration);
    Map city(0, 320, 0, DIFFICULTY_NONE);
    CheckEverbloom(city, Frostwall, 6601991, true, migration != nullptr, false);
    if (migration)
    {
        CheckEverbloom(city, Lunarfall, 6601992, true, true, true);
        CheckEverbloom(city, Frostwall, 6601996, false, true, true);

        MapInstanced parent(EverbloomMap, 320);
        InstanceMap reloaded(EverbloomMap, 320, 6611197, DIFFICULTY_HEROIC, &parent);
        auto* save = sInstanceSaveMgr->AddInstanceSave(EverbloomMap, reloaded.GetInstanceId(), DIFFICULTY_HEROIC, 1, "E B 3 3 0 0 0 ", 0, true, true);
        Require(save, "Missing pre-fix private Everbloom save");
        reloaded.CreateInstanceData(save);
        auto* instance = reloaded.GetInstanceScript();
        Require(instance && instance->GetBossState(DATA_PROTECTORS) == DONE && instance->GetCompletedEncounterMask() == 5,
            "Re-entry lost the genuine old Protectors victory");
        std::cout << "PASS old Everbloom save restores only the actual Protectors encounter bit\n";
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEverbloomFinder, false); }
