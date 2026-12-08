#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "QuestLootChest.h"

namespace
{
constexpr uint32 MapId = 1116, QuestId = 39278, Manifest = 127989, Shipment = 128027;
constexpr uint32 Chest = 243345, Knuckles = 83888, BagFiller = 25;
constexpr uint64 ChestSpawn = 25392780, KnucklesSpawn = 321946;

void LoadManifest(bool baseline)
{
    LoadBarrensQuests(
#include "NativeMissingManifest.inc"
        , 1);
    auto mission = WorldDatabase.Query("SELECT RewardItemID,ItemAmount FROM mission_reward WHERE MissionID=647");
    Require(mission && mission->Fetch()[0].GetUInt32() == Manifest && mission->Fetch()[1].GetUInt32() == 1,
        "Black Market Journal lost its original manifest reward");
    auto otherOffer = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE quest=39278");
    Require(otherOffer && !otherOffer->Fetch()[0].GetUInt32(), "The shipment quest acquired an unexpected NPC offer");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=321946");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=39278");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=243345");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=243345");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=243345");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native quest messages could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    auto placements = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject");
    Require(placements && placements->Fetch()[0].GetUInt32() == (baseline ? 0u : 1u), "Unexpected shipment placement count");
    if (!baseline)
        sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    sQuestDataStore->LoadGameObjectForQuests();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

void Open(LootPlayer& player, GameObject& chest)
{
    Move(player, chest.GetPosition());
    Require(player.CastSpell(&chest, 3365, false) == SPELL_CAST_OK, "The original chest lock rejected the normal open spell");
    Tick(player, 4000);
}

void Close(LootPlayer& player, GameObject& chest)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = chest.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void Take(LootPlayer& player, GameObject& chest)
{
    Open(player, chest);
    auto* loot = player.GetPersonalLoot(chest.GetGUID());
    Require(player.GetLootGUID() == chest.GetGUID() && loot, "The eligible player did not get personal chest loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Shipment, "The chest showed the wrong shipment");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Close(player, chest);
}

void CheckManifest()
{
    bool const baseline = std::getenv("MISSING_MANIFEST_BASELINE");
    LoadManifest(baseline);
    Map map(MapId, 39278, 0, DIFFICULTY_NONE);
    auto* placement = sObjectMgr->GetGOData(ChestSpawn);
    if (baseline)
    {
        Require(!placement && !LootTemplates_Gameobject.GetLootFor(Chest), "Original data already included the Black Market shipment");
        std::cout << "EXPECTED COUNTERFACTUAL: Black Market Journal had its start item, but the shipment chest and loot were missing\n";
        return;
    }

    Require(placement && placement->id == Chest && placement->posX == 4880.f && placement->posY == 5939.f,
        "The submerged chest did not use the native quest location");
    map.LoadGrid(placement->posX, placement->posY);
    auto* chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Chest, ChestSpawn));
    Require(chest && chest->IsPersonal(), "The original personal chest did not enter the world");
    float const floor = map.GetHeight(placement->posX, placement->posY, placement->posZ + 3.f, true, 6.f);
    LiquidData water{};
    Require(std::abs(floor - placement->posZ) < 0.3f &&
        map.getLiquidStatus(placement->posX, placement->posY, placement->posZ + 1.f, MAP_ALL_LIQUIDS, &water) != LIQUID_MAP_NO_WATER,
        "The chest is not on the submerged floor next to the wreck");
    chest->Update(5000);

    auto* receiver = sObjectMgr->GetCreatureData(KnucklesSpawn);
    Require(receiver && receiver->id == Knuckles, "Mister Knuckles lost his original placement");
    map.LoadGrid(receiver->posX, receiver->posY);
    auto* knuckles = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Knuckles, KnucklesSpawn));
    Require(knuckles && knuckles->hasInvolvedQuest(QuestId) && !knuckles->hasQuest(QuestId),
        "Only the original item may start the quest at the turn-in actor");

    LootPlayer alliance(KeepSession(map, "Alliance shipment diver"), map, 392781, chest->GetPosition());
    LootPlayer horde(KeepSession(map, "Horde shipment diver"), map, 392782, chest->GetPosition());
    for (auto [player, race] : {std::pair{&alliance, RACE_HUMAN}, std::pair{&horde, RACE_ORC}})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(100);
        Require(!chest->ActivateToQuest(player), "The chest offered interaction before the manifest");
        Move(*player, chest->GetPosition());
        player->CastSpell(chest, 3365, false);
        Tick(*player, 4000);
        Require(player->GetLootGUID() != chest->GetGUID() && !player->HasItemCount(Shipment),
            "The player accessed the chest before starting the quest");
    }
    for (auto* player : {&alliance, &horde})
        Require(player->AddItem(Manifest, 1) && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            chest->ActivateToQuest(player), "The original starter did not unlock the personal chest");

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        if (!alliance.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec position;
            Require(alliance.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, BagFiller, 1) == EQUIP_ERR_OK &&
                alliance.StoreNewItem(position, BagFiller, true), "Could not prepare an inventory-full test");
        }
    ItemPosCountVec shipmentPosition;
    Require(alliance.CanStoreNewItem(NULL_BAG, NULL_SLOT, shipmentPosition, Shipment, 1) == EQUIP_ERR_INV_FULL,
        "The test did not exhaust shipment inventory space");
    Take(alliance, *chest);
    Require(alliance.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !alliance.HasItemCount(Shipment),
        "A full inventory completed the quest");
    alliance.DestroyItemCount(BagFiller, 1, true);

    for (auto* player : {&alliance, &horde})
    {
        Take(*player, *chest);
        Require(player->HasItemCount(Shipment, 1) && player->GetItemCount(Shipment) == 1 &&
            player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !chest->ActivateToQuest(player),
            "A valid diver did not receive exactly one shipment");
        Move(*player, knuckles->GetPosition());
        Reward(*player, *knuckles, QuestId);
        Require(player->GetQuestRewardStatus(QuestId) && !player->HasItemCount(Shipment) && !chest->ActivateToQuest(player),
            "Mister Knuckles did not take the shipment and reward the quest");
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                item->RemoveFromWorld();
        player->GetSession()->SetPlayer(nullptr);
    }
    std::cout << "PASS both factions looted and delivered the personal shipment, including retry after a full inventory\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckManifest, false);
}
