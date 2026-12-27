#define main RetainedBlacksmithingWorkOrderMain
#include "NativeBlacksmithingWorkOrder.cpp"
#undef main
#include "FoundryElementalRunes.h"
#include "LootMgr.h"
#include "Mail.h"
#include "MailPackets.h"
#include "SpellPackets.h"

struct WorkOrderMailId { using Type = uint32 ObjectMgr::*; friend Type Access(WorkOrderMailId); };
template struct FixtureAccess<WorkOrderMailId, &ObjectMgr::_mailId>;

namespace
{
constexpr uint32 StoneItem = 115280;
constexpr uint32 LegacyQuest = 35998;
constexpr uint32 MightQuest = 36013, RuneItem = FoundryElementalRunes::Rune, Tablet = 115509, AssembleRune = 170470;
constexpr uint32 OverflowMail = 860230000;
constexpr std::array<uint32, 15> MaterialChests{233832,235892,236649,236652,236721,236948,237027,237138,
    237146,237665,238761,239066,239067,239237,239238};

bool LoadWorkOrderMaterialLoot(uint32 questId, uint32 itemId, bool forceRoll)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string entries;
    for (uint32 id : MaterialChests)
        entries += (entries.empty() ? "" : ",") + std::to_string(id);
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template "
        "WHERE Entry IN(%s)", entries.c_str());
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, "
        "ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3)");
    auto rows = WorldDatabase.PQuery("SELECT COUNT(*) FROM gameobject_loot_template WHERE Item=%u "
        "AND Chance=0 AND QuestRequired=0 AND GroupId=0 AND MinCount=1 AND MaxCount=1", itemId);
    Require(rows && rows->Fetch()[0].GetUInt64() == MaterialChests.size(), "The old work-order material data did not match the original rows");
    char const* migration = std::getenv("LEGION_ABROGATOR_WORK_ORDERS_UPDATE");
    if (migration)
    {
        for (auto const* name : {"gameobject_loot_template", "conditions"})
        {
            auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The candidate requires a private loot or condition table");
        }
        std::ifstream input(migration);
        Require(bool(input), "Could not open the work-order loot update");
        std::vector<std::string> statements;
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                statements.push_back(std::move(statement));
        Require(statements.size() == 2, "Unexpected work-order update scope");
        for (unsigned attempt = 0; attempt < 2; ++attempt)
            for (auto const& statement : statements)
                WorldDatabase.DirectExecute(statement.c_str());
        auto loot = WorldDatabase.PQuery("SELECT COUNT(*) FROM gameobject_loot_template WHERE Item=%u "
            "AND Chance=0.5 AND QuestRequired=0 AND GroupId=0 AND MinCount=1 AND MaxCount=1", itemId);
        auto conditions = WorldDatabase.PQuery("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=4 AND SourceEntry=%u "
            "AND ConditionTypeOrReference=9 AND ConditionValue1=%u AND NegativeCondition=0", itemId, questId);
        Require(loot && loot->Fetch()[0].GetUInt64() == MaterialChests.size() && conditions &&
            conditions->Fetch()[0].GetUInt64() == MaterialChests.size(), "The work-order update did not install the 15 rare quest drops");
        if (forceRoll)
            WorldDatabase.DirectPExecute("UPDATE gameobject_loot_template SET Chance=100 WHERE Item=%u", itemId);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LootIdSet loaded;
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    for (uint32 entry : MaterialChests)
    {
        auto const* chest = sObjectMgr->GetGameObjectTemplate(entry);
        Require(chest && chest->type == GAMEOBJECT_TYPE_GARRISON_SHIPMENT && loaded.contains(entry),
            "An original work-order chest is missing from native loot");
    }
    if (migration)
        sConditionMgr->LoadConditions();
    return migration != nullptr;
}

void CheckMaterialOverflow(ForgePlayer& player, ForgeGarrison& estate, GameObject& chest, GarrisonMap& home,
    uint32 questId, uint32 itemId, bool baseline)
{
    auto* mailbox = new GameObject;
    Require(mailbox->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), 143984, &home, 1,
        player.GetPosition(), G3D::Quat(), 255, GO_STATE_READY) && home.AddToMap(mailbox) &&
        mailbox->GetGoType() == GAMEOBJECT_TYPE_MAILBOX, "The original mailbox template must be usable");
    WorldPackets::Mail::MailGetList list{WorldPacket(CMSG_MAIL_GET_LIST)};
    list.Mailbox = mailbox->GetGUID();
    player.GetSession()->HandleGetMailList(list);
    Require(player.IsMailsLoaded() && !player.GetMailSize(), "The overflow fixture needs an empty native mailbox");
    uint32 const mailId = OverflowMail + uint32(player.GetGUIDLow());
    sObjectMgr->*Access(WorkOrderMailId{}) = mailId;

    FillBackpack(player);
    ItemPosCountVec destinations;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, itemId, 1) == EQUIP_ERR_INV_FULL,
        "The real backpack still has space for the material");

    auto collect = [&] {
        auto& queue = estate.PrepareCompletedOrders(71, 36);
        estate.Update(120000);
        auto save = CharacterDatabase.BeginTransaction();
        estate.SaveToDB(save);
        CharacterDatabase.CommitTransaction(save);
        auto orders = ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS, player.GetGUIDLow());
        Require(orders && orders->GetRowCount() == 2, "The two completed orders must exist before collection");
        auto const resources = player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES);
        Collect(player, chest);
        Collect(player, chest);
        Require(queue.empty() && player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES) == resources + 60 &&
            !player.GetItemCount(itemId), "Two orders must pay their resources once while bags are full");
        Require(!ReadForgeRows(CHAR_SEL_CHARACTER_GARRISON_SHIPMENTS, player.GetGUIDLow()),
            "Collected orders must be removed from the database before another login");
    };

    collect();
    Require(!player.GetMailSize(), "A work order without the quest generated recovery mail");
    player.AddQuest(sQuestDataStore->GetQuestTemplate(questId), nullptr);
    Require(player.HasQuestForItem(itemId), "The work-order owner is missing the active quest material");
    collect();
    auto* mail = player.GetMail(mailId);
    if (baseline)
    {
        Require(!mail && !player.GetMailSize(), "The old full-bag path unexpectedly preserved its forced material");
        std::cout << "EXPECTED COUNTERFACTUAL the full backpack lost the forced material while collecting two orders\n";
    }
    else
    {
        Require(player.GetMailSize() == 1 && mail && mail->sender == 34337 && mail->items.size() == 1 &&
            mail->items.front().item_template == itemId, "The Postmaster must have one attachment for the actual forced roll");
        auto row = CharacterDatabase.PQuery("SELECT i.count FROM mail_items m JOIN item_instance i ON i.guid=m.item_guid "
            "WHERE m.mail_id=%u AND m.receiver=" UI64FMTD " AND i.itemEntry=%u", mailId, player.GetGUIDLow(), itemId);
        Require(row && row->GetRowCount() == 1 && row->Fetch()[0].GetUInt32() == 1,
            "The transaction must persist the actual single attachment to the owner");

        WorldPackets::Mail::MailTakeItem take{WorldPacket(CMSG_MAIL_TAKE_ITEM)};
        take.Mailbox = mailbox->GetGUID();
        take.MailID = mail->messageID;
        take.AttachID = uint32(mail->items.front().item_guid);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE,
            "The mailed item must wait for actual inventory collection");
        player.GetSession()->HandleMailTakeItem(take);
        Require(!player.GetItemCount(itemId) && mail->items.size() == 1, "A full inventory may not consume the attachment");
        player.DestroyItemCount(FillerSword, 1, true);
        player.GetSession()->HandleMailTakeItem(take);
        player.GetSession()->HandleMailTakeItem(take);
        Require(player.GetItemCount(itemId) == 1 && mail->items.empty(), "The mailbox must deliver the material exactly once");
        std::cout << "PASS full-bag work orders retain one persisted material through an actual mailbox claim\n";
    }
    player.DestroyItemCount(itemId, player.GetItemCount(itemId), true);
    player.DestroyItemCount(FillerSword, player.GetItemCount(FillerSword), true);
    home.RemoveFromMap(mailbox, true);
}

void AssembleLastTablet(ForgePlayer& player)
{
    auto* stack = player.GetItemByEntry(RuneItem);
    Require(stack && player.GetItemCount(RuneItem) == 300, "The work order must supply the 300th rune for the last tablet");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = stack->GetGUID();
    use.bagIndex = stack->GetBagSlot();
    use.slot = stack->GetSlot();
    use.Cast.SpellID = AssembleRune;
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
    Require(!player.GetItemCount(RuneItem) && player.GetItemCount(Tablet) == 3, "The original spell must assemble the third tablet");
}

void CheckWorkOrderMaterials()
{
    LoadForgeData();
    bool const elemental = std::getenv("LEGION_ELEMENTAL_RUNE_WORK_ORDERS") != nullptr;
    bool const alliance = std::getenv("LEGION_RUNE_WORK_ORDERS_ALLIANCE") != nullptr;
    uint32 const questId = elemental ? MightQuest : LegacyQuest;
    uint32 const itemId = elemental ? RuneItem : StoneItem;
    if (elemental)
    {
        // The private checkpoint predates the released Foundry source quantity.
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID=36013");
        WorldDatabase.DirectExecute("UPDATE quest_template SET ItemDropQuantity1=900 WHERE ID=36013 AND ItemDrop1=115510 AND ItemDropQuantity1=1");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    }
    std::string questQuery =
#include "NativeGarrisonSmoke.inc"
        ;
    questQuery.replace(questQuery.find(" WHERE ID IN"), std::string::npos, " WHERE ID=" + std::to_string(questId));
    LoadBarrensQuests(questQuery.c_str(), 1);
    bool const forceRoll = std::getenv("LEGION_ABROGATOR_WORK_ORDERS_FORCE_ROLL") != nullptr;
    auto const* overflow = std::getenv("LEGION_ABROGATOR_WORK_ORDERS_OVERFLOW");
    bool const repaired = LoadWorkOrderMaterialLoot(questId, itemId, forceRoll);
    auto const& route = alliance ? AllianceForge : HordeForge;
    uint32 const ownerId = elemental ? 361080 + uint32(alliance) + 2 * uint32(overflow != nullptr) : (overflow ? 361075 : 360100);
    MapInstanced parent(route.MapId, 0);
    GarrisonMap home(route.MapId, 0, ownerId, &parent, ObjectGuid::Create<HighGuid::Player>(ownerId));
    Position const arrival = alliance ? Position{1820.90f,232.568f,72.9462f} : Position{5642.63f,4507.24f,119.89f};
    ForgePlayer player(KeepSession(home, "Ring work-order owner"), home, ownerId, arrival);
    PrepareVisitor(player, route.Race);
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    ForgeGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    estate.LoadForge(route);
    sWorld->setRate(RATE_DROP_CURRENCY_AMOUNT, 1.f);

    struct ChestRoute { uint32 Id, Container, Shipment; };
    constexpr ChestRoute chests[]{{233832, 36, 71}, {237027, 66, 138}, {239067, 77, 175}};
    auto const* material = sObjectMgr->GetItemTemplate(itemId);
    Require(material, "No original ring material ItemSparse record");
    std::cout << "POINT item " << itemId << " quality " << unsigned(material->GetQuality()) << ", loot difficulty "
        << unsigned(home.GetLootDifficulty()) << '\n';
    uint32 withoutQuest = 0;
    uint32 whileActive = 0;
    for (auto const& chestRoute : chests)
    {
        auto* chest = new GameObject;
        Require(chest->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), chestRoute.Id, &home, 1,
            player.GetPosition(), G3D::Quat(), 255, GO_STATE_READY) && home.AddToMap(chest), "Native work-order chest failed to publish");
        if (overflow)
        {
            Require(repaired && forceRoll && chestRoute.Id == 233832, "The overflow control needs released loot with the bonus forced");
            CheckMaterialOverflow(player, estate, *chest, home, questId, itemId, std::string_view(overflow) == "baseline");
            home.RemoveFromMap(chest, true);
            return;
        }
        auto collectPair = [&]() {
            uint32 const before = player.GetItemCount(itemId);
            auto& queue = estate.PrepareCompletedOrders(chestRoute.Shipment, chestRoute.Container);
            estate.Update(120000);
            uint32 const resources = player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES);
            uint32 const seals = player.GetItemCount(113681);
            Collect(player, *chest);
            Require(queue.empty(), "The work-order chest did not collect both completed shipments");
            if (chestRoute.Id == 239067)
                Require(player.GetItemCount(113681) == seals + 2, "Missing War Mill seals");
            else
                Require(player.GetCurrency(CURRENCY_TYPE_GARRISON_RESOURCES) == resources + 60, "Missing two shipments of resources");
            uint32 const count = player.GetItemCount(itemId) - before;
            Collect(player, *chest);
            Require(player.GetItemCount(itemId) == before + count, "An empty chest generated more quest items");
            return count;
        };
        withoutQuest += collectPair();
        player.AddQuest(sQuestDataStore->GetQuestTemplate(questId), nullptr);
        Require(player.HasQuestForItem(itemId), "The work-order owner is missing the actual active quest material");
        bool const finish = forceRoll && chestRoute.Id == 239067;
        if (finish)
        {
            player.DestroyItemCount(itemId, player.GetItemCount(itemId), true);
            if (elemental)
                Require(player.AddItem(Tablet, 2), "The work order must supply the last missing reagent for the third tablet");
            Require(player.AddItem(itemId, elemental ? 299 : 124) && player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE,
                "Could not prepare the carried materials before the final bonus");
        }
        whileActive += collectPair();
        if (finish)
        {
            if (elemental)
                AssembleLastTablet(player);
            Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && !collectPair() &&
                player.GetItemCount(itemId) == (elemental ? 0u : 125u), "A completed objective received an additional shipment material");
        }
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(questId);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        home.RemoveFromMap(chest, true);
    }
    player.DestroyItemCount(itemId, player.GetItemCount(itemId), true);
    if (elemental)
        player.DestroyItemCount(Tablet, player.GetItemCount(Tablet), true);
    std::cout << "POINT native work-order material totals without quest=" << withoutQuest << " active=" << whileActive << '\n';
    Require(!withoutQuest, "Work orders paid a material without the matching active quest");
    if (repaired)
    {
        Require(forceRoll ? whileActive == std::size(chests) : whileActive <= std::size(chests),
            "The payout did not match the selected rare loot path");
        std::cout << "PASS work-order resources and seals, native active quest admission and one material per successful collection roll\n";
    }
    else
    {
        Require(!whileActive, "Old work-order materials could be rolled despite the zero legendary chance");
        std::cout << "EXPECTED COUNTERFACTUAL finished work orders paid their main rewards and could not roll the zero-chance legendary material\n";
    }
}
}

int main(int argc, char** argv)
{
    if (std::getenv("LEGION_ABROGATOR_RETAINED_FORGE"))
        return RetainedBlacksmithingWorkOrderMain(argc, argv);
    return RunBarrensNativeProbe(argc, argv, CheckWorkOrderMaterials, false);
}
