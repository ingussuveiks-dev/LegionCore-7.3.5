#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "AchievementMgr.h"
#include "DisableMgr.h"
#include "DraenorDungeonDailies.h"
#include "GameTime.h"
#include "Group.h"
#include "LootMgr.h"
#include "QuestPackets.h"

void AddSC_garrison_general();

struct DailyDungeonReset
{
    using Type = time_t World::*;
    friend Type Access(DailyDungeonReset);
};
template struct FixtureAccess<DailyDungeonReset, &World::m_NextDailyQuestReset>;

struct DailyDungeonInitReset
{
    using Type = void (World::*)();
    friend Type Access(DailyDungeonInitReset);
};
template struct FixtureAccess<DailyDungeonInitReset, &World::InitDailyQuestResetTime>;

struct DailyDungeonSave
{
    using Type = void (Player::*)(CharacterDatabaseTransaction&);
    friend Type Access(DailyDungeonSave);
};
template struct FixtureAccess<DailyDungeonSave, &Player::_SaveQuestStatus>;

template <int slot>
struct DailyDungeonLoad
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(DailyDungeonLoad<slot>);
};
template struct FixtureAccess<DailyDungeonLoad<0>, &Player::_LoadQuestStatus>;
template struct FixtureAccess<DailyDungeonLoad<1>, &Player::_LoadQuestStatusObjectives>;

struct DailyDungeonEvents
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(DailyDungeonEvents);
};
template struct FixtureAccess<DailyDungeonEvents, &Unit::m_Functions>;

struct DailyDungeonLoot
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(DailyDungeonLoot);
};
template struct FixtureAccess<DailyDungeonLoot, &LootStore::LoadLootTable>;

namespace
{
namespace Dailies = DraenorDungeonDailies;

struct Hall
{
    uint32 MapId;
    uint8 Race;
    uint64 Giver;
    uint64 Receiver;
};

constexpr Hall Frostwall{1153, RACE_ORC, 25300920, 261202};
constexpr Hall Lunarfall{1159, RACE_HUMAN, 261386, 261387};
constexpr uint32 SavedPlayer = 2804480;
constexpr uint32 Resources = CURRENCY_TYPE_GARRISON_RESOURCES;

struct BossPlacement
{
    uint32 MapId;
    uint64 Spawn;
    uint64 HeroicSpawn = 0;
};

constexpr std::array<BossPlacement, 8> Placements{{
    {1182,146900174}, {1175,146788013,146789504}, {1208,147000097}, {1195,255573},
    {1176,256377}, {1209,256816}, {1279,261083}, {1358,255898}
}};

struct Visitor : NativePlayer
{
    Visitor(WorldSession& session, Map& map, uint64 id, Position const& position, uint8 race) : NativePlayer(&session, map, id, position)
    {
        SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
        setFactionForRace(race);
        SetLevel(100);
        SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(getLevel()));
        GetAchievementMgr()->m_canUpdateAchiev = 1;
        session.SetMap(&map);
    }

    ~Visitor() { GetSession()->SetPlayer(nullptr); }
};

struct DungeonParty : Group
{
    DungeonParty(Player& first, Player& second) : Members{&first, &second}
    {
        for (auto player : Members)
        {
            MemberSlot member;
            member.Guid = player->GetGUID();
            member.Class = player->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(member);
            player->SetGroup(this, 0);
        }
    }

    ~DungeonParty()
    {
        for (auto player : Members)
            player->SetGroup(nullptr);
    }

    std::array<Player*, 2> Members;
};

void LoadDailies(bool baseline)
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "An isolated character schema is required");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    DisableMgr::LoadDisables();
    Require(sObjectMgr->LoadTrinityStrings(), "The original NPC text is missing");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    sScriptMgr->SwapScriptContext(true);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN "
        "(25300920,261202,261386,261387,146900174,146788013,146789504,147000097,255573,256377,256816,261083,255898)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(77734,74790,80005,83612,76407,76266,83846,77120)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters "
        "WHERE creditType=0 AND creditEntry IN(77734,74790,80005,83612,76407,76266,83846,77120)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE (quest BETWEEN 37780 AND 37796 AND quest<>37788) OR quest IN(37756,37766)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE (quest BETWEEN 37780 AND 37796 AND quest<>37788) OR quest IN(37756,37766)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry BETWEEN 37780 AND 37796 AND SourceEntry<>37788");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::unordered_map<uint32, std::vector<uint32>> maps{{1153,{}},{1159,{}}};
    for (auto const& placement : Placements)
        maps.emplace(placement.MapId, std::vector<uint32>{});
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);

    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    if (!baseline)
    {
        sConditionMgr->LoadConditions();
        sObjectMgr->LoadInstanceEncounters();
        Require((LootTemplates_Creature.*Access(DailyDungeonLoot{}))() > 0, "The fixture did not load authored boss loot");
    }
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
}

Position SpawnPosition(uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement, "Missing authored actor placement");
    return {placement->posX, placement->posY, placement->posZ, placement->orientation};
}

Creature& LoadActor(Player& player, Map& map, uint64 spawn)
{
    Position const position = SpawnPosition(spawn);
    map.LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto actor = player.FindNearestCreature(sObjectMgr->GetCreatureData(spawn)->id, 100.f, true);
    Require(actor && actor->GetDBTableGUIDLow() == spawn, "The authored actor did not publish");
    return *actor;
}

void Relocate(Player& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
}

void Accept(Player& player, Creature const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    packet.QuestGiverGUID = giver.GetGUID();
    packet.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(packet);
}

void Reward(Player& player, Creature const& receiver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestGiverGUID = receiver.GetGUID();
    packet.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(packet);
}

void CheckHall(Hall const& hall, bool baseline)
{
    MapInstanced parent(hall.MapId, 300);
    InstanceMap map(hall.MapId, 300, hall.MapId, DIFFICULTY_NORMAL, &parent);
    WorldSession session(0, "Isolated Draenor dungeon daily", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    Visitor player(session, map, 2804481 + (hall.Race == RACE_ORC), SpawnPosition(hall.Giver), hall.Race);
    Creature& giver = LoadActor(player, map, hall.Giver);
    Creature& receiver = LoadActor(player, map, hall.Receiver);
    bool const horde = hall.Race == RACE_ORC;
    auto questFor = [horde](Dailies::Dungeon const& dungeon) { return horde ? dungeon.Horde : dungeon.Alliance; };
    auto& reset = sWorld->*Access(DailyDungeonReset{});
    auto const firstDay = (GameTime::GetGameTime() / DAY / 8 + 1) * 8;
    reset = firstDay * DAY;
    if (baseline)
    {
        auto const& first = Dailies::Rotation.front();
        Require(giver.hasQuest(questFor(first)) && !giver.hasQuest(questFor(Dailies::Rotation.back())),
            "The broken offer baseline was not reproduced");
        auto const questId = questFor(first);
        Accept(player, giver, questId);
        reset += DAY;
        player.DailyReset();
        Require(player.IsActiveQuest(questId), "The old daily was expected to survive a reset");
        std::cout << "EXPECTED COUNTERFACTUAL: missing garrison offers and the old accepted daily survives a reset\n";
        return;
    }

    for (size_t index = 0; index < Dailies::Rotation.size(); ++index)
    {
        reset = (firstDay + index) * DAY;
        auto const& chosen = Dailies::Rotation[index];
        uint32 const questId = questFor(chosen);
        auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
        for (auto const& candidate : Dailies::Rotation)
        {
            uint32 const id = questFor(candidate);
            auto const* current = sQuestDataStore->GetQuestTemplate(id);
            auto const* opposite = sQuestDataStore->GetQuestTemplate(horde ? candidate.Alliance : candidate.Horde);
            Require(current && current->IsDaily() && current->IsRepeatable() && giver.hasQuest(id) && receiver.hasInvolvedQuest(id),
                "A daily is missing its original admission or turn-in data");
            Require(player.CanTakeQuest(current, false) == (id == questId) && opposite && !player.CanTakeQuest(opposite, false),
                "The rotating offer is missing, duplicated or available to the wrong faction");
        }

        Relocate(player, giver.GetPosition());
        player.SetLevel(quest->MinLevel - 1);
        Accept(player, giver, questId);
        Require(!player.IsActiveQuest(questId), "The daily admitted a player below its boss's level requirement");
        player.SetLevel(100);
        Accept(player, giver, questId);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(quest, false),
            "The ordinary offer did not accept the daily as incomplete");
        player.KilledMonsterCredit(299);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "An unrelated kill finished the daily");
        player.KilledMonsterCredit(chosen.Boss);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "The final boss objective did not complete");

        Relocate(player, receiver.GetPosition());
        uint32 const balance = player.GetCurrency(Resources);
        Reward(player, receiver, questId);
        Reward(player, receiver, questId);
        Require(player.GetCurrency(Resources) == balance + 175 && player.IsQuestDailyRewarded(questId) &&
            !player.CanTakeQuest(quest, false), "Turn-in did not pay exactly 175 once or missed the daily lockout");
        reset += DAY;
        player.DailyReset();
        Require(!player.IsQuestDailyRewarded(questId), "Daily reset left the previous day's reward lockout active");
        std::cout << "PASS native daily offer, boss objective and reward " << questId << '\n';
    }
}

void CheckResetClock(bool baseline)
{
    auto const now = GameTime::GetGameTime();
    time_t const baselineReward = now - 2 * DAY;
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE character_queststatus_daily (time INT UNSIGNED NOT NULL)");
    CharacterDatabase.DirectExecute(("INSERT INTO character_queststatus_daily (time) VALUES (" +
        std::to_string(baselineReward) + ")").c_str());
    (sWorld->*Access(DailyDungeonInitReset{}))();
    CharacterDatabase.DirectExecute("DROP TEMPORARY TABLE character_queststatus_daily");
    auto const pending = sWorld->GetNextDailyQuestsResetTime();
    if (baseline)
    {
        Require(pending == baselineReward, "The old restart schedule was expected to use the previous reward time");
        std::cout << "EXPECTED COUNTERFACTUAL: startup used the old reward timestamp instead of the missed reset boundary\n";
    }
    else
    {
        tm local{};
        localtime_r(&pending, &local);
        Require(local.tm_hour == 6 && local.tm_min == 0 && pending <= now && pending + DAY > now,
            "After downtime the pending reset moved away from the latest daily boundary");
        std::cout << "PASS downtime restart keeps the pending reset at the realm's daily boundary\n";
    }
}

PreparedQueryResult QueryCheckpoint(CharacterDatabaseStatements statement)
{
    auto* query = CharacterDatabase.GetPreparedStatement(statement);
    query->setUInt32(0, 0);
    query->setUInt64(1, SavedPlayer);
    PreparedQueryResult result;
    auto callback = CharacterDatabase.AsyncQuery(query).WithPreparedCallback([&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading saved quest state");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return result;
}

void SaveCheckpoint(Player& player)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    (player.*Access(DailyDungeonSave{}))(transaction);
    CharacterDatabase.CommitTransaction(transaction);
}

void LoadCheckpoint(Player& player)
{
    (player.*Access(DailyDungeonLoad<0>{}))(QueryCheckpoint(CHAR_SEL_CHARACTER_QUESTSTATUS));
    (player.*Access(DailyDungeonLoad<1>{}))(QueryCheckpoint(CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES));
}

void CheckResetAndLogin()
{
    MapInstanced parent(Frostwall.MapId, 300);
    InstanceMap map(Frostwall.MapId, 300, Frostwall.MapId, DIFFICULTY_NORMAL, &parent);
    WorldSession session(0, "Isolated daily checkpoint", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    auto& reset = sWorld->*Access(DailyDungeonReset{});
    auto const now = GameTime::GetGameTime();
    auto const end = now + HOUR;
    auto const day = Dailies::CurrentDay(end, now);
    auto const& dungeon = Dailies::Rotation[day % Dailies::Rotation.size()];
    uint32 const questId = dungeon.Horde;
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    CharacterDatabase.DirectExecute("DELETE FROM character_queststatus WHERE guid=2804480 AND quest BETWEEN 37780 AND 37796 AND quest<>37788");
    CharacterDatabase.DirectExecute("DELETE FROM character_queststatus_objectives WHERE guid=2804480 AND quest BETWEEN 37780 AND 37796 AND quest<>37788");
    Position const start = SpawnPosition(Frostwall.Giver);
    Position const finish = SpawnPosition(Frostwall.Receiver);
    reset = end;
    {
        Visitor player(session, map, SavedPlayer, start, Frostwall.Race);
        Creature& giver = LoadActor(player, map, Frostwall.Giver);
        player.RemoveActiveQuest(44746); // The shared fixture initializes this unrelated task.
        Accept(player, giver, questId);
        player.KilledMonsterCredit(dungeon.Boss);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "Could not seed a completed daily checkpoint");
        SaveCheckpoint(player);
        auto persisted = QueryCheckpoint(CHAR_SEL_CHARACTER_QUESTSTATUS);
        Require(persisted && persisted->GetRowCount() == 1 && persisted->Fetch()[0].GetUInt32() == questId &&
            persisted->Fetch()[2].GetUInt32() == day, "Saved daily did not keep its original rotation");
    }
    {
        Visitor player(session, map, SavedPlayer, finish, Frostwall.Race);
        Creature& receiver = LoadActor(player, map, Frostwall.Receiver);
        LoadCheckpoint(player);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && player.CanRewardQuest(quest, false),
            "A same-day login lost actual saved boss credit");
        player.AddQuest(sQuestDataStore->GetQuestTemplate(37756), nullptr);
        reset += DAY;
        Reward(player, receiver, questId);
        Require(!player.GetCurrency(Resources), "A late reward packet paid before reset cleanup");
        player.DailyReset();
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_NONE && player.FindQuestSlot(questId) == MAX_QUEST_LOG_SIZE &&
            player.IsActiveQuest(37756), "The reset left the old daily or removed a distinct weekly");
    }
    reset = end + 8 * DAY;
    {
        Visitor player(session, map, SavedPlayer, start, Frostwall.Race);
        Creature& giver = LoadActor(player, map, Frostwall.Giver);
        LoadCheckpoint(player);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_NONE && player.CanTakeQuest(quest, false),
            "The old completed save returned when its dungeon rotated back");
        Accept(player, giver, questId);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(questId, dungeon.Boss),
            "The next daily attempt inherited the old boss credit");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(questId);
        session.HandleQuestLogRemoveQuest(abandon);
        Require(player.CanTakeQuest(quest, false), "An abandoned daily cannot be retried on the same day");
        Accept(player, giver, questId);
        reset += DAY;
        player.DailyReset();
        Require(!player.IsActiveQuest(questId), "An uncompleted daily survived reset");
    }

    reset = end;
    for (bool stale : {false, true})
    {
        CharacterDatabase.PExecute("UPDATE character_queststatus SET timer=%u WHERE guid=%u AND quest=%u",
            uint32(stale ? end - DAY - 1 : now), SavedPlayer, questId);
        Visitor player(session, map, SavedPlayer, finish, Frostwall.Race);
        LoadCheckpoint(player);
        Require((player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE) == !stale,
            "Legacy save timestamp was misclassified at login");
    }
    std::cout << "PASS same-day saved objective, completed and incomplete expiry, late reward rejection, eight-day return, retry and legacy login\n";
}

void CheckBossDeaths()
{
    auto const& rotations = Dailies::Rotation;
    auto& reset = sWorld->*Access(DailyDungeonReset{});
    reset = GameTime::GetGameTime() + HOUR;
    uint32 instanceId = 9630000;
    for (size_t index = 0; index < rotations.size(); ++index)
    {
        auto const& placement = Placements[index];
        auto const& dungeon = rotations[index];
        for (uint8 race : {uint8(RACE_ORC), uint8(RACE_HUMAN)})
            for (auto difficulty : {DIFFICULTY_NORMAL, DIFFICULTY_HEROIC})
                for (uint8 killer = 0; killer < 3; ++killer)
                {
                    MapInstanced parent(placement.MapId, 300);
                    InstanceMap map(placement.MapId, 300, ++instanceId, difficulty, &parent);
                    Require(sInstanceSaveMgr->AddInstanceSave(placement.MapId, instanceId, difficulty, 0, "", 0, true, true),
                        "The fixture did not create an instance save for the real boss kill");
                    WorldSession first(0, "Isolated dungeon killer", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
                    WorldSession second(0, "Isolated dungeon group member", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
                    uint64 const spawn = difficulty == DIFFICULTY_HEROIC && placement.HeroicSpawn ? placement.HeroicSpawn : placement.Spawn;
                    Position const position = SpawnPosition(spawn);
                    Visitor player(first, map, 2804483, position, race);
                    Visitor partner(second, map, 2804484, position, race);
                    auto const* data = sObjectMgr->GetCreatureData(spawn);
                    player.SetPhaseMask(data->phaseMask, false);
                    partner.SetPhaseMask(data->phaseMask, false);
                    player.SetPhaseId(data->PhaseID, false);
                    partner.SetPhaseId(data->PhaseID, false);
                    Creature& boss = LoadActor(player, map, spawn);
                    Require(boss.GetEntry() == dungeon.Boss, "The authored spawn is not the selected dungeon boss");
                    DungeonParty group(player, partner);
                    DungeonPet pet(player, map);
                    DungeonGuardian guardian(player, map);
                    uint32 const questId = race == RACE_ORC ? dungeon.Horde : dungeon.Alliance;
                    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
                    for (auto member : group.Members)
                        member->AddQuest(quest, nullptr);
                    Unit* finisher = killer == 0 ? static_cast<Unit*>(&player) : killer == 1 ? static_cast<Unit*>(&pet) : &guardian;
                    boss.LowerPlayerDamageReq(boss.GetHealth());
                    finisher->Kill(&boss, false);
                    finisher->Kill(&boss, false);
                    Require(!boss.IsAlive(), "The authored boss did not die through the native kill dispatch");
                    for (auto member : group.Members)
                    {
                        (member->*Access(DailyDungeonEvents{})).Update(100);
                        Require(member->GetQuestObjectiveData(questId, dungeon.Boss) == 1 &&
                            member->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE,
                            "Native boss death lost or doubled player, pet, guardian or eligible member credit");
                        member->UnbindInstance(placement.MapId, difficulty, true);
                    }
                }
        std::cout << "PASS original death dispatch, both factions, Normal and Heroic, player/pet/guardian and eligible group for " << dungeon.Boss << '\n';
    }
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        bool const baseline = std::getenv("DRAENOR_DUNGEON_DAILY_BASELINE") != nullptr;
        InitializeDungeon(argc, argv);
        LoadDailies(baseline);
        CheckResetClock(baseline);
        CheckHall(Frostwall, baseline);
        CheckHall(Lunarfall, baseline);
        if (!baseline)
        {
            CheckResetAndLogin();
            CheckBossDeaths();
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
