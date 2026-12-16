#define DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
#include "NativeDraenorLevelingCombat.cpp"
#include "MovementPackets.h"

struct LithicTextHistoryTag
{
    using Type = CreatureTextRepeatMap CreatureTextMgr::*;
    friend Type Access(LithicTextHistoryTag);
};
template struct FixtureAccess<LithicTextHistoryTag, &CreatureTextMgr::mTextRepeatMap>;

namespace
{
constexpr uint32 Gift = 35013;
constexpr uint32 Followup = 35245;
constexpr uint32 Bangle = 117493;
constexpr uint32 Lithic = 80834;
constexpr ObjectGuid::LowType KurekkSpawn = 343500;
constexpr ObjectGuid::LowType LithicSpawn = 343515;

struct RemoveQuestItems
{
    DungeonPlayer& Player;

    ~RemoveQuestItems()
    {
        for (uint32 item : {Bangle, 113010u})
            if (uint32 count = Player.GetItemCount(item))
                Player.DestroyItemCount(item, count, true);
    }
};

void LoadLithicContent()
{
    WorldDatabase.DirectExecute("DROP TEMPORARY TABLE IF EXISTS smart_scripts");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid=80834) OR (source_type=9 AND entryorguid=8083400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM "
        "legion_world.creature_template_addon WHERE entry=80834");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text "
        "WHERE CreatureID=80834");
    if (char const* migration = std::getenv("LEGION_LITHIC_SQL"))
    {
        for (char const* table : {"smart_scripts", "conditions"})
        {
            auto shadow = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The migration requires connection-local SmartAI and condition tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The Lithic migration is missing");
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
        }
    }
}

void UpdateLocation(DungeonPlayer& player)
{
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void Pulse(DungeonPlayer& player, Creature& memory, uint32 duration, DungeonPlayer* companion = nullptr)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 50)
    {
        player.Unit::Update(50);
        if (companion)
            companion->Unit::Update(50);
        memory.Update(50);
        player.GetMap()->MoveAllCreaturesInMoveList();
    }
}

void StepTogether(DungeonPlayer& first, DungeonPlayer& second, Creature& memory, Movement::PointsArray const& path)
{
    // Both clients stop just inside the LOS event radius in the same map update.
    Position outside = first.GetPosition();
    Position inside;
    bool foundEntrance = false;
    float const minRange = 40.0f + memory.GetObjectSize() + std::min(first.GetObjectSize(), second.GetObjectSize());
    float const maxRange = 40.0f + memory.GetObjectSize() + std::max(first.GetObjectSize(), second.GetObjectSize());
    for (size_t i = 1; i < path.size() && !foundEntrance; ++i)
    {
        auto const& from = path[i - 1];
        auto const& to = path[i];
        uint32 const steps = std::max(1u, uint32(std::ceil((to - from).length() * 4.0f)));
        for (uint32 step = 1; step <= steps; ++step)
        {
            auto const point = from + (to - from) * (float(step) / steps);
            Position candidate{point.x, point.y, point.z, outside.GetOrientation()};
            if (memory.GetExactDist(candidate) < minRange - 0.1f)
            {
                inside = candidate;
                foundEntrance = true;
                break;
            }
            if (memory.GetExactDist(candidate) > maxRange + 0.1f)
                outside = candidate;
        }
    }
    Require(foundEntrance && outside.GetExactDist(inside) <= 2.0f, "The ground path did not cross the arrival radius");
    Map& map = *first.GetMap();
    for (DungeonPlayer* player : {&first, &second})
    {
        map.PlayerRelocation(player, outside.GetPositionX(), outside.GetPositionY(), outside.GetPositionZ(), outside.GetOrientation());
        Require(!memory.IsWithinDistInMap(player, 40.0f), "Both players must start outside the LOS event");
        player->SetClientControl(player, true);
    }
    Pulse(first, memory, 1000, &second);
    Require(!first.GetQuestObjectiveData(Gift, Lithic) && !second.GetQuestObjectiveData(Gift, Lithic),
        "A player received credit before stepping into the arrival radius");
    for (DungeonPlayer* player : {&first, &second})
    {
        WorldPackets::Movement::ClientPlayerMovement move{WorldPacket(CMSG_MOVE_HEARTBEAT)};
        move.movementInfo.Guid = player->GetGUID();
        move.movementInfo.Pos = inside;
        move.movementInfo.ClientMoveTime = getMSTime();
        move.movementInfo.MoveTime = GameTime::GetGameTimeMS();
        player->GetSession()->HandleMovementOpcodes(move);
        Require(player->GetExactDist(inside) < 0.1f && memory.IsWithinDistInMap(player, 40.0f) &&
            memory.IsWithinLOSInMap(player), "The client's last ground step did not enter the original LOS event");
    }
    Pulse(first, memory, 6000, &second);
}

void WalkToMemory(DungeonPlayer& player, Creature& memory, DungeonPlayer* companion = nullptr)
{
    Map& map = *player.GetMap();
    Position const stop = memory.GetPosition();
    std::array<float, 8> const bearings{4.41108f, 4.9f, 3.75f, 5.5f, 3.15f, 0.0f, 1.0f, 2.0f};
    for (float bearing : bearings)
    {
        Position approach = stop;
        stop.SimplePosXYRelocationByAngle(approach, 55.0f, bearing, true);
        map.LoadGrid(approach.GetPositionX(), approach.GetPositionY());
        float const ground = map.GetHeight(approach.GetPositionX(), approach.GetPositionY(), stop.GetPositionZ() + 10.0f);
        if (std::abs(ground - stop.GetPositionZ()) > 10.0f)
            continue;
        approach.Relocate(approach.GetPositionX(), approach.GetPositionY(), ground, bearing);
        map.PlayerRelocation(&player, approach.GetPositionX(), approach.GetPositionY(), ground, bearing);
        UpdateLocation(player);

        PathGenerator path(&player);
        if (!path.CalculatePath(stop) || !(path.GetPathType() & PATHFIND_NORMAL) ||
            (path.GetPathType() & (PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            continue;
        auto const end = path.GetActualEndPosition();
        if (stop.GetExactDist(end.x, end.y, end.z) > 3.0f || path.GetTotalLength() < 45.0f)
            continue;

        if (companion)
        {
            map.PlayerRelocation(companion, approach.GetPositionX(), approach.GetPositionY(), ground, bearing);
            UpdateLocation(*companion);
            StepTogether(player, *companion, memory, path.GetPath());
            return;
        }
        auto const credit = player.GetQuestObjectiveData(Gift, Lithic);
        Pulse(player, memory, 1000);
        Require(player.GetQuestObjectiveData(Gift, Lithic) == credit, "Memory gave arrival credit outside the authored radius");
        Movement::MoveSplineInit walk(player);
        walk.MovebyPath(path.GetPath());
        walk.SetWalk(true);
        walk.SetVelocity(player.GetSpeed(MOVE_WALK));
        int32 const duration = walk.Launch();
        Require(duration > 0, "The ground approach spline did not launch");
        Pulse(player, memory, uint32(duration) + 6000);
        Require(player.GetExactDist(stop) < 3.0f, "The ordinary movement spline did not reach Memory of Lithic");
        std::cout << "Ground approach from " << approach.ToString() << " walked " << path.GetTotalLength()
            << " yards, actor phase=" << player.InSamePhase(&memory) << ", react=" << unsigned(memory.GetReactState()) << '\n';
        return;
    }
    throw std::runtime_error("No native ground path reached Memory of Lithic from outside the authored radius");
}

void Abandon(DungeonPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
}

void AcceptGift(DungeonPlayer& player, Route const& route, Creature& giver, Creature& memory)
{
    Map& map = *player.GetMap();
    Prepare(player);
    player.SetLevel(route.Level);
    player.GetReputationMgr().LoadFromDB({});
    for (uint32 quest : route.Prerequisites)
        player.SetRewardedQuest(quest);

    Require(memory.GetEntry() == Lithic && memory.AI(), "The original Memory of Lithic failed to publish with AI");
    UpdateQuestPhase(player, map, memory);
    Pulse(player, memory, 1000);
    Require(!player.InSamePhase(&memory) && !player.GetQuestObjectiveData(Gift, Lithic),
        "Memory of Lithic admitted a player before taking the quest");
    UpdateQuestPhase(player, map, giver);
    AcceptAt(player, map, giver, Gift);
    Require(player.GetQuestStatus(Gift) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Bangle) == 1,
        "Kurekk did not start the quest with one carried Heavy Bangle");
}

void RewardGift(DungeonPlayer& player, Creature& memory)
{
    Require(player.InSamePhase(&memory) && player.GetQuestObjectiveData(Gift, Lithic) == 1 &&
        player.GetQuestStatus(Gift) == QUEST_STATUS_COMPLETE, "Ordinary arrival did not satisfy Lithic's Gift");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Gift;
    reward.QuestGiverGUID = memory.GetGUID();
    reward.ItemChoiceID = ChooseReward(player, *sQuestDataStore->GetQuestTemplate(Gift));
    uint64 const before = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const paid = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Gift) && paid > before && player.GetMoney() == paid && !player.GetItemCount(Bangle),
        "Memory did not exchange the Bangle for exactly one reward");
    UpdateLocation(player);
    Require(player.InSamePhase(&memory), "Memory disappeared before offering the follow-up");
    AcceptAt(player, *player.GetMap(), memory, Followup);
    Require(player.IsActiveQuest(Followup), "Memory did not offer the native follow-up after the reward");
    UpdateLocation(player);
    Require(!player.InSamePhase(&memory), "Memory remained in the player's phase after accepting the follow-up");
    Abandon(player, Followup);
    Require(!player.GetItemCount(113010), "The test follow-up did not remove its supplied item on abandonment");
    std::cout << "PASS race " << unsigned(player.getRace()) << " witnessed arrival, one 35013 exchange and 35245 acceptance\n";
}

void CheckGift(Route const& route)
{
    Map map(Draenor, Gift + route.Race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + Gift * 4 + route.Race);
    RemoveQuestItems cleanup{player};
    auto& giver = FindEnemy(map, KurekkSpawn);
    auto& memory = FindEnemy(map, LithicSpawn);
    AcceptGift(player, route, giver, memory);
    Abandon(player, Gift);
    UpdateQuestPhase(player, map, memory);
    Pulse(player, memory, 1000);
    Require(!player.IsActiveQuest(Gift) && !player.GetQuestObjectiveData(Gift, Lithic) && !player.InSamePhase(&memory),
        "An abandoned attempt still admitted the player to Memory of Lithic");
    AcceptGift(player, route, giver, memory);
    WalkToMemory(player, memory);
    RewardGift(player, memory);
}

void CheckConcurrentArrivals(Route const& alliance, Route const& horde)
{
    Map map(Draenor, Gift + 10, 0, DIFFICULTY_NONE);
    DungeonPlayer first(map, alliance.Race, 2760055);
    DungeonPlayer second(map, horde.Race, 2760056);
    RemoveQuestItems cleanupFirst{first}, cleanupSecond{second};
    auto& giver = FindEnemy(map, KurekkSpawn);
    auto& memory = FindEnemy(map, LithicSpawn);
    AcceptGift(first, alliance, giver, memory);
    AcceptGift(second, horde, giver, memory);
    auto& textHistory = sCreatureTextMgr->*Access(LithicTextHistoryTag{});
    textHistory.erase(memory.GetGUIDLow());
    WalkToMemory(first, memory, &second);
    int32 const firstCredit = first.GetQuestObjectiveData(Gift, Lithic);
    int32 const secondCredit = second.GetQuestObjectiveData(Gift, Lithic);
    std::cout << "Concurrent independent player credits " << firstCredit << ',' << secondCredit << '\n';
    if (std::getenv("LEGION_LITHIC_BASELINE"))
    {
        Require(firstCredit + secondCredit == 1, "The original shared timed list did not reproduce lost arrivals");
        Abandon(first, Gift);
        Abandon(second, Gift);
        std::cout << "EXPECTED COUNTERFACTUAL the second arrival replaced the first player's pending credit\n";
        return;
    }
    Require(firstCredit == 1 && secondCredit == 1, "A stationary arrival lost its credit to the other player");
    auto const speech = textHistory.find(memory.GetGUIDLow());
    Require(speech != textHistory.end() && speech->second.contains(0) && speech->second.contains(1),
        "The original two lines of dialogue did not execute after concurrent arrivals");
    std::cout << "PASS shared arrival ran both original dialogue lines\n";
    WalkToMemory(first, memory);
    WalkToMemory(second, memory);
    RewardGift(first, memory);
    RewardGift(second, memory);
}

void CheckPartyArrival(Route const& route)
{
    Map map(Draenor, Gift + 11, 0, DIFFICULTY_NONE);
    DungeonPlayer first(map, route.Race, 2760057);
    DungeonPlayer member(map, route.Race, 2760058);
    RemoveQuestItems cleanupFirst{first}, cleanupMember{member};
    auto& giver = FindEnemy(map, KurekkSpawn);
    auto& memory = FindEnemy(map, LithicSpawn);
    AcceptGift(first, route, giver, memory);
    AcceptGift(member, route, giver, memory);

    first.SetName("LithicArriver");
    member.SetName("LithicMember");
    for (auto* subject : {&first, &member})
        sWorld->AddCharacterInfo(subject->GetGUID(), subject->GetSession()->GetAccountId(), subject->GetName(),
            GENDER_MALE, subject->getRace(), subject->getClass(), route.Level);
    auto group = std::make_unique<Group>();
    Require(group->Create(&first), "Could not create the isolated Lithic party");
    sGroupMgr->AddGroup(group.get());
    std::unique_ptr<Group, decltype([](Group* party) { party->Disband(true); })> party(group.release());
    Require(party->AddMember(&member), "Could not add the eligible member to the Lithic party");

    map.PlayerRelocation(&member, -197.961f, 963.948f, 78.0166f, 4.41108f);
    UpdateLocation(member);
    Require(!memory.IsWithinDistInMap(&member, 40.0f) && member.InSamePhase(&memory),
        "The eligible member must be nearby but outside the independent arrival radius");
    WalkToMemory(first, memory);
    Require(first.GetQuestObjectiveData(Gift, Lithic) == 1 && member.GetQuestObjectiveData(Gift, Lithic) == 1,
        "The original group-credit rules did not credit an eligible nearby member");
    Abandon(member, Gift);
    RewardGift(first, memory);
    std::cout << "PASS shared arrival credited the eligible party member exactly once\n";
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
        std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        std::vector<Route> const routes{
            {Gift, RACE_HUMAN, 96, KurekkSpawn, LithicSpawn, {35003, 35004, 35011}, {Lithic, Bangle}, 0, 0, {}, 0, true},
            {Gift, RACE_ORC, 96, KurekkSpawn, LithicSpawn, {35003, 35004, 35011}, {Lithic, Bangle}, 0, 0, {}, 0, true},
            {Followup, RACE_HUMAN, 96, LithicSpawn, LithicSpawn, {Gift}, {113010}},
        };
        LoadCombatFixture(routes, true, false, false, {}, {}, nullptr, {}, LoadLithicContent);
        sObjectMgr->LoadCreatureTemplateAddons();
        sCreatureTextMgr->LoadCreatureTexts();
        CheckGift(routes[0]);
        CheckGift(routes[1]);
        CheckConcurrentArrivals(routes[0], routes[1]);
        CheckPartyArrival(routes[0]);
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
