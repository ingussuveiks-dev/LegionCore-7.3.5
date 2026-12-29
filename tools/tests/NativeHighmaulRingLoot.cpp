#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "GarrisonMgr.h"
#include "GroupMgr.h"
#include <fstream>

void AddSC_instance_highmaul();
void AddSC_boss_koragh();
void AddSC_boss_imperator_margok();
void AddSC_boss_kargath_bladefist();
void AddSC_boss_the_butcher();
void AddSC_boss_brackenspore();
void AddSC_boss_tectus();
void AddSC_boss_twin_ogron();

struct HighmaulWeeklyResetTag { using Type = time_t World::*; friend Type Access(HighmaulWeeklyResetTag); };
template struct FixtureAccess<HighmaulWeeklyResetTag, &World::m_NextInstanceWeeklyReset>;
struct HighmaulSaveLootTag { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(HighmaulSaveLootTag); };
template struct FixtureAccess<HighmaulSaveLootTag, &Player::_SaveLootCooldown>;
struct HighmaulMissionRewardsTag { using Type = void (GarrisonMgr::*)(); friend Type Access(HighmaulMissionRewardsTag); };
template struct FixtureAccess<HighmaulMissionRewardsTag, &GarrisonMgr::LoadMissionsRewards>;

namespace
{
constexpr uint32 Empire = 35997, Legacy = 35998, Upgrade = 36004, Scrying = 36005, LaterOffer = 39022;
constexpr uint32 Tome = 115288, Sigil = 115289, Stone = 115280;
constexpr uint32 Talador = 1116, Highmaul = 1228, Khadgar = 83823, KhadgarSpawn = 14620011;
constexpr std::array<Difficulty, 4> Difficulties{DIFFICULTY_NORMAL_RAID, DIFFICULTY_HEROIC_RAID,
    DIFFICULTY_MYTHIC_RAID, DIFFICULTY_LFR_RAID};
constexpr std::array Bosses{std::tuple{79015u, 500739u, Tome}, std::tuple{77428u, 500871u, Sigil}};

struct RaidVisit
{
    InstanceMap& Raid;
    Map& Tower;
    Position Return;
    std::span<LootPlayer*> Players;

    void Leave()
    {
        for (auto* player : Players)
            if (player->GetMap() == &Raid)
            {
                Visit(*player, Tower, Return);
                player->UnbindInstance(Raid.GetId(), Raid.GetDifficultyID());
            }
    }

    ~RaidVisit() { Leave(); }
};

void ApplyHighmaulMigration(char const* path)
{
    std::ifstream input(path);
    Require(bool(input), "Missing staged Highmaul ring migration");
    std::string statement((std::istreambuf_iterator<char>(input)), {});
    for (auto part = statement.find(';'); part != std::string::npos; part = statement.find(';'))
    {
        WorldDatabase.DirectExecute(statement.substr(0, part).c_str());
        statement.erase(0, part + 1);
    }
}

void LoadHighmaulRing(char const* update, bool allBosses = false, char const* stoneUpdate = nullptr, bool clusterRoll = false)
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35997,35998,36004,36005,39022)");
    LoadBarrensQuests(sql.c_str(), 5);
    auto links = WorldDatabase.Query("SELECT ID,PrevQuestID,NextQuestID FROM quest_template_addon WHERE ID IN(35997,35998,36004,36005,39022)");
    Require(links && links->GetRowCount() == 5, "Missing original Highmaul ring links");
    do
    {
        auto* row = links->Fetch();
        if (row[1].GetInt32())
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(row[0].GetUInt32()))->prevQuests.push_back(row[1].GetInt32());
        if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(row[2].GetUInt32())))
            next->prevQuests.push_back(row[0].GetInt32());
    } while (links->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(allBosses ?
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,500080,500338,500367,500642,500722,500723,500739,500871)" :
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,500739,500871)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1228");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters "
        "WHERE creditEntry IN(77404,77428,78237,78238,78491,78714,78948,79015)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35997,35998,36005)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(35997,35998,36005)");
    WorldDatabase.DirectExecute(allBosses ?
        "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(77404,77428,78237,78238,78491,78714,78948,79015)" :
        "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(79015,77428)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(35997,35998,36005)");
    if (update)
    {
        for (auto const* name : {"creature_loot_template", "conditions"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Highmaul update requires isolated temporary tables");
        }
        ApplyHighmaulMigration(update);
    }
    if (stoneUpdate)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE creature_loot_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Stone update requires isolated creature loot");
        ApplyHighmaulMigration(stoneUpdate);
        auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Item IN(115280,115981) AND QuestRequired=1 AND LootMode=23");
        Require(rows && rows->Fetch()[0].GetUInt32() == 15, "The seven encounter loot tables are incomplete");
        if (clusterRoll)
        {
            // Exercise the alternate real item through native corpse loot without depending on the random roll.
            WorldDatabase.DirectExecute("DELETE FROM creature_loot_template WHERE Item=115280 AND Entry<>77428 AND GroupId=2");
            WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=115981 AND GroupId=2");
        }
    }
    if (allBosses)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=231770");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_loot_template SELECT * FROM legion_world.spell_loot_template WHERE Entry IN(115981,170648)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_highmaul();
    AddSC_boss_koragh();
    AddSC_boss_imperator_margok();
    if (allBosses)
    {
        AddSC_boss_kargath_bladefist();
        AddSC_boss_the_butcher();
        AddSC_boss_brackenspore();
        AddSC_boss_tectus();
        AddSC_boss_twin_ogron();
    }
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadInstanceTemplate();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPersonalLootTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (update)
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
    sObjectMgr->LoadInstanceEncounters();
    LootIdSet loot;
    LootTemplates_Creature.LoadAndCollectLootIds(loot);
    if (allBosses)
    {
        sObjectMgr->LoadPageTexts();
        sObjectMgr->LoadGameObjectTemplate();
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
        LootTemplates_Spell.LoadAndCollectLootIds(loot);
        (sGarrisonMgr.*Access(HighmaulMissionRewardsTag{}))();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Player, allBosses ? 360120 : 360050);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, KhadgarSpawn + 64);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(KhadgarSpawn + 1);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(359970000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Talador, {}}, {Highmaul, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void PrepareHighmaul(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
}

bool ContainsQuestLoot(LootPlayer& player, Creature& boss, uint32 item, bool take = false, bool fullBags = false)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = boss.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    bool found = false;
    if (player.GetLootGUID() == boss.GetGUID())
    {
        for (auto* loot : {&boss.loot, player.GetPersonalLoot(boss.GetGUID())})
        {
            if (!loot)
                continue;
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [item](auto const& entry) { return entry.Loot.ItemID == item; });
            if (slot == response.Items.end())
                continue;
            found = true;
            if (!take)
                break;

            uint32 const before = player.GetItemCount(item);
            WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
            request.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
            if (fullBags)
            {
                FillCoinBags(player);
                player.GetSession()->HandleAutostoreLootItemOpcode(request);
                Require(player.GetItemCount(item) == before, "A full backpack received the Highmaul quest item");
                player.GetSession()->DoLootRelease(boss.GetGUID());
                player.DestroyItemCount(25, player.GetItemCount(25), true);
                Require(ContainsQuestLoot(player, boss, item, true), "Reopening the original corpse after clearing bags lost the quest drop");
                return true;
            }
            player.GetSession()->HandleAutostoreLootItemOpcode(request);
            player.GetSession()->HandleAutostoreLootItemOpcode(request);
            if (player.GetItemCount(item) != before + slot->Quantity)
                std::cerr << "Loot slot " << unsigned(slot->LootListID) << " from " << boss.GetEntry() <<
                    " advertised " << slot->Quantity << " of item " << item << " to a player with " << before <<
                    " but the final count is " << player.GetItemCount(item) << ". Active group roll slot: " <<
                    bool(player.GetGroup() && player.GetGroup()->isRolledSlot(slot->LootListID - 1)) << std::endl;
            Require(player.GetItemCount(item) == before + slot->Quantity, "The real Highmaul corpse did not deliver the rolled quest item quantity exactly once");
            auto const* stored = player.GetItemByEntry(item, true);
            Require(stored, "The stored quest item could not be inspected in the recipient's inventory");
            Require(!stored->HasFlag(ITEM_FIELD_DYNAMIC_FLAGS, ITEM_FLAG_BOP_TRADEABLE),
                "A personal quest drop was made tradable through the raid eligibility list");
            break;
        }
        player.GetSession()->DoLootRelease(boss.GetGUID());
    }
    return found;
}

void ReloadSavedRaidLockouts(Player& player)
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE(),@@port");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char" && schema->Fetch()[1].GetUInt32() != 3306,
        "Raid lockout persistence requires the isolated character database");

    auto transaction = CharacterDatabase.BeginTransaction();
    (player.*Access(HighmaulSaveLootTag{}))(transaction);
    auto commit = CharacterDatabase.AsyncCommitTransaction(transaction);
    bool saved = false;
    commit.AfterComplete([&saved](bool success) { saved = success; });
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!commit.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out saving the weekly raid encounters");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Require(saved, "The native raid loot receipt did not save");

    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_PLAYER_LOOTCOOLDOWN);
    statement->setUInt64(0, player.GetGUIDLow());
    PreparedQueryResult result;
    auto read = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&result](PreparedQueryResult rows) { result = std::move(rows); });
    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!read.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out reloading the weekly raid encounters");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Require(bool(result), "The native login query did not find the raid loot receipts");
    player.ResetLootCooldown();
    (player.*Access(CoinLoadReceipt{}))(std::move(result));
}

void CheckSavedHighmaulLockout(Player& player, Difficulty mode)
{
    ReloadSavedRaidLockouts(player);
    // Test the boundary on the fixture clock and restore it before the alternate-difficulty kill.
    struct RestoreClock
    {
        time_t Original = GameTime::GameTime;
        ~RestoreClock() { GameTime::GameTime = Original; }
    } restoreClock;
    time_t const reset = sWorld->getNextInstanceWeeklyReset();
    for (auto const& [entry, spawn, item] : Bosses)
    {
        GameTime::GameTime = reset - 1;
        Require(player.IsPlayerLootCooldown(entry, TYPE_CREATURE, mode), "A saved Highmaul receipt expired before reset");
        GameTime::GameTime = reset;
        Require(!player.IsPlayerLootCooldown(entry, TYPE_CREATURE, mode), "A saved Highmaul receipt remained locked through reset");
    }
}

void CheckHighmaulBaseline()
{
    LoadHighmaulRing(nullptr);
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing Zangarra Khadgar placement");
    Map tower(Talador, 326, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "Zangarra Khadgar is missing");
    LootPlayer traveler(KeepSession(tower, "Highmaul ring recipient"), tower, 359971, khadgar->GetPosition());
    LootPlayer observer(KeepSession(tower, "Highmaul quest prerequisites"), tower, 359972, khadgar->GetPosition());
    PrepareHighmaul(traveler, RACE_HUMAN);
    PrepareHighmaul(observer, RACE_ORC);
    Accept(observer, *khadgar, Empire);
    Accept(observer, *khadgar, Legacy);
    Require(!observer.IsActiveQuest(Empire) && observer.IsActiveQuest(Legacy), "Unexpected original Highmaul admission");
    observer.SetRewardedQuest(Empire);
    Accept(observer, *khadgar, Scrying);
    Require(observer.IsActiveQuest(Scrying), "Original Scrying Game unexpectedly required both paid quests");
    traveler.SetRewardedQuest(Upgrade);
    Accept(traveler, *khadgar, Empire);
    Accept(traveler, *khadgar, Legacy);
    Require(traveler.IsActiveQuest(Empire) && traveler.IsActiveQuest(Legacy), "Power Unleashed did not admit the original Highmaul quests");

    MapInstanced host(Highmaul, 326);
    InstanceMap raid(Highmaul, 326, 35997001, DIFFICULTY_NORMAL_RAID, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(Highmaul, raid.GetInstanceId(), DIFFICULTY_NORMAL_RAID, 0, {}, 0, true, true);
    Require(save, "Missing Highmaul instance save");
    raid.CreateInstanceData(save);
    std::array<LootPlayer*, 1> players{&traveler};
    RaidVisit visit{raid, tower, khadgar->GetPosition(), players};
    for (auto const& [entry, spawn, item] : Bosses)
    {
        auto const* data = sObjectMgr->GetCreatureData(spawn);
        Require(data, "Missing the original Highmaul boss placement");
        Visit(traveler, raid, Location(*data));
        auto* boss = traveler.FindNearestCreature(entry, 10.0f);
        Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == spawn, "The original boss and AI did not publish");
        boss->SetLootRecipient(&traveler);
        boss->LowerPlayerDamageReq(boss->GetHealth());
        traveler.Kill(boss, false);
        Require(!boss->IsAlive() && !traveler.HasItemCount(item) && !ContainsQuestLoot(traveler, *boss, item) &&
            !ContainsQuestLoot(traveler, *boss, Stone), "Original Highmaul unexpectedly had its legendary quest loot");
        Visit(traveler, tower, khadgar->GetPosition());
    }
    traveler.UnbindInstance(Highmaul, DIFFICULTY_NORMAL_RAID);
    Require(traveler.GetQuestStatus(Empire) == QUEST_STATUS_INCOMPLETE && traveler.GetQuestStatus(Legacy) == QUEST_STATUS_INCOMPLETE,
        "Original quest objectives advanced without the real items");
    std::cout << "EXPECTED COUNTERFACTUAL original Highmaul bosses did not produce the ring quest loot; Legacy and Scrying opened early\n";
}

void CheckRaidMode(Map& tower, Creature& khadgar, size_t modeIndex)
{
    auto const difficulty = Difficulties[modeIndex];
    uint32 const characterId = 359980 + 4 * modeIndex;
    LootPlayer traveler(KeepSession(tower, "Highmaul first-kill recipient"), tower, characterId, khadgar.GetPosition());
    LootPlayer member(KeepSession(tower, "Highmaul first-kill raid member"), tower, characterId + 1, khadgar.GetPosition());
    LootPlayer late(KeepSession(tower, "Highmaul raid member accepting after the kill"), tower, characterId + 2, khadgar.GetPosition());
    LootPlayer outsider(KeepSession(tower, "Highmaul outsider with an active quest"), tower, characterId + 3, khadgar.GetPosition());
    for (auto* player : {&traveler, &member, &late, &outsider})
        PrepareHighmaul(*player, modeIndex % 2 ? RACE_ORC : RACE_HUMAN);

    Accept(late, khadgar, Empire);
    Accept(late, khadgar, Legacy);
    Require(!late.IsActiveQuest(Empire) && !late.IsActiveQuest(Legacy), "A raid quest opened before a genuine ring handoff");
    for (auto* player : {&traveler, &member, &outsider})
    {
        player->SetRewardedQuest(modeIndex % 2 ? LaterOffer : Upgrade);
        Accept(*player, khadgar, Empire);
        Accept(*player, khadgar, Legacy);
        Require(player->IsActiveQuest(Empire) && player->IsActiveQuest(Legacy), "The two raid quests did not open together after the correct handoff");
    }

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(characterId, 0);
    sGroupMgr->AddGroup(&party);
    party.ConvertToRaid(false);
    party.SetLootMethod(PERSONAL_LOOT);
    struct Detach
    {
        Group& Party;
        std::array<LootPlayer*, 3> Members;
        ~Detach()
        {
            for (auto* player : Members)
                player->SetGroup(nullptr, 0);
            sGroupMgr->RemoveGroup(&Party);
        }
    } detach{party, {&traveler, &member, &late}};
    for (auto* player : detach.Members)
    {
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

    MapInstanced host(Highmaul, 326);
    auto const otherMode = Difficulties[(modeIndex + 1) % Difficulties.size()];
    for (auto const mode : {difficulty, otherMode})
    {
        bool const first = mode == difficulty;
        auto const instance = characterId * 100 + mode;
        InstanceMap raid(Highmaul, 326, instance, mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(Highmaul, instance, mode, 0, {}, 0, true, true);
        Require(save, "Missing private raid save");
        raid.CreateInstanceData(save);
        std::array<LootPlayer*, 4> players{&traveler, &member, &late, &outsider};
        RaidVisit visit{raid, tower, khadgar.GetPosition(), players};
        for (auto const& [entry, spawn, item] : Bosses)
        {
            auto const* placement = sObjectMgr->GetCreatureData(spawn);
            Require(placement, "Missing the original Highmaul boss placement");
            for (auto* player : players)
                Visit(*player, raid, Location(*placement));
            auto* boss = traveler.FindNearestCreature(entry, 10.0f);
            Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == spawn, "The original Highmaul boss and AI did not publish");
            boss->SetLootRecipient(&traveler);
            boss->LowerPlayerDamageReq(boss->GetHealth());
            if (entry == 79015)
            {
                LootPet pet(traveler, raid);
                pet.*Access(CoinPetOwner{}) = true;
                Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &traveler, "Missing native pet ownership");
                pet.Kill(boss, false);
            }
            else
                traveler.Kill(boss, false);

            Require(!boss->IsAlive(), "The Highmaul encounter did not reach actual boss death");
            Require(!ContainsQuestLoot(outsider, *boss, item), "An untapped visitor received raid quest loot");
            Require(!ContainsQuestLoot(late, *boss, item), "A pre-accept or already saved raid member received quest loot");
            if (!first)
                continue;

            Require(!traveler.GetItemCount(item) && !member.GetItemCount(item), "The encounter bypassed native inventory loot");
            Require(!ContainsQuestLoot(traveler, *boss, item == Tome ? Sigil : Tome), "The Highmaul boss produced the other boss's item");
            Require(ContainsQuestLoot(traveler, *boss, item, true, true), "Missing first-kill loot, including full-bag retry");
            Require(ContainsQuestLoot(member, *boss, item, true), "The first looter consumed the other raid member's quest item");
            Require(traveler.IsPlayerLootCooldown(entry, TYPE_CREATURE, mode) && late.IsPlayerLootCooldown(entry, TYPE_CREATURE, mode) &&
                !outsider.IsPlayerLootCooldown(entry, TYPE_CREATURE, mode), "The weekly kill receipt did not follow actual raid eligibility");
        }
        visit.Leave();
        if (first)
        {
            CheckSavedHighmaulLockout(late, mode);
            late.SetRewardedQuest(Upgrade);
            Accept(late, khadgar, Empire);
            Require(late.IsActiveQuest(Empire), "A valid later quest acceptance was denied");
        }
    }

    for (auto* player : {&traveler, &member})
    {
        Require(player->GetQuestStatus(Empire) == QUEST_STATUS_COMPLETE, "The two real items did not complete Empire's Fall");
        auto reward = [&](uint32 quest) {
            WorldPackets::Quest::QuestGiverChooseReward request{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
            request.QuestGiverGUID = khadgar.GetGUID();
            request.QuestID = quest;
            request.ItemChoiceID = 0;
            player->GetSession()->HandleQuestGiverChooseReward(request);
        };
        uint32 const first = player == &traveler ? Empire : Legacy;
        uint32 const second = first == Empire ? Legacy : Empire;
        Require(player->AddItem(Stone, 124), "Could not seed the independent Legacy reward test");
        reward(Legacy);
        Require(!player->GetQuestRewardStatus(Legacy) && player->GetItemCount(Stone) == 124, "Legacy accepted fewer than 125 stones");
        Require(player->AddItem(Stone, 1) && player->GetQuestStatus(Legacy) == QUEST_STATUS_COMPLETE,
            "125 stones did not complete the original Legacy objective");
        reward(first);
        Accept(*player, khadgar, Scrying);
        Require(!player->IsActiveQuest(Scrying), "One Highmaul turn-in opened The Scrying Game");
        reward(second);
        Require(player->GetQuestRewardStatus(Empire) && !player->GetItemCount(Tome) && !player->GetItemCount(Sigil),
            "Native Khadgar turn-in did not consume both quest items");
        Require(player->GetQuestRewardStatus(Legacy) && !player->GetItemCount(Stone), "Native Legacy turn-in did not consume the 125 stones");
        Accept(*player, khadgar, Scrying);
        Require(player->IsActiveQuest(Scrying), "Both rewarded Highmaul quests did not open The Scrying Game");
    }
    Require(!late.GetItemCount(Tome) && !late.GetItemCount(Sigil), "Changing raid difficulty reopened the same weekly encounter quest loot");
    std::cout << "PASS Highmaul difficulty " << unsigned(difficulty) << " exact bosses, corpse reopen, saved weekly rekill and Khadgar turn-in\n";
}

void CheckHighmaul()
{
    auto const* update = std::getenv("LEGION_HIGHMAUL_RING_UPDATE");
    if (!update)
    {
        CheckHighmaulBaseline();
        return;
    }
    auto const* stone = std::getenv("LEGION_HIGHMAUL_STONE_UPDATE");
    LoadHighmaulRing(update, false, stone && *stone ? stone : nullptr);
    (*sWorld).*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing Zangarra Khadgar placement");
    Map tower(Talador, 326, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "Zangarra Khadgar is missing");
    for (size_t mode = 0; mode < Difficulties.size(); ++mode)
        CheckRaidMode(tower, *khadgar, mode);
}
}

#ifndef HIGHMAUL_RING_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHighmaul, false); }
#endif
