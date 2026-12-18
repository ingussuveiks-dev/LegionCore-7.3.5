#define main ClutchRescueProbeMain
#include "NativeClutchRescue.cpp"
#undef main
#include "GameObjectModel.h"

namespace
{
constexpr uint32 Disarming = 25883;
constexpr uint32 Tridents = 203300;
constexpr uint32 QuestTridents = 203301;
constexpr uint64 QuestStack = 200095;

void LoadDisarming(char const* migration)
{
    LoadClutch(false);
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(25883)");
    LoadBarrensQuests(query.c_str(), 1);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id IN(203300,203301)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(203300,203301)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter SELECT * FROM legion_world.gameobject_queststarter WHERE quest=25883");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender SELECT * FROM legion_world.gameobject_questender WHERE quest=25883");
    if (migration)
    {
        for (char const* table : {"gameobject", "conditions"})
        {
            auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(result && result->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "Disarming must only update this connection's fixture tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY(guid)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
            "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        ApplyFixtureMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (!migration)
        return;

    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 250000);
    sObjectMgr->LoadGameobjects();
    sConditionMgr->LoadConditions();
}

GameObject& TridentStack(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "A restored Clutch trident stack is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* stack = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(stack, "The restored stack did not publish through the native world loader");
    stack->Update(1000);
    return *stack;
}

void BreakTridents(LootPlayer& player, GameObject& stack)
{
    Position approach = stack.GetPosition();
    approach.m_positionZ += 1.f;
    Move(player, approach);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = stack.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    for (uint32 elapsed = 0; elapsed < 4000; elapsed += 100)
        player.Unit::Update(100);
}

void CheckDisarming()
{
    char const* migration = std::getenv("LEGION_CLUTCH_DISARMING_MIGRATION");
    LoadDisarming(migration);
    if (!migration)
    {
        Require(!WorldDatabase.Query("SELECT guid FROM gameobject WHERE id IN(203300,203301)"),
            "The original gameobject placements were already present");
        std::cout << "EXPECTED COUNTERFACTUAL the native Disarming giver and every objective stack had no world spawn\n";
        return;
    }

    Map map(0, 0, 0, DIFFICULTY_NONE);
    GameObject& giver = TridentStack(map, QuestTridents, QuestStack);
    auto rows = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=203300 ORDER BY guid");
    Require(rows && rows->GetRowCount() == 15, "All fifteen historical objective stacks must be restored exactly once");
    std::vector<GameObject*> stacks;
    do { stacks.push_back(&TridentStack(map, Tridents, rows->Fetch()[0].GetUInt64())); } while (rows->NextRow());
    std::vector<GameObject*> restored{&giver};
    restored.insert(restored.end(), stacks.begin(), stacks.end());
    for (GameObject const* object : restored)
    {
        auto const& pos = object->GetPosition();
        uint32 const area = map.GetAreaId(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
        bool const wet = map.IsInWater(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ() + 1.f);
        std::cout << "POINT " << object->GetDBTableGUIDLow() << ' ' << area << ' ' << wet << '\n';
        Require(area == 5059 && wet, "A historical trident placement missed the underwater Clutch");
    }

    LootPlayer player(KeepSession(map, "Vashj'ir trident objective"), map, 6601977, giver.GetPosition());
    PrepareVisitor(player, std::getenv("LEGION_CLUTCH_DISARMING_HORDE") ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(80);
    player.SetClientControl(&player, true);
    Accept(player, giver, Disarming);
    Require(!player.IsActiveQuest(Disarming), "How Disarming started before its prerequisite reward");
    BreakTridents(player, *stacks.front());
    Require(!player.GetQuestObjectiveData(Disarming, Tridents) && !stacks.front()->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE),
        "An unqualified player could break a real trident stack");

    player.SetRewardedQuest(Wake);
    Move(player, giver.GetPosition());
    Accept(player, giver, Disarming);
    Require(player.IsActiveQuest(Disarming), "The actual trident questgiver did not start How Disarming");
    BreakTridents(player, *stacks[0]);
    Require(player.GetQuestObjectiveData(Disarming, Tridents) == 1, "A native trident interaction did not award progress");
    BreakTridents(player, *stacks[0]);
    Require(player.GetQuestObjectiveData(Disarming, Tridents) == 1, "One active trident stack credited again without respawning");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Disarming);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Move(player, giver.GetPosition());
    Accept(player, giver, Disarming);
    Require(player.IsActiveQuest(Disarming) && !player.GetQuestObjectiveData(Disarming, Tridents), "A new attempt inherited the old trident credit");
    for (uint32 i = 1; i <= 6; ++i)
    {
        BreakTridents(player, *stacks[i]);
        Require(player.GetQuestObjectiveData(Disarming, Tridents) == i, "A distinct restored stack did not advance Disarming exactly once");
    }
    Require(player.GetQuestStatus(Disarming) == QUEST_STATUS_COMPLETE, "The sixth trident stack did not complete the quest");
    Reward(player, player, Disarming);
    Require(player.GetQuestRewardStatus(Disarming), "The native remote reward did not finish How Disarming");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original trident questgiver, sixteen underwater placements, abandon and reaccept, six actual trident actions and native remote reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDisarming, false); }
