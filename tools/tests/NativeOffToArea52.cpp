#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include <fstream>

namespace
{
constexpr uint32 Delivery = 10183;
constexpr uint32 Hired = 10186;
constexpr uint32 BetaBreadcrumb = 10260;
constexpr uint32 OtherBreadcrumb = 11036;
constexpr uint32 Notes = 28359;

void LoadArea52(bool baseline)
{
    std::string const ids = "(10183,10186,10260,11036,11037,11040,11042,39201,39202)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + ids).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry=10260");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(23678,23679)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(10183,10186)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(10183,10186)");
    if (!baseline)
    {
        auto migration = std::getenv("LEGION_AREA_52_MIGRATION");
        Require(migration, "A staged Area 52 migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the Area 52 migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + ids);
    LoadBarrensQuests(query.c_str(), 9);
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon");
    Require(addons && addons->GetRowCount() == 9, "The Area 52 breadcrumb and exclusive group are required");
    do
    {
        auto* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        uint32 const objectiveFlags = quest->SpecialFlags;
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(objectiveFlags);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, quest->Id);
        if (quest->NextQuestID)
        {
            auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID)));
            Require(next, "The Area 52 follow-up template was omitted");
            next->prevQuests.push_back(quest->NextQuestID < 0 ? -int32(quest->Id) : int32(quest->Id));
        }
    } while (addons->NextRow());
    Require(sQuestDataStore->GetQuestTemplate(Delivery)->SourceItemId == Notes, "The bridge offer must provide the original notes");
    auto breadcrumb = sQuestDataStore->GetQuestTemplate(BetaBreadcrumb);
    Require(breadcrumb->NextQuestID == (baseline ? Delivery : 0), "The beta-only prerequisite did not match the test variant");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 23680);
    sObjectMgr->LoadCreatures();
    auto const maps = std::unordered_map<uint32, std::vector<uint32>>{{530, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CheckDelivery(Map& map, Creature& giver, Creature& receiver, uint8 race, bool baseline, uint64 guid)
{
    LootPlayer player(KeepSession(map, "Off To Area 52"), map, guid, giver.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(68);
    auto const* hired = sQuestDataStore->GetQuestTemplate(Hired);
    Require(!player.CanTakeQuest(hired, false), "You're Hired must wait for one of its original breadcrumbs");
    Accept(player, giver, Delivery);
    if (baseline)
    {
        Require(!player.IsActiveQuest(Delivery) && !player.HasItemCount(Notes), "The disabled beta predecessor did not block the original offer");
        std::cout << "EXPECTED COUNTERFACTUAL Coppernickels refuses the delivery without the retired beta quest\n";
    }
    else
    {
        Require(player.GetQuestStatus(Delivery) == QUEST_STATUS_COMPLETE && player.GetItemCount(Notes) == 1,
            "Normal acceptance did not provide the one required delivery item");
        auto const money = player.GetMoney();
        Move(player, receiver.GetPosition());
        Reward(player, receiver, Delivery);
        Require(player.GetQuestRewardStatus(Delivery) && !player.HasItemCount(Notes), "Fuselage did not consume the original notes and reward the delivery");
        auto const rewardMoney = player.GetMoney();
        Reward(player, receiver, Delivery);
        Require(player.GetMoney() == rewardMoney && rewardMoney >= money, "Fuselage rewarded the notes twice");
        Accept(player, receiver, Hired);
        Require(player.GetQuestStatus(Hired) == QUEST_STATUS_INCOMPLETE, "The original Area 52 follow-up did not open after delivery");
        std::cout << "PASS Coppernickels notes, Fuselage reward and You're Hired for race " << unsigned(race) << '\n';
    }
    player.GetSession()->SetPlayer(nullptr);
}

void CheckArea52()
{
    bool const baseline = std::getenv("LEGION_AREA_52_BASELINE") != nullptr;
    LoadArea52(baseline);
    Map map(530, 0, 0, DIFFICULTY_NONE);
    auto* giver = Spawn(map, 19569, 23678);
    auto* receiver = Spawn(map, 19570, 23679);
    CheckDelivery(map, *giver, *receiver, RACE_HUMAN, baseline, 6601400);
    if (baseline)
        return;
    CheckDelivery(map, *giver, *receiver, RACE_ORC, false, 6601401);
    LootPlayer player(KeepSession(map, "Area 52 alternate breadcrumb"), map, 6601402, giver->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(68);
    player.SetRewardedQuest(OtherBreadcrumb);
    Accept(player, *giver, Delivery);
    Require(!player.IsActiveQuest(Delivery) && !player.HasItemCount(Notes), "The original exclusive breadcrumb rules were lost");
    Move(player, receiver->GetPosition());
    Accept(player, *receiver, Hired);
    Require(player.GetQuestStatus(Hired) == QUEST_STATUS_INCOMPLETE, "The other rewarded breadcrumb must still unlock You're Hired");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS existing alternate breadcrumb still unlocks the follow-up and excludes duplicate delivery\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckArea52, false); }
