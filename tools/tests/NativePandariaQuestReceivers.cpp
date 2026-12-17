#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootPackets.h"

namespace
{
constexpr uint32 AngQuest = 29909;
constexpr uint32 FuelQuest = 32137;
constexpr uint32 Fuel = 91846;

struct Receiver
{
    uint32 Entry;
    uint64 Spawn;
    uint32 Zone;
    uint32 Area;
};

constexpr Receiver Ang{56207, 14620001, 5805, 5939};
constexpr Receiver Trixel{67535, 14620002, 6134, 6612};

Creature* LoadActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    if (!placement || placement->id != entry || placement->mapid != map.GetId())
        return nullptr;
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
}

Creature& RequireReceiver(Map& map, Receiver const& receiver)
{
    auto* actor = LoadActor(map, receiver.Entry, receiver.Spawn);
    Require(actor && actor->HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER), "Archived receiver did not spawn with its questgiver flag");
    uint32 zone, area;
    map.GetZoneAndAreaId(zone, area, actor->GetPositionX(), actor->GetPositionY(), actor->GetPositionZ());
    if (zone != receiver.Zone || area != receiver.Area)
        throw std::runtime_error("Archived receiver location resolves to " + std::to_string(zone) + "/" + std::to_string(area));
    float const floor = map.GetHeight(actor->GetPositionX(), actor->GetPositionY(), actor->GetPositionZ() + 2.0f, true, 6.0f);
    Require(std::abs(actor->GetPositionZ() - floor) < 3.0f, "Archived receiver is off walkable ground");
    return *actor;
}

void CheckAng(Map& map, uint8 race)
{
    auto* pang = LoadActor(map, 56204, 206106);
    Require(pang, "Pang is missing from his native farm");
    LootPlayer player(KeepSession(map, "Ang Thunderfoot"), map, race, pang->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);
    Accept(player, *pang, AngQuest);
    Require(player.GetQuestStatus(AngQuest) == QUEST_STATUS_NONE, "Pang offered the delivery before the previous quest");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(29908);
    Accept(player, *pang, AngQuest);
    Require(player.GetQuestStatus(AngQuest) == QUEST_STATUS_COMPLETE, "The original objective-free delivery did not start");
    Reward(player, *pang, AngQuest);
    Require(player.GetQuestStatus(AngQuest) == QUEST_STATUS_COMPLETE, "Pang incorrectly awarded the travel quest");
    Creature& ang = RequireReceiver(map, Ang);
    Move(player, ang.GetPosition());
    Reward(player, ang, AngQuest);
    Require(player.GetQuestStatus(AngQuest) == QUEST_STATUS_REWARDED, "Ang did not award the completed delivery");
    Accept(player, ang, 29940);
    Require(player.IsActiveQuest(29940), "Ang did not offer Taking a Crop");
    std::cout << "PASS 29909 Pang, Ang, turn-in and Taking a Crop for race " << uint32(race) << '\n';
}

void CheckFuel(Map& map)
{
    auto* grizzle = LoadActor(map, 67542, 254672);
    Require(grizzle, "Grizzle is missing from the Blacksand Spillway");
    LootPlayer player(KeepSession(map, "Blacksand Spillway"), map, 14, grizzle->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(90);
    Accept(player, *grizzle, FuelQuest);
    Require(player.GetQuestStatus(FuelQuest) == QUEST_STATUS_INCOMPLETE, "The original fuel quest was not offered");
    Creature& trixel = RequireReceiver(map, Trixel);
    Move(player, trixel.GetPosition());
    Reward(player, trixel, FuelQuest);
    Require(player.GetQuestStatus(FuelQuest) == QUEST_STATUS_INCOMPLETE, "Trixel accepted fuel before collection");

    auto placements = WorldDatabase.Query("SELECT guid,id FROM gameobject ORDER BY guid");
    Require(bool(placements), "The original fuel barrels are missing");
    do
    {
        auto const guid = placements->Fetch()[0].GetUInt64();
        auto const entry = placements->Fetch()[1].GetUInt32();
        auto const* data = sObjectMgr->GetGOData(guid);
        map.LoadGrid(data->posX, data->posY);
        auto* source = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, guid));
        Require(source, "The original fuel barrel did not publish");
        Move(player, source->GetPosition());
        for (uint32 elapsed = 0; source->getLootState() == GO_NOT_READY && elapsed < 20000; elapsed += 500)
            source->Update(500);
        Require(source->ActivateToQuest(&player), "Fuel barrel is inaccessible during the quest");
        Require(player.CastSpell(source, 3365, false) == SPELL_CAST_OK, "The native barrel opening cast failed");
        Tick(player, 6000);
        Require(player.GetLootGUID() == source->GetGUID(), "Opening the fuel barrel did not create its loot session");
        WorldPackets::Loot::LootResponse response;
        source->loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& result : response.Items)
            if (result.Loot.ItemID == Fuel)
            {
                auto const before = player.GetItemCount(Fuel);
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(source->loot.GetGUID(), result.LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                Require(player.GetItemCount(Fuel) == before + result.Quantity, "Fuel loot was lost or paid twice");
            }
        player.GetSession()->DoLootRelease(source->GetGUID());
    } while (player.GetItemCount(Fuel) < 9 && placements->NextRow());

    Require(player.GetItemCount(Fuel) == 9 && player.GetQuestStatus(FuelQuest) == QUEST_STATUS_COMPLETE,
        "Nine actual barrel pickups did not complete the fuel objective");
    Move(player, trixel.GetPosition());
    Reward(player, trixel, FuelQuest);
    Require(player.GetQuestStatus(FuelQuest) == QUEST_STATUS_REWARDED && !player.GetItemCount(Fuel),
        "The original Trixel reward failed or did not consume the fuel");
    std::cout << "PASS 32137 Grizzle, nine Blacksand barrels and the original Trixel reward\n";
}

void LoadPandariaReceivers()
{
    std::string quests =
#include "NativeAshranReportingQuests.inc"
        ;
    quests.replace(quests.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29908,29909,29911,29940,32137)");
    LoadBarrensQuests(quests.c_str(), 5);
    bool const baseline = std::getenv("PANDARIA_RECEIVERS_BASELINE") != nullptr;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(baseline ?
        "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(206106,254672)" :
        "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(206106,254672,14620001,14620002)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(216176,216314)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=870 AND id IN(216176,216314) AND guid<100000");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=45540 AND Item=91846");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(29909,29911,29940,32137)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(29909,29911,29940,32137)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14620010);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 110000);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original fuel loot row did not load");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{870, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{870, {}}});
    Map map(870, 300, 0, DIFFICULTY_NONE);
    if (baseline)
    {
        Require(!LoadActor(map, Ang.Entry, Ang.Spawn) && !LoadActor(map, Trixel.Entry, Trixel.Spawn),
            "The original data already places the investigated receivers");
        std::cout << "EXPECTED COUNTERFACTUAL original world rows contain the quest relations without either actual receiver\n";
        return;
    }
    CheckAng(map, RACE_HUMAN);
    CheckAng(map, RACE_ORC);
    CheckFuel(map);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, LoadPandariaReceivers, false); }
