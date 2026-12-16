#define DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
#include "NativeDraenorLevelingCombat.cpp"
#include "BlackrockForgeworker.h"
#include "BlackrockQuarryWarning.h"
#include "WaypointManager.h"

struct QuarryTextReceiptTag
{
    using Type = CreatureTextRepeatMap CreatureTextMgr::*;
    friend Type Access(QuarryTextReceiptTag);
};
template struct FixtureAccess<QuarryTextReceiptTag, &CreatureTextMgr::mTextRepeatMap>;
struct QuarrySaveTag { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(QuarrySaveTag); };
struct QuarryLoadTag { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(QuarryLoadTag); };
struct QuarryFunctionsTag { using Type = FunctionProcessor Unit::*; friend Type Access(QuarryFunctionsTag); };
struct QuarrySceneStatusTag
{
    using Type = std::unordered_map<uint32, SceneEventStatus> Player::*;
    friend Type Access(QuarrySceneStatusTag);
};
template struct FixtureAccess<QuarrySaveTag, &Player::_SaveQuestStatus>;
template struct FixtureAccess<QuarryLoadTag, &Player::_LoadQuestStatusObjectives>;
template struct FixtureAccess<QuarryFunctionsTag, &Unit::m_Functions>;
template struct FixtureAccess<QuarrySceneStatusTag, &Player::m_sceneStatus>;

namespace
{
constexpr uint32 PrepareWeapons = 112337;
constexpr uint32 CaveToRidge = 163770;
constexpr uint32 Kelidan = 79702, KelidanSpawn = 258918, KelidanReceiver = 259057;
constexpr uint32 KelidanAlliance = 34436, KelidanHorde = 34741, KelidanReveal = 801;
constexpr uint32 KelidanAllianceGiver = 259655, KelidanHordeGiver = 258900;
constexpr uint32 AllianceArmingPrisoners = 167887, HordeArmingPrisoners = 163246;
constexpr uint32 AllianceArmingScene = 831, HordeArmingScene = 729;
constexpr uint32 PrepareBattleRewardSpell = 159390;
constexpr uint32 BattleOfTheForge = 34439;
constexpr uint32 AllianceForgeFollowers = 161074, HordeForgeFollowers = 161168;
constexpr uint32 ForgeGrunt = 80786, ForgeWarcrusher = 80775;
constexpr uint32 ForgeReceiver = 259221, ExtraForgeReceiver = 260549;
constexpr uint32 DamExplosionScene = 732;
std::array<uint32, 15> const ForgeGruntSpawns{
    259058, 259061, 259062, 259065, 259071, 259077, 259079, 259080, 259082, 259086,
    259087, 259088, 259092, 259094, 259101
};
std::array<uint32, 3> const ForgeWarcrusherSpawns{259056, 259060, 259067};
constexpr uint32 ForgePhase = 162685, BlackhandReveal = 162540, BlackhandRevealScene = 719;
constexpr uint32 DrekThar = 78996, DrekTharSpawn = 258955;
constexpr uint32 Maladaar = 79537, MaladaarSpawn = 258990;
constexpr uint8 RallyText = 3;
constexpr uint32 QuarryBlackhand = 83949;
constexpr uint32 QuarryThrallSpawn = 258959, QuarryPrisonerSpawn = 258952, QuarrySecondPrisonerSpawn = 258956;
constexpr uint32 LooseWeapon = 231818, MediumWeaponRack = 231816, LargeWeaponRack = 231817;
constexpr uint32 LooseWeaponSpawn = 105920, MediumWeaponRackSpawn = 105935, LargeWeaponRackSpawn = 105932;
constexpr uint32 FiveWeaponRack = 231815, FiveWeaponRackSpawn = 105937;
constexpr uint32 Slaghauler = 81357, Forgeworker = 81367;
constexpr uint32 SlaghaulerSpawn = 259004, ForgeworkerSpawn = 259007;
constexpr uint32 ForgeworkerCarrier = 259005;
constexpr uint32 CarrierRack = 105934, CarrierRackEntry = 231815;
constexpr uint32 KneelingLock = 43, TinkeringLock = 93;
constexpr uint32 OpenKneeling = 6478, OpenTinkering = 6477;
std::vector<uint32> const QuarryBlessingOrder{169097, 169096, 169095, 169098};

void AcknowledgeScene(DungeonPlayer& player, uint32 sceneId);

void CollectQuarryWeaponObjects(DungeonPlayer& player, Map& map)
{
    auto& largeRack = FindOriginalGameObject(map, LargeWeaponRackSpawn, LargeWeaponRack);
    UpdateQuestPhase(player, map, largeRack);
    OpenQuestObject(player, largeRack, OpenKneeling);
    Require(player.GetLootGUID() != largeRack.GetGUID() && largeRack.getLootState() == GO_READY,
        "The kneeling spell opened a rack that required the native tinkering lock");

    TakeQuestObjectLoot(player, map, largeRack, PrepareWeapons, 6, TinkeringLock, OpenTinkering);
    TakeQuestObjectLoot(player, map, FindOriginalGameObject(map, MediumWeaponRackSpawn, MediumWeaponRack),
        PrepareWeapons, 4, TinkeringLock, OpenTinkering);
    TakeQuestObjectLoot(player, map, FindOriginalGameObject(map, LooseWeaponSpawn, LooseWeapon),
        PrepareWeapons, 1, KneelingLock, OpenKneeling);
    Require(player.GetItemCount(PrepareWeapons) == 11, "The original quarry objects did not provide their different quantities");
    std::cout << "PASS quest " << (player.GetTeam() == ALLIANCE ? 35019 : 35005)
        << " used the original tinkering and kneeling locks to gather eleven weapons\n";
}

void RespawnQuarryWorker(Creature& worker, Map& map)
{
    worker.RemoveCorpse(false);
    map.MoveAllCreaturesInMoveList();
    worker.Respawn(false);
    Require(worker.IsAlive(), "The test worker did not respawn for the next quarry check");
    if (worker.GetDBTableGUIDLow() == ForgeworkerCarrier)
        for (unsigned tick = 0; tick < 120 && !worker.HasAura(BlackrockForgeworker::CarryingWeapons); ++tick)
        {
            worker.Update(50); // Publish the ordinary throttled respawn callback.
            map.MoveAllCreaturesInMoveList();
        }
}

uint32 LootQuarryWorker(DungeonPlayer& player, Map& map, uint32 spawn, uint32 entry, bool withPet)
{
    auto& worker = FindEnemy(map, spawn);
    UpdateQuestPhase(player, map, worker);
    Require(worker.GetEntry() == entry && player.InSamePhase(&worker), "The original quarry worker is unavailable");
    Kill(player, map, worker, withPet);
    uint32 const weapons = LootCreatureItem(player, worker, PrepareWeapons);
    Require(!LootCreatureItem(player, worker, PrepareWeapons), "Reopening the same corpse duplicated quarry weapons");
    RespawnQuarryWorker(worker, map);
    return weapons;
}

void PrepareForgeworkerBundleData()
{
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid = 259005");
    if (char const* migration = std::getenv("LEGION_TANAAN_FORGEWORKER_BUNDLE_SQL"))
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template");
        for (auto const* table : {"creature_template", "creature_loot_template"})
        {
            auto shadow = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Forgeworker bundle migration requires private template and loot tables");
        }
        std::ifstream file(migration);
        Require(bool(file), "The Forgeworker bundle migration could not be opened");
        std::stringstream sql;
        for (std::string line; std::getline(file, line);)
            if (!line.starts_with("--"))
                sql << line << '\n';
        auto const commands = sql.str();
        for (unsigned pass = 0; pass < 2; ++pass)
        {
            std::istringstream input(commands);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
        sObjectMgr->LoadScriptNames();
        sObjectMgr->LoadCreatureTemplates();
    }
    auto config = WorldDatabase.Query("SELECT c.ScriptName, l.MinCount, l.MaxCount FROM creature_template c "
        "JOIN creature_loot_template l ON l.Entry = c.lootid WHERE c.entry = 81367 AND l.Item = 112337 AND l.QuestRequired = 1");
    Require(config && config->GetRowCount() == 1 && config->Fetch()[0].GetString() == "npc_tanaan_quarry_forgeworker" &&
        config->Fetch()[1].GetUInt32() == 1 && config->Fetch()[2].GetUInt32() == 1,
        "The Forgeworker bundle script and ordinary one-weapon drop are not configured");
}

Creature& WaitForForgeworkerBundle(Map& map, bool carrying)
{
    auto& worker = FindEnemy(map, ForgeworkerCarrier);
    Require(worker.GetWaypointPath() == ForgeworkerCarrier && worker.GetEntry() == Forgeworker,
        "The weapon carrier did not use the original quarry patrol");
    for (uint32 tick = 0; tick < 600 && worker.HasAura(BlackrockForgeworker::CarryingWeapons) != carrying; ++tick)
    {
        worker.Update(50);
        map.MoveAllCreaturesInMoveList();
    }
    Require(worker.HasAura(BlackrockForgeworker::CarryingWeapons) == carrying,
        carrying ? "The Forgeworker did not pick up a bundle" : "The Forgeworker did not unload at the rack");
    return worker;
}

void CheckForgeworkerBundleWithFailedRoll(DungeonPlayer& player, Map& map, bool alliance)
{
    auto const* item = sObjectMgr->GetItemTemplate(PrepareWeapons);
    Require(item && item->GetQuality() == ITEM_QUALITY_NORMAL, "The quarry weapon fixture must use the normal item loot rate");

    struct RestoreLootRates
    {
        float NormalRate = sWorld->getRate(RATE_DROP_ITEM_NORMAL);
        bool DungeonOnlyX1 = sWorld->getBoolConfig(CONFIG_DROP_DUNGEON_ONLY_X1);
        ~RestoreLootRates()
        {
            sWorld->setRate(RATE_DROP_ITEM_NORMAL, NormalRate);
            sWorld->setBoolConfig(CONFIG_DROP_DUNGEON_ONLY_X1, DungeonOnlyX1);
        }
    } restore;

    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 0.0f);
    sWorld->setBoolConfig(CONFIG_DROP_DUNGEON_ONLY_X1, false);
    Require(LootTemplates_Creature.IsRatesAllowed() &&
        !LootStoreItem(PrepareWeapons, 0, 0, 97.3495f, true, 0, 0, 1, 1).Roll(true, map.IsDungeon()),
        "The ordinary corpse's weapon roll must fail in this check");

    uint32 const before = player.GetItemCount(PrepareWeapons);
    WaitForForgeworkerBundle(map, false);
    Require(!LootQuarryWorker(player, map, ForgeworkerCarrier, Forgeworker, !alliance) &&
        player.GetItemCount(PrepareWeapons) == before,
        "The unloaded carrier ignored the failed weapon roll");
    WaitForForgeworkerBundle(map, true);
    Require(LootQuarryWorker(player, map, ForgeworkerCarrier, Forgeworker, alliance) == BlackrockForgeworker::WeaponsPerBundle &&
        player.GetItemCount(PrepareWeapons) == before + BlackrockForgeworker::WeaponsPerBundle,
        "A carried bundle must yield five weapons even when the ordinary roll fails");
    std::cout << "PASS five quest weapons from a carried bundle with the ordinary roll disabled for race "
        << unsigned(player.getRace()) << '\n';
}

void CheckForgeworkerBundleLoot(DungeonPlayer& player, Map& map, bool alliance)
{
    auto& rack = FindOriginalGameObject(map, CarrierRack, CarrierRackEntry);
    auto& carrier = FindEnemy(map, ForgeworkerCarrier);
    Require(carrier.HasAura(BlackrockForgeworker::CarryingWeapons), "The carrier was missing its bundle before the rack approach");
    auto& returned = WaitForForgeworkerBundle(map, false);
    if (returned.GetExactDist(&rack) >= 3.0f)
        throw std::runtime_error("The original bundle disappeared at waypoint " + std::to_string(returned.GetCurrentWaypointID()) +
            " (" + returned.GetPosition().ToString() + "); rack is at " + rack.GetPosition().ToString());
    WaitForForgeworkerBundle(map, true);

    bool const counterfactual = std::getenv("LEGION_TANAAN_FORGEWORKER_STOCK_LOOT") != nullptr;
    if (!counterfactual)
        CheckForgeworkerBundleWithFailedRoll(player, map, alliance);
    for (bool carrying : {true, false})
    {
        uint32 quantity = 0;
        uint32 const before = player.GetItemCount(PrepareWeapons);
        for (unsigned attempt = 0; attempt < 8 && !quantity; ++attempt)
        {
            auto& worker = WaitForForgeworkerBundle(map, carrying);
            worker.AI()->EnterEvadeMode();
            Require(worker.HasAura(BlackrockForgeworker::CarryingWeapons) == carrying,
                "Evade reset the bundle independently of the patrol");
            for (uint32 tick = 0; tick < 300 && worker.HasUnitState(UNIT_STATE_EVADE); ++tick)
            {
                worker.Update(50);
                map.MoveAllCreaturesInMoveList();
            }
            Require(!worker.HasUnitState(UNIT_STATE_EVADE), "The Forgeworker did not return from evade");
            WaitForForgeworkerBundle(map, carrying);
            quantity = LootQuarryWorker(player, map, ForgeworkerCarrier, Forgeworker, carrying == alliance);
            Require(worker.HasAura(BlackrockForgeworker::CarryingWeapons), "The respawned Forgeworker did not pick up its bundle");
        }
        uint32 const expected = carrying && !counterfactual ? BlackrockForgeworker::WeaponsPerBundle : 1;
        Require(quantity == expected && player.GetItemCount(PrepareWeapons) == before + expected,
            "The corpse's native quest loot did not reflect the visible bundle when killed");
    }
    std::cout << (counterfactual ? "EXPECTED COUNTERFACTUAL: visible Forgeworker bundle with stock loot gave one weapon\n" :
        "PASS native Forgeworker patrol pickup, unloading, evade and respawn; player and pet kills yielded five or one quest weapons\n");
}

void CheckForgeworkerPartyLoot(DungeonPlayer& leader, Map& map, Route const& route, Creature& giver)
{
    DungeonPlayer member(map, route.Race, leader.GetGUIDLow() + 100);
    DungeonPlayer observer(map, route.Race, leader.GetGUIDLow() + 101);
    struct RemoveMemberWeapons
    {
        DungeonPlayer& Member;
        DungeonPlayer& Observer;

        ~RemoveMemberWeapons()
        {
            for (auto* subject : {&Member, &Observer})
                if (uint32 count = subject->GetItemCount(PrepareWeapons))
                    subject->DestroyItemCount(PrepareWeapons, count, true);
        }
    } cleanup{member, observer};

    leader.SetName("QuarryLeader");
    member.SetName("QuarryMember");
    observer.SetName("QuarryObserver");
    for (auto* subject : {&member, &observer})
    {
        Prepare(*subject);
        subject->SetLevel(route.Level);
        for (uint32 quest : route.PhaseHistory)
            subject->SetRewardedQuest(quest);
        for (uint32 quest : route.Prerequisites)
            subject->SetRewardedQuest(quest);
        UpdateQuestPhase(*subject, map, giver);
        AcknowledgeScene(*subject, 753);
        UpdateQuestPhase(*subject, map, giver);
    }
    AcceptAt(member, map, giver, route.Quest);
    Require(member.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && observer.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE,
        "The same-party fixture must have one questing member and one member without the quest");

    for (auto* subject : {&leader, &member, &observer})
        sWorld->AddCharacterInfo(subject->GetGUID(), subject->GetSession()->GetAccountId(), subject->GetName(),
            GENDER_MALE, subject->getRace(), subject->getClass(), route.Level);
    auto group = std::make_unique<Group>();
    Require(group->Create(&leader), "Could not create the isolated quarry party");
    sGroupMgr->AddGroup(group.get());
    std::unique_ptr<Group, decltype([](Group* party) { party->Disband(true); })> party(group.release());
    Require(party->AddMember(&member) && party->AddMember(&observer) && party->GetLootMethod() == PERSONAL_LOOT,
        "The isolated quarry party did not use the native personal loot method");

    auto& worker = WaitForForgeworkerBundle(map, true);
    for (auto* subject : {&leader, &member, &observer})
    {
        UpdateQuestPhase(*subject, map, worker);
        Require(subject->InSamePhase(&worker) && subject->IsAtGroupRewardDistance(&worker),
            "All quarry party members must see the same corpse and be in loot range");
    }
    Kill(leader, map, worker, route.Race == RACE_ORC);

    Require(!LootCreatureItem(observer, worker, PrepareWeapons) && !observer.GetItemCount(PrepareWeapons),
        "The carried bundle granted a quest item to a party member without the quest");
    for (auto* subject : {&member, &leader})
    {
        uint32 const before = subject->GetItemCount(PrepareWeapons);
        Require(LootCreatureItem(*subject, worker, PrepareWeapons) == BlackrockForgeworker::WeaponsPerBundle &&
            subject->GetItemCount(PrepareWeapons) == before + BlackrockForgeworker::WeaponsPerBundle,
            "Each eligible party member must receive one complete carried bundle");
        Require(!LootCreatureItem(*subject, worker, PrepareWeapons), "Reopening the party corpse duplicated quarry weapons");
    }
    RespawnQuarryWorker(worker, map);
    std::cout << "PASS personal loot gave five weapons to each eligible member and none without the quest for " << route.Quest << '\n';
}

void CheckForgeworkerPaths(char const* migration, bool baseline)
{
    std::array<std::pair<uint32, std::size_t>, 6> const routes{{
        {258941, 5}, {259005, 8}, {259008, 10}, {259020, 5}, {259021, 10}, {259250, 9}
    }};
    std::string const spawns = "258941,259005,259008,259020,259021,259250,259007";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN (" + spawns + ")").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry = 81367");
    std::string const addonFilter = baseline ? "0" : "guid IN (" + spawns + ")";
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE " + addonFilter).c_str());
    WorldDatabase.DirectExecute("ALTER TABLE creature_addon ADD PRIMARY KEY (guid)");
    if (migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature_addon");
        Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Forgeworker migration requires a private addon table");
        std::ifstream file(migration);
        Require(bool(file), "The Forgeworker path migration could not be opened");
        std::ostringstream sql;
        sql << file.rdbuf();
        WorldDatabase.DirectExecute(sql.str().c_str());
        WorldDatabase.DirectExecute(sql.str().c_str());
    }
    auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM creature_addon");
    Require(rows && rows->Fetch()[0].GetUInt64() == (baseline ? 0u : routes.size()), "The scoped Forgeworker addon row count is wrong");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 259251);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadCreatureAddons();
    sWaypointMgr->Load();

    Map map(TanaanIntro, 259005, 0, DIFFICULTY_NONE);
    for (auto const& [spawn, nodes] : routes)
    {
        auto const* path = sWaypointMgr->GetPath(spawn);
        Require(path && path->size() == nodes, "The recorded Forgeworker path is incomplete");
        for (auto const& waypoint : *path)
            map.LoadGrid(waypoint.x, waypoint.y);
        auto& worker = FindEnemy(map, spawn);
        Require(worker.GetEntry() == Forgeworker, "The recorded path is attached to a different creature");
        Require(worker.GetWaypointPath() == (baseline ? 0 : spawn), "The original Forgeworker did not load the expected path");
        Position const original = worker.GetPosition();
        bool reachedEnd = false;
        bool returnedToStart = false;
        uint32 maxWaypoint = 0;
        for (unsigned tick = 0; tick < (baseline ? 120u : 2400u) && !returnedToStart; ++tick)
        {
            worker.Update(50);
            map.MoveAllCreaturesInMoveList();
            uint32 const waypoint = worker.GetCurrentWaypointID();
            maxWaypoint = std::max(maxWaypoint, waypoint);
            reachedEnd |= waypoint == nodes - 1;
            returnedToStart = reachedEnd && waypoint == 0;
        }
        if (baseline)
            Require(worker.GetExactDist(&original) < 0.25f && !reachedEnd, "A Forgeworker moved without a path assignment");
        else if (!reachedEnd || !returnedToStart)
            throw std::runtime_error("Forgeworker " + std::to_string(spawn) + " did not traverse and loop its recorded path. Highest node " +
                std::to_string(maxWaypoint) + ", current node " + std::to_string(worker.GetCurrentWaypointID()) +
                ", position " + worker.GetPosition().ToString());
    }
    Require(FindEnemy(map, ForgeworkerSpawn).GetWaypointPath() == 0, "The stationary Forgeworker received a path");
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: all six recorded Forgeworker paths are disconnected\n" :
        "PASS six original Forgeworkers loaded, traversed and looped their recorded paths; the stationary spawn stayed independent\n");
}

struct QuarryBlessingObserver : CreatureAI
{
    using CreatureAI::CreatureAI;
    std::vector<uint32> Hits;
    void UpdateAI(uint32 /*diff*/) override { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        Creature const* thrall = caster ? caster->ToCreature() : nullptr;
        if (thrall && thrall->GetDBTableGUIDLow() == QuarryThrallSpawn &&
            std::find(QuarryBlessingOrder.begin(), QuarryBlessingOrder.end(), spell->Id) != QuarryBlessingOrder.end())
            Hits.push_back(spell->Id);
    }
};

std::vector<Route> const PrepareBattleRoutes =
{
    {35019, RACE_HUMAN, 90, 258958, 258958, {KelidanAlliance}, {PrepareWeapons}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34431, 34432, 34434}, 0, false, 0, TanaanIntro},
    {35005, RACE_ORC, 90, 258959, 258959, {KelidanHorde}, {PrepareWeapons}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34737, 34739, 34740}, 0, false, 0, TanaanIntro},
    {BattleOfTheForge, RACE_HUMAN, 90, 258964, 258964, {}, {}, 0, 0, {}, 0, false, 0, TanaanIntro}
};

void ApplyQuarryBlessingConditionCandidate()
{
    if (char const* path = std::getenv("LEGION_TANAAN_BLESSING_TARGET_SQL"))
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE conditions");
        Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The blessing migration requires private conditions");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, "
            "ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3)");
        std::ifstream file(path);
        Require(bool(file), "The blessing target migration could not be opened");
        std::ostringstream sql;
        sql << file.rdbuf();
        WorldDatabase.DirectExecute(sql.str().c_str());
        WorldDatabase.DirectExecute(sql.str().c_str());
    }
}

void LoadPrepareBattleScenes()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (161074,161119,161140,161168,161183,162685,163246,163770,163772,167887)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN (672,673,686,719,729,730,732,753,801,831)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN (672,673,686,719,729,730,732,753,801,831)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger=162685 AND spell_effect=162540");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN (78996,79537,79702,83949)");
    Require(sSpellMgr->GetSpellInfo(ForgePhase) && sSpellMgr->GetSpellInfo(BlackhandReveal), "The native Forge phase and reveal spells must exist before loading the link");
    auto shadow = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "The Blackrock scene checks require a private spell_area table");
    if (std::getenv("LEGION_TANAAN_FORGE_FOLLOWERS_BASELINE"))
        WorldDatabase.DirectExecute("UPDATE spell_area SET racemask = CASE spell WHEN 161074 THEN 18875469 WHEN 161168 THEN 33555378 END "
            "WHERE (spell,racemask) IN ((161074,824181837),(161168,234881970)) AND area=7043 AND quest_start=34439 AND quest_start_status=8");
    for (char const* candidate : {"LEGION_TANAAN_PREPARE_SQL", "LEGION_TANAAN_ARMING_ALLIANCE_SQL", "LEGION_TANAAN_FORGE_FOLLOWERS_SQL"})
    {
        auto const* path = std::getenv(candidate);
        if (!path)
            continue;
        std::ifstream file(path);
        Require(bool(file), "The Blackrock Prepare for Battle migration could not be opened");
        std::ostringstream sql;
        sql << file.rdbuf();
        WorldDatabase.DirectExecute(sql.str().c_str());
        WorldDatabase.DirectExecute(sql.str().c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellAreas();
    sCreatureTextMgr->LoadCreatureTexts();
    for (auto const& [speaker, broadcast] : {std::pair{DrekThar, 83381u}, std::pair{Maladaar, 83382u}})
    {
        auto const* text = sCreatureTextMgr->GetTextGroup(speaker, RallyText);
        Require(text && !text->empty() && text->front().BroadcastTextID == broadcast &&
            text->front().type == CHAT_MSG_MONSTER_YELL, "The original faction rally yell is missing");
    }
    uint8 warningGroup = 0;
    auto warning = WorldDatabase.Query("SELECT Type, Sound FROM creature_text WHERE CreatureID=83949 AND GroupID=0 AND BroadcastTextId=85429");
    Require(sCreatureTextMgr->HasBroadCastText(QuarryBlackhand, 85429, warningGroup) && warningGroup == 0 &&
        warning && warning->GetRowCount() == 1 && warning->Fetch()[0].GetUInt8() == CHAT_MSG_MONSTER_YELL &&
        warning->Fetch()[1].GetUInt32() == 45472,
        "The original Blackhand warning is missing");
}

void ApplyForgeReceiverCandidate()
{
    auto const* path = std::getenv("LEGION_TANAAN_FORGE_RECEIVER_SQL");
    if (!path)
        return;
    auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature");
    Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "The duplicate receiver test requires a connection-local creature table");
    std::ifstream input(path);
    Require(bool(input), "The duplicate receiver migration is missing");
    std::stringstream sql;
    for (std::string line; std::getline(input, line);)
        if (!line.starts_with("--"))
            sql << line << '\n';
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::istringstream statements(sql.str());
        for (std::string statement; std::getline(statements, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
        auto state = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE guid IN(259221,260549) AND id=78996");
        Require(state && state->Fetch()[0].GetUInt32() == 1, "The migration did not preserve exactly one high-ground receiver");
    }
}

void LoadAllianceRally()
{
    char const* path = std::getenv("LEGION_TANAAN_ALLIANCE_RALLY_SQL");
    if (!path)
        return;

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template");
    auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature_template");
    Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "The rally migration requires a private creature_template table");
    std::ifstream file(path);
    Require(bool(file), "The quarry rally migration could not be opened");
    std::ostringstream sql;
    sql << file.rdbuf();
    WorldDatabase.DirectExecute(sql.str().c_str());
    WorldDatabase.DirectExecute(sql.str().c_str());
    auto const registration = WorldDatabase.Query("SELECT ScriptName FROM creature_template WHERE Entry=78554");
    Require(registration && registration->Fetch()[0].GetString() == "npc_tanaan_quarry_maraad", "Maraad's script mapping is missing");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
}

uint32 FindSceneInstance(DungeonPlayer const& player, uint32 sceneId)
{
    uint32 instance = 0;
    for (auto const& [id, scene] : player.*Access(CostOfWarSceneInstancesTag{}))
        if (scene == sceneId)
            instance = std::max(instance, id);
    Require(instance != 0, "The original scene did not publish an active instance");
    return instance;
}

void AcknowledgeScene(DungeonPlayer& player, uint32 sceneId)
{
    WorldPackets::Scene::SceneInstance playback{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    playback.SceneInstanceID = FindSceneInstance(player, sceneId);
    player.GetSession()->HandleScenePlaybackComplete(playback);
    Require(player.HasSceneStatus(sceneId, SCENE_COMPLETE), "The native playback acknowledgement was not recorded");
}

void CompleteKelidan(DungeonPlayer& player, Map& map, uint32 quest)
{
    bool const alliance = quest == KelidanAlliance;
    Creature& giver = FindEnemy(map, alliance ? KelidanAllianceGiver : KelidanHordeGiver);
    UpdateQuestPhase(player, map, giver);
    Require(player.InSamePhase(&giver), "The original cave questgiver was not visible after the preceding quests");
    AcceptAt(player, map, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The cave questgiver did not offer Keli'dan");

    Creature& boss = FindEnemy(map, KelidanSpawn);
    UpdateQuestPhase(player, map, boss);
    Require(player.InSamePhase(&boss), "Keli'dan was unavailable to the faction after acceptance");
    if (alliance)
    {
        boss.LowerPlayerDamageReq(uint32(boss.GetMaxHealth()));
        boss.SetLootRecipient(&player);
        player.Kill(&boss, false);
        (player.*Access(BonusKillQueueTag{})).Update(100);
    }
    else
        KillWithGuardian(player, map, boss);
    Require(!boss.IsAlive() && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(quest, Kelidan) == 1, "The genuine Keli'dan kill did not complete the cave quest");

    player.UpdateArea(player.GetAreaId());
    WorldPackets::Scene::SceneTriggerEvent escape{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    escape.SceneInstanceID = FindSceneInstance(player, KelidanReveal);
    escape.Event = "Teleport";
    player.GetSession()->HandleSceneTriggerEvent(escape);
    Require(player.IsBeingTeleportedNear(), "The real Keli'dan victory scene did not request the quarry transfer");
    WorldPackets::Movement::MoveTeleportAck arrival{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    arrival.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(arrival);
    Require(!player.IsBeingTeleportedNear() && player.GetExactDist(4519.2f, -2294.0f, 33.8118f) < 0.1f,
        "The cave transfer did not land outside the quarry on its own acknowledgement");

    Creature& khadgar = FindEnemy(map, KelidanReceiver);
    UpdateQuestPhase(player, map, khadgar);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest;
    reward.QuestGiverGUID = khadgar.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest), "Khadgar did not reward the player who fought Keli'dan and arrived");
    auto const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetMoney() == money, "Repeating the Keli'dan turn-in rewarded money again");
    std::cout << "PASS quest " << quest << " original Keli'dan kill, scene transfer and Khadgar reward\n";
}

void CheckQuarrySceneAfterReload(DungeonPlayer& player, Map& map, Creature& actor, uint32 aura, uint32 scene)
{
    Require(player.HasSceneStatus(scene, SCENE_COMPLETE) && !player.HasAura(aura),
        "The reload requires an acknowledged scene with its presentation aura removed");

    // The scenario presentation is transient. Preserve the accepted quest and
    // inventory while reconstructing the corresponding state of a new login.
    (player.*Access(QuarrySceneStatusTag{})).clear();
    (player.*Access(CostOfWarSceneInstancesTag{})).clear();
    UpdateQuestPhase(player, map, actor);
    Require(player.HasAura(aura) && player.HasSceneStatus(scene, SCENE_LAUNCH),
        "The quarry phase did not reconstruct its presentation after scene state was lost");
    AcknowledgeScene(player, scene);
    UpdateQuestPhase(player, map, actor);
    Require(player.HasSceneStatus(scene, SCENE_COMPLETE) && !player.HasAura(aura) && player.InSamePhase(&actor),
        "The rebuilt scene did not bring the player back to the original quest actor");
}

void CheckWarningReload(DungeonPlayer& player, uint32 questId)
{
    auto save = CharacterDatabase.BeginTransaction();
    (player.*Access(QuarrySaveTag{}))(save);
    CharacterDatabase.CommitTransaction(save);
    auto* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES);
    stmt->setUInt32(0, player.GetSession()->GetAccountId());
    stmt->setUInt64(1, player.GetGUIDLow());
    auto callback = CharacterDatabase.AsyncQuery(stmt);
    callback.WithPreparedCallback([&](PreparedQueryResult result)
    {
        Require(bool(result), "The Blackhand warning was not saved with the quest");
        player.getQuestStatus(questId)->SavedScriptData = 0;
        (player.*Access(QuarryLoadTag{}))(result);
        Require(player.HasHeardBlackrockQuarryWarning(questId), "Relog did not restore the personal Blackhand warning receipt");
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading the Blackhand warning receipt");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void CheckPrepareBattle(Route const& route, bool baseline)
{
    bool const alliance = route.Race == RACE_HUMAN;
    uint32 const armingAura = alliance ? AllianceArmingPrisoners : HordeArmingPrisoners;
    uint32 const armingScene = alliance ? AllianceArmingScene : HordeArmingScene;
    uint32 const otherArmingAura = alliance ? HordeArmingPrisoners : AllianceArmingPrisoners;
    uint32 const otherArmingScene = alliance ? HordeArmingScene : AllianceArmingScene;
    Map map(TanaanIntro, route.Quest + route.Race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + route.Quest * 4 + route.Race);
    struct RemoveTestWeapons
    {
        DungeonPlayer& Player;
        ~RemoveTestWeapons()
        {
            if (uint32 count = Player.GetItemCount(PrepareWeapons))
                Player.DestroyItemCount(PrepareWeapons, count, true);
        }
    } cleanup{player};
    Prepare(player);
    player.SetLevel(route.Level);
    for (uint32 prerequisite : route.PhaseHistory)
        player.SetRewardedQuest(prerequisite);

    Creature& giver = FindEnemy(map, route.Giver);
    Creature& speaker = FindEnemy(map, alliance ? MaladaarSpawn : DrekTharSpawn);
    Creature& otherSpeaker = FindEnemy(map, alliance ? DrekTharSpawn : MaladaarSpawn);
    auto& textReceipts = sCreatureTextMgr->*Access(QuarryTextReceiptTag{});
    textReceipts.erase(speaker.GetGUIDLow());
    textReceipts.erase(otherSpeaker.GetGUIDLow());
    UpdateQuestPhase(player, map, giver);
    AcceptAt(player, map, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "Prepare for Battle ignored its prerequisite");
    if (baseline)
        player.SetRewardedQuest(route.Prerequisites.front());
    else
        CompleteKelidan(player, map, route.Prerequisites.front());
    UpdateQuestPhase(player, map, giver);
    Require(player.GetAreaId() == 7043, "The original questgiver is outside Blackrock Quarry");
    Require(player.HasAura(CaveToRidge) != baseline && player.HasSceneStatus(753, SCENE_LAUNCH) != baseline,
        "Unexpected Cave to Ridge state before acceptance");
    Require(!player.InSamePhase(&giver), "The quarry actor appeared before the arrival scene completed");
    AcceptAt(player, map, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The quarry quest was available before the arrival scene completed");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL quest " << route.Quest <<
            " Cave to Ridge does not launch and the arrival-phase giver remains hidden\n";
        return;
    }

    AcknowledgeScene(player, 753);
    UpdateQuestPhase(player, map, giver);
    Require(player.HasSceneStatus(753, SCENE_COMPLETE) && !player.HasAura(CaveToRidge),
        "Quarry area refresh replayed the acknowledged arrival scene");
    Require(player.InSamePhase(&giver), "The arrival scene acknowledgement did not reveal the original questgiver");
    Require(!LootQuarryWorker(player, map, SlaghaulerSpawn, Slaghauler, true) &&
        !LootQuarryWorker(player, map, ForgeworkerSpawn, Forgeworker, false),
        "A quarry worker gave quest weapons before Prepare for Battle was accepted");
    bool const checkBundles = std::getenv("LEGION_TANAAN_FORGEWORKER_BUNDLE") != nullptr;
    if (checkBundles)
    {
        Require(FindEnemy(map, ForgeworkerCarrier).HasAura(BlackrockForgeworker::CarryingWeapons),
            "The original Forgeworker did not spawn with its visible weapon bundle");
        Require(!LootQuarryWorker(player, map, ForgeworkerCarrier, Forgeworker, true),
            "A carried bundle gave weapons before quest acceptance");
    }
    Creature& thrall = FindEnemy(map, QuarryThrallSpawn);
    Require(player.InSamePhase(&thrall), "Quarry Thrall was not visible after the faction's arrival scene");
    std::vector<QuarryBlessingObserver*> observers;
    for (uint32 spawn : {QuarryPrisonerSpawn, QuarrySecondPrisonerSpawn, DrekTharSpawn})
    {
        Creature& target = FindEnemy(map, spawn);
        Require(player.InSamePhase(&target), "The blessing target fixture is outside the quest phase");
        auto* observer = new QuarryBlessingObserver(&target);
        Require(target.AIM_Initialize(observer), "Could not bind the blessing target observer");
        observers.push_back(observer);
    }
    AcceptAt(player, map, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original giver did not offer Prepare for Battle");
    auto& scheduled = player.*Access(QuarryFunctionsTag{});
    bool const expectMissingBlessing = std::getenv("LEGION_TANAAN_EXPECT_MISSING_BLESSINGS") != nullptr;
    scheduled.Update(1000);
    auto const firstBlessing = expectMissingBlessing ? std::vector<uint32>{} : std::vector<uint32>{169097};
    Require(observers[0]->Hits == firstBlessing && observers[1]->Hits == firstBlessing && observers[2]->Hits.empty(),
        "The first blessing did not reach both prisoner entries exclusively");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(route.Quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    scheduled.Update(15000);
    Require(observers[0]->Hits == firstBlessing && observers[1]->Hits == firstBlessing, "An abandoned quest continued the blessings");
    for (auto* observer : observers)
        observer->Hits.clear();
    AcceptAt(player, map, giver, route.Quest);
    for (uint32 delay : {1000, 4000, 4000, 4000, 4000})
        scheduled.Update(delay);
    auto const expectedBlessings = expectMissingBlessing ? std::vector<uint32>{} : QuarryBlessingOrder;
    Require(observers[0]->Hits == expectedBlessings && observers[1]->Hits == expectedBlessings && observers[2]->Hits.empty(),
        "The native spell chain did not deliver the expected four blessings exactly once to each prisoner");
    std::cout << (expectMissingBlessing ? "EXPECTED COUNTERFACTUAL" : "PASS") << " quest " << route.Quest <<
        " original Thrall blessings " << (expectMissingBlessing ? "were absent" : "reached both prisoner entries in order and canceled on abandon") << '\n';
    Quest const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest && quest->GetObjectives().size() == 1, "The original weapon objective is missing");
    auto const& objective = quest->GetObjectives().front();
    Require(objective.Type == QUEST_OBJECTIVE_ITEM && objective.ObjectID == PrepareWeapons && objective.Amount == 30,
        "The original weapon requirement changed");
    bool const reloadScenes = std::getenv("LEGION_TANAAN_RELOAD_QUARRY_SCENES");
    if (reloadScenes)
    {
        CheckQuarrySceneAfterReload(player, map, giver, CaveToRidge, 753);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE &&
            !player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(PrepareWeapons),
            "Reconstructing the arrival presentation changed quest or weapon progress");
    }
    sScriptMgr->OnUpdate(&player, 50);
    Require(!player.HasHeardBlackrockQuarryWarning(route.Quest), "Blackhand yelled before the player collected the weapons");
    CollectQuarryWeaponObjects(player, map);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
        "Eleven weapons from the original racks and ground item completed the quest");
    uint32 slaghaulerWeapons = 0;
    uint32 forgeworkerWeapons = 0;
    for (unsigned attempt = 0; attempt < 8 && !slaghaulerWeapons; ++attempt)
        slaghaulerWeapons = LootQuarryWorker(player, map, SlaghaulerSpawn, Slaghauler, !alliance);
    for (unsigned attempt = 0; attempt < 8 && !forgeworkerWeapons; ++attempt)
        forgeworkerWeapons = LootQuarryWorker(player, map, ForgeworkerSpawn, Forgeworker, alliance);
    Require(slaghaulerWeapons == 1 && forgeworkerWeapons >= 1 && forgeworkerWeapons <= (checkBundles ? 1u : 5u) &&
        player.GetItemCount(PrepareWeapons) == 11 + slaghaulerWeapons + forgeworkerWeapons,
        "The original quarry workers did not supply their configured weapon quantities");
    std::cout << "PASS quest " << route.Quest << " looted " << slaghaulerWeapons << " from the Slaghauler and "
        << forgeworkerWeapons << " from the Forgeworker with active quest, player and pet kills, and no repeated corpse loot\n";
    if (checkBundles)
    {
        CheckForgeworkerBundleLoot(player, map, alliance);
        if (std::getenv("LEGION_TANAAN_FORGEWORKER_PARTY"))
            CheckForgeworkerPartyLoot(player, map, route, giver);
    }
    auto& fiveWeaponRack = FindOriginalGameObject(map, FiveWeaponRackSpawn, FiveWeaponRack);
    TakeQuestObjectLoot(player, map, fiveWeaponRack, PrepareWeapons, 5, TinkeringLock, OpenTinkering);
    std::cout << "PASS quest " << route.Quest << " received five weapons from the northern Iron Horde rack\n";
    CollectQuestItems(player, map, objective);
    UpdateQuestPhase(player, map, giver);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasAura(armingAura) && !player.HasAura(otherArmingAura),
        "Arming Prisoners started before the weapon reward or item credit failed");
    bool const expectMissingWarning = std::getenv("LEGION_TANAAN_EXPECT_MISSING_BLACKHAND_WARNING");
    map.PlayerRelocation(&player, giver.GetPositionX() - 80.0f, giver.GetPositionY(), giver.GetPositionZ(), 0.0f);
    sScriptMgr->OnUpdate(&player, 50);
    Require(!player.HasHeardBlackrockQuarryWarning(route.Quest), "Blackhand yelled away from the return approach");
    UpdateQuestPhase(player, map, giver);
    sScriptMgr->OnUpdate(&player, 50);
    Require(player.HasHeardBlackrockQuarryWarning(route.Quest) != expectMissingWarning, "Unexpected Blackhand warning at the return approach");
    if (!expectMissingWarning)
    {
        auto* warningSpeaker = player.FindNearestCreature(QuarryBlackhand, 10.0f);
        Require(warningSpeaker && player.canSeeOrDetect(warningSpeaker) && warningSpeaker->HasQuestObjectScope(),
            "The native Blackhand narrator was not published for the player");
        DungeonPlayer bystander(map, route.Race, player.GetGUIDLow() + 1);
        UpdateQuestPhase(bystander, map, giver);
        Require(!bystander.canSeeOrDetect(warningSpeaker), "The original narrator was published to a nearby bystander");
        CheckWarningReload(player, route.Quest);
        player.CancelQuestObjects(route.Quest);
        sScriptMgr->OnUpdate(&player, 50);
        auto* after = player.FindNearestCreature(QuarryBlackhand, 10.0f);
        Require(!after || after == warningSpeaker, "A completed quest replayed the Blackhand warning");
    }
    std::cout << (expectMissingWarning ? "EXPECTED COUNTERFACTUAL" : "PASS") << " quest " << route.Quest <<
        " personal Blackhand warning " << (expectMissingWarning ? "was missing" : "on approach and persisted once") << '\n';

    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = giver.GetGUID();
    reward.ItemChoiceID = ChooseReward(player, *quest);
    Require(reward.ItemChoiceID && !player.GetItemCount(reward.ItemChoiceID), "The original reward choice is missing or already present");
    auto moneyBefore = player.GetMoney();
    auto weaponsBefore = player.GetItemCount(PrepareWeapons);
    Require(!textReceipts.contains(speaker.GetGUIDLow()), "The faction speaker rallied before the native reward");
    Require(player.canSeeOrDetect(&speaker), "The original speaker was not visible at the quarry reward");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    auto const rally = textReceipts.find(speaker.GetGUIDLow());
    bool const rallied = rally != textReceipts.end() && rally->second.contains(RallyText);
    bool const wrongSpeaker = textReceipts.contains(otherSpeaker.GetGUIDLow());
    textReceipts.erase(speaker.GetGUIDLow());
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetMoney() > moneyBefore &&
        player.GetItemCount(PrepareWeapons) == weaponsBefore - objective.Amount, "Native reward did not consume 30 weapons or grant money");
    Require(player.GetQuestStatus(BattleOfTheForge) == QUEST_STATUS_NONE, "The next quest was accepted automatically");
    auto moneyAfter = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    auto rewardCount = player.GetItemCount(reward.ItemChoiceID);
    if (rewardCount)
        player.DestroyItemCount(reward.ItemChoiceID, rewardCount, true);
    Require(player.GetMoney() == moneyAfter && rewardCount == 1, "The native reward failed to award exactly one choice and one money reward");
    Require(!wrongSpeaker && !textReceipts.contains(otherSpeaker.GetGUIDLow()), "The other faction's speaker rallied at the native reward");
    Require(!textReceipts.contains(speaker.GetGUIDLow()), "Repeating the reward packet replayed the faction yell");
    bool const expectMissingRally = alliance && std::getenv("LEGION_TANAAN_EXPECT_MISSING_ALLIANCE_RALLY");
    Require(rallied != expectMissingRally, "Unexpected faction yell at the native reward");
    std::cout << (expectMissingRally ? "EXPECTED COUNTERFACTUAL" : "PASS")
        << " quest " << route.Quest << " speaker " << speaker.GetEntry()
        << " faction yell " << (rallied ? "dispatched once" : "was missing") << '\n';
    Require(!player.HasAura(CaveToRidge), "The arrival aura remained active after reward");
    if (alliance && std::getenv("LEGION_TANAAN_EXPECT_SHARED_ARMING"))
    {
        Require(player.HasAura(HordeArmingPrisoners) && player.HasSceneStatus(HordeArmingScene, SCENE_LAUNCH) &&
            !player.HasAura(AllianceArmingPrisoners), "The prior Alliance reward did not reproduce the Horde scene");
        if (uint32 leftovers = player.GetItemCount(PrepareWeapons))
            player.DestroyItemCount(PrepareWeapons, leftovers, true);
        std::cout << "EXPECTED COUNTERFACTUAL quest 35019 published Horde scene 729 instead of Alliance scene 831\n";
        return;
    }
    Require(player.HasAura(armingAura) && player.HasSceneStatus(armingScene, SCENE_LAUNCH) &&
        !player.HasAura(otherArmingAura) && !player.HasSceneStatus(otherArmingScene, SCENE_LAUNCH),
        "The native reward did not start the faction's arming scene exclusively");
    auto const* armingPackage = sSpellMgr->GetSpellScene(armingScene);
    Require(armingPackage && armingPackage->SceneScriptPackageID == (alliance ? 981 : 906),
        "The faction's scene does not reference its native prisoner choreography");
    Require(!player.HasAura(ForgePhase) && !player.HasSceneStatus(BlackhandRevealScene, SCENE_LAUNCH),
        "The Blackhand reveal started during the weapon reward without accepting The Battle of the Forge");

    Creature& cordana = FindEnemy(map, PrepareBattleRoutes.back().Giver);
    uint32 const armingInstance = FindSceneInstance(player, armingScene);
    if (reloadScenes)
    {
        // Lose the transient presentation while the original giver is still in
        // the reward phase, then drive the reward spell before an area refresh.
        Require(player.InSamePhase(&giver) && player.IsWithinDistInMap(&giver, INTERACTION_DISTANCE),
            "The reward spell check requires the original turn-in phase");
        player.RemoveAurasDueToSpell(armingAura);
        (player.*Access(QuarrySceneStatusTag{})).erase(armingScene);
        giver.CastSpell(&player, PrepareBattleRewardSpell, true);
        Require(player.HasAura(armingAura) && player.HasSceneStatus(armingScene, SCENE_LAUNCH) && !player.HasAura(otherArmingAura),
            "The reward spell did not restore the faction's Arming Prisoners scene");
        auto const restoredScene = FindSceneInstance(player, armingScene);
        Require(restoredScene != armingInstance, "The reward spell retained an instance after its aura was lost");
        giver.CastSpell(&player, PrepareBattleRewardSpell, true);
        Require(FindSceneInstance(player, armingScene) == restoredScene,
            "Repeating the reward spell replaced the restored scene instance");
        AcknowledgeScene(player, armingScene);
        giver.CastSpell(&player, PrepareBattleRewardSpell, true);
        UpdateQuestPhase(player, map, cordana);
        Require(player.HasSceneStatus(armingScene, SCENE_COMPLETE) && !player.HasAura(armingAura),
            "The reward spell or area refresh replayed the acknowledged scene");
        std::cout << "PASS quest " << route.Quest << " reward spell restored the faction scene without replaying it\n";
        CheckQuarrySceneAfterReload(player, map, cordana, armingAura, armingScene);
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestRewardStatus(route.Quest) && player.GetMoney() == moneyAfter &&
            !player.GetItemCount(reward.ItemChoiceID) && !player.HasAura(otherArmingAura),
            "Reconstructing the faction presentation duplicated the previous reward or selected the other scene");
        std::cout << "PASS quest " << route.Quest
            << " reconstructed both quarry presentations from the surviving quest states without duplicate rewards\n";
    }
    else
    {
        UpdateQuestPhase(player, map, cordana);
        Require(player.HasAura(armingAura) && !player.HasSceneStatus(armingScene, SCENE_COMPLETE) &&
            FindSceneInstance(player, armingScene) == armingInstance,
            "The looping prisoner scene stopped or restarted before the player accepted the next quest");
    }

    AcceptAt(player, map, cordana, BattleOfTheForge);
    for (uint32 elapsed = 0; elapsed < 1000 && !player.HasSceneStatus(BlackhandRevealScene, SCENE_LAUNCH); elapsed += 50)
        player.Unit::Update(50);
    Require(player.GetQuestStatus(BattleOfTheForge) == QUEST_STATUS_INCOMPLETE &&
        !player.HasAura(armingAura) && !player.HasAura(otherArmingAura), "The real follow-up acceptance did not stop the arming scenes");
    Require(player.HasAura(ForgePhase) && player.HasSceneStatus(BlackhandRevealScene, SCENE_LAUNCH),
        "The real follow-up acceptance did not publish the linked Blackhand reveal");
    auto const* revealPackage = sSpellMgr->GetSpellScene(BlackhandRevealScene);
    Require(revealPackage && revealPackage->SceneScriptPackageID == 896, "The Blackhand reveal package is incorrect");
    auto const revealInstance = FindSceneInstance(player, BlackhandRevealScene);
    auto const& activeScenes = player.*Access(CostOfWarSceneInstancesTag{});
    Require(std::none_of(activeScenes.begin(), activeScenes.end(), [armingScene](auto const& scene)
        { return scene.second == armingScene; }), "The original prisoner scene instance survived the handoff");
    Require(std::count_if(activeScenes.begin(), activeScenes.end(), [](auto const& scene)
        { return scene.second == BlackhandRevealScene; }) == 1, "The handoff created multiple Blackhand reveal instances");
    WorldPackets::Scene::SceneInstance stalePlayback{WorldPacket(CMSG_SCENE_PLAYBACK_CANCELED)};
    stalePlayback.SceneInstanceID = armingInstance;
    player.GetSession()->HandleScenePlaybackCanceled(stalePlayback);
    player.GetSession()->HandleScenePlaybackComplete(stalePlayback);
    UpdateQuestPhase(player, map, cordana);
    Require(!player.HasAura(armingAura) && FindSceneInstance(player, BlackhandRevealScene) == revealInstance &&
        !player.HasSceneStatus(BlackhandRevealScene, SCENE_COMPLETE),
        "A stale prisoner scene acknowledgement altered the new Blackhand reveal");
    if (player.GetItemCount(PrepareWeapons))
        player.DestroyItemCount(PrepareWeapons, player.GetItemCount(PrepareWeapons), true);
    std::cout << "PASS quest " << route.Quest <<
        " original acceptance, 30 looted weapons, one reward, arming scene " << armingScene <<
        " retired on the handoff, and one native Blackhand reveal\n";
}

std::array<uint32, 3> ForgeCompanionEntries(Player const& player)
{
    return {player.GetTeam() == ALLIANCE ? 79767u : 79315u, 78430, 79675};
}

void CheckForgeCompanions(DungeonPlayer& player, bool expected)
{
    Map& map = *player.GetMap();
    player.Unit::Update(50);
    map.MoveAllCreaturesInMoveList();
    map.RemoveAllObjectsInRemoveList();
    auto const entries = ForgeCompanionEntries(player);
    for (uint32 entry : entries)
    {
        auto const& summons = *player.GetSummonList(entry);
        Require(summons.size() == (expected ? 1u : 0u), "The Forge aura failed to publish or remove exactly one owned companion");
        if (expected)
        {
            Creature* companion = map.GetCreature(summons.front());
            Require(companion && companion->IsAlive() && companion->InSamePhase(&player) && companion->ToTempSummon() &&
                companion->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
                companion->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
                "A Forge companion did not enter the owner's phase and start following");
        }
    }
    uint32 const otherFaction = entries[0] == 79767 ? 79315 : 79767;
    Require(player.GetSummonList(otherFaction)->empty(), "The other faction's Forge companion appeared");
}

void CheckForgeFollowers(bool baseline)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(BattleOfTheForge);
    Require(quest != nullptr, "The original Battle of the Forge quest is missing");
    for (Races race : {RACE_HUMAN, RACE_ORC, RACE_PANDAREN_ALLIANCE, RACE_PANDAREN_HORDE,
        RACE_VOID_ELF, RACE_LIGHTFORGED_DRAENEI, RACE_NIGHTBORNE, RACE_HIGHMOUNTAIN_TAUREN})
    {
        Map map(TanaanIntro, BattleOfTheForge + race, 0, DIFFICULTY_NONE);
        DungeonPlayer player(map, race, 2700000 + race);
        Prepare(player);
        player.SetLevel(90);
        bool const alliance = player.GetTeam() == ALLIANCE;
        Route const& prepare = PrepareBattleRoutes[alliance ? 0 : 1];
        for (uint32 prerequisite : prepare.PhaseHistory)
            player.SetRewardedQuest(prerequisite);
        player.SetRewardedQuest(prepare.Prerequisites.front());
        player.SetRewardedQuest(prepare.Quest);

        Creature& cordana = FindEnemy(map, PrepareBattleRoutes.back().Giver);
        UpdateQuestPhase(player, map, cordana);
        Require(player.GetAreaId() == 7043, "The Forge follower probe must start in Blackrock Quarry");
        bool const wereMissing = baseline && race >= RACE_NIGHTBORNE;
        auto checkFollowerAura = [&](bool expected, char const* stage)
        {
            uint32 const factionAura = alliance ? AllianceForgeFollowers : HordeForgeFollowers;
            uint32 const otherAura = alliance ? HordeForgeFollowers : AllianceForgeFollowers;
            AuraApplication const* aura = player.GetAuraApplication(factionAura);
            if (bool(aura) != expected || player.HasAura(otherAura))
                throw std::runtime_error("Forge follower aura mismatch for race " + std::to_string(race) +
                    " at " + stage + ": expected " + std::to_string(expected) + ", found " + std::to_string(bool(aura)));
            if (aura)
            {
                std::array<uint32, 3> const summonSpells{alliance ? 158818u : 161166u, 161065, 161167};
                for (uint8 i = 0; i < summonSpells.size(); ++i)
                {
                    auto const* effect = aura->GetBase()->GetSpellInfo()->GetEffect(SpellEffIndex(i));
                    Require(aura->HasEffect(i) && effect->ApplyAuraName == SPELL_AURA_SUMMON_CONTROLLER && effect->TriggerSpell == summonSpells[i],
                        "The original Forge summon-controller effect is missing or belongs to the other faction");
                }
            }
            CheckForgeCompanions(player, expected);
        };

        checkFollowerAura(false, "before acceptance");
        AcceptAt(player, map, cordana, BattleOfTheForge);
        Require(player.GetQuestStatus(BattleOfTheForge) == QUEST_STATUS_INCOMPLETE, "The faction could not accept The Battle of the Forge");
        checkFollowerAura(!wereMissing, "acceptance");
        player.UpdateArea(7043);
        checkFollowerAura(!wereMissing, "refresh");
        player.UpdateArea(7042);
        checkFollowerAura(false, "departure");
        UpdateQuestPhase(player, map, cordana);
        checkFollowerAura(!wereMissing, "re-entry");
        player.RemoveActiveQuest(BattleOfTheForge);
        player.SetQuestSlot(0, 0);
        UpdateQuestPhase(player, map, cordana);
        checkFollowerAura(false, "abandonment");
        AcceptAt(player, map, cordana, BattleOfTheForge);
        checkFollowerAura(!wereMissing, "retry");
        player.SetQuestStatus(BattleOfTheForge, QUEST_STATUS_COMPLETE);
        player.SetQuestUpdate(BattleOfTheForge);
        checkFollowerAura(false, "objectives complete");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: all four allied races can accept The Battle of the Forge but have no summon aura\n" :
        "PASS native Forge acceptance, three owned faction companions following, re-entry, retry and cleanup for eight races\n");
}

void CheckForgeBattle(Route const& prepare, bool originalDuplicate)
{
    Map map(TanaanIntro, BattleOfTheForge + prepare.Race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, prepare.Race, 2700040 + prepare.Race);
    Prepare(player);
    player.SetLevel(90);
    for (uint32 prerequisite : prepare.PhaseHistory)
        player.SetRewardedQuest(prerequisite);
    player.SetRewardedQuest(prepare.Prerequisites.front());
    player.SetRewardedQuest(prepare.Quest);

    Creature& cordana = FindEnemy(map, PrepareBattleRoutes.back().Giver);
    UpdateQuestPhase(player, map, cordana);
    AcceptAt(player, map, cordana, BattleOfTheForge);
    Require(player.GetQuestStatus(BattleOfTheForge) == QUEST_STATUS_INCOMPLETE, "Cordana did not start the Forge battle");
    CheckForgeCompanions(player, true);

    auto defeat = [&](auto const& spawns, uint32 entry)
    {
        uint32 credited = 0;
        for (auto spawn : spawns)
        {
            Creature& enemy = FindEnemy(map, spawn);
            UpdateQuestPhase(player, map, enemy);
            Require(enemy.GetEntry() == entry && enemy.InSamePhase(&player) && player.GetAreaId() == 7043,
                "The Forge did not publish its original enemy in the active battle phase");
            if (credited == 0)
            {
                auto const& cordanaSummons = *player.GetSummonList(78430);
                Require(cordanaSummons.size() == 1, "The active battle lost its summoned Cordana");
                auto* companion = map.GetCreature(cordanaSummons.front());
                Require(companion && companion->IsAlive(), "The active battle lost its actual companion actor");
                // Bring the fixture follower within melee reach before exercising her native kill dispatch.
                map.CreatureRelocation(companion, enemy.GetPositionX() + 1.0f, enemy.GetPositionY(), enemy.GetPositionZ(),
                    enemy.GetOrientation());
                map.MoveAllCreaturesInMoveList();
                uint32 const damage = uint32(std::ceil(double(enemy.GetHealth(companion)) *
                    enemy.GetHealthMultiplierForTarget(companion))) + 1;
                companion->DealDamage(&enemy, damage);
                (player.*Access(BonusKillQueueTag{})).Update(100);
            }
            else
                Kill(player, map, enemy, false);
            Require(!enemy.IsAlive() && player.GetQuestObjectiveData(BattleOfTheForge, entry) == ++credited,
                "A real Blackrock kill did not provide the next quest credit");
        }
    };
    defeat(ForgeGruntSpawns, ForgeGrunt);
    defeat(ForgeWarcrusherSpawns, ForgeWarcrusher);
    Require(player.GetQuestStatus(BattleOfTheForge) == QUEST_STATUS_COMPLETE, "The native Forge objectives did not complete");
    CheckForgeCompanions(player, false);

    Creature& drek = FindEnemy(map, ForgeReceiver);
    UpdateQuestPhase(player, map, drek);
    Require(drek.InSamePhase(&player) && drek.hasInvolvedQuest(BattleOfTheForge), "The original high-ground receiver is unavailable");
    auto const* duplicate = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(TanaanIntro, DrekThar, ExtraForgeReceiver));
    bool const duplicateVisible = duplicate && duplicate->IsAlive() && duplicate->InSamePhase(&player);
    Require(duplicateVisible == originalDuplicate, "Unexpected duplicate Farseer Drek'Thar on the Forge high ground");

    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = BattleOfTheForge;
    reward.QuestGiverGUID = drek.GetGUID();
    reward.ItemChoiceID = ChooseReward(player, *sQuestDataStore->GetQuestTemplate(BattleOfTheForge));
    uint64 const before = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const after = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(BattleOfTheForge) && after > before && player.GetMoney() == after,
        "Farseer Drek'Thar did not issue one native Forge battle reward");
    Require(player.HasSceneStatus(DamExplosionScene, SCENE_LAUNCH), "The native Forge reward did not publish Dam Explosion");
    AcknowledgeScene(player, DamExplosionScene);
    if (reward.ItemChoiceID)
        player.DestroyItemCount(reward.ItemChoiceID, player.GetItemCount(reward.ItemChoiceID), true);
    std::cout << (originalDuplicate ? "EXPECTED COUNTERFACTUAL: two visible Drek'Thar spawns at the active Forge turn-in\n" :
        "PASS Forge companion/player kills, one high-ground receiver, one reward and the Dam Explosion scene\n");
}
}

int main(int argc, char** argv)
{
    bool initialized = false;
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        initialized = true;
        auto chars = CharacterDatabase.Query("SELECT DATABASE()");
        auto auth = LoginDatabase.Query("SELECT DATABASE()");
        Require(chars && chars->Fetch()[0].GetString() == "fixture_char" && auth &&
            auth->Fetch()[0].GetString() == "fixture_auth", "Use isolated character and login schemas");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        std::unordered_map<uint32, std::vector<uint32>> const maps{{TanaanIntro, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        if (std::getenv("LEGION_TANAAN_FORGEWORKER_PATHS"))
            CheckForgeworkerPaths(std::getenv("LEGION_TANAAN_FORGEWORKER_PATHS_SQL"),
                std::getenv("LEGION_TANAAN_FORGEWORKER_PATHS_BASELINE") != nullptr);
        else
        {
            auto fixtureRoutes = PrepareBattleRoutes;
            fixtureRoutes.push_back({KelidanAlliance, RACE_HUMAN, 90, KelidanAllianceGiver, KelidanReceiver, {}, {Kelidan}, 0, 0, {}, 0, false, 0, TanaanIntro});
            fixtureRoutes.push_back({KelidanHorde, RACE_ORC, 90, KelidanHordeGiver, KelidanReceiver, {}, {Kelidan}, 0, 0, {}, 0, false, 0, TanaanIntro});
            bool const checkBundles = std::getenv("LEGION_TANAAN_FORGEWORKER_BUNDLE") != nullptr;
            bool const checkForgeBattle = std::getenv("LEGION_TANAAN_FORGE_BATTLE") != nullptr;
            std::set<uint64> extraCreatures{DrekTharSpawn, MaladaarSpawn, QuarryPrisonerSpawn, QuarrySecondPrisonerSpawn, KelidanSpawn};
            if (checkForgeBattle)
            {
                extraCreatures.insert({ForgeReceiver, ExtraForgeReceiver});
                extraCreatures.insert(ForgeGruntSpawns.begin(), ForgeGruntSpawns.end());
                extraCreatures.insert(ForgeWarcrusherSpawns.begin(), ForgeWarcrusherSpawns.end());
            }
            std::set<uint64> objectSpawns{LooseWeaponSpawn, MediumWeaponRackSpawn, LargeWeaponRackSpawn, FiveWeaponRackSpawn};
            if (checkBundles)
                objectSpawns.insert(CarrierRack);
            LoadCombatFixture(fixtureRoutes, true, false, false,
                extraCreatures,
                {169095, 169096, 169097, 169098}, ApplyQuarryBlessingConditionCandidate,
                objectSpawns, []
                {
                    if (std::getenv("LEGION_TANAAN_FORGEWORKER_BUNDLE"))
                        PrepareForgeworkerBundleData();
                    ApplyForgeReceiverCandidate();
                });
            if (checkBundles)
            {
                Require(sObjectMgr->GetCreatureData(ForgeworkerCarrier), "The Forgeworker bundle fixture has no carrier spawn");
                sObjectMgr->LoadCreatureAddons();
                sWaypointMgr->Load();
            }
            LoadAllianceRally();
            LoadPrepareBattleScenes();
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_wod_dark_portal();
            sScriptMgr->SwapScriptContext(true);
            bool const forgeFollowersBaseline = std::getenv("LEGION_TANAAN_FORGE_FOLLOWERS_BASELINE") != nullptr;
            CheckForgeFollowers(forgeFollowersBaseline);
            if (checkForgeBattle)
                for (auto const& route : PrepareBattleRoutes)
                    if (route.Quest != BattleOfTheForge)
                        CheckForgeBattle(route, std::getenv("LEGION_TANAAN_FORGE_DUPLICATE_BASELINE") != nullptr);
            if (!forgeFollowersBaseline && !checkForgeBattle)
                for (auto const& route : PrepareBattleRoutes)
                    if (route.Quest != BattleOfTheForge)
                        CheckPrepareBattle(route, std::getenv("LEGION_TANAAN_PREPARE_BASELINE") != nullptr);
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    if (initialized)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
        WorldDatabase.Close();
        HotfixDatabase.Close();
        MySQL::Library_End();
    }
    return result;
}
