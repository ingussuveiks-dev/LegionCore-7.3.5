#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY

void AddSC_instance_highmaul();
void AddSC_instance_blackrock_foundry();
void AddSC_instance_hellfire_citadel();

struct RaidFinderWeeklyReset
{
    using Type = time_t World::*;
    friend Type Access(RaidFinderWeeklyReset);
};
template struct FixtureAccess<RaidFinderWeeklyReset, &World::m_NextInstanceWeeklyReset>;

struct RaidFinderLoadCooldown
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(RaidFinderLoadCooldown);
};
template struct FixtureAccess<RaidFinderLoadCooldown, &Player::_LoadLfgCooldown>;

namespace
{
constexpr uint32 Valor = 1191;
constexpr uint32 Highmaul = 1228;
constexpr uint32 Foundry = 1205;
constexpr uint32 Citadel = 1448;
constexpr uint32 ArchimondeWing = 986;
constexpr uint64 ArchimondeSpawn = 504707;
Position const CityStart{-8495.0f, 1052.0f, 19.0f, 0.0f};
constexpr std::array Wings{823u, 846u, 847u, 848u, 849u, 850u, 851u, 982u, 983u, 984u, 985u, 986u};

LONG WINAPI RaidFinderCrashTrace(EXCEPTION_POINTERS* error)
{
    auto const imageBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
    std::cerr << "Raid Finder probe fault RVA " << std::hex << (address >= imageBase ? address - imageBase : address)
        << std::dec << std::endl;
    return CrashTrace(error);
}

std::string EncounterIds()
{
    std::string ids;
    for (auto const* encounter : sDungeonEncounterStore)
        if (encounter->MapID == Highmaul || encounter->MapID == Foundry || encounter->MapID == Citadel)
        {
            if (!ids.empty())
                ids += ',';
            ids += std::to_string(encounter->ID);
        }
    return ids;
}

void LoadRaidFinderValor()
{
    Require(bool(CharacterDatabase.Query("SELECT 1 WHERE DATABASE() = 'fixture_char'")), "Raid Finder probe needs a private character schema");
    GameTime::UpdateGameTimers();
    sWorld->*Access(RaidFinderWeeklyReset{}) = GameTime::GetGameTime() + 3 * DAY;

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37505,37506,40829) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 3);
    for (uint32 id : {37505, 37506, 40829})
    {
        auto flags = WorldDatabase.PQuery("SELECT SpecialFlags FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(flags), "Missing a native Raid Finder reward quest");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(flags->Fetch()[0].GetUInt32());
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map IN(1205,1228,1448)");
    std::string const ids = EncounterIds();
    Require(!ids.empty(), "The client encounter catalog did not load");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry IN(" + ids + ")").c_str());
    WorldDatabase.DirectExecute("UPDATE instance_encounters SET creditType=2 WHERE entry=1794 AND creditEntry=90296");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE lfg_dungeon_rewards SELECT * FROM legion_world.lfg_dungeon_rewards "
        "WHERE dungeonId IN(823,846,847,848,849,850,851,982,983,984,985,986)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=504707");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=91331");
    // The fixture predates these auxiliary registrations in the released Citadel script.
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names (PRIMARY KEY(spell_id,ScriptName)) "
        "SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(183023,184053,189647,189665,190466)");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_attunement_portal' WHERE entry IN(96233,96234)");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_assault_cannon' WHERE entry=90018");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_assault_gate' WHERE entry=90019");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_socrethar_construct' WHERE entry=90296");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_socrethar_soul' WHERE entry=92330");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_hfc_socrethar_reinforcement' WHERE entry IN(91938,91941,92767,95101)");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names(spell_id,ScriptName) VALUES "
        "(183023,'spell_hfc_socrethar_owned_soul'),(184053,'spell_hfc_socrethar_owned_soul'),(190466,'spell_hfc_socrethar_incomplete_binding'),"
        "(189647,'spell_hfc_attunement_flight'),(189665,'spell_hfc_attunement_flight'),"
        "(189647,'spell_hfc_attunement_flight_timeout'),(189665,'spell_hfc_attunement_flight_timeout')");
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
    AddSC_instance_highmaul();
    AddSC_instance_blackrock_foundry();
    AddSC_instance_hellfire_citadel();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 600000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 600000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(402640000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {Foundry, {}}, {Highmaul, {}}, {Citadel, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void KillArchimonde(LootPlayer& player, InstanceMap& raid, bool petFinisher)
{
    auto const* placement = sObjectMgr->GetCreatureData(ArchimondeSpawn);
    Require(placement && placement->mapid == Citadel, "Missing the original Archimonde spawn");
    raid.LoadGrid(placement->posX, placement->posY);
    Move(player, Location(*placement));
    auto* boss = player.FindNearestCreature(91331, 25.0f);
    Require(boss && boss->IsAlive() && boss->GetDBTableGUIDLow() == ArchimondeSpawn && boss->IsDungeonBoss(),
        "The original Archimonde actor did not publish");
    boss->SetLootRecipient(&player);
    boss->LowerPlayerDamageReq(boss->GetHealth());
    if (petFinisher)
    {
        LootPet pet(player, raid);
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(boss, false);
    }
    else
        player.Kill(boss, false);
    Require(!boss->IsAlive(), "The real encounter did not reach the native death dispatcher");
}

uint32 RunWing(LootPlayer& player, Map& city, uint32 wing, uint32 instanceId, bool savedExtraBit = false, bool testOtherCopy = false)
{
    auto const* data = sLFGMgr->GetLFGDungeon(wing);
    auto const* reward = sLFGMgr->GetDungeonReward(wing, player.getLevel());
    Require(data && data->dbc->IsRaidFinder() && data->expansion == EXPANSION_WARLORDS_OF_DRAENOR &&
        reward && reward->encounterMask, "Missing a native Draenor Raid Finder wing or mask");
    auto const mapId = uint32(data->map);
    auto const mode = Difficulty(data->difficulty);
    auto const* encounters = sObjectMgr->GetDungeonEncounterList(mapId, mode);
    Require(encounters, "No live encounter rows for the native raid");
    uint32 boundMask = 0;
    uint32 otherBit = 0;
    std::vector<DungeonEncounter const*> wingEncounters;
    for (auto const* encounter : *encounters)
    {
        uint32 const bit = 1u << encounter->dbcEntry->Bit;
        if (reward->encounterMask & bit)
        {
            wingEncounters.push_back(encounter);
            boundMask |= bit;
        }
        else
            otherBit = bit;
    }
    Require(boundMask == reward->encounterMask && otherBit && !wingEncounters.empty(), "The wing's bits must match live encounter rows");

    MapInstanced parent(mapId, 320);
    InstanceMap raid(mapId, 320, instanceId, mode, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(mapId, instanceId, mode, savedExtraBit ? otherBit : 0, {}, 0, true, true);
    Require(save, "Missing a private Raid Finder instance save");
    raid.CreateInstanceData(save);
    auto* script = raid.GetInstanceScript();
    Require(script, "The original Raid Finder instance script must load");
    Require(!savedExtraBit || (script->GetCompletedEncounterMask() & otherBit), "The reloaded raid lost the other wing's saved encounter bit");
    uint32 const before = player.GetCurrency(Valor);

    Visit(player, raid, {data->x, data->y, data->z, data->o});
    struct ReturnToCity
    {
        LootPlayer& Player;
        Map& City;
        uint32 MapId;
        Difficulty Mode;
        ~ReturnToCity()
        {
            if (auto* party = Player.GetGroup())
                party->Disband();
            Visit(Player, City, CityStart);
            Player.UnbindInstance(MapId, Mode, true);
        }
    } restore{player, city, mapId, mode};

    lfg::LfgProposal proposal(wing);
    proposal.leader = player.GetGUID();
    proposal.queueId = wing;
    proposal.players[proposal.leader].role = lfg::PLAYER_ROLE_TANK;
    proposal.players[proposal.leader].accept = lfg::LFG_ANSWER_AGREE;
    (sLFGMgr->*Access(CoinSelection{}))(proposal.leader, {Wings.front(), wing}, wing);
    (sLFGMgr->*Access(CoinQueueState{}))(proposal.leader, lfg::LFG_STATE_DUNGEON, wing);
    (sLFGMgr->*Access(CoinProposal{}))(proposal);
    auto* group = player.GetGroup();
    Require(group && group->isLFGGroup(), "The original LFG proposal must create its raid group");
    ObjectGuid const party = group->GetGUID();

    if (testOtherCopy)
    {
        Map other(mapId, 320, instanceId + 1, mode);
        sLFGMgr->FinishDungeon(party, wing, &other);
        Tick(player, 200);
        Require(player.GetCurrency(Valor) == before && !player.IsLfgCooldown(wing) &&
            sLFGMgr->GetState(party, wing) == lfg::LFG_STATE_DUNGEON,
            "A different copy of the assigned map paid or finished this group's run");
    }

    for (size_t i = 0; i < wingEncounters.size(); ++i)
    {
        auto const* binding = wingEncounters[i];
        if (wing == ArchimondeWing)
            KillArchimonde(player, raid, player.GetTeam() == ALLIANCE);
        else
            raid.UpdateEncounterState(binding->creditType, binding->creditEntry, &player, &player);
        Tick(player, 200);
        if (i + 1 < wingEncounters.size())
            Require(player.GetCurrency(Valor) == before && sLFGMgr->GetState(party, wing) != lfg::LFG_STATE_FINISHED_DUNGEON,
                "A partial wing awarded the weekly reward");
    }
    Require((script->GetCompletedEncounterMask() & boundMask) == boundMask &&
        sLFGMgr->GetState(party, wing) == lfg::LFG_STATE_FINISHED_DUNGEON, "The completed wing did not finish through the native encounter path");
    sLFGMgr->FinishDungeon(party, wing, &raid);
    Tick(player, 200);
    return player.GetCurrency(Valor) - before;
}

void CheckPersistedClaims(LootPlayer& player, uint32 expectedValor, time_t newDeadline, bool renewed)
{
    for (uint32 attempt = 0; attempt < 300; ++attempt)
    {
        auto balance = CharacterDatabase.PQuery("SELECT total_count FROM character_currency WHERE guid=" UI64FMTD " AND currency=%u",
            player.GetGUIDLow(), Valor);
        auto rows = CharacterDatabase.PQuery("SELECT dungeonId,respawnTime FROM character_lfg_cooldown WHERE guid=" UI64FMTD " ORDER BY dungeonId",
            player.GetGUIDLow());
        if (balance && balance->Fetch()[0].GetUInt32() == expectedValor && rows && rows->GetRowCount() == Wings.size())
        {
            bool matching = true;
            for (uint32 wing : Wings)
            {
                auto const* row = rows->Fetch();
                time_t const expected = renewed && wing != 847 && wing != ArchimondeWing ? newDeadline - WEEK : newDeadline;
                matching &= row[0].GetUInt32() == wing && row[1].GetUInt32() == uint32(expected);
                rows->NextRow();
            }
            if (matching)
                return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Require(false, "The native reward failed to persist Valor and every wing receipt without a separate character save");
}

void ReloadWeeklyClaims(LootPlayer& player)
{
    player.ResetLootCooldown();
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_PLAYER_LFGCOOLDOWN);
    statement->setUInt64(0, player.GetGUIDLow());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&player](PreparedQueryResult rows) {
        (player.*Access(RaidFinderLoadCooldown{}))(std::move(rows));
    });
    for (uint32 attempt = 0; attempt < 300 && !query.InvokeIfReady(); ++attempt)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    for (uint32 wing : Wings)
        Require(player.IsLfgCooldown(wing), "The prepared login query lost a wing's independent weekly claim");
}

void CheckRaidFinderValor()
{
    SetUnhandledExceptionFilter(RaidFinderCrashTrace);
    LoadRaidFinderValor();
    Map city(0, 320, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(city, "Draenor Raid Finder player"), city, 402640, CityStart);
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);

    if (std::getenv("LEGION_DRAENOR_LFR_BASELINE"))
    {
        Require(RunWing(player, city, ArchimondeWing, 6641000) == 75 &&
            player.IsLfgCooldown(Wings.front()) && !player.IsLfgCooldown(ArchimondeWing),
            "Expected Archimonde's wing to get the first selected wing's 75 Valor and receipt");
        std::cout << "EXPECTED COUNTERFACTUAL Archimonde paid 75 Valor and consumed the other wing's weekly reward\n";
        return;
    }

    uint32 instanceId = 6641100;
    for (uint32 wing : Wings)
    {
        uint32 const expected = wing >= 982 ? 150 : 75;
        Require(RunWing(player, city, wing, instanceId++, wing == 984, wing == 982) == expected &&
            player.IsLfgCooldown(wing), "An assigned wing failed to award its exact weekly Valor");
        auto const* data = sLFGMgr->GetLFGDungeon(wing);
        std::cout << "POINT wing " << wing << " map " << data->map << " paid " << expected << " Valor" << std::endl;
    }
    Require(player.GetCurrency(Valor) == 1275, "The twelve weekly wings did not award their expected total");
    time_t const weekly = sWorld->getNextInstanceWeeklyReset();
    CheckPersistedClaims(player, 1275, weekly, false);
    ReloadWeeklyClaims(player);
    Require(RunWing(player, city, 847, instanceId++) == 0 &&
        RunWing(player, city, ArchimondeWing, instanceId++) == 0, "A repeat wing paid again after loading cooldowns");

    time_t const now = GameTime::GetGameTime();
    GameTime::GameTime = weekly + 1;
    sWorld->*Access(RaidFinderWeeklyReset{}) = weekly + WEEK;
    Require(RunWing(player, city, 847, instanceId++) == 75 &&
        RunWing(player, city, ArchimondeWing, instanceId++) == 150, "The new week did not restore the wing rewards independently");
    CheckPersistedClaims(player, 1500, weekly + WEEK, true);
    GameTime::GameTime = now;
    sWorld->*Access(RaidFinderWeeklyReset{}) = weekly;

    LootPlayer horde(KeepSession(city, "Independent Horde Raid Finder player"), city, 402641, CityStart);
    PrepareVisitor(horde, RACE_ORC);
    horde.SetLevel(100);
    horde.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    Require(RunWing(horde, city, ArchimondeWing, instanceId) == 150 && horde.IsLfgCooldown(ArchimondeWing),
        "Another character's Archimonde claim blocked the Horde player");
    std::cout << "PASS 12 native Raid Finder wings, exact instance, bonus saved bit, persisted per-wing rewards, repeats and weekly expiry\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRaidFinderValor, false); }
