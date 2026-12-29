#define BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY
#include "NativeToGuldan.cpp"
#undef BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY

#include "LootMgr.h"
#include "LootPackets.h"
#include "PhaseMgr.h"

#include <optional>

namespace
{
constexpr uint32 IronDocks = 7520, ChargeChest = 240517, DetonatorChest = 240518;
constexpr uint32 ChargeItem = 122515, DetonatorItem = 122516;
constexpr uint32 AllianceQuest = 38254, HordeQuest = 38570;
constexpr uint32 SpareDetonatorSpawn = 117213;

struct Derailment
{
    uint32 Quest, Travel, Followup, StarterEntry, StarterSpawn, EnderEntry, EnderSpawn, Charges, Detonator, Phase;
};

constexpr Derailment AllianceDerailment{AllianceQuest, 38257, 38255, 90180, 301378, 90177, 11039621, 25145618, 117222, 3890};
constexpr Derailment HordeDerailment{HordeQuest, 38568, 38571, 89937, 301077, 92401, 11039618, 117215, 117218, 3876};

void LoadDerailment()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(301378,301077,11039621,11039618)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(117213,117215,117218,117222,25145618)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(240517,240518)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(240517,240518)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38254,38255,38570,38571)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38254,38570)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6721 AND entry IN(58,64)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=6721 AND SourceEntry IN(58,64)");
    for (char const* table : {"creature", "gameobject", "gameobject_template", "gameobject_loot_template", "phase_definitions", "conditions"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Iron Docks fixture requires isolated data");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38254,38255,38257,38258,38568,38570,38571,38573)");
    LoadBarrensQuests(sql.c_str(), 8);
    auto predecessors = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(38254,38255,38570,38571)");
    Require(predecessors && predecessors->GetRowCount() == 4, "The original Derailment and train prerequisites are missing");
    do
    {
        auto* fields = predecessors->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->prevQuests.push_back(fields[1].GetUInt32());
    } while (predecessors->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    LootIdSet loot;
    LootTemplates_Gameobject.LoadAndCollectLootIds(loot);
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360480);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11039700);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25145650);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(382540000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{MapId, {}}});
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

std::optional<WorldPackets::Loot::LootRequest> OpenSupply(LootPlayer& player, GameObject& chest, uint32 itemId)
{
    chest.Update(100);
    if (player.CastSpell(&chest, 3365, false) != SPELL_CAST_OK)
        return std::nullopt;
    Tick(player, 6000);
    if (player.GetLootGUID() != chest.GetGUID())
        return std::nullopt;
    Loot* loot = player.GetPersonalLoot(chest.GetGUID());
    Require(loot, "The real chest opened without a loot source");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto item = std::find_if(response.Items.begin(), response.Items.end(),
        [itemId](auto const& entry) { return entry.Loot.ItemID == itemId; });
    if (item == response.Items.end())
        return std::nullopt;
    return WorldPackets::Loot::LootRequest{loot->GetGUID(), item->LootListID};
}

void TakeSupply(LootPlayer& player, WorldPackets::Loot::LootRequest const& slot)
{
    WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
    request.Loot.push_back(slot);
    player.GetSession()->HandleAutostoreLootItemOpcode(request);
}

void ReleaseSupply(LootPlayer& player, GameObject const& chest)
{
    if (player.GetLootGUID() != chest.GetGUID())
        return;
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = chest.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

bool Collect(LootPlayer& player, GameObject& chest, uint32 itemId)
{
    auto const slot = OpenSupply(player, chest, itemId);
    if (slot)
        TakeSupply(player, *slot);
    ReleaseSupply(player, chest);
    return slot.has_value();
}

void RetryFullBackpack(LootPlayer& player, GameObject& chest, uint32 itemId)
{
    FillCoinBags(player);
    ItemPosCountVec destinations;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, itemId, 1) == EQUIP_ERR_INV_FULL,
        "The real supply must not fit in the full backpack");
    Require(Collect(player, chest, itemId) && !player.HasItemCount(itemId) && player.GetLootGUID().IsEmpty(),
        "The full backpack did not exercise the native loot offer and release");

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        if (auto* filler = player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot); filler && filler->GetEntry() == 25)
        {
            player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            return;
        }
    throw std::runtime_error("The full backpack did not contain a removable filler item");
}

void DockPosition(Map& map, LootPlayer& player, Position const& point)
{
    MoveVisitor(map, player, point);
    player.GetZoneAndAreaId(player.m_zoneId, player.m_areaId);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

GameObject& AtChest(Map& map, LootPlayer& player, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->areaId == IronDocks, "The original Iron Docks supply spawn is missing");
    DockPosition(map, player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, entry, spawn));
    Require(chest && chest->GetGOInfo()->GetLockId() == 1690 && chest->GetGOInfo()->GetLootId() == entry,
        "The original quest chest, lock or loot binding is missing");
    return *chest;
}

void CheckDerailment(Derailment const& route, LootPlayer& player, LootPlayer& observer)
{
    Map& map = *player.GetMap();
    auto const* start = sObjectMgr->GetCreatureData(route.StarterSpawn);
    Require(start && start->id == route.StarterEntry, "The original Iron Docks contact is missing");
    DockPosition(map, player, {start->posX, start->posY, start->posZ, start->orientation});
    auto* giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.StarterEntry, route.StarterSpawn));
    Require(giver && giver->hasQuest(route.Quest), "The original faction contact did not offer Derailment");
    Accept(player, *giver, route.Quest);
    Require(!player.IsActiveQuest(route.Quest), "Derailment opened before the real shipwright handoff");
    player.SetRewardedQuest(route.Travel);
    Accept(player, *giver, route.Quest);
    Require(player.IsActiveQuest(route.Quest), "Derailment did not open after the faction's shipwright handoff");

    auto& charges = AtChest(map, player, ChargeChest, route.Charges);
    DockPosition(map, observer, charges.GetPosition());
    Require(!Collect(observer, charges, ChargeItem) && !observer.HasItemCount(ChargeItem), "A visitor could collect a quest supply");
    if (route.Quest == AllianceQuest)
    {
        auto staleRequest = OpenSupply(player, charges, ChargeItem);
        Require(staleRequest.has_value(), "The abandon case requires a real pending loot request");
        TakeSupply(observer, *staleRequest);
        Require(!observer.HasItemCount(ChargeItem), "A visitor collected someone else's personal loot");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(route.Quest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        TakeSupply(player, *staleRequest);
        Require(!player.HasItemCount(ChargeItem), "A stale loot packet delivered supplies after abandonment");
        ReleaseSupply(player, charges);
        DockPosition(map, player, giver->GetPosition());
        Accept(player, *giver, route.Quest);
        Require(player.IsActiveQuest(route.Quest), "The original contact did not allow a fresh attempt");
        AtChest(map, player, ChargeChest, route.Charges);
    }
    RetryFullBackpack(player, charges, ChargeItem);
    Require(Collect(player, charges, ChargeItem) && player.GetItemCount(ChargeItem) == 1, "The real charges were not stored exactly once");
    Require(!Collect(player, charges, ChargeItem) && player.GetItemCount(ChargeItem) == 1, "Reopening duplicated a stored supply");
    auto& detonator = AtChest(map, player, DetonatorChest, route.Detonator);
    if (route.Quest == AllianceQuest)
    {
        player.AddPlayerLootCooldown(detonator.GetEntry(), detonator.GetGUIDLow(), TYPE_GO, false);
        Require(player.IsPlayerLootCooldown(detonator.GetEntry(), TYPE_GO), "A legacy cooldown must be present in the recovery case");
    }
    RetryFullBackpack(player, detonator, DetonatorItem);
    Require(Collect(player, detonator, DetonatorItem) && player.GetItemCount(DetonatorItem) == 1 &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The real detonator did not complete the two supply objectives");

    player.DestroyItemCount(DetonatorItem, 1, true);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(DetonatorItem),
        "Discarding the required detonator did not reopen its objective");
    auto& replacement = AtChest(map, player, DetonatorChest, route.Quest == HordeQuest ? SpareDetonatorSpawn : route.Detonator);
    Require(Collect(player, replacement, DetonatorItem) && player.GetItemCount(ChargeItem) == 1 && player.GetItemCount(DetonatorItem) == 1 &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The actual chest did not replace a discarded detonator");

    auto const* contact = sObjectMgr->GetCreatureData(route.EnderSpawn);
    Require(contact && contact->id == route.EnderEntry, "The native track-side receiver is missing");
    DockPosition(map, player, {contact->posX, contact->posY, contact->posZ, contact->orientation});
    auto* receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.EnderEntry, route.EnderSpawn));
    Require(receiver && player.GetPhases().count(route.Phase) &&
        player.GetNPCIfCanInteractWith(receiver->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == receiver,
        "The original track-side receiver is not reachable in the live Derailment phase");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = receiver->GetGUID();
    reward.QuestID = route.Quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(ChargeItem) && !player.HasItemCount(DetonatorItem),
        "The real receiver did not consume both held supplies on reward");
    Accept(player, *receiver, route.Followup);
    Require(player.IsActiveQuest(route.Followup), "The original receiver did not offer The Train Gang");
}

void CheckBothRoutes()
{
    LoadDerailment();
    Map map(MapId, 339, 0, DIFFICULTY_NONE);
    Position const origin{9052.9f, 767.627f, 5.01798f};
    LootPlayer alliance(KeepSession(map, "Alliance supply collector"), map, 360470, origin);
    LootPlayer horde(KeepSession(map, "Horde supply collector"), map, 360471, origin);
    LootPlayer observer(KeepSession(map, "Iron Docks visitor"), map, 360472, origin);
    for (auto* player : {&alliance, &horde, &observer})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
    }
    CheckDerailment(AllianceDerailment, alliance, observer);
    CheckDerailment(HordeDerailment, horde, observer);
    std::cout << "PASS both native Derailment quests through both full-backpack retries, replacement supplies, receiver and The Train Gang offer\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBothRoutes, false); }
