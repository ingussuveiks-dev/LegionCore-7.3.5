#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "ItemPackets.h"
#include "QuestPackets.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 DalaranMap = 1220, Vendor = 103792;
constexpr uint64 VendorSpawn = 273038;
constexpr uint32 PurchaseQuest = 47591, ShiningQuest = 47592;
constexpr uint32 DubiousLamp = 151749, GrimyLamp = 151180, ShiningKit = 151181, PolishedLamp = 151197;
constexpr uint32 ShiningSpell = 245988, ShiningCredit = 123557;
constexpr uint64 Price = 500 * GOLD;

void LoadLamps(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(47591,47592)");
    ShadowWorldTable("quest_template_addon", "ID IN(47591,47592)");
    ShadowWorldTable("quest_objectives", "QuestID IN(47591,47592)");
    ShadowWorldTable("creature_queststarter", "quest IN(47591,47592)");
    ShadowWorldTable("creature_questender", "quest IN(47591,47592)");
    ShadowWorldTable("creature", "guid=273038");
    ShadowWorldTable("npc_vendor", "entry=103792");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=19 AND SourceEntry IN(47591,47592)) OR "
        "(SourceTypeOrReferenceId=25 AND SourceGroup=103792)");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "GriftahLamp.inc"
        , 2, ShiningQuest);
    auto classMasks = WorldDatabase.Query("SELECT ID,AllowableClasses FROM quest_template_addon WHERE ID IN(47591,47592)");
    if (classMasks)
        do
        {
            auto fields = classMasks->Fetch();
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->AllowableClasses = fields[1].GetInt32();
        } while (classMasks->NextRow());
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 273039);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadVendors();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!migration.empty())
    {
        sQuestDataStore->LoadCreatureQuestRelations();
        sConditionMgr->LoadConditions();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellProcEvents();
    }
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DalaranMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DalaranMap,{}}});
}

void Purchase(LootPlayer& player, Creature const& vendor, uint32 item, bool succeeds)
{
    auto const* goods = vendor.GetVendorItems();
    auto const money = player.GetMoney();
    auto const count = player.GetItemCount(item);
    for (uint32 slot = 0; slot < goods->GetItemCount(); ++slot)
    {
        if (goods->GetItem(slot)->item != int32(item))
            continue;
        WorldPackets::Item::BuyItem packet{WorldPacket(CMSG_BUY_ITEM)};
        packet.Item.ItemID = item;
        packet.VendorGUID = vendor.GetGUID();
        packet.Muid = slot + 1;
        packet.Slot = NULL_SLOT;
        packet.ItemType = ITEM_VENDOR_TYPE_ITEM;
        packet.Quantity = 1;
        player.GetSession()->HandleBuyItemOpcode(packet);
        Require(player.GetItemCount(item) == count + (succeeds ? 1 : 0), "Griftah purchase did not enforce quest state");
        Require(player.GetMoney() == money - (succeeds ? Price : 0), "Griftah purchase did not preserve the authentic price");
        return;
    }
    throw std::runtime_error("Expected Griftah merchandise was not loaded");
}

void Accept(LootPlayer& player, Creature const& vendor, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = vendor.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void TurnIn(LootPlayer& player, Creature const& vendor, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = vendor.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void PolishLamp(LootPlayer& player)
{
    auto* kit = player.GetItemByEntry(ShiningKit);
    Require(kit, "The original shining kit is absent");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = kit->GetGUID();
    use.bagIndex = kit->GetBagSlot();
    use.slot = kit->GetSlot();
    use.Cast.SpellID = ShiningSpell;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 15000);
}

void CheckLamps()
{
    auto const migration = sConfigMgr->GetStringDefault("GriftahLamp.Migration", "");
    LoadLamps(migration);
    Map map(DalaranMap, 47591, 0, DIFFICULTY_NONE);
    auto const* spawn = sObjectMgr->GetCreatureData(VendorSpawn);
    Require(spawn && spawn->id == Vendor, "Original Griftah placement missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* vendor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DalaranMap, Vendor, VendorSpawn));
    Require(vendor && vendor->hasInvolvedQuest(PurchaseQuest) && vendor->hasInvolvedQuest(ShiningQuest),
        "The original Griftah turn-ins did not load");
    if (migration.empty())
    {
        bool missing = !vendor->hasQuest(PurchaseQuest) && !vendor->hasQuest(ShiningQuest);
        auto* goods = vendor->GetVendorItems();
        for (auto slot = 0u; slot < goods->GetItemCount(); ++slot)
            missing = missing && goods->GetItem(slot)->item != int32(DubiousLamp) && goods->GetItem(slot)->item != int32(ShiningKit);
        Require(missing, "The original quest and purchase gaps were not reproduced");
        std::cout << "BASELINE Griftah has neither lamp quest offer nor native merchandise\n";
        return;
    }
    Require(vendor->hasQuest(PurchaseQuest) && vendor->hasQuest(ShiningQuest), "Griftah's two starting relations did not load");
    for (uint8 race : {RACE_HUMAN, RACE_BLOODELF})
    {
        LootPlayer player(KeepSession(map, "Griftah lamp test"), map, 475910 + race, vendor->GetPosition());
        PrepareVisitor(player, race);
        player.SetMoney(4000 * GOLD);
        player.SetLevel(100);
        Purchase(player, *vendor, DubiousLamp, false);
        Accept(player, *vendor, PurchaseQuest);
        Require(player.GetQuestStatus(PurchaseQuest) == QUEST_STATUS_NONE, "A Warrior can accept the Rogue quest");
        player.SetClass(CLASS_ROGUE);
        player.SetLevel(99);
        Accept(player, *vendor, PurchaseQuest);
        Require(player.GetQuestStatus(PurchaseQuest) == QUEST_STATUS_NONE, "An underlevel Rogue can accept the quest");
        player.SetLevel(100);
        Accept(player, *vendor, ShiningQuest);
        Require(player.GetQuestStatus(ShiningQuest) == QUEST_STATUS_NONE, "Griftah offered the polishing quest before the purchase reward");
        Accept(player, *vendor, PurchaseQuest);
        Require(player.GetQuestStatus(PurchaseQuest) == QUEST_STATUS_INCOMPLETE, "The proper Rogue did not receive the first quest");
        Purchase(player, *vendor, ShiningKit, false);
        auto const availableMoney = player.GetMoney();
        player.SetMoney(Price - 1);
        Purchase(player, *vendor, DubiousLamp, false);
        Require(player.GetQuestStatus(PurchaseQuest) == QUEST_STATUS_INCOMPLETE, "Failed payment completed the first quest");
        player.SetMoney(availableMoney);
        Purchase(player, *vendor, DubiousLamp, true);
        Require(player.GetQuestStatus(PurchaseQuest) == QUEST_STATUS_COMPLETE, "The original purchased lamp did not satisfy the quest");
        TurnIn(player, *vendor, PurchaseQuest);
        Require(player.GetQuestRewardStatus(PurchaseQuest) && !player.GetItemCount(DubiousLamp) &&
            player.GetItemCount(GrimyLamp) == 1, "The first native turn-in did not exchange the lamp");
        Purchase(player, *vendor, GrimyLamp, false);
        Accept(player, *vendor, ShiningQuest);
        Require(player.GetQuestStatus(ShiningQuest) == QUEST_STATUS_INCOMPLETE, "Griftah did not offer the next authentic quest");
        Purchase(player, *vendor, ShiningKit, true);
        if (race == RACE_BLOODELF)
        {
            player.DestroyItemCount(GrimyLamp, 1, true);
            PolishLamp(player);
            Require(!player.GetItemCount(PolishedLamp) && !player.GetQuestObjectiveData(ShiningQuest, ShiningCredit),
                "A shining kit without a real Grimy Lamp awarded progress");
            Purchase(player, *vendor, GrimyLamp, true);
        }
        PolishLamp(player);
        Require(!player.GetItemCount(GrimyLamp) && player.GetItemCount(PolishedLamp) == 1 &&
            player.GetQuestObjectiveData(ShiningQuest, ShiningCredit) == 1, "The original kit did not consume and polish the actual lamp");
        TurnIn(player, *vendor, ShiningQuest);
        Require(player.GetQuestRewardStatus(ShiningQuest) && !player.GetItemCount(ShiningKit) &&
            player.GetItemCount(PolishedLamp) == 1, "The second native turn-in did not preserve the polished lamp");
        Purchase(player, *vendor, GrimyLamp, false);
        Purchase(player, *vendor, ShiningKit, false);
        std::cout << "PASS Griftah quest purchases, polishing and two native rewards for race " << unsigned(race) << '\n';
    }
}
}

#ifndef GRIFTAH_LAMP_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLamps, false); }
#endif
