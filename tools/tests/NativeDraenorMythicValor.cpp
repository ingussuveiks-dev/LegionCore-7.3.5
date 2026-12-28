#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "Memory.h"

void AddSC_instance_bloodmaul_slag_mines();
void AddSC_instance_shadowmoon_burial_grounds();
void AddSC_instance_auchindoun();
void AddSC_instance_iron_docks();
void AddSC_instance_grimrail_depot();
void AddSC_instance_the_everbloom();
void AddSC_instance_upper_blackrock_spire();
void AddSC_boss_skulloc();

struct MythicValorWeeklyReset
{
    using Type = time_t World::*;
    friend Type Access(MythicValorWeeklyReset);
};
template struct FixtureAccess<MythicValorWeeklyReset, &World::m_NextInstanceWeeklyReset>;

struct MythicValorLoadCooldown
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(MythicValorLoadCooldown);
};
template struct FixtureAccess<MythicValorLoadCooldown, &Player::_LoadLfgCooldown>;

namespace
{
constexpr uint32 Valor = 1191;
Position const CityStart{-8495.0f, 1052.0f, 19.0f, 0.0f};

struct Dungeon
{
    uint32 MapId;
    uint32 Encounter;
    uint32 Entry;
    uint64 Spawn;
};

constexpr std::array Dungeons{
    Dungeon{1175, 1654, 74790, 256536}, Dungeon{1176, 1682, 76407, 256377},
    Dungeon{1182, 1714, 77734, 146900174}, Dungeon{1195, 1754, 83612, 255573},
    Dungeon{1208, 1736, 80005, 147000097}, Dungeon{1209, 1701, 76266, 256816},
    Dungeon{1279, 1756, 83846, 261083}, Dungeon{1358, 1762, 77120, 255898}
};
constexpr Dungeon const& IronDocks = Dungeons[3];
constexpr Dungeon const& SkyreachValor = Dungeons[5];

LONG WINAPI MythicValorCrashTrace(EXCEPTION_POINTERS* error)
{
    auto const imageBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
    std::cerr << "Mythic Valor probe fault RVA " << std::hex << (address >= imageBase ? address - imageBase : address)
        << std::dec << std::endl;
    return CrashTrace(error);
}

uint32 NativeSlot(Dungeon const& dungeon)
{
    uint32 result = 0;
    for (auto const* slot : sLfgDungeonsStore)
        if (slot->MapID == dungeon.MapId && slot->DifficultyID == DIFFICULTY_MYTHIC_DUNGEON &&
            slot->ExpansionLevel == EXPANSION_WARLORDS_OF_DRAENOR)
        {
            Require(!result, "The dungeon has more than one native unscaled Mythic slot");
            result = slot->ID;
        }
    Require(result != 0, "Missing a native unscaled Mythic dungeon slot");
    return result;
}

void LoadMythicValor()
{
    Require(bool(CharacterDatabase.Query("SELECT 1 WHERE DATABASE() = 'fixture_char'")), "Mythic Valor needs the isolated character schema");
    GameTime::UpdateGameTimers();
    sWorld->*Access(MythicValorWeeklyReset{}) = GameTime::GetGameTime() + 3 * DAY;

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template "
        "WHERE map IN(1175,1176,1182,1195,1208,1209,1279,1358)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters "
        "WHERE entry IN(1654,1682,1698,1701,1714,1736,1749,1754,1756,1762)");
    // The test snapshot predates the released Auchindoun and Iron Docks bindings.
    WorldDatabase.DirectExecute("DELETE FROM instance_encounters WHERE entry IN(1714,1754) AND difficulty=-1");
    WorldDatabase.DirectExecute("INSERT INTO instance_encounters(entry,difficulty,creditType,creditEntry,lastEncounterDungeon,comment) "
        "VALUES(1714,-1,0,77734,0,'Terongor'),(1754,-1,2,83612,0,'Skulloc group')");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN "
        "(256536,256377,146900174,255573,255598,255508,255472,147000097,256816,261083,255898)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(74790,76407,77734,81305,83612,80005,76266,83846,77120)");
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
    sLFGMgr->LoadLFGDungeons(true);
    sObjectMgr->LoadInstanceEncounters();
    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_bloodmaul_slag_mines();
    AddSC_instance_shadowmoon_burial_grounds();
    AddSC_instance_auchindoun();
    AddSC_instance_iron_docks();
    AddSC_instance_grimrail_depot();
    AddSC_instance_skyreach();
    AddSC_instance_the_everbloom();
    AddSC_instance_upper_blackrock_spire();
    AddSC_boss_skulloc();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 600000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 600000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(402650000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
    for (auto const& dungeon : Dungeons)
    {
        maps.try_emplace(dungeon.MapId);
        auto const* native = sDungeonEncounterStore.LookupEntry(dungeon.Encounter);
        Require(native && native->MapID == dungeon.MapId, "A final encounter was assigned to the wrong native map");
        auto const* bindings = sObjectMgr->GetDungeonEncounterList(dungeon.MapId, DIFFICULTY_MYTHIC_DUNGEON);
        Require(bindings && std::any_of(bindings->begin(), bindings->end(), [&](auto const* binding)
        {
            return binding->dbcEntry == native && binding->creditEntry == dungeon.Entry &&
                binding->creditType == (dungeon.MapId == IronDocks.MapId ? ENCOUNTER_CREDIT_SCRIPTED : ENCOUNTER_CREDIT_KILL_CREATURE);
        }), "Missing the live matching final encounter binding");
        std::cout << "POINT native map " << dungeon.MapId << " slot " << NativeSlot(dungeon) << " encounter " << dungeon.Encounter << std::endl;
    }
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void PrepareHero(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
}

Creature& AtBoss(LootPlayer& player, InstanceMap& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == map.GetId(), "Missing the placed Draenor encounter actor");
    map.LoadGrid(placement->posX, placement->posY);
    Move(player, Location(*placement));
    auto* actor = player.FindNearestCreature(entry, 20.0f);
    if (!actor || !actor->IsAlive() || actor->GetDBTableGUIDLow() != spawn)
        throw std::runtime_error("Missing placed boss " + std::to_string(entry) + " in map " + std::to_string(map.GetId()));
    return *actor;
}

void Defeat(LootPlayer& player, Creature& boss, bool petFinisher)
{
    boss.SetLootRecipient(&player);
    boss.LowerPlayerDamageReq(boss.GetHealth());
    if (petFinisher)
    {
        LootPet pet(player, *player.GetMap());
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(&boss, false);
    }
    else
        player.Kill(&boss, false);
    Require(!boss.IsAlive(), "The real encounter actor did not die through the native dispatcher");
}

uint32 CompleteDungeon(Map& city, LootPlayer& player, Dungeon const& dungeon, Difficulty mode, uint32 instanceId,
    bool petFinisher = false, LootPlayer* member = nullptr)
{
    auto const* placement = sObjectMgr->GetCreatureData(dungeon.Spawn);
    Require(placement, "Missing original end boss placement");
    MapInstanced parent(dungeon.MapId, 320);
    InstanceMap map(dungeon.MapId, 320, instanceId, mode, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(dungeon.MapId, instanceId, mode, 0, {}, 0, true, true);
    Require(save, "Missing the private dungeon save");
    map.CreateInstanceData(save);
    Require(map.GetInstanceScript(), "The original instance script must load");
    struct ReturnToCity
    {
        Map& City;
        InstanceMap& Instance;
        LootPlayer& Player;
        LootPlayer* Member;
        ~ReturnToCity()
        {
            for (auto* hero : {&Player, Member})
                if (hero && hero->GetMap() == &Instance)
                {
                    hero->SetPhaseMask(1, false);
                    hero->SetPhaseId({}, false);
                    Visit(*hero, City, CityStart);
                    hero->UnbindInstance(Instance.GetId(), Instance.GetDifficultyID(), true);
                }
        }
    } restore{city, map, player, member};
    Visit(player, map, Location(*placement));
    player.SetPhaseMask(placement->phaseMask, false);
    player.SetPhaseId(placement->PhaseID, false);
    if (member)
    {
        Visit(*member, map, Location(*placement));
        member->SetPhaseMask(placement->phaseMask, false);
        member->SetPhaseId(placement->PhaseID, false);
    }
    uint32 const before = player.GetCurrency(Valor);

    if (dungeon.MapId == IronDocks.MapId)
    {
        Defeat(player, AtBoss(player, map, 81305, 255472), false);
        Defeat(player, AtBoss(player, map, dungeon.Entry, dungeon.Spawn), false);
        Defeat(player, AtBoss(player, map, 83613, 255598), false);
        Require(player.GetCurrency(Valor) == before, "A non-final boss or partial Skulloc encounter awarded Valor");
        Defeat(player, AtBoss(player, map, 83616, 255508), petFinisher);
    }
    else
    {
        auto& boss = AtBoss(player, map, dungeon.Entry, dungeon.Spawn);
        Require(boss.IsDungeonBoss(), "The live creature is missing its dungeon encounter binding");
        uint32 const beforeMask = map.GetInstanceScript()->GetCompletedEncounterMask();
        map.UpdateEncounterState(ENCOUNTER_CREDIT_KILL_CREATURE, boss.GetEntry(), &boss, &player);
        Require(player.GetCurrency(Valor) == before, "A live final boss awarded completion without a kill");
        map.GetInstanceScript()->SetCompletedEncountersMask(beforeMask);
        Defeat(player, boss, petFinisher);
    }

    auto const* native = sDungeonEncounterStore.LookupEntry(dungeon.Encounter);
    Require(map.GetInstanceScript()->GetCompletedEncounterMask() & (1u << native->Bit), "The actual final encounter did not reach the native completion mask");
    return player.GetCurrency(Valor) - before;
}

void ReloadClaims(LootPlayer& player, uint32 expectedValor, size_t count)
{
    bool persisted = false;
    for (uint32 attempt = 0; attempt < 300 && !persisted; ++attempt)
    {
        auto result = CharacterDatabase.PQuery("SELECT total_count,(SELECT COUNT(*) FROM character_lfg_cooldown WHERE guid=" UI64FMTD ") "
            "FROM character_currency WHERE guid=" UI64FMTD " AND currency=1191", player.GetGUIDLow(), player.GetGUIDLow());
        persisted = result && result->Fetch()[0].GetUInt32() == expectedValor && result->Fetch()[1].GetUInt32() == count;
        if (!persisted)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Require(persisted, "Native completion did not persist currency and weekly receipts without a character save");
    player.ResetLootCooldown();
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_PLAYER_LFGCOOLDOWN);
    statement->setUInt64(0, player.GetGUIDLow());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&player](PreparedQueryResult rows) {
        (player.*Access(MythicValorLoadCooldown{}))(std::move(rows));
    });
    for (uint32 attempt = 0; attempt < 300 && !query.InvokeIfReady(); ++attempt)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
}

void CheckMythicValor()
{
    SetUnhandledExceptionFilter(MythicValorCrashTrace);
    LoadMythicValor();
    Map city(0, 320, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(city, "Draenor Mythic leader"), city, 402650, CityStart);
    PrepareHero(player, RACE_HUMAN);
    uint32 instance = 6651000;

    if (std::getenv("LEGION_DRAENOR_MYTHIC_BASELINE"))
    {
        Require(CompleteDungeon(city, player, SkyreachValor, DIFFICULTY_MYTHIC_DUNGEON, instance, true) == 0 &&
            !player.IsLfgCooldown(NativeSlot(SkyreachValor)), "Expected a real Mythic Viryx victory without Valor");
        std::cout << "EXPECTED COUNTERFACTUAL native Mythic Viryx victory awarded no Valor\n";
        return;
    }

    for (Difficulty mode : {DIFFICULTY_NORMAL, DIFFICULTY_HEROIC, DIFFICULTY_MYTHIC_KEYSTONE})
        Require(CompleteDungeon(city, player, SkyreachValor, mode, instance++) == 0 &&
            !player.IsLfgCooldown(NativeSlot(SkyreachValor)), "A non-Mythic completion consumed the reward");

    for (auto const& dungeon : Dungeons)
    {
        uint32 result = 0;
        if (dungeon.MapId == IronDocks.MapId)
        {
            LootPlayer member(KeepSession(city, "Present Mythic group member"), city, 402651, CityStart);
            LootPlayer absent(KeepSession(city, "Absent Mythic group member"), city, 402652, CityStart);
            PrepareHero(member, RACE_HUMAN);
            PrepareHero(absent, RACE_HUMAN);
            auto* party = new Group();
            Require(party->Create(&player), "Could not create the native dungeon party");
            sGroupMgr->AddGroup(party);
            auto cleanup = Trinity::make_unique_ptr_with_deleter(party, [](Group* group) { group->Disband(); });
            Require(party->AddMember(&member) && party->AddMember(&absent), "Could not join the native dungeon party");
            result = CompleteDungeon(city, player, dungeon, DIFFICULTY_MYTHIC_DUNGEON, instance++, true, &member);
            Require(member.GetCurrency(Valor) == 300 && member.IsLfgCooldown(NativeSlot(dungeon)) &&
                absent.GetCurrency(Valor) == 0 && !absent.IsLfgCooldown(NativeSlot(dungeon)),
                "The native Mythic award did not distinguish present and absent group members");
        }
        else
            result = CompleteDungeon(city, player, dungeon, DIFFICULTY_MYTHIC_DUNGEON, instance++, true);
        Require(result == 300 &&
            player.IsLfgCooldown(NativeSlot(dungeon)), "The qualifying native final encounter did not award 300 weekly Valor");
        std::cout << "POINT dungeon " << dungeon.MapId << " awarded 300 Valor" << std::endl;
    }
    ReloadClaims(player, 2400, 8);
    for (auto const& dungeon : Dungeons)
        Require(player.IsLfgCooldown(NativeSlot(dungeon)), "Native login lost a weekly Mythic completion");
    Require(CompleteDungeon(city, player, SkyreachValor, DIFFICULTY_MYTHIC_DUNGEON, instance++) == 0,
        "A new instance reopened the same weekly reward after reloading");

    time_t const now = GameTime::GetGameTime();
    time_t const weekly = sWorld->getNextInstanceWeeklyReset();
    GameTime::GameTime = weekly + 1;
    sWorld->*Access(MythicValorWeeklyReset{}) = weekly + WEEK;
    Require(CompleteDungeon(city, player, SkyreachValor, DIFFICULTY_MYTHIC_DUNGEON, instance++) == 300,
        "A new week did not reopen the Mythic reward");
    ReloadClaims(player, 2700, 8);
    Require(player.IsLfgCooldown(NativeSlot(SkyreachValor)) && !player.IsLfgCooldown(NativeSlot(IronDocks)),
        "Native login did not distinguish the current week from expired receipts");
    GameTime::GameTime = now;
    sWorld->*Access(MythicValorWeeklyReset{}) = weekly;
    LootPlayer horde(KeepSession(city, "Independent Horde Mythic player"), city, 402653, CityStart);
    PrepareHero(horde, RACE_ORC);
    Require(CompleteDungeon(city, horde, SkyreachValor, DIFFICULTY_MYTHIC_DUNGEON, instance) == 300,
        "Another character's completion consumed the Horde player's specific weekly reward");
    std::cout << "PASS eight placed bosses, exact mode, grouped Skulloc encounter, pet credit, persisted currency, repeat and weekly reset\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMythicValor, false); }
