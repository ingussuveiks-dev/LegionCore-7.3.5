#define main ForgeReferenceMain
#include "NativeBlacksmithingWorkOrder.cpp"
#undef main

namespace
{
constexpr uint32 JewelOrderStarted = 86115;
constexpr uint32 JewelDelivery = 116843;
constexpr uint32 TaladiteCrystal = 115524;
constexpr ForgeRoute AllianceJeweler{1159, SITE_ID_GARRISON_ALLIANCE, 3, 19, 36644, 77356, 77775, 236651, 118, 105, RACE_HUMAN, 96};
constexpr ForgeRoute HordeJeweler{1153, SITE_ID_GARRISON_HORDE, 3, 18, 37573, 79832, 79830, 237067, 132, 131, RACE_ORC, 96};

class JewelGarrison : public ForgeGarrison
{
public:
    using ForgeGarrison::ForgeGarrison;
    ShipmentSet& JewelOrders() { return _shipments[GARR_BTYPE_GEM]; }
};

void CheckJeweler(ForgeRoute const& route, bool baseline)
{
    uint32 const id = 3757300 + route.Race;
    MapInstanced parent(route.MapId, 300);
    GarrisonMap home(route.MapId, 300, id, &parent, ObjectGuid::Create<HighGuid::Player>(id));
    Position const arrival = route.Race == RACE_ORC ? Position{5642.63f, 4507.24f, 119.89f} : Position{1820.90f, 232.568f, 72.9462f};
    ForgePlayer player(KeepSession(home, "Jewelcrafting order"), home, id, arrival);
    PrepareVisitor(player, route.Race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.SetSkill(SKILL_JEWELCRAFTING, 9, 700, 700);
    JewelGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    Plot& plot = estate.LoadForge(route);
    auto building = plot.CreateGameObject(&home, estate.GetFaction(), &estate);
    Require(building && home.AddToMap(building), "The level-one Gem Boutique failed to publish");
    Creature* giver = nullptr;
    Creature* worker = nullptr;
    GameObject* chest = nullptr;
    for (auto const& guid : plot.BuildingInfo.Spawns)
    {
        if (guid.IsCreature() && guid.GetEntry() == route.Giver)
            giver = home.GetCreature(guid);
        if (guid.IsCreature() && guid.GetEntry() == route.Worker)
            worker = home.GetCreature(guid);
        if (guid.IsGameObject() && guid.GetEntry() == route.Chest)
            chest = home.GetGameObject(guid);
    }
    Require(giver && worker && chest, "The original Gem Boutique questgiver, worker or chest is missing");
    Move(player, giver->GetPosition());
    Require(!estate.canAddShipmentOrder(worker), "The level-one shop offers orders without the tutorial");
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original offer did not start the tutorial");
    Require(player.AddItem(109119, 20) && player.AddItem(109118, 20), "Could not prepare the native crafting reagents");
    Order(player, *worker);
    auto& queue = estate.JewelOrders();
    Require(queue.size() == 1, "The original shipment packet did not queue one order");
    if (baseline && route.Race == RACE_ORC)
    {
        Require(queue.front().ShipmentRecID == route.Normal && queue.front().ShipmentDuration == 14400 &&
            !player.GetQuestObjectiveData(route.Quest, JewelOrderStarted), "The old Horde order did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL Horde queued the four-hour regular order with no tutorial credit\n";
        return;
    }
    Require(queue.front().ShipmentRecID == route.Tutorial && !queue.front().ShipmentDuration &&
        player.GetQuestObjectiveData(route.Quest, JewelOrderStarted) == 1 && !player.HasItemCount(JewelDelivery),
        "Expected the original instant tutorial order and one start credit");
    estate.Update(120000);
    if (!baseline || route.Race == RACE_HUMAN)
    {
        FillBackpack(player);
        ItemPosCountVec destinations;
        Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, JewelDelivery, 1) == EQUIP_ERR_INV_FULL,
            "The test bag can still fit the tutorial delivery");
        auto const order = queue.front().ShipmentID;
        Collect(player, *chest);
        Collect(player, *chest);
        Require(!player.HasItemCount(JewelDelivery) && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
            "The full backpack received the tutorial delivery");
        if (baseline)
            Require(queue.empty(), "The old full-backpack collection did not reproduce the lost tutorial shipment");
        else
            Require(queue.size() == 1 && queue.front().ShipmentID == order, "The full backpack lost the tutorial order");
        player.DestroyItemCount(FillerSword, player.GetItemCount(FillerSword), true);
        if (baseline)
        {
            std::cout << "EXPECTED COUNTERFACTUAL the old Alliance chest discarded the tutorial order with a full backpack\n";
            Order(player, *worker);
            Require(queue.size() == 1, "A second Alliance tutorial order could not be placed");
            estate.Update(120000);
        }
    }
    Collect(player, *chest);
    Collect(player, *chest);
    Require(queue.empty() && player.GetItemCount(JewelDelivery) == 1 && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The original chest did not deliver the tutorial item once");
    Move(player, worker->GetPosition());
    Reward(player, *worker, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(JewelDelivery) && player.GetItemCount(TaladiteCrystal) == 5,
        "The original employee did not reward the workshop quest");
    Order(player, *worker);
    Require(queue.size() == 1 && queue.front().ShipmentRecID == route.Normal && queue.front().ShipmentDuration == 14400,
        "Rewarding the tutorial did not restore the normal shipment");
    player.DestroyItemCount(TaladiteCrystal, 5, true);
    std::cout << "PASS Jewelcrafting quest " << route.Quest << " instant order, actual chest delivery, reward and regular follow-up\n";
}

void CheckJewelcrafting()
{
    auto schema = CharacterDatabase.Query("SELECT @@port,DATABASE()");
    Require(schema && schema->Fetch()[0].GetUInt32() != 3306 && schema->Fetch()[1].GetString() == "fixture_char", "Use the private shipment fixture");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36644,37573)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36644,37573)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_creature AS SELECT * FROM legion_world.garrison_building_creature WHERE BuildID=96 AND id IN(77356,77775,79832,79830)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_gameobject AS SELECT * FROM legion_world.garrison_building_gameobject WHERE BuildID=96 AND id IN(236651,237067)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_shipment AS SELECT * FROM legion_world.garrison_shipment WHERE ContainerID IN(51,62)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(36644,37573)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string questQuery =
#include "NativeGarrisonSmoke.inc"
        ;
    questQuery.replace(questQuery.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36644,37573)");
    LoadBarrensQuests(questQuery.c_str(), 2);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    sGarrisonMgr.Initialize();
    std::unordered_map<uint32, std::vector<uint32>> maps{{1153, {}}, {1159, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    CheckJeweler(AllianceJeweler, baseline);
    CheckJeweler(HordeJeweler, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckJewelcrafting, false); }
