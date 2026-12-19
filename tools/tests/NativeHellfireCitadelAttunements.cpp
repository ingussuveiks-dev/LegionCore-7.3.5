#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "ConditionMgr.h"
#include "HellfireCitadelAttunements.h"
#include <fstream>

void AddSC_instance_hellfire_citadel();

struct CitadelResetClock
{
    using Type = time_t World::*;
    friend Type Access(CitadelResetClock);
};
template struct FixtureAccess<CitadelResetClock, &World::m_NextInstanceWeeklyReset>;

namespace
{
namespace Citadel = HellfireCitadelAttunements;
constexpr uint32 Khadgar = 95659;
constexpr uint64 KhadgarSpawn = 504010;
constexpr uint32 IronReaver = 90284;
constexpr uint64 IronReaverSpawn = 504072;

struct RaidPlayerDetach
{
    LootPlayer& Player;
    Difficulty Mode;
    ~RaidPlayerDetach()
    {
        if (auto* party = Player.GetGroup())
            party->Disband();
        Player.UnbindInstance(Citadel::MapId, Mode, true);
        if (Player.GetMapRef().isValid())
            Player.GetMapRef().unlink();
        Player.GetSession()->SetPlayer(nullptr);
    }
};

void LoadAttunements(char const* migration)
{
    Require(bool(CharacterDatabase.Query("SELECT 1 WHERE DATABASE() = 'fixture_char'")), "Expected isolated character schema");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(39499,39500,39501,39502,39504,39505)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(39499,39500,39501,39502,39504,39505)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(39499,39500,39501,39502,39504,39505)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(39499,39500,39501,39502,39504,39505)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(39499,39500,39501,39502,39504,39505)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1448");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry IN(1783,1785,1795)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(503866,504010,504072,504290)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(90199,90284,91349)");
    auto privateTable = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
    Require(privateTable && privateTable->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Quest changes require a temporary table");

    if (migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "Could not open staged raid quest migration");
        std::string sql((std::istreambuf_iterator<char>(input)), {});
        for (unsigned repeat = 0; repeat < 2; ++repeat)
        {
            std::istringstream statements(sql);
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
            auto receipt = WorldDatabase.Query("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=19");
            Require(receipt && receipt->Fetch()[0].GetUInt32() == 18, "Expected the exact six quest admission paths after each migration run");
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string questQuery =
#include "NativeAshranReportingQuests.inc"
        ;
    questQuery.replace(questQuery.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(39499,39500,39501,39502,39504,39505)");
    LoadBarrensQuests(questQuery.c_str(), 6);
    for (auto const& route : Citadel::Difficulties)
        for (uint32 id : {route.SoulQuest, route.FelQuest})
        {
            auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
                "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
                "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", id);
            auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
            Require(bool(addon), "Missing raid quest addon template");
            quest->LoadQuestTemplateAddon(addon->Fetch());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        }

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (migration)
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
    sLFGMgr->LoadLFGDungeons(true);
    sObjectMgr->LoadInstanceEncounters();
    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_hellfire_citadel();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660199000);
    sObjectMgr->*Access(CoinMailId{}) = 6601990;
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {Citadel::MapId, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& RaidActor(LootPlayer& player, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == Citadel::MapId, "The original Citadel placement is missing");
    player.GetMap()->LoadGrid(placement->posX, placement->posY);
    Move(player, Location(*placement));
    auto* actor = player.FindNearestCreature(entry, 20.0f);
    if (!actor || actor->GetDBTableGUIDLow() != spawn)
        throw std::runtime_error("Failed to publish original Citadel actor " + std::to_string(entry));
    return *actor;
}

void KillRaidBoss(LootPlayer& player, Creature& boss, bool petFinisher)
{
    if (!boss.IsAlive())
    {
        boss.RemoveCorpse(false);
        boss.Respawn(false);
    }
    if (!boss.IsAlive() || !boss.IsDungeonBoss() || !boss.IsAIEnabled)
        throw std::runtime_error("Expected a live placed raid boss " + std::to_string(boss.GetEntry()) +
            " alive=" + std::to_string(boss.IsAlive()) + " boss=" + std::to_string(boss.IsDungeonBoss()) +
            " AI=" + std::to_string(boss.IsAIEnabled) + " state=" + std::to_string(boss.getDeathState()));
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
    Require(!boss.IsAlive(), "The encounter failed to die through the native dispatcher");
    Tick(player, 150);
}

void CheckSavedClaim(Player& player, uint32 spell, Difficulty mode)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_PLAYER_LOOTCOOLDOWN);
    statement->setUInt64(0, player.GetGUIDLow());
    PreparedQueryResult result;
    auto callback = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading the raid claim");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Require(bool(result), "The actual first boss kill did not commit its weekly receipt");
    auto saved = CharacterDatabase.PQuery("SELECT respawnTime FROM character_loot_cooldown WHERE guid=" UI64FMTD
        " AND entry=%u AND type=%u AND difficultyID=%u", player.GetGUIDLow(), spell, uint32(TYPE_SPELL), uint32(mode));
    Require(saved && saved->Fetch()[0].GetUInt32() == uint32(sWorld->getNextInstanceWeeklyReset()), "Weekly receipt time or difficulty is wrong");
    player.ResetLootCooldown(true);
    Require(player.IsPlayerLootCooldown(spell, TYPE_SPELL, mode), "A fresh claim was erased by the scheduled reset");
    player.ResetLootCooldown();
    (player.*Access(CoinLoadReceipt{}))(std::move(result));
    Require(player.IsPlayerLootCooldown(spell, TYPE_SPELL, mode), "The native login loader lost a current raid claim");
}

void AdvanceWeek()
{
    auto& reset = sWorld->*Access(CitadelResetClock{});
    GameTime::GameTime = reset + 1;
    reset += WEEK;
}

void CheckGroupRemnant(Map& city, LootPlayer& leader, Creature& khadgar, Creature& gorefiend, Citadel::RaidDifficulty const& route, uint8 race)
{
    Position const cityLocation{-8949, -132, 83, 0};
    LootPlayer member(KeepSession(city, "Citadel raid member"), city, 6601997, cityLocation);
    RaidPlayerDetach detach{member, route.Mode};
    PrepareVisitor(member, race);
    member.SetLevel(100);
    member.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    Visit(member, *leader.GetMap(), khadgar.GetPosition());
    Accept(member, khadgar, route.SoulQuest);
    Require(member.IsActiveQuest(route.SoulQuest), "The eligible group member could not take the same quest");
    FillCoinBags(member);
    auto* raid = new Group();
    Require(raid->Create(&leader), "Could not create a private test raid");
    raid->ConvertToRaid();
    Require(raid->AddMember(&member), "Could not add the eligible raid member");

    Move(member, gorefiend.GetPosition());
    KillRaidBoss(leader, gorefiend, true);
    Require(leader.GetItemCount(route.SoulRemnant) == 1 && !member.GetItemCount(route.SoulRemnant), "A full member backpack affected the leader or gained a stored item");
    CheckSavedClaim(member, route.SoulConduit, route.Mode);
    auto mailed = CharacterDatabase.PQuery("SELECT COUNT(*) FROM mail_items m JOIN item_instance i ON i.guid=m.item_guid "
        "WHERE m.receiver=" UI64FMTD " AND i.itemEntry=%u AND i.count=1", member.GetGUIDLow(), route.SoulRemnant);
    Require(mailed && mailed->Fetch()[0].GetUInt32() == 1, "The eligible raid member did not receive exactly one genuine item by mail");

    Visit(member, city, cityLocation);
    AdvanceWeek();
    KillRaidBoss(leader, gorefiend, false);
    Require(leader.GetItemCount(route.SoulRemnant) == 2 && !member.IsPlayerLootCooldown(route.SoulConduit, TYPE_SPELL, route.Mode),
        "A raid member outside the instance consumed the next weekly claim");
    std::cout << "PASS grouped pet finisher, one item mailed to full backpack, and off-instance exclusion\n";
}

void CheckRaidMode(Map& city, Citadel::RaidDifficulty const& route, uint64 guid, uint8 race, bool fixed)
{
    uint32 const instanceId = 6609900 + route.Mode;
    MapInstanced parent(Citadel::MapId, 320);
    InstanceMap map(Citadel::MapId, 320, instanceId, route.Mode, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(Citadel::MapId, instanceId, route.Mode, 0, {}, 0, true, true);
    Require(save, "Missing private Citadel instance save");
    map.CreateInstanceData(save);
    Require(map.GetInstanceScript() && map.GetLootDifficulty() == route.Mode, "The raid script or native loot difficulty is missing");

    LootPlayer player(KeepSession(city, "Citadel attunement"), city, guid, { -8949, -132, 83, 0 });
    RaidPlayerDetach detach{player, route.Mode};
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    auto const* entrance = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(entrance, "The original Khadgar placement is missing");
    Visit(player, map, Location(*entrance));
    auto& reaver = RaidActor(player, IronReaver, IronReaverSpawn);
    auto& gorefiend = RaidActor(player, Citadel::Gorefiend, Citadel::GorefiendSpawn);
    auto& mannoroth = RaidActor(player, Citadel::Mannoroth, Citadel::MannorothSpawn);
    auto& khadgar = RaidActor(player, Khadgar, KhadgarSpawn);
    if (fixed)
    {
        Accept(player, khadgar, route.SoulQuest);
        Require(!player.IsActiveQuest(route.SoulQuest), "Khadgar offered the attunement before defeating Iron Reaver");
    }
    KillRaidBoss(player, reaver, false);
    Move(player, khadgar.GetPosition());
    if (fixed)
    {
        auto const& wrongMode = Citadel::Difficulties[route.Mode == DIFFICULTY_NORMAL_RAID ? 1 : 0];
        Accept(player, khadgar, wrongMode.SoulQuest);
        Accept(player, khadgar, route.FelQuest);
        Require(!player.IsActiveQuest(wrongMode.SoulQuest) && !player.IsActiveQuest(route.FelQuest), "Khadgar admitted a wrong difficulty or omitted the first quest");
    }
    Accept(player, khadgar, route.SoulQuest);
    Require(player.IsActiveQuest(route.SoulQuest), "The matching Khadgar offer did not accept after Iron Reaver");
    if (fixed && route.Mode == DIFFICULTY_NORMAL_RAID)
        CheckGroupRemnant(city, player, khadgar, gorefiend, route, race);
    else
        KillRaidBoss(player, gorefiend, route.Mode != DIFFICULTY_NORMAL_RAID);
    if (!fixed)
    {
        Require(!player.GetItemCount(route.SoulRemnant) && !player.IsPlayerLootCooldown(route.SoulConduit, TYPE_SPELL, route.Mode),
            "The old build unexpectedly delivered a Soul Remnant");
        Move(player, khadgar.GetPosition());
        Accept(player, khadgar, route.FelQuest);
        Require(!player.IsActiveQuest(route.FelQuest), "The baseline unexpectedly offered The Fel Spire");
        std::cout << "EXPECTED COUNTERFACTUAL original Heroic Gorefiend gives zero remnants and no Fel Spire offer\n";
        return;
    }

    uint32 const startingCount = route.Mode == DIFFICULTY_NORMAL_RAID ? 2 : 1;
    Require(player.GetItemCount(route.SoulRemnant) == startingCount, "First real Gorefiend kills did not deliver the matching items");
    CheckSavedClaim(player, route.SoulConduit, route.Mode);
    KillRaidBoss(player, gorefiend, false);
    Require(player.GetItemCount(route.SoulRemnant) == startingCount, "Repeated kill in the same week duplicated the remnant");
    for (unsigned count = startingCount + 1; count <= 4; ++count)
    {
        AdvanceWeek();
        KillRaidBoss(player, gorefiend, count % 2 == 0);
        Require(player.GetItemCount(route.SoulRemnant) == count, "New weekly Gorefiend kill did not deliver exactly once");
    }
    Require(player.GetQuestStatus(route.SoulQuest) == QUEST_STATUS_COMPLETE, "Four original remnants must complete Well of Souls");
    Move(player, khadgar.GetPosition());
    Reward(player, khadgar, route.SoulQuest);
    Require(player.GetQuestRewardStatus(route.SoulQuest) && !player.GetItemCount(route.SoulRemnant), "The native reward failed to consume the remnants");

    KillRaidBoss(player, mannoroth, false);
    Require(player.IsPlayerLootCooldown(route.FelConduit, TYPE_SPELL, route.Mode) && !player.GetItemCount(route.FelEssence),
        "Killing Mannoroth before accepting the follow-up must consume only the weekly eligibility");
    Move(player, khadgar.GetPosition());
    Accept(player, khadgar, route.FelQuest);
    Require(player.IsActiveQuest(route.FelQuest), "The Fel Spire did not open after the matching first quest");
    KillRaidBoss(player, mannoroth, true);
    Require(!player.GetItemCount(route.FelEssence), "Accepting after the weekly kill allowed a duplicate lockout reward");
    for (unsigned count = 1; count <= 4; ++count)
    {
        AdvanceWeek();
        KillRaidBoss(player, mannoroth, count % 2 != 0);
        Require(player.GetItemCount(route.FelEssence) == count, "New weekly Mannoroth kill did not deliver the matching essence exactly once");
    }
    Require(player.GetQuestStatus(route.FelQuest) == QUEST_STATUS_COMPLETE, "Four original essences must complete The Fel Spire");
    Move(player, khadgar.GetPosition());
    Reward(player, khadgar, route.FelQuest);
    Require(player.GetQuestRewardStatus(route.FelQuest) && !player.GetItemCount(route.FelEssence), "The native Fel Spire reward failed to consume the essences");
    std::cout << "PASS actual raid bosses and Khadgar rewards through both quests, difficulty=" << uint32(route.Mode) << '\n';
}

void CheckAttunements()
{
    auto const* migration = std::getenv("LEGION_HELLFIRE_ATTUNEMENT_MIGRATION");
    LoadAttunements(migration);
    sWorld->*Access(CitadelResetClock{}) = GameTime::GetGameTime() + WEEK;
    Map city(0, 320, 0, DIFFICULTY_NONE);
    CheckRaidMode(city, Citadel::Difficulties[1], 6601991, RACE_HUMAN, migration != nullptr);
    if (migration)
    {
        CheckRaidMode(city, Citadel::Difficulties[0], 6601992, RACE_ORC, true);
        CheckRaidMode(city, Citadel::Difficulties[2], 6601996, RACE_ORC, true);

        MapInstanced parent(Citadel::MapId, 320);
        InstanceMap finder(Citadel::MapId, 320, 6609917, DIFFICULTY_LFR_RAID, &parent);
        auto* save = sInstanceSaveMgr->AddInstanceSave(Citadel::MapId, finder.GetInstanceId(), DIFFICULTY_LFR_RAID, 0, {}, 0, true, true);
        Require(save, "Missing private Raid Finder instance save");
        finder.CreateInstanceData(save);
        LootPlayer visitor(KeepSession(city, "Citadel Raid Finder visitor"), city, 6601997, {-8949, -132, 83, 0});
        RaidPlayerDetach detach{visitor, DIFFICULTY_LFR_RAID};
        PrepareVisitor(visitor, RACE_ORC);
        visitor.SetLevel(100);
        visitor.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        auto const& normal = Citadel::Difficulties[0];
        auto const* placement = sObjectMgr->GetCreatureData(Citadel::GorefiendSpawn);
        Require(placement, "Missing original Gorefiend placement in Raid Finder");
        Visit(visitor, finder, Location(*placement));
        auto& boss = RaidActor(visitor, Citadel::Gorefiend, Citadel::GorefiendSpawn);
        visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(normal.SoulQuest), nullptr);
        Require(visitor.IsActiveQuest(normal.SoulQuest), "The carried Normal quest was not in the visitor's log");
        KillRaidBoss(visitor, boss, true);
        Require(!visitor.GetItemCount(normal.SoulRemnant) && !visitor.IsPlayerLootCooldown(normal.SoulConduit, TYPE_SPELL, normal.Mode),
            "Raid Finder gave an item or bound the weekly claim for a different difficulty");
        std::cout << "PASS Raid Finder excludes a carried Normal quest and its weekly receipt\n";
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAttunements, false); }
