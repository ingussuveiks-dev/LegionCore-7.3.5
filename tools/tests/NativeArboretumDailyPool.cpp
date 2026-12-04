#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ArboretumSerpent.h"
#include "PoolMgr.h"
#include <filesystem>

void AddSC_the_jade_forest();

namespace
{
using namespace ArboretumSerpent;
constexpr uint32 ChallengePool = 603, FixtureSiblingPool = 65099, FeedingTime = 30156;
constexpr uint32 Windblade = 58420, Elder = 58564;
constexpr std::array<uint32, 6> DailyQuests{SkyRace, 31717, 31718, 31719, 31720, 31721};

uint32 GiverFor(uint32 quest)
{
    return quest == SkyRace ? Windblade : Elder;
}

void LoadDailyPoolInputs()
{
    LoadBarrensQuests(
#include "NativeArboretumDailyPool.inc"
        , 9);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(226405,226427)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(30152,30156) OR quest BETWEEN 31717 AND 31721");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(30152,30156) OR quest BETWEEN 31717 AND 31721");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 "
        "AND (SourceEntry=30152 OR SourceEntry BETWEEN 31717 AND 31721)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_template AS SELECT * FROM legion_world.pool_template WHERE entry=603");
    WorldDatabase.DirectExecute("INSERT INTO pool_template VALUES (65099,1,'Isolated sibling quest pool')");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_quest AS SELECT * FROM legion_world.pool_quest WHERE pool_entry=603");
    WorldDatabase.DirectExecute("INSERT INTO pool_quest VALUES (30156,65099,'Isolated sibling quest')");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_creature AS SELECT * FROM legion_world.pool_creature WHERE 1=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_gameobject AS SELECT * FROM legion_world.pool_gameobject WHERE 1=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pool_pool AS SELECT * FROM legion_world.pool_pool WHERE 1=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE game_event_pool AS SELECT * FROM legion_world.game_event_pool WHERE 1=0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_jade_forest();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 410000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    sObjectMgr->LoadCreatures();
}

void SeedSavedDaily(bool stale, uint32 quest)
{
    auto configured = sConfigMgr->GetStringDefault("NativeArboretumDailyPool.CharacterFixturePath", "");
    auto identity = CharacterDatabase.Query("SELECT DATABASE(),@@datadir");
    Require(identity && !configured.empty() && identity->Fetch()[0].GetString() == "fixture_char" &&
        std::filesystem::equivalent(identity->Fetch()[1].GetString(), configured), "Daily pool needs the isolated character fixture");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("DELETE FROM pool_quest_save WHERE pool_id IN(603,65099)");
    CharacterDatabase.DirectPExecute("INSERT INTO pool_quest_save (pool_id,quest_id) VALUES (603,%u),(65099,30156)",
        stale ? FeedingTime : quest);
}

uint32 CheckOneOffer()
{
    uint32 active = 0;
    for (uint32 quest : DailyQuests)
    {
        Require(sPoolMgr->IsPartOfAPool<Quest>(quest) == ChallengePool, "The original daily was absent from the challenge rotation");
        auto offers = sQuestDataStore->GetCreatureQuestRelationBounds(GiverFor(quest));
        uint32 const occurrences = std::count_if(offers.first, offers.second, [quest](auto const& offer)
        {
            return offer.second == quest;
        });
        if (sPoolMgr->IsSpawnedObject<Quest>(quest))
        {
            Require(!active && occurrences == 1, "The challenge pool published more than one offer or duplicated a relation");
            active = quest;
        }
        else
            Require(!occurrences, "An inactive daily still had its native start relation");
    }
    Require(active && sPoolMgr->IsPartOfAPool<Quest>(FeedingTime) == FixtureSiblingPool &&
        sPoolMgr->IsSpawnedObject<Quest>(FeedingTime), "The challenge pool lost its eligible quest or disturbed the sibling");
    return active;
}

void CheckSavedDaily(uint32 quest)
{
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    do
    {
        auto current = CharacterDatabase.Query("SELECT pool_id,quest_id FROM pool_quest_save WHERE pool_id IN(603,65099) ORDER BY pool_id,quest_id");
        if (current && current->GetRowCount() == 2 && current->Fetch()[0].GetUInt32() == ChallengePool &&
            current->Fetch()[1].GetUInt32() == quest && current->NextRow() &&
            current->Fetch()[0].GetUInt32() == FixtureSiblingPool && current->Fetch()[1].GetUInt32() == FeedingTime)
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
    } while (std::chrono::steady_clock::now() < deadline);
    Require(false, "The real character database did not retain both pools' selections");
}

Creature& LoadGiver(Map& map, uint32 entry)
{
    uint64 const spawn = entry == Windblade ? 226405 : 226427;
    auto position = sObjectMgr->GetCreatureData(spawn);
    Require(position && position->id == entry, "The pool's original quest giver was not retained");
    map.LoadGrid(position->posX, position->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(actor && actor->IsAlive(), "The active quest giver did not publish");
    return *actor;
}

void CheckDailyPool()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeArboretumDailyPool.Baseline", false);
    bool const stale = baseline || sConfigMgr->GetBoolDefault("NativeArboretumDailyPool.Stale", false);
    int32 const index = sConfigMgr->GetIntDefault("NativeArboretumDailyPool.Index", 0);
    Require(index >= 0 && size_t(index) < DailyQuests.size(), "Unknown initial daily quest");
    LoadDailyPoolInputs();
    SeedSavedDaily(stale, DailyQuests[index]);
    sPoolMgr->LoadFromDB();

    if (baseline)
    {
        Require(std::none_of(DailyQuests.begin(), DailyQuests.end(), [](uint32 quest)
        {
            return sPoolMgr->IsSpawnedObject<Quest>(quest);
        }), "The original loader unexpectedly replaced an out-of-pool saved quest");
        std::cout << "EXPECTED COUNTERFACTUAL: an out-of-pool saved quest leaves the original Arboretum pool without an offer\n";
        return;
    }

    uint32 initial = CheckOneOffer();
    Require(stale || initial == DailyQuests[index], "A valid saved daily did not survive startup");
    CheckSavedDaily(initial);
    Map map(MapId, 881, 0, DIFFICULTY_NONE);
    auto& giver = LoadGiver(map, GiverFor(initial));
    LootPlayer player(KeepSession(map, "Arboretum rotation participant"), map, 8891, giver.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    auto faction = sFactionStore.LookupEntry(1271);
    Require(faction != nullptr, "The Order of the Cloud Serpent faction was missing");
    player.GetReputationMgr().SetReputation(faction, 21000);
    auto& history = const_cast<RewardedQuestSet&>(player.getRewardedQuests());
    history.insert(30142);
    history.insert(CheckpointTraining);
    Accept(player, giver, initial);
    Require(player.GetQuestStatus(initial) == QUEST_STATUS_INCOMPLETE, "The active daily did not admit its normal accept packet");
    for (uint32 quest : DailyQuests)
        if (quest != initial)
        {
            auto& inactive = LoadGiver(map, GiverFor(quest));
            Move(player, inactive.GetPosition());
            Accept(player, inactive, quest);
            Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "An inactive daily accepted a direct quest packet");
        }

    uint32 previous = initial;
    for (uint8 day = 0; day < 4; ++day)
    {
        sPoolMgr->ChangeDailyQuests();
        uint32 const current = CheckOneOffer();
        Require(current != previous && player.GetQuestStatus(initial) == QUEST_STATUS_INCOMPLETE,
            "Daily rotation repeated the previous offer or canceled an accepted quest");
        CheckSavedDaily(current);
        previous = current;
    }
    std::cout << "PASS Arboretum daily pool " << initial << " startup, exclusive offer, reset, saved state and sibling isolation\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckDailyPool, false);
}
