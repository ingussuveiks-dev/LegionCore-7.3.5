#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include <fstream>

namespace
{
struct Route
{
    uint32 Quest;
    uint32 Retired;
    uint32 Giver;
    uint32 Spawn;
    uint32 MapId;
    uint8 Race;
};

constexpr Route Routes[] = {
    {1204, 1260, 4794, 150331, 1, RACE_HUMAN},
    {5581, 5381, 5395, 173504, 1, RACE_ORC},
    {7141, 7221, 13816, 131050, 0, RACE_HUMAN},
    {7142, 7222, 13817, 130416, 0, RACE_ORC},
    {9345, 9344, 16858, 11914, 530, RACE_ORC},
    {25021, 27081, 38927, 108321, 1, RACE_BLOODELF}
};

void LoadRoutes(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon "
        "WHERE ID IN(1204,5581,7141,7142,9345,25021) OR ABS(NextQuestID) IN(1204,5581,7141,7142,9345,25021)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables SELECT * FROM legion_world.disables "
        "WHERE sourceType=1 AND entry IN(1260,5381,7221,7222,9344,27081)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(150331,173504,131050,130416,11914,108321)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(1204,5581,7141,7142,9345,25021)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(1204,5581,7141,7142,9345,25021)");
    // Older fixture snapshots predate the six direct prerequisite repairs.
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 "
        "WHERE (ID,PrevQuestID) IN((1204,1260),(5581,5381),(7141,7221),(7142,7222),(9345,9344),(25021,27081))");

    auto retired = WorldDatabase.Query("SELECT COUNT(*) FROM disables");
    Require(retired && retired->Fetch()[0].GetUInt64() == std::size(Routes), "The retired breadcrumb records must remain disabled");
    if (!baseline)
    {
        char const* migration = std::getenv("LEGION_RETIRED_REVERSE_MIGRATION");
        Require(migration, "A staged reverse prerequisite migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the reverse prerequisite migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos,
        " WHERE ID IN(1204,1260,5381,5581,7141,7142,7221,7222,9344,9345,25021,27081)");
    LoadBarrensQuests(query.c_str(), 2 * std::size(Routes));

    auto active = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon "
        "WHERE ID IN(1204,5581,7141,7142,9345,25021)");
    Require(active && active->GetRowCount() == std::size(Routes), "The original offers require their addon flags");
    do
    {
        auto* fields = active->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        uint32 const objectiveFlags = quest->SpecialFlags;
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(objectiveFlags);
    } while (active->NextRow());

    auto direct = WorldDatabase.Query("SELECT COUNT(*) FROM quest_template_addon WHERE ID IN(1204,5581,7141,7142,9345,25021) AND PrevQuestID=0");
    Require(direct && direct->Fetch()[0].GetUInt64() == std::size(Routes), "The previous migrations must have cleared the direct links");
    auto links = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE ABS(NextQuestID) IN(1204,5581,7141,7142,9345,25021)");
    if (baseline)
    {
        Require(links && links->GetRowCount() == std::size(Routes), "The original reverse prerequisite links are missing");
        do
        {
            auto const id = links->Fetch()[0].GetUInt32();
            auto const next = links->Fetch()[1].GetInt32();
            auto* successor = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(next)));
            Require(successor && sQuestDataStore->GetQuestTemplate(id), "Both ends of the loaded reverse prerequisite are required");
            successor->prevQuests.push_back(next < 0 ? -int32(id) : int32(id));
        } while (links->NextRow());
    }
    else
        Require(!links, "A retired breadcrumb still contributes a reverse prerequisite");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 174000);
    sObjectMgr->LoadCreatures();
    auto const maps = std::unordered_map<uint32, std::vector<uint32>>{{0, {}}, {1, {}}, {530, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CheckRoute(Route const& route, bool baseline, uint64 guid)
{
    Map map(route.MapId, 0, 0, DIFFICULTY_NONE);
    auto* giver = Spawn(map, route.Giver, route.Spawn);
    LootPlayer player(KeepSession(map, "Retired reverse prerequisite"), map, guid, giver->GetPosition());
    PrepareVisitor(player, route.Race);
    player.SetLevel(60);
    Require(giver->hasQuest(route.Quest) && giver->hasInvolvedQuest(route.Quest), "The actual questgiver and turn-in links are required");
    Require(!player.GetQuestRewardStatus(route.Retired), "A fresh character already has a legacy receipt");
    Accept(player, *giver, route.Quest);
    if (baseline)
    {
        Require(!player.IsActiveQuest(route.Quest), "The reverse breadcrumb admission block did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL " << route.Quest << " still blocked by " << route.Retired << '\n';
    }
    else
    {
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original offer did not start its objectives");
        Require(!player.GetQuestRewardStatus(route.Retired) && !player.GetQuestRewardStatus(route.Quest), "Acceptance awarded a quest completion");
        std::cout << "PASS " << route.Quest << " accepted at " << route.Giver << " without retired " << route.Retired << '\n';
    }
    player.GetSession()->SetPlayer(nullptr);
}

void CheckRoutes()
{
    bool const baseline = std::getenv("LEGION_RETIRED_REVERSE_BASELINE") != nullptr;
    LoadRoutes(baseline);
    uint64 guid = 6601300;
    for (auto const& route : Routes)
        CheckRoute(route, baseline, guid++);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRoutes, false); }
