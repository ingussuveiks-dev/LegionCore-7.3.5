#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#undef BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "AreaTriggerData.h"
#include "DraenorNumismatics.h"
#include "GameTime.h"
#include "GroupMgr.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "ItemEnchantmentMgr.h"
#include "LFGMgr.h"
#include "LFGScripts.h"
#include "MapInstanced.h"
#include "PlayerDefines.h"
#include <span>

void AddSC_instance_skyreach();
void AddSC_instance_eye_of_azshara();
void AddSC_instance_violet_hold_legion();
void AddSC_boss_fel_lord_betrug();

namespace GameTime { extern time_t GameTime; }

struct CoinResetClock
{
    using Type = time_t World::*;
    friend Type Access(CoinResetClock);
};
template struct FixtureAccess<CoinResetClock, &World::m_NextDailyQuestReset>;

struct CoinProposal
{
    using Type = void (lfg::LFGMgr::*)(lfg::LfgProposal const&);
    friend Type Access(CoinProposal);
};
template struct FixtureAccess<CoinProposal, &lfg::LFGMgr::MakeNewGroup>;

struct CoinSelection
{
    using Type = void (lfg::LFGMgr::*)(ObjectGuid, lfg::LfgDungeonSet const&, uint32);
    friend Type Access(CoinSelection);
};
template struct FixtureAccess<CoinSelection, &lfg::LFGMgr::SetSelectedDungeons>;

struct CoinQueueState
{
    using Type = void (lfg::LFGMgr::*)(ObjectGuid, lfg::LfgState, uint32);
    friend Type Access(CoinQueueState);
};
template struct FixtureAccess<CoinQueueState, &lfg::LFGMgr::SetState>;

struct CoinLoadReceipt
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(CoinLoadReceipt);
};
template struct FixtureAccess<CoinLoadReceipt, &Player::_LoadLootCooldown>;

struct CoinPetOwner
{
    using Type = bool Unit::*;
    friend Type Access(CoinPetOwner);
};
template struct FixtureAccess<CoinPetOwner, &Unit::m_ControlledByPlayer>;

struct CoinMailId
{
    using Type = uint32 ObjectMgr::*;
    friend Type Access(CoinMailId);
};
template struct FixtureAccess<CoinMailId, &ObjectMgr::_mailId>;

namespace
{
using namespace DraenorNumismatics;
constexpr uint32 CuratorAlliance = 6294, CuratorHorde = 6566;
constexpr uint64 AllianceSpawn = 82048, HordeSpawn = 135693;
constexpr std::array<uint32, 4> AllianceLine{38345, 38394, 38396, 38402};
constexpr std::array<uint32, 4> HordeLine{38346, 38395, 38397, 38404};
constexpr std::array<uint32, 4> RequiredCoins{5, 10, 25, 50};
constexpr std::array<uint32, 4> UpgradeItems{122338, 122340, 122339, 122341};
constexpr std::array<uint32, 4> SkyreachBosses{75964, 76141, 76143, 76266};
constexpr std::array<uint32, 5> EyeBosses{91784, 91789, 91797, 91808, 96028};
constexpr std::array<uint32, 1> VioletBosses{102446};

struct Run
{
    uint32 MapId, DungeonId, RandomId, FirstReward;
    uint8 Level;
    Difficulty Mode;
    std::span<uint32 const> Bosses;
};

Run const Skyreach{1209, 780, DraenorRandomHeroic, 37333, 100, DIFFICULTY_HEROIC, SkyreachBosses};
Run const Eye{1456, 1175, LegionRandomHeroic, 42897, 110, DIFFICULTY_HEROIC, EyeBosses};
Run const Violet{1544, 1209, LegionRandomHeroic, 42897, 110, DIFFICULTY_HEROIC, VioletBosses};
Run const NormalSkyreach{1209, 779, 788, 0, 100, DIFFICULTY_NORMAL, SkyreachBosses};

void LoadNumismatics()
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The coin probe requires an isolated character schema");
    GameTime::UpdateGameTimers();
    sWorld->*Access(CoinResetClock{}) = GameTime::GetGameTime() + DAY;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos,
        " WHERE ID IN(37333,37334,37335,37336,38306,38344,38345,38346,38394,38395,38396,38397,38402,38404,42897,42899,42915,42916,44584)");
    LoadBarrensQuests(sql.c_str(), 19);
    for (uint32 id : {37333, 37334, 37335, 37336, 42897, 42899, 42915, 42916, 44584})
    {
        auto flags = WorldDatabase.PQuery("SELECT SpecialFlags FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(flags), "Missing native Dungeon Finder quest flags");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(flags->Fetch()[0].GetUInt32());
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(82048,135693) OR "
        "(map IN(1209,1456,1544) AND id IN(75964,76141,76143,76266,91784,91789,91797,91808,96028,102446))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(38345,38346,38394,38395,38396,38397,38402,38404)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(38345,38346,38394,38395,38396,38397,38402,38404)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map IN(1209,1456,1544)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters "
        "WHERE entry IN(1698,1699,1700,1701,1810,1811,1812,1813,1814,1855,1856)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(75964,76141,76143,76266,91784,91789,91797,91808,96028,102446)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE lfg_dungeon_rewards SELECT * FROM legion_world.lfg_dungeon_rewards WHERE dungeonId IN(788,789,1046,1175)");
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
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->SetOptions(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER);
    sLFGMgr->LoadLFGDungeons(true);
    sLFGMgr->LoadRewards();
    sObjectMgr->LoadInstanceEncounters();
    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    new lfg::LFGGroupScript();
    AddSC_instance_skyreach();
    AddSC_instance_eye_of_azshara();
    AddSC_instance_violet_hold_legion();
    AddSC_boss_fel_lord_betrug();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660199000);
    sObjectMgr->*Access(CoinMailId{}) = 6601990;
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1209, {}}, {1456, {}}, {1544, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void Visit(LootPlayer& player, Map& destination, Position const& location)
{
    if (player.GetMapRef().isValid())
        player.GetMapRef().unlink();
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&destination);
    player.Relocate(location);
    player.GetSession()->SetMap(&destination);
    destination.LoadGrid(location.GetPositionX(), location.GetPositionY());
    destination.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    player.Unit::AddToWorld();
    player.GetMapRef().link(&destination, &player);
    player.UpdateObjectVisibility(true);
}

Position Location(CreatureData const& data)
{
    return {data.posX, data.posY, data.posZ, data.orientation};
}

Creature& Curator(Map& city, uint8 race)
{
    uint64 spawn = race == RACE_ORC ? HordeSpawn : AllianceSpawn;
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement, "Missing original heirloom curator placement");
    city.LoadGrid(placement->posX, placement->posY);
    auto* actor = city.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, race == RACE_ORC ? CuratorHorde : CuratorAlliance, spawn));
    Require(actor && actor->IsAlive(), "The original curator did not publish");
    return *actor;
}

void AdvanceDay()
{
    auto& reset = sWorld->*Access(CoinResetClock{});
    GameTime::GameTime = reset + 1;
    reset += DAY;
}

struct RunMember
{
    LootPlayer* Player;
    uint32 Selection;
    bool OtherInstance = false;
};

void CompleteRun(Map& city, Run const& run, std::initializer_list<RunMember> members, bool petFinisher = false)
{
    static uint32 instanceId = 6609900;
    MapInstanced parent(run.MapId, 320);
    InstanceMap dungeon(run.MapId, 320, ++instanceId, run.Mode, &parent);
    InstanceMap other(run.MapId, 320, ++instanceId, run.Mode, &parent);
    struct ReturnToCity
    {
        Map& City;
        std::initializer_list<RunMember> Members;
        Run const& Route;
        ~ReturnToCity()
        {
            if (auto* party = Members.begin()->Player->GetGroup())
                party->Disband();
            for (auto const& member : Members)
            {
                member.Player->UnbindInstance(Route.MapId, Route.Mode, true);
                if (member.Player->GetMap() != &City)
                    Visit(*member.Player, City, Curator(City, member.Player->getRace()).GetPosition());
            }
        }
    } returnToCity{city, members, run};
    dungeon.CreateInstanceData(nullptr);
    Require(dungeon.GetInstanceScript() && sInstanceSaveMgr->AddInstanceSave(run.MapId, dungeon.GetInstanceId(), run.Mode, 0, {}, 0, true, true),
        "The native dungeon instance script or instance save did not load");
    auto const* selected = sLFGMgr->GetLFGDungeon(run.DungeonId);
    Require(selected && selected->random_id == run.RandomId && selected->difficulty == run.Mode,
        "Native dungeon pool or difficulty did not match");
    Position const entrance{selected->x, selected->y, selected->z, selected->o};
    lfg::LfgProposal proposal(run.DungeonId);
    proposal.leader = members.begin()->Player->GetGUID();
    proposal.queueId = run.RandomId;
    for (auto const& member : members)
    {
        LootPlayer& player = *member.Player;
        player.SetLevel(run.Level);
        Visit(player, member.OtherInstance ? other : dungeon, entrance);
        auto guid = player.GetGUID();
        (sLFGMgr->*Access(CoinSelection{}))(guid, {member.Selection}, run.RandomId);
        (sLFGMgr->*Access(CoinQueueState{}))(guid, lfg::LFG_STATE_DUNGEON, run.RandomId);
        auto& accepted = proposal.players[guid];
        accepted.role = guid == proposal.leader ? lfg::PLAYER_ROLE_TANK : lfg::PLAYER_ROLE_DAMAGE;
        accepted.accept = lfg::LFG_ANSWER_AGREE;
    }

    (sLFGMgr->*Access(CoinProposal{}))(proposal);
    LootPlayer& owner = *members.begin()->Player;
    auto* party = owner.GetGroup();
    Require(party && party->isLFGGroup(), "Accepted proposal did not create its native LFG party");
    ObjectGuid const partyGuid = party->GetGUID();

#ifndef NUMISMATICS_BASELINE
    for (auto const& member : members)
    {
        auto guid = member.Player->GetGUID();
        bool const random = run.Mode == DIFFICULTY_HEROIC && member.Selection == run.RandomId;
        uint16 const expectedQueue = random ? run.RandomId : 0;
        auto row = CharacterDatabase.PQuery("SELECT lfgRandomQueue FROM group_member WHERE guid=%u AND memberGuid=" UI64FMTD,
            party->GetDbStoreId(), guid.GetCounter());
        auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while ((!row || row->Fetch()[0].GetUInt16() != expectedQueue) && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            row = CharacterDatabase.PQuery("SELECT lfgRandomQueue FROM group_member WHERE guid=%u AND memberGuid=" UI64FMTD,
                party->GetDbStoreId(), guid.GetCounter());
        }
        if (!row || row->Fetch()[0].GetUInt16() != expectedQueue)
            std::cout << "POINT persistence dungeon=" << run.DungeonId << " member=" << guid.GetCounter() << " selection=" << member.Selection
                << " expected=" << expectedQueue << " saved=" << (row ? int(row->Fetch()[0].GetUInt16()) : -1) << '\n';
        Require(row && row->Fetch()[0].GetUInt16() == expectedQueue, "Pending group member random queue was not persisted");
        auto const prior = sLFGMgr->GetSelectedDungeons(guid, run.RandomId);
        sLFGMgr->SetupGroupMember(guid, partyGuid);
        if (!sLFGMgr->GetSelectedDungeons(guid, run.RandomId).count(random ? run.RandomId : run.DungeonId))
            std::cout << "POINT login dungeon=" << run.DungeonId << " member=" << guid.GetCounter() << " selection=" << member.Selection
                << " before=" << (prior.empty() ? 0 : *prior.begin()) << " queue=" << sLFGMgr->GetQueueId(partyGuid) << '\n';
        Require(sLFGMgr->GetSelectedDungeons(guid, run.RandomId).count(random ? run.RandomId : run.DungeonId),
            "Same-server LFG login did not preserve the authentic queue selection");
        (sLFGMgr->*Access(CoinSelection{}))(guid, {}, run.RandomId);
        sLFGMgr->SetupGroupMember(guid, partyGuid, row->Fetch()[0].GetUInt16());
        Require(sLFGMgr->GetSelectedDungeons(guid, run.RandomId).count(random ? run.RandomId : run.DungeonId),
            "LFG restart receipt did not restore the genuine queue selection");
    }
#endif

    for (uint32 entry : run.Bosses)
    {
        auto spawn = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=%u AND id=%u ORDER BY guid LIMIT 1", run.MapId, entry);
        Require(bool(spawn), "Matching original dungeon boss was not found");
        auto const guid = spawn->Fetch()[0].GetUInt64();
        auto const* placement = sObjectMgr->GetCreatureData(guid);
        Require(placement, "Missing original dungeon boss placement");
        dungeon.LoadGrid(placement->posX, placement->posY);
        Move(owner, Location(*placement));
        Creature* actor = owner.FindNearestCreature(entry, 20.0f);
        Require(actor && actor->GetDBTableGUIDLow() == guid && actor->IsDungeonBoss(), "Original dungeon encounter actor did not publish");
        actor->LowerPlayerDamageReq(actor->GetHealth());
        if (petFinisher && entry == run.Bosses.back())
        {
            LootPet pet(owner, dungeon);
            pet.*Access(CoinPetOwner{}) = true;
            pet.Kill(actor, false);
        }
        else
            owner.Kill(actor, false);
        Require(!actor->IsAlive(), "Configured dungeon boss did not die through the native kill path");
        if (entry != run.Bosses.back())
            Require(sLFGMgr->GetState(partyGuid, run.RandomId) != lfg::LFG_STATE_FINISHED_DUNGEON, "An earlier encounter ended the dungeon");
    }

    if (sLFGMgr->GetState(partyGuid, run.RandomId) != lfg::LFG_STATE_FINISHED_DUNGEON)
        std::cout << "POINT dungeon=" << run.DungeonId << " mask=" << dungeon.GetInstanceScript()->GetCompletedEncounterMask()
            << " party=" << sLFGMgr->GetDungeon(partyGuid) << " members=" << dungeon.GetPlayers().getSize() << '\n';
    Require(sLFGMgr->GetState(partyGuid, run.RandomId) == lfg::LFG_STATE_FINISHED_DUNGEON, "Actual encounters did not complete the LFG queue");
#ifdef NUMISMATICS_BASELINE
    sLFGMgr->FinishDungeon(partyGuid, run.DungeonId);
#else
    sLFGMgr->FinishDungeon(partyGuid, run.DungeonId, &dungeon);
#endif
    for (auto const& member : members)
        Tick(*member.Player, 200);
}

void CheckIncrease(uint32 prior, Player& player)
{
    auto const current = player.GetItemCount(Coin);
    Require(current >= prior + 3 && current <= prior + 7, "Awarded coins were outside the daily amount");
}

void FillCoinBags(Player& player)
{
    for (unsigned count = 0; count < 200; ++count)
    {
        ItemPosCountVec destinations;
        auto const result = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, 25, 1);
        if (result == EQUIP_ERR_INV_FULL)
            return;
        Require(result == EQUIP_ERR_OK && player.StoreNewItem(destinations, 25, true), "Cannot fill real inventory");
    }
    throw std::runtime_error("Coin mailbox fixture did not fill the backpack");
}

void CheckDeliveryReceipt(Player& player)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_PLAYER_LOOTCOOLDOWN);
    statement->setUInt64(0, player.GetGUIDLow());
    PreparedQueryResult result;
    auto callback = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out reading the real persisted coin receipt");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Require(bool(result), "Missing native character cooldown result");
    auto saved = CharacterDatabase.PQuery("SELECT respawnTime FROM character_loot_cooldown WHERE guid=" UI64FMTD
        " AND entry=%u AND type=%u AND difficultyID=%u", player.GetGUIDLow(), DailyRewardSpell, uint32(TYPE_SPELL), uint32(DIFFICULTY_NONE));
    Require(saved && saved->Fetch()[0].GetUInt32() == uint32(sWorld->GetNextDailyQuestsResetTime()),
        "The delivered coin batch did not save its cooldown for the correct quest daily reset");
    player.ResetLootCooldown();
    Require(!player.IsPlayerLootCooldown(DailyRewardSpell, TYPE_SPELL, DIFFICULTY_NONE), "Fixture could not clear the in-memory receipt");
    (player.*Access(CoinLoadReceipt{}))(std::move(result));
}

void ClearIncidentalDungeonLoot(Player& player)
{
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
        if (auto* item = player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            uint32 const entry = item->GetEntry();
            if (entry != Coin && std::find(UpgradeItems.begin(), UpgradeItems.end(), entry) == UpgradeItems.end())
                player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
        }
}

void FinishLine(Map& city, LootPlayer& player, Creature& curator, Run const& run, std::array<uint32, 4> const& quests)
{
    for (size_t stage = 0; stage < quests.size(); ++stage)
    {
        uint32 const quest = quests[stage];
        if (!player.IsActiveQuest(quest))
            Accept(player, curator, quest);
        Require(player.IsActiveQuest(quest), "The curator did not offer the next authentic stage");
        for (size_t remaining = 20; player.GetItemCount(Coin) < RequiredCoins[stage] && remaining; --remaining)
        {
            AdvanceDay();
            uint32 const before = player.GetItemCount(Coin);
            CompleteRun(city, run, {{&player, run.RandomId}});
            CheckIncrease(before, player);
            ClearIncidentalDungeonLoot(player);
        }
        uint32 const before = player.GetItemCount(Coin);
        Require(before >= RequiredCoins[stage] && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
            "The delivered coins did not complete the actual quest objective");
        auto const* info = sQuestDataStore->GetQuestTemplate(quest);
        Require(player.CanRewardQuest(info, uint32(0), false), "The original curator failed its reward admission");
        Reward(player, curator, quest);
        std::cout << "POINT curator quest=" << quest << " coins=" << before << "->" << player.GetItemCount(Coin)
            << " reward=" << player.GetItemCount(UpgradeItems[stage]) << '\n';
        Require(player.GetQuestRewardStatus(quest) && player.GetItemCount(Coin) == before - RequiredCoins[stage] &&
            player.GetItemCount(UpgradeItems[stage]) == 1, "The original curator did not consume the exact quantity or grant the native upgrade");
    }
}

void CheckCoins()
{
    LoadNumismatics();
    Map city(0, 320, 0, DIFFICULTY_NONE);
    auto& krom = Curator(city, RACE_HUMAN);
    auto& estelle = Curator(city, RACE_ORC);
    LootPlayer alliance(KeepSession(city, "Coin collector Alliance"), city, 6601991, krom.GetPosition());
    LootPlayer horde(KeepSession(city, "Coin collector Horde"), city, 6601992, estelle.GetPosition());
    LootPlayer ineligible(KeepSession(city, "Coin observer"), city, 6601996, krom.GetPosition());
    LootPlayer late(KeepSession(city, "Coin collector in other instance"), city, 6601997, krom.GetPosition());
    struct Detach
    {
        std::initializer_list<LootPlayer*> Players;
        ~Detach()
        {
            for (auto* player : Players)
            {
                if (player->GetMapRef().isValid())
                    player->GetMapRef().unlink();
                player->GetSession()->SetPlayer(nullptr);
            }
        }
    } detach{{&alliance, &horde, &ineligible, &late}};
    for (auto* player : detach.Players)
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    }
    for (auto* player : {&alliance, &horde, &late})
    {
        bool const isHorde = player == &horde;
        player->SetLevel(100);
        player->SetRewardedQuest(isHorde ? 38306 : 38344);
        Accept(*player, isHorde ? estelle : krom, isHorde ? HordeQuest : AllianceQuest);
        Require(player->IsActiveQuest(isHorde ? HordeQuest : AllianceQuest), "The earned notebook did not open its collector quest");
    }

#ifdef NUMISMATICS_BASELINE
    CompleteRun(city, Skyreach, {{&alliance, Skyreach.RandomId}});
    Require(alliance.IsQuestDFRewarded(Skyreach.FirstReward) && !alliance.GetItemCount(Coin),
        "Expected the original completed Heroic run to lack its coin reward");
    Require(alliance.AddItem(Coin, 7), "The baseline collector could not load its already-owned coin checkpoint");
    Reward(alliance, krom, AllianceQuest);
    Require(alliance.GetQuestRewardStatus(AllianceQuest) && alliance.GetItemCount(Coin) == 7,
        "Expected the original collector payment to spare the required coins");
    std::cout << "EXPECTED COUNTERFACTUAL the genuine Heroic gave no coins and the collector kept an existing payment\n";
#else
    CompleteRun(city, NormalSkyreach, {{&alliance, NormalSkyreach.RandomId}});
    CompleteRun(city, Skyreach, {{&alliance, Skyreach.DungeonId}});
    Require(!alliance.GetItemCount(Coin), "A Normal or specific Heroic queue issued coins");

    CompleteRun(city, Skyreach, {{&alliance, Skyreach.RandomId}, {&ineligible, Skyreach.RandomId}, {&late, Skyreach.RandomId, true}}, true);
    CheckIncrease(0, alliance);
    Require(!ineligible.GetItemCount(Coin) && !late.GetItemCount(Coin), "A player without the quest or in a different copy of the map received coins");
    Require(alliance.IsQuestDFRewarded(Skyreach.FirstReward), "The original first Heroic reward did not run");
    auto const first = alliance.GetItemCount(Coin);
    CompleteRun(city, Eye, {{&alliance, Eye.RandomId}});
    Require(alliance.GetItemCount(Coin) == first && alliance.IsQuestDFRewarded(Eye.FirstReward),
        "Two qualifying queues in one day duplicated coins or suppressed the original Legion reward");

    CheckDeliveryReceipt(alliance);
    Require(alliance.IsPlayerLootCooldown(DailyRewardSpell, TYPE_SPELL, DIFFICULTY_NONE),
        "The persisted receipt did not reload through the native character loader");
    alliance.ResetLootCooldown(true);
    CompleteRun(city, Skyreach, {{&alliance, Skyreach.RandomId}});
    Require(alliance.GetItemCount(Coin) == first, "A weekly instance reset cancelled the active coin receipt");

    FillCoinBags(late);
    CompleteRun(city, Skyreach, {{&late, Skyreach.RandomId}});
    Require(!late.GetItemCount(Coin), "Full-bag delivery mutated carried inventory");
    CheckDeliveryReceipt(late);
    auto mail = CharacterDatabase.PQuery("SELECT COUNT(*),COALESCE(SUM(i.count),0) FROM mail_items m JOIN item_instance i "
        "ON i.guid=m.item_guid JOIN mail d ON d.id=m.mail_id WHERE d.sender=34337 AND i.itemEntry=%u AND m.receiver=" UI64FMTD,
        Coin, late.GetGUIDLow());
    Require(mail && mail->Fetch()[0].GetUInt32() == 1 && mail->Fetch()[1].GetUInt32() >= 3 && mail->Fetch()[1].GetUInt32() <= 7,
        "The Postmaster did not own exactly one full daily coin stack");
    std::cout << "PASS normal, specific, ineligible and different-instance guards; native repeat and first rewards, restart receipt and full bags\n";

    if (alliance.GetQuestStatus(AllianceQuest) != QUEST_STATUS_COMPLETE)
    {
        AdvanceDay();
        CompleteRun(city, Skyreach, {{&alliance, Skyreach.RandomId}});
    }
    Require(alliance.GetQuestStatus(AllianceQuest) == QUEST_STATUS_COMPLETE, "The first collection should have enough coins before the Violet Hold run");
    AdvanceDay();
    auto const pendingTurnIn = alliance.GetItemCount(Coin);
    CompleteRun(city, Violet, {{&alliance, Violet.RandomId}}, true);
    CheckIncrease(pendingTurnIn, alliance);
    std::cout << "PASS native Fel Lord Betrug finish while Numismatics is complete and waiting for turn-in\n";

    FinishLine(city, alliance, krom, Skyreach, AllianceLine);
    FinishLine(city, horde, estelle, Eye, HordeLine);
    AdvanceDay();
    auto const afterFinal = horde.GetItemCount(Coin);
    CompleteRun(city, Eye, {{&horde, Eye.RandomId}});
    CheckIncrease(afterFinal, horde);
    std::cout << "PASS eight heirloom upgrade turn-ins and exact coin consumption, retained daily source after the final reward\n";
#endif
}
}

#ifndef NUMISMATICS_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCoins, false); }
#endif
