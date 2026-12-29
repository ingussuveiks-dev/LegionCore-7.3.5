#define main RetainedHighmaulRingMain
#include "NativeHighmaulRingLoot.cpp"
#undef main
#include "SmartScriptMgr.h"

void AddSC_instance_blackrock_foundry();

namespace
{
constexpr uint32 FoundryMap = 1205, HeartQuest = 36009, KirinTor = 36007;
constexpr uint32 FurnaceHeart = 76806, FurnaceHeartSpawn = 501883, QuestHeart = 115479;
constexpr uint32 FoundryRuneQuest = 36013, FoundryRuneItem = 115510;

void LoadFoundryCatalog()
{
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_blackrock_foundry();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPersonalLootTemplate();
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
    sObjectMgr->LoadInstanceEncounters();
    sSmartScriptMgr->LoadSmartAIFromDB();
    LootIdSet loot;
    LootTemplates_Creature.LoadAndCollectLootIds(loot);
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360240);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, KhadgarSpawn + 64);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(KhadgarSpawn + 1);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(360090000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Talador, {}}, {FoundryMap, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void LoadFoundryRunesForBoss(char const* update, uint32 quest, uint32 boss)
{
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(36007,%u,36013)", quest);
    for (auto const* name : {"quest_template", "quest_template_addon", "creature_loot_template"})
    {
        auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Foundry rune migration requires isolated tables");
    }
    WorldDatabase.DirectExecute("DELETE FROM creature_loot_template WHERE Item=115510");
    ApplyHighmaulMigration(update);
    WorldDatabase.DirectPExecute("DELETE FROM creature_loot_template WHERE Item=115510 AND Entry<>%u", boss);
    auto row = WorldDatabase.PQuery("SELECT COUNT(*) FROM creature_loot_template WHERE Entry=%u AND Item=115510 AND QuestRequired=1 AND LootMode=23", boss);
    Require(row && row->Fetch()[0].GetUInt64() == 1, "The original Foundry boss rune row was not loaded");
}

void LoadFoundryHeart(char const* update)
{
    auto const* runes = std::getenv("LEGION_FOUNDRY_HEART_RUNES_UPDATE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,501883)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1205");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE creditEntry=76806");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36009,36013)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(36009,36013)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(76806,7680600,7680601,7680602)");
    // Both variants start from the original scoped loot, even after release.
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(76806,76809) AND NOT (Entry=76806 AND Item=115479)");
    if (update)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE creature_loot_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Foundry candidate requires a private loot table");
        ApplyHighmaulMigration(update);
        auto row = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Entry=76806 AND Item=115479 AND QuestRequired=1 AND LootMode=23");
        Require(row && row->Fetch()[0].GetUInt64() == 1, "The native Foundry loot fixture did not load the candidate row");
    }
    if (runes)
    {
        Require(update, "Testing the shared Furnace receipt requires the released heart drop");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(36007,36009,36013)");
        LoadFoundryRunesForBoss(runes, HeartQuest, FurnaceHeart);
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, runes ? " WHERE ID IN(36007,36009,36013)" : " WHERE ID IN(36007,36009)");
    LoadBarrensQuests(sql.c_str(), runes ? 3 : 2);
    LoadFoundryCatalog();
}

struct FoundryVisit
{
    InstanceMap& Raid;
    Map& Tower;
    Position Return;
    std::span<LootPlayer*> Players;

    ~FoundryVisit()
    {
        for (auto* player : Players)
            if (player->GetMap() == &Raid)
            {
                Visit(*player, Tower, Return);
                player->UnbindInstance(FoundryMap, Raid.GetDifficultyID());
            }
    }
};

struct FoundryParty
{
    Group Party;
    std::array<LootPlayer*, 3> Members;

    explicit FoundryParty(std::array<LootPlayer*, 3> members) : Members(members)
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Members.front()->GetGUIDLow(), 0);
        sGroupMgr->AddGroup(&Party);
        Party.ConvertToRaid(false);
        Party.SetLootMethod(PERSONAL_LOOT);
        for (auto* player : Members)
        {
            player->SetGroup(&Party, 0);
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
        }
    }

    ~FoundryParty()
    {
        for (auto* player : Members)
            player->SetGroup(nullptr, 0);
        sGroupMgr->RemoveGroup(&Party);
    }
};

Creature* DefeatFurnaceHeart(InstanceMap& raid, LootPlayer& traveler, std::span<LootPlayer*> players, bool petKill)
{
    auto const* placement = sObjectMgr->GetCreatureData(FurnaceHeartSpawn);
    Require(placement, "Missing original Blast Furnace elemental placement");
    for (auto* player : players)
        Visit(*player, raid, Location(*placement));
    auto* boss = traveler.FindNearestCreature(FurnaceHeart, 10.f);
    Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == FurnaceHeartSpawn &&
        !ContainsQuestLoot(traveler, *boss, QuestHeart), "The original Heart of the Mountain was missing or gave loot while alive");
    boss->AI()->UpdateAI(10);
    traveler.CombatStart(boss);
    boss->AddThreat(&traveler, 1.f);
    Require(boss->isInCombat(), "The final phase fixture did not enter native raid combat");
    boss->AI()->SetData(3, 3);
    for (unsigned tick = 0; tick < 12; ++tick)
        boss->AI()->UpdateAI(10);
    Require(!boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE), "The native final phase did not release the Heart of the Mountain");
    Require(traveler.IsAlive(), "The raid fixture attacker did not survive the phase transition");
    boss->SetLootRecipient(&traveler);
    boss->LowerPlayerDamageReq(boss->GetHealth());
    if (petKill)
    {
        LootPet pet(traveler, raid);
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(boss, false);
    }
    else
        traveler.Kill(boss, false);
    Require(!boss->IsAlive(), "The real Furnace elemental survived the fixture kill");
    for (auto* player : players)
        player->UpdatePosition(boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ(), boss->GetOrientation());
    return boss;
}

void CheckHeartMode(Map& tower, Creature& khadgar, size_t index, bool fixed, bool lockoutBaseline = false)
{
    Difficulty const mode = Difficulties[index];
    bool const checkLockout = std::getenv("LEGION_FOUNDRY_HEART_RUNES_UPDATE");
    sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
    uint32 const playerId = 360200 + 4 * index;
    LootPlayer traveler(KeepSession(tower, "Furnace Heart recipient"), tower, playerId, khadgar.GetPosition());
    LootPlayer member(KeepSession(tower, "Furnace Heart raid member"), tower, playerId + 1, khadgar.GetPosition());
    LootPlayer late(KeepSession(tower, "Furnace Heart no quest"), tower, playerId + 2, khadgar.GetPosition());
    LootPlayer outsider(KeepSession(tower, "Furnace Heart outsider"), tower, playerId + 3, khadgar.GetPosition());
    std::array<LootPlayer*, 4> players{&traveler, &member, &late, &outsider};
    for (auto* player : players)
    {
        PrepareHighmaul(*player, index % 2 ? RACE_ORC : RACE_HUMAN);
        // The entire raid is represented by four test players. Give the
        // attacker a health pool that can absorb the final phase's first hit.
        player->SetMaxHealth(100000000);
        player->SetHealth(100000000);
        Accept(*player, khadgar, HeartQuest);
        Require(!player->IsActiveQuest(HeartQuest), "The Foundry quest opened before Khadgar rewarded the Kirin Tor upgrade");
        if (player != &late)
        {
            player->SetRewardedQuest(KirinTor);
            Accept(*player, khadgar, HeartQuest);
            Require(player->IsActiveQuest(HeartQuest), "The original Khadgar did not offer Heart of the Fury");
        }
    }

    FoundryParty party({&traveler, &member, &late});
    if (checkLockout)
    {
        Accept(traveler, khadgar, FoundryRuneQuest);
        Require(traveler.IsActiveQuest(FoundryRuneQuest), "The shared receipt test requires the original rune quest");
    }

    MapInstanced host(FoundryMap, 325);
    {
        InstanceMap raid(FoundryMap, 325, playerId * 100 + mode, mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
        Require(save, "Missing private Foundry raid save");
        raid.CreateInstanceData(save);
        FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
        auto* boss = DefeatFurnaceHeart(raid, traveler, std::span{players}.first(3), index % 2);
        Visit(outsider, raid, boss->GetPosition());
        Require(traveler.IsAlive() && member.IsAlive(), "The raid fixture's looters did not survive the encounter death");
        Require(!boss->IsAlive() && !ContainsQuestLoot(outsider, *boss, QuestHeart) && !ContainsQuestLoot(late, *boss, QuestHeart),
            "The boss survived or a foreign or unquested player got the quest heart");
        for (auto* player : {&traveler, &member})
        {
            bool const found = ContainsQuestLoot(*player, *boss, QuestHeart, fixed, fixed && player == &member);
            if (found != fixed)
            {
                WorldPackets::Loot::LootResponse response;
                boss->loot.BuildLootResponse(response, player, ALL_PERMISSION);
                WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
                open.Unit = boss->GetGUID();
                player->GetSession()->HandleLootUnit(open);
                std::cout << "POINT Furnace packet opened=" << (player->GetLootGUID() == boss->GetGUID()) <<
                    " alive=" << player->IsAlive() << " health=" << player->GetHealth() <<
                    " vehicle or creature=" << open.Unit.IsCreatureOrVehicle() << " creature=" << open.Unit.IsCreature() <<
                    " in range=" << boss->IsWithinDistInMap(player, LOOT_DISTANCE) <<
                    " target=" << boss->CanTargetQuestObject(player) <<
                    " map lookup=" << (player->GetMap()->GetCreature(open.Unit) == boss) << " items=";
                for (auto const& entry : response.Items)
                    std::cout << entry.Loot.ItemID << ',';
                std::cout << '\n';
                auto const* personal = player->GetPersonalLoot(boss->GetGUID());
                std::cout << "POINT failed Furnace loot mode=" << unsigned(mode) << " boss loot id=" << boss->GetCreatureTemplate()->lootid <<
                    " second raider=" << (player == &member) << " personal=" << bool(personal) << " public quest entries=" << boss->loot.quest_items.size() <<
                    " personal quest entries=" << (personal ? personal->quest_items.size() : 0) <<
                    " requested item=" << player->HasQuestForItem(QuestHeart) << " tapped=" << boss->isTappedBy(player) <<
                    " first player's items=" << traveler.GetItemCount(QuestHeart) << " distance=" << boss->GetDistance(player) <<
                    " recipient=" << bool(boss->GetLootRecipient()) << " quest viewers=" << boss->loot.GetPlayerQuestItems().size() <<
                    " viewer present=" << boss->loot.GetPlayerQuestItems().contains(player->GetGUIDLow()) <<
                    " visible items=" << boss->loot.hasItemFor(player) << '\n';
                for (auto const& item : boss->loot.quest_items)
                    if (item.item.ItemID == QuestHeart)
                        std::cout << "POINT shared heart taken=" << bool(item.is_looted) << " per-player=" << bool(item.freeforall) << '\n';
            }
            Require(found == fixed, "The actual Furnace loot did not match the baseline or repaired quest row");
            if (fixed)
                Require(player->GetQuestStatus(HeartQuest) == QUEST_STATUS_COMPLETE && !ContainsQuestLoot(*player, *boss, QuestHeart),
                    "The actual heart did not complete the objective once");
        }
        if (checkLockout)
        {
            Require(traveler.IsPlayerLootCooldown(FurnaceHeart, TYPE_CREATURE, mode) &&
                late.IsPlayerLootCooldown(FurnaceHeart, TYPE_CREATURE, mode) &&
                !outsider.IsPlayerLootCooldown(FurnaceHeart, TYPE_CREATURE, mode), "The Furnace receipt did not follow actual raid eligibility");
            Require(ContainsQuestLoot(traveler, *boss, FoundryRuneItem, true), "The heart and runes did not share the kill's original eligibility");
            Require(traveler.GetItemCount(FoundryRuneItem) == 9 || traveler.GetItemCount(FoundryRuneItem) == 27,
                "The Furnace rune drop had an invalid quantity");

            Visit(late, tower, khadgar.GetPosition());
            late.SetRewardedQuest(KirinTor);
            Accept(late, khadgar, HeartQuest);
            Require(late.IsActiveQuest(HeartQuest), "An eligible visitor could not take the quest after the first kill");
            Visit(late, raid, boss->GetPosition());
            Require(!ContainsQuestLoot(late, *boss, QuestHeart), "A late acceptance reopened the original corpse");
        }
    }

    if (checkLockout)
    {
        auto const alternate = Difficulties[(index + 1) % Difficulties.size()];
        auto repeat = [&](uint32 instance, Difficulty difficulty, bool drop, bool take)
        {
            InstanceMap raid(FoundryMap, 325, instance, difficulty, &host);
            auto* save = sInstanceSaveMgr->AddInstanceSave(FoundryMap, instance, difficulty, 0, {}, 0, true, true);
            Require(save, "Missing private repeat Furnace raid save");
            raid.CreateInstanceData(save);
            FoundryVisit visit{raid, tower, khadgar.GetPosition(), players};
            auto* boss = DefeatFurnaceHeart(raid, traveler, std::span{players}.first(3), index % 2);
            Require(ContainsQuestLoot(late, *boss, QuestHeart, take) == drop,
                "The repeat Furnace kill did not respect the original weekly receipt");
            Require(!ContainsQuestLoot(traveler, *boss, FoundryRuneItem), "The repeat kill reopened the Furnace rune drop");
        };
        repeat(playerId * 100 + 50, mode, lockoutBaseline, false);
        repeat(playerId * 100 + 60, alternate, lockoutBaseline, false);
        if (lockoutBaseline)
        {
            std::cout << "EXPECTED COUNTERFACTUAL the active weekly Furnace receipt blocked runes but allowed a new heart in both modes\n";
            return;
        }

        sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() - 1;
        late.AddPlayerLootCooldown(FurnaceHeart, 0, TYPE_CREATURE, true, mode);
        sWorld->*Access(HighmaulWeeklyResetTag{}) = GameTime::GetGameTime() + 7 * DAY;
        repeat(playerId * 100 + 70, alternate, true, true);
        Require(late.GetQuestStatus(HeartQuest) == QUEST_STATUS_COMPLETE && late.GetItemCount(QuestHeart) == 1,
            "The heart after the elapsed reset did not count exactly once");
    }

    if (fixed)
        for (auto* player : {&traveler, &member})
        {
            WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
            reward.QuestGiverGUID = khadgar.GetGUID();
            reward.QuestID = HeartQuest;
            player->GetSession()->HandleQuestGiverChooseReward(reward);
            Require(player->GetQuestRewardStatus(HeartQuest) && !player->GetItemCount(QuestHeart),
                "The genuine Khadgar turn-in did not consume the actual Heart of the Fury");
        }
    std::cout << (fixed ? "PASS repaired Heart of the Fury mode " : "EXPECTED COUNTERFACTUAL missing Heart of the Fury mode ") << unsigned(mode) << '\n';
}

void CheckFoundryHeart()
{
    auto const* update = std::getenv("LEGION_FOUNDRY_HEART_UPDATE");
    LoadFoundryHeart(update);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    auto const* data = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(data, "Missing original Zangarra receiver");
    Map tower(Talador, 325, 0, DIFFICULTY_NONE);
    tower.LoadGrid(data->posX, data->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "The original Zangarra receiver did not publish");
    if (std::getenv("LEGION_FOUNDRY_HEART_LOCKOUT_BASELINE"))
        CheckHeartMode(tower, *khadgar, 0, true, true);
    else if (update)
        for (size_t index = 0; index < Difficulties.size(); ++index)
            CheckHeartMode(tower, *khadgar, index, true);
    else
        CheckHeartMode(tower, *khadgar, 0, false);
}
}

#ifndef LEGION_FOUNDRY_SHARED_FIXTURE
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFoundryHeart, false); }
#endif
