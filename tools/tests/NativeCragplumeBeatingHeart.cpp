#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#undef BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "GarrisonMap.h"
#include "MapInstanced.h"
#include "PlayerDefines.h"
#include <fstream>

void AddSC_cragplume_cauldron();

namespace
{
constexpr uint32 Lands = 1116, GiantCauldron = 34337, Thisalee = 78251;
constexpr uint64 ThisaleeSpawn = 19616926;
constexpr std::array<uint32, 3> Assignments{34338, 34339, 34340};
struct Delivery
{
    uint32 Quest, CapitalMap, Receiver;
    uint64 Spawn;
    uint8 Race;
};
constexpr Delivery Alliance{34410, 1159, 88112, 261443, RACE_HUMAN};
constexpr Delivery Horde{34341, 1153, 79740, 261244, RACE_ORC};

struct DeliveryPlayer : LootPlayer
{
    using LootPlayer::LootPlayer;
    ~DeliveryPlayer()
    {
        if (GetMapId() == Alliance.CapitalMap || GetMapId() == Horde.CapitalMap)
            UnbindInstance(GetMapId(), DIFFICULTY_NORMAL);
    }
};

void ApplyUpdate(char const* name)
{
    auto* path = std::getenv(name);
    Require(path, "The required Cragplume migration path is missing");
    std::ifstream source(path);
    Require(bool(source), "The Cragplume migration is unavailable");
    for (std::string statement; std::getline(source, statement, ';');)
        if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadHandoff(bool baseline)
{
    for (auto statement : {
        "SET SESSION TRANSACTION READ WRITE",
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(19616926,261443,261244)",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID BETWEEN 34337 AND 34410",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34341,34410)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(34341,34410)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(19,20) "
            "AND SourceEntry IN(34341,34410) AND Comment NOT LIKE 'The Beating Heart:%'"})
        WorldDatabase.DirectExecute(statement);
    ApplyUpdate("LEGION_CRAGPLUME_CAULDRON_UPDATE");
    if (!baseline)
    {
        ApplyUpdate("LEGION_CRAGPLUME_HEART_HANDOFF");
        ApplyUpdate("LEGION_CRAGPLUME_HEART_HANDOFF");
        auto rules = WorldDatabase.Query("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=19 "
            "AND SourceEntry IN(34341,34410) AND ConditionTypeOrReference=8");
        Require(rules && rules->Fetch()[0].GetUInt32() == 6, "The six original prerequisite checks did not replay identically");
    }

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34337,34338,34339,34340,34341,34410)");
    LoadBarrensQuests(sql.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_cragplume_cauldron();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616929);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Lands, {}}, {Alliance.CapitalMap, {}}, {Horde.CapitalMap, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& ActorAt(Map& map, uint32 entry, uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->mapid == map.GetId() && placement->id == entry, "The original garrison handoff actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER), "An authentic handoff NPC did not load");
    return *actor;
}

void CheckHandoff(Map& field, Creature& thisalee, Delivery const& route, bool baseline)
{
    MapInstanced parent(route.CapitalMap, 320);
    GarrisonMap garrison(route.CapitalMap, 320, route.Quest, &parent, ObjectGuid::Empty);
    auto const* placement = sObjectMgr->GetCreatureData(route.Spawn);
    Require(placement && placement->mapid == route.CapitalMap && placement->id == route.Receiver,
        "The original garrison handoff placement is missing");
    Position const destination{placement->posX, placement->posY, placement->posZ, placement->orientation};
    auto const wrongQuest = route.Race == RACE_ORC ? Alliance.Quest : Horde.Quest;
    Require(thisalee.hasQuest(route.Quest), "The original handoff starter changed");
    for (unsigned prior = 0; prior < 8; ++prior)
    {
        DeliveryPlayer player(KeepSession(field, "Cragplume handoff recipient"), field, route.Quest * 100 + prior, thisalee.GetPosition());
        PrepareVisitor(player, route.Race);
        player.SetLevel(100);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.SetRewardedQuest(GiantCauldron);
        for (size_t step = 0; step < Assignments.size(); ++step)
            if (prior & (1u << step))
                player.SetRewardedQuest(Assignments[step]);
            else
                player.SetQuestStatus(Assignments[step], QUEST_STATUS_COMPLETE);
        Accept(player, thisalee, wrongQuest);
        Require(!player.IsActiveQuest(wrongQuest), "The original faction restriction was lost");
        Accept(player, thisalee, route.Quest);
        bool const admitted = baseline ? route.Race == RACE_HUMAN || (prior & 1u) : prior == 7;
        Require(player.IsActiveQuest(route.Quest) == admitted, "Thisalee did not honour the original three-reward sequence");
        if (admitted && !baseline)
        {
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasItemCount(110295),
                "The delivery must be ready after the genuine previous Heart turn-in");
            Reward(player, thisalee, route.Quest);
            Require(!player.GetQuestRewardStatus(route.Quest), "The starter cannot reward the garrison delivery");
            field.RemovePlayerFromMap(&player, false);
            player.SetMap(&garrison);
            player.Relocate(destination);
            player.GetSession()->SetMap(&garrison);
            Require(garrison.AddPlayerToMap(&player, false), "The test participant could not enter the actual garrison map");
            PrepareVisitor(player, route.Race);
            player.SetLevel(100);
            auto* receiver = player.FindNearestCreature(route.Receiver, INTERACTION_DISTANCE);
            Require(receiver && receiver->GetDBTableGUIDLow() == route.Spawn && receiver->hasInvolvedQuest(route.Quest),
                "The original faction receiver did not publish from its garrison spawn");
            Require(player.GetNPCIfCanInteractWith(receiver->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == receiver,
                "The original faction receiver was inaccessible");
            Reward(player, *receiver, route.Quest);
            auto const money = player.GetMoney();
            Reward(player, *receiver, route.Quest);
            Require(player.GetQuestRewardStatus(route.Quest) && player.GetMoney() == money, "The native garrison reward did not pay exactly once");
        }
        player.GetSession()->SetPlayer(nullptr);
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL " : "PASS ") << route.Quest
              << ": eight prerequisite combinations, race restrictions and original garrison receiver\n";
}

void CheckAll()
{
    bool const baseline = std::getenv("LEGION_CRAGPLUME_HEART_BASELINE") != nullptr;
    LoadHandoff(baseline);
    Map field(Lands, 320, 0, DIFFICULTY_NONE);
    auto& thisalee = ActorAt(field, Thisalee, ThisaleeSpawn);
    CheckHandoff(field, thisalee, Alliance, baseline);
    CheckHandoff(field, thisalee, Horde, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAll, false); }
