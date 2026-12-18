#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include <fstream>
#include <set>

namespace
{
constexpr uint32 Netherlight = 1512;
constexpr uint32 Betild = 102709;
constexpr uint32 Faol = 102655;
constexpr uint32 Empower = 41017;
constexpr uint32 BetaOffer = 41018;
constexpr uint32 Actions = 41019;
constexpr uint32 Selection = 97067;

void LoadHandoff()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(339429,339460)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(41017,41018,41019)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(41017,41018,41019)"})
        WorldDatabase.DirectExecute(statement);
    auto* path = std::getenv("LEGION_PRIEST_HANDOFF_UPDATE");
    Require(path, "Missing staged priest handoff migration");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable priest handoff migration");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::set<uint32> questIds{41015, Empower, BetaOffer, Actions};
    for (auto* poi : sAdventureMapPOIStore)
        if (poi->Type == 1 && poi->QuestID > 0 && poi->QuestID <= 45088)
            questIds.insert(poi->QuestID);
    std::string filter;
    for (uint32 id : questIds)
    {
        if (!filter.empty())
            filter += ',';
        filter += std::to_string(id);
    }
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    auto const suffix = " WHERE ID IN(" + filter + ')';
    query.replace(query.find(" WHERE ID IN"), std::string::npos, suffix);
    auto count = WorldDatabase.Query(("SELECT COUNT(*) FROM quest_template" + suffix).c_str());
    Require(count && count->Fetch()[0].GetUInt32() > 4, "Native scouting map quest rows missing");
    LoadBarrensQuests(query.c_str(), count->Fetch()[0].GetUInt32());
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{Netherlight, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Netherlight, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 340000);
    sObjectMgr->LoadCreatures();
}

Creature& FindHandoffActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "The original priest class hall placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Netherlight, entry, spawn));
    Require(actor && actor->IsAlive(), "The real priest campaign actor did not load");
    return *actor;
}

void CheckHandoff(uint8 race)
{
    Map map(Netherlight, Actions, 0, DIFFICULTY_NONE);
    auto& artificer = FindHandoffActor(map, Betild, 339429);
    auto& bishop = FindHandoffActor(map, Faol, 339460);
    LootPlayer player(KeepSession(map, "Priest class hall handoff"), map, 4101800 + race, artificer.GetPosition());
    PrepareVisitor(player, race);
    player.SetClass(CLASS_PRIEST);
    player.SetLevel(102);
    player.GetAchievementMgr()->m_canUpdateAchiev = 1;
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.SetPhaseId({5814, 5815}, true);
    Require(artificer.hasQuest(Empower) && !artificer.hasQuest(BetaOffer) && bishop.hasQuest(Actions) &&
        bishop.hasInvolvedQuest(Actions), "The regular priest offer or its real questgiver changed");
    Accept(player, artificer, BetaOffer);
    Require(player.GetQuestStatus(BetaOffer) == QUEST_STATUS_NONE, "Betild still offers the retired beta quest");

    Move(player, bishop.GetPosition());
    Accept(player, bishop, Actions);
    Require(player.GetQuestStatus(Actions) == QUEST_STATUS_NONE, "Scouting unlocked before artifact empowerment");
    player.SetRewardedQuest(Empower);
    player.SetRewardedQuest(41015);
    Accept(player, bishop, Actions);
    Require(player.GetQuestStatus(Actions) == QUEST_STATUS_INCOMPLETE &&
        player.GetQuestObjectiveData(Actions, Selection) == 0, "The released campaign did not start or started with a false scouting credit");

    AdventureMapPOIEntry const* available = nullptr;
    for (auto* poi : sAdventureMapPOIStore)
        if (poi->Type == 1)
        {
            auto* quest = sQuestDataStore->GetQuestTemplate(poi->QuestID);
            if (!quest)
                continue;
            auto* condition = sPlayerConditionStore.LookupEntry(poi->PlayerConditionID);
            auto canTake = player.CanTakeQuest(quest, false);
            bool const canScout = player.GetSession()->AdventureMapPOIAvailable(poi->ID);
            std::cout << "SITE scouting POI=" << poi->ID << " quest=" << poi->QuestID <<
                " condition=" << poi->PlayerConditionID << " modifier=" << (condition ? condition->ModifierTreeID : 0) <<
                " eligible=" << canTake << " available=" << canScout << '\n';
            if (canScout)
            {
                available = poi;
                break;
            }
        }
    Require(available != nullptr, "No legitimate scouting area was available for the test priest");
    uint32 const selected = available->QuestID;
    WorldPackets::Quest::AdventureJournalStartQuest scout{WorldPacket(CMSG_ADVENTURE_JOURNAL_START_QUEST)};
    scout.QuestID = selected;
    player.GetSession()->HandleAdventureJournalStartQuest(scout);
    Require(player.IsActiveQuest(selected) && player.getAdventureQuestID() == selected &&
        player.GetQuestObjectiveData(Actions, Selection) == 1 && player.GetQuestStatus(Actions) == QUEST_STATUS_COMPLETE,
        "Selecting a real available scouting area did not complete Actions on Azeroth");
    auto const before = player.GetMoney();
    Reward(player, bishop, Actions);
    Require(player.GetQuestRewardStatus(Actions) && player.GetMoney() > before, "The actual Alonsus did not grant the scouting reward");
    auto const paid = player.GetMoney();
    Reward(player, bishop, Actions);
    Require(player.GetMoney() == paid, "Actions on Azeroth paid twice");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE priest race=" << unsigned(race) << " scouting quest=" << selected << " received the released campaign reward\n";
}

void TestHandoff()
{
    LoadHandoff();
    CheckHandoff(RACE_HUMAN);
    CheckHandoff(RACE_UNDEAD_PLAYER);
    std::cout << "PASS both priest factions reached the released campaign reward without the beta branch\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestHandoff, false); }
