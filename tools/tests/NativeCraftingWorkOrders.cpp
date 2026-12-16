#define main ForgeReferenceMain
#include "NativeBlacksmithingWorkOrder.cpp"
#undef main

namespace
{
struct WorkOrderRoute
{
    ForgeRoute Plot;
    uint32 BuildingType;
};

constexpr WorkOrderRoute WorkOrderRoutes[]{
    {{1331, SITE_ID_GARRISON_ALLIANCE, 2, 18, 36641, 77363, 77791, 235704, 114, 60, RACE_HUMAN, 76}, GARR_BTYPE_ALCHEMY_LAB},
    {{1159, SITE_ID_GARRISON_ALLIANCE, 3, 18, 36642, 77383, 78207, 236685, 119, 104, RACE_HUMAN, 90}, GARR_BTYPE_TANNERY},
    {{1159, SITE_ID_GARRISON_ALLIANCE, 3, 18, 36643, 77382, 77778, 236420, 120, 72, RACE_HUMAN, 94}, GARR_BTYPE_TAILORING},
    {{1159, SITE_ID_GARRISON_ALLIANCE, 3, 19, 36645, 77354, 77781, 236642, 115, 106, RACE_HUMAN, 93}, GARR_BTYPE_ENCHANTERS},
    {{1159, SITE_ID_GARRISON_ALLIANCE, 3, 18, 36646, 77365, 77831, 236646, 116, 107, RACE_HUMAN, 91}, GARR_BTYPE_ENGINEERING},
    {{1159, SITE_ID_GARRISON_ALLIANCE, 3, 19, 36647, 77372, 77777, 236648, 117, 108, RACE_HUMAN, 95}, GARR_BTYPE_SCRIBE},
    {{1153, SITE_ID_GARRISON_HORDE, 3, 20, 37568, 79813, 79814, 237913, 122, 121, RACE_ORC, 76}, GARR_BTYPE_ALCHEMY_LAB},
    {{1153, SITE_ID_GARRISON_HORDE, 3, 20, 37570, 79821, 79820, 237133, 126, 125, RACE_ORC, 93}, GARR_BTYPE_ENCHANTERS},
    {{1153, SITE_ID_GARRISON_HORDE, 3, 18, 37571, 79826, 86696, 237142, 128, 127, RACE_ORC, 123}, GARR_BTYPE_ENGINEERING},
    {{1153, SITE_ID_GARRISON_HORDE, 3, 18, 37572, 79829, 79831, 237063, 130, 129, RACE_ORC, 95}, GARR_BTYPE_SCRIBE},
    {{1330, SITE_ID_GARRISON_HORDE, 2, 18, 37574, 79834, 79833, 237102, 134, 133, RACE_ORC, 90}, GARR_BTYPE_TANNERY},
    {{1153, SITE_ID_GARRISON_HORDE, 3, 19, 37575, 79864, 79863, 237181, 136, 135, RACE_ORC, 94}, GARR_BTYPE_TAILORING},
};

class WorkshopGarrison : public ForgeGarrison
{
public:
    using ForgeGarrison::ForgeGarrison;
    ShipmentSet& OrdersFor(uint32 buildingType) { return _shipments[buildingType]; }
};

void CheckWorkOrder(WorkOrderRoute const& route)
{
    auto const& site = route.Plot;
    uint32 const id = 7400000 + site.Quest;
    MapInstanced parent(site.MapId, 300);
    GarrisonMap home(site.MapId, 300, id, &parent, ObjectGuid::Create<HighGuid::Player>(id));
    Position const arrival = site.Race == RACE_ORC ? Position{5642.63f, 4507.24f, 119.89f} : Position{1820.90f, 232.568f, 72.9462f};
    ForgePlayer player(KeepSession(home, "Crafting work order"), home, id, arrival);
    PrepareVisitor(player, site.Race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    WorkshopGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    Plot& plot = estate.LoadForge(site);
    auto building = plot.CreateGameObject(&home, estate.GetFaction(), &estate);
    Require(building && home.AddToMap(building), "The authored workshop did not publish");
    Creature* giver = nullptr;
    Creature* receiver = nullptr;
    GameObject* chest = nullptr;
    for (auto const& guid : plot.BuildingInfo.Spawns)
    {
        if (guid.IsCreature() && guid.GetEntry() == site.Giver)
            giver = home.GetCreature(guid);
        if (guid.IsCreature() && guid.GetEntry() == site.Worker)
            receiver = home.GetCreature(guid);
        if (guid.IsGameObject() && guid.GetEntry() == site.Chest)
            chest = home.GetGameObject(guid);
    }
    Require(giver && receiver && chest, "The original giver, receiver or chest is missing");
    Move(player, giver->GetPosition());
    Accept(player, *giver, site.Quest);
    Require(player.GetQuestStatus(site.Quest) == QUEST_STATUS_INCOMPLETE, "The authentic quest offer did not start the tutorial");

    auto const* quest = sQuestDataStore->GetQuestTemplate(site.Quest);
    auto const* shipment = sCharShipmentStore.LookupEntry(site.Tutorial);
    Require(quest && shipment && shipment->Duration == 0, "The native workshop tutorial data is missing");
    uint32 const delivery = shipment->DummyItemID;
    auto const& objectives = quest->GetObjectives();
    auto const credit = std::find_if(objectives.begin(), objectives.end(), [](QuestObjective const& objective)
        { return objective.Type == QUEST_OBJECTIVE_MONSTER; });
    Require(credit != objectives.end(), "The authored start credit is missing");
    auto const* spell = sSpellMgr->GetSpellInfo(shipment->SpellID);
    Require(spell, "The original tutorial spell is missing");
    for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        if (spell->Reagents.Reagent[i] > 0)
            Require(player.AddItem(spell->Reagents.Reagent[i], spell->Reagents.ReagentCount[i]), "Could not prepare a native reagent");

    Order(player, *receiver);
    auto& queue = estate.OrdersFor(route.BuildingType);
    Require(queue.size() == 1 && queue.front().ShipmentRecID == site.Tutorial && !queue.front().ShipmentDuration &&
        player.GetQuestObjectiveData(site.Quest, credit->ObjectID) == 1 && !player.HasItemCount(delivery), "The tutorial order did not start with one credit");
    estate.Update(120000);
    FillBackpack(player);
    ItemPosCountVec destinations;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, delivery, 1) == EQUIP_ERR_INV_FULL,
        "The test bag can still fit the delivery");
    auto const order = queue.front().ShipmentID;
    Collect(player, *chest);
    Require(queue.size() == 1 && queue.front().ShipmentID == order && !player.HasItemCount(delivery),
        "The full backpack lost or paid the tutorial order");
    player.DestroyItemCount(FillerSword, player.GetItemCount(FillerSword), true);
    Collect(player, *chest);
    Collect(player, *chest);
    Require(queue.empty() && player.GetItemCount(delivery) == 1 && player.GetQuestStatus(site.Quest) == QUEST_STATUS_COMPLETE,
        "The original chest did not deliver the tutorial item once");
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, site.Quest);
    uint32 const reward = quest->RewardItemId[0];
    Require(player.GetQuestRewardStatus(site.Quest) && !player.HasItemCount(delivery) &&
        player.GetItemCount(reward) == quest->RewardItemCount[0], "The original employee did not reward the workshop quest");
    player.DestroyItemCount(reward, player.GetItemCount(reward), true);
    std::cout << "PASS work order " << site.Quest << " maps " << site.MapId << " plot " << site.PlotId << " paid shipment " << site.Tutorial << '\n';
}

void CheckWorkOrders()
{
    auto schema = CharacterDatabase.Query("SELECT @@port,DATABASE()");
    Require(schema && schema->Fetch()[0].GetUInt32() != 3306 && schema->Fetch()[1].GetString() == "fixture_char", "Use the private shipment fixture");
    std::string const quests = "(36641,36642,36643,36645,36646,36647,37568,37570,37571,37572,37574,37575)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN%s", quests.c_str());
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN%s", quests.c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_creature AS SELECT * FROM legion_world.garrison_building_creature WHERE BuildID IN(76,90,91,93,94,95,123)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_building_gameobject AS SELECT * FROM legion_world.garrison_building_gameobject WHERE BuildID IN(76,90,91,93,94,95,123)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_shipment AS SELECT * FROM legion_world.garrison_shipment WHERE ContainerID IN(31,37,50,52,53,54,57,59,60,61,63,64)");
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN%s", quests.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string questQuery =
#include "NativeGarrisonSmoke.inc"
        ;
    questQuery.replace(questQuery.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(questQuery.c_str(), std::size(WorkOrderRoutes));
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
    std::unordered_map<uint32, std::vector<uint32>> maps{{1153, {}}, {1159, {}}, {1330, {}}, {1331, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    uint32 const select = std::getenv("WORK_ORDER_QUEST") ? std::strtoul(std::getenv("WORK_ORDER_QUEST"), nullptr, 10) : 0;
    for (auto const& route : WorkOrderRoutes)
        if (!select || route.Plot.Quest == select)
        {
            std::cout << "SITE work order " << route.Plot.Quest << std::endl;
            CheckWorkOrder(route);
        }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWorkOrders, false); }
