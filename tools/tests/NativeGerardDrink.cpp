#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#undef BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "PlayerDefines.h"

namespace
{
constexpr uint32 DrinkQuest = 16, Gerard = 255, Joshua = 258, Water = 159, Apple = 4536;
constexpr uint64 GerardSpawn = 102632, JoshuaSpawn = 102644;

void LoadDrink()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID=16");
    LoadBarrensQuests(sql.c_str(), 1);
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=16");
    Require(bool(addon), "The original Gerard quest addon is missing");
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(DrinkQuest));
    quest->LoadQuestTemplateAddon(addon->Fetch());
    Require(quest->IsRepeatable() && quest->GetObjectives().size() == 1 &&
        quest->GetObjectives()[0].Type == QUEST_OBJECTIVE_ITEM && quest->GetObjectives()[0].ObjectID == Water &&
        quest->GetObjectives()[0].Amount == 1 && quest->RewardItemId[0] == Apple, "Gerard's original exchange changed");
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(102632,102644)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_vendor SELECT * FROM legion_world.npc_vendor WHERE entry=258 AND item=159");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=16");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadVendors();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 102645);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660499000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& OriginalActor(Map& map, uint32 entry, uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Original Maclure Vineyard actor missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "Original Maclure Vineyard actor failed to load");
    return *actor;
}

void CheckDrink()
{
    LoadDrink();
    Map map(0, 320, 0, DIFFICULTY_NONE);
    Creature& gerard = OriginalActor(map, Gerard, GerardSpawn);
    Creature& joshua = OriginalActor(map, Joshua, JoshuaSpawn);
    Require(gerard.hasQuest(DrinkQuest) && gerard.hasInvolvedQuest(DrinkQuest), "Gerard must offer and accept the exchange");
    auto const* vendor = joshua.GetVendorItems();
    Require(vendor && vendor->GetItemCount() == 1 && vendor->GetItem(0)->item == Water, "Joshua's ordinary water sale is missing");

    LootPlayer customer(KeepSession(map, "Gerard test customer"), map, 1600255, gerard.GetPosition());
    PrepareVisitor(customer, RACE_HUMAN);
    customer.SetLevel(6);
    customer.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    customer.SetMoney(GOLD);
    Accept(customer, gerard, DrinkQuest);
    Reward(customer, gerard, DrinkQuest);
    Require(!customer.HasItemCount(Apple), "Gerard granted an apple before receiving a drink");
    for (uint32 apples = 1; apples <= 2; ++apples)
    {
        Move(customer, joshua.GetPosition());
        customer.BuyItemFromVendorSlot(joshua.GetGUID(), 0, Water, 1, NULL_BAG, NULL_SLOT);
        Require(customer.GetItemCount(Water) == 1, "The original water purchase must succeed");
        Move(customer, gerard.GetPosition());
        if (!customer.IsActiveQuest(DrinkQuest))
            Accept(customer, gerard, DrinkQuest);
        Reward(customer, gerard, DrinkQuest);
        Require(!customer.HasItemCount(Water) && customer.GetItemCount(Apple) == apples,
            "Gerard's original reward must exchange one water for one apple");
        Reward(customer, gerard, DrinkQuest);
        Require(customer.GetItemCount(Apple) == apples, "A repeated reward packet cannot reuse spent water");
    }
    std::cout << "PASS 16: two original Joshua purchases and Gerard exchanges, each consuming one water and granting one apple\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDrink, false); }
