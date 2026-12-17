#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GarrisonMap.h"
#include "MapInstanced.h"

namespace
{
struct Delivery
{
    uint32 Quest, Prerequisite, FollowUp, Giver, Receiver, Zone, Area, Item;
    uint64 GiverSpawn, ReceiverSpawn;
    uint8 Race;
};

constexpr Delivery Gleam{27899,27669,27900,47005,46978,5034,5597,0,117473,14620006,RACE_HUMAN};
constexpr Delivery WeakestLink{28198,27631,28210,46134,46883,5034,5500,0,116940,14620007,RACE_ORC};
constexpr Delivery Grinding{34034,0,34035,78487,77928,6720,7014,109747,344921,14620008,RACE_ORC};
constexpr Delivery Recon{35837,0,35838,81492,83051,6755,7469,0,351725,14620009,RACE_HUMAN};
constexpr Delivery RoostAlliance{35861,0,0,81492,77982,6719,6910,0,351725,14620010,RACE_HUMAN};
constexpr Delivery RoostHorde{35876,0,0,78487,77982,6719,6910,0,344921,14620010,RACE_ORC};
constexpr Delivery CallAlliance{35988,0,36157,83858,83823,6662,7157,0,261384,14620011,RACE_HUMAN};
constexpr Delivery CallHorde{35988,0,36157,83858,83823,6662,7157,0,261211,14620011,RACE_ORC};

Creature* LoadActor(Map& map, uint32 entry, uint64 guid)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    if (!data || data->mapid != map.GetId() || data->id != entry)
        return nullptr;
    map.LoadGrid(data->posX, data->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
}

void TransferForTest(LootPlayer& player, Map& destination, Position const& position, uint8 race)
{
    if (&destination == player.GetMap())
    {
        Move(player, position);
        return;
    }
    player.GetMap()->RemovePlayerFromMap(&player, false);
    player.SetMap(&destination);
    player.Relocate(position);
    player.GetSession()->SetMap(&destination);
    Require(destination.AddPlayerToMap(&player, false), "Test participant could not enter the real destination map");
    PrepareVisitor(player, race);
    player.SetLevel(100);
}

void CheckDelivery(Delivery const& route, Map& source, Map& destination, uint64 playerGuid, bool baseline)
{
    Creature* giver = LoadActor(source, route.Giver, route.GiverSpawn);
    Require(giver, ("Native giver did not publish for quest " + std::to_string(route.Quest)).c_str());
    Creature* recipient = LoadActor(destination, route.Receiver, route.ReceiverSpawn);
    if (baseline)
    {
        auto count = WorldDatabase.PQuery("SELECT COUNT(*) FROM legion_world.creature WHERE map=%u AND id=%u",
            destination.GetId(), route.Receiver);
        Require(count && !count->Fetch()[0].GetUInt32() && !recipient, "Found a native receiver in the baseline data");
        std::cout << "EXPECTED COUNTERFACTUAL missing receiver for " << route.Quest << '\n';
        return;
    }
    Require(recipient && recipient->HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER), "Restored receiver could not be contacted");
    uint32 zone, area;
    destination.GetZoneAndAreaId(zone, area, recipient->GetPositionX(), recipient->GetPositionY(), recipient->GetPositionZ());
    Require(zone == route.Zone && area == route.Area, "Receiver has the wrong native area");
    float const floor = destination.GetHeight(recipient->GetPositionX(), recipient->GetPositionY(), recipient->GetPositionZ() + 1.0f, true, 4.0f);
    Require(std::abs(floor - recipient->GetPositionZ()) < 0.3f, "Receiver is off the verified navigable surface");
    LootPlayer player(KeepSession(source, "Restored delivery"), source, playerGuid, giver->GetPosition());
    PrepareVisitor(player, route.Race);
    player.SetLevel(route.Quest < 33000 ? 88 : 100);
    if (route.Prerequisite)
    {
        Accept(player, *giver, route.Quest);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "Delivery was offered without its prerequisite");
        const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(route.Prerequisite);
    }
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, ("Native offer did not activate completed delivery " + std::to_string(route.Quest)).c_str());
    if (route.Item)
        Require(player.GetItemCount(route.Item) == 1, "The original delivery item was not issued");
    Reward(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The starting actor incorrectly awarded the delivery");
    TransferForTest(player, destination, recipient->GetPosition(), route.Race);
    Require(player.GetNPCIfCanInteractWith(recipient->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == recipient,
        "Restored receiver is not selectable in the native phase");
    Reward(player, *recipient, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), ("The original receiver did not reward quest " + std::to_string(route.Quest)).c_str());
    if (route.Item)
        Require(!player.GetItemCount(route.Item), "Payment was retained after delivery");
    Reward(player, *recipient, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "Repeated reward changed the rewarded state");
    if (route.FollowUp)
    {
        Accept(player, *recipient, route.FollowUp);
        Require(player.IsActiveQuest(route.FollowUp), ("The original receiver did not offer follow-up " + std::to_string(route.FollowUp)).c_str());
    }
    std::cout << "PASS encounter-free delivery quest " << route.Quest << " race " << uint32(route.Race) << '\n';
}

void CheckRoutes()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos,
        " WHERE ID IN(27631,27669,27899,27900,28198,28210,34034,34035,35837,35838,35861,35876,35988,36157)");
    LoadBarrensQuests(sql.c_str(), 14);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,RequiredMaxRepFaction,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(27631,27669,27899,27900,28198,28210,34034,34035,35837,35838,35861,35876,35988,36157)");
    Require(addons && addons->GetRowCount() == 14, "Original quest add-ons are incomplete");
    do
    {
        auto* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        if (quest->NextQuestID)
            if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID))))
                next->prevQuests.push_back(quest->NextQuestID < 0 ? -int32(quest->GetQuestId()) : int32(quest->GetQuestId()));
        for (auto const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_ITEM)
                quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    }
    while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(
        "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(116940,117473,261211,261384,344921,351725,14620006,14620007,14620008,14620009,14620010,14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(27899,27900,28198,28210,34034,34035,35837,35838,35861,35876,35988,36157)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(27899,28198,34034,35837,35861,35876,35988)");
    auto conditions = WorldDatabase.Query("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(27899,27900,28198,28210,34034,34035,35837,35838,35861,35876,35988,36157)");
    Require(conditions && !conditions->Fetch()[0].GetUInt32(), "Selected quest condition rows must be loaded into this fixture");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14620100);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    std::unordered_map<uint32, std::vector<uint32>> mapIds{{1,{}},{1116,{}},{1152,{}},{1153,{}},{1158,{}},{1159,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(mapIds);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(mapIds);

    auto uldum = std::make_unique<Map>(1, 320, 0, DIFFICULTY_NONE);
    auto draenor = std::make_unique<Map>(1116, 320, 0, DIFFICULTY_NONE);
    auto frostwallLevelOneParent = std::make_unique<MapInstanced>(1152, 320);
    auto frostwallLevelOne = std::make_unique<GarrisonMap>(1152, 320, 0, frostwallLevelOneParent.get(), ObjectGuid::Empty);
    auto frostwallLevelTwoParent = std::make_unique<MapInstanced>(1153, 320);
    auto frostwallLevelTwo = std::make_unique<GarrisonMap>(1153, 320, 0, frostwallLevelTwoParent.get(), ObjectGuid::Empty);
    auto lunarfallLevelOneParent = std::make_unique<MapInstanced>(1158, 320);
    auto lunarfallLevelOne = std::make_unique<GarrisonMap>(1158, 320, 0, lunarfallLevelOneParent.get(), ObjectGuid::Empty);
    auto lunarfallLevelTwoParent = std::make_unique<MapInstanced>(1159, 320);
    auto lunarfallLevelTwo = std::make_unique<GarrisonMap>(1159, 320, 0, lunarfallLevelTwoParent.get(), ObjectGuid::Empty);
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    CheckDelivery(Gleam, *uldum, *uldum, 12, baseline);
    CheckDelivery(WeakestLink, *uldum, *uldum, 13, baseline);
    CheckDelivery(Grinding, *frostwallLevelOne, *draenor, 14, baseline);
    CheckDelivery(Recon, *lunarfallLevelOne, *draenor, 15, baseline);
    CheckDelivery(RoostAlliance, *lunarfallLevelOne, *draenor, 16, baseline);
    CheckDelivery(RoostHorde, *frostwallLevelOne, *draenor, 17, baseline);
    CheckDelivery(CallAlliance, *lunarfallLevelTwo, *draenor, 18, baseline);
    CheckDelivery(CallHorde, *frostwallLevelTwo, *draenor, 19, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRoutes, false); }