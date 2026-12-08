#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "GossipData.h"
#include "GossipDef.h"
#include "ItemPackets.h"
#include "NPCPackets.h"
#include "QuestPackets.h"

void AddSC_dark_memento();

namespace
{
constexpr uint32 BrokenIsles = 1220, DarkMementoQuest = 45392, Moorgoth = 100633, Velonara = 100452;
constexpr uint32 FirstMeeting = 60093, RosesDelivered = 60094, ReplyDelivered = 60095;
constexpr uint32 Rose = 3420, Hood = 143663;

void LoadMemento(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(45392,60093,60094,60095)");
    ShadowWorldTable("quest_template_addon", "ID=45392");
    ShadowWorldTable("quest_objectives", "QuestID IN(45392,60093,60094,60095)");
    ShadowWorldTable("creature_queststarter", "quest=45392");
    ShadowWorldTable("creature_questender", "quest=45392");
    ShadowWorldTable("creature_template", "entry IN(100633,100452)");
    ShadowWorldTable("creature", "guid IN(339138,339182)");
    ShadowWorldTable("npc_vendor", "entry=100633");
    ShadowWorldTable("npc_text", "ID BETWEEN 55120 AND 55133");
    ShadowWorldTable("gossip_menu", "MenuID BETWEEN 55120 AND 55133");
    ShadowWorldTable("gossip_menu_option", "MenuID BETWEEN 55120 AND 55133");
    ShadowWorldTable("phase_definitions", "ZoneId=7503 AND FIND_IN_SET('7877',REPLACE(PhaseId,' ',''))");
    ShadowWorldTable("conditions", "((SourceTypeOrReferenceId=14 OR SourceTypeOrReferenceId=15) AND SourceGroup BETWEEN 55120 AND 55133) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=45392) OR (SourceTypeOrReferenceId=25 AND SourceGroup=100633)");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "DarkMemento.inc"
        , migration.empty() ? 1 : 4, ReplyDelivered);
    auto classMask = WorldDatabase.Query("SELECT AllowableClasses FROM quest_template_addon WHERE ID=45392");
    Require(bool(classMask), "Dark Memento quest addon missing");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(DarkMementoQuest))->AllowableClasses = classMask->Fetch()[0].GetInt32();
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 339183);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadVendors();
    sObjectMgr->LoadPhaseDefinitions();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!migration.empty())
    {
        sQuestDataStore->LoadCreatureQuestRelations();
        sObjectMgr->LoadNPCText();
        sGossipDataStore->LoadGossipMenuItems();
        sGossipDataStore->LoadGossipMenu();
        sConditionMgr->LoadConditions();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_dark_memento();
        sScriptMgr->SwapScriptContext(true);
    }
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{BrokenIsles,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{BrokenIsles,{}}});
}

Creature* Placed(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "Original Trueshot Lodge placement missing");
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
}

void MoveTo(LootPlayer& player, Creature const& npc)
{
    player.UpdatePosition(npc.GetPosition(), true);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    std::cout << "DATA Trueshot Lodge area " << area << " zone " << zone
        << " NPC " << npc.GetEntry() << " phase " << player.HasPhaseId(7877)
        << " visible " << player.InSamePhase(&npc) << std::endl;
}

GossipMenu& Current(LootPlayer& player) { return player.PlayerTalkClass->GetGossipMenu(); }

void Open(LootPlayer& player, Creature const& npc)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = npc.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Choose(LootPlayer& player, Creature const& npc, uint32 menu, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = npc.GetGUID();
    select.GossipID = menu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Progress(LootPlayer& player, Creature const& npc, uint32 menu, uint32 option = 0)
{
    Require(Current(player).GetMenuId() == menu && Current(player).GetItem(option), "Expected authentic dialogue choice missing");
    Choose(player, npc, menu, option);
}

void Buy(LootPlayer& player, Creature const& vendor, uint32 item, uint64 price)
{
    auto const beforeMoney = player.GetMoney();
    auto const beforeCount = player.GetItemCount(item);
    auto const goods = vendor.GetVendorItems();
    Require(goods, "Moorgoth's original merchandise list did not load");
    for (uint32 slot = 0; slot < goods->GetItemCount(); ++slot)
    {
        if (goods->GetItem(slot)->item != int32(item))
            continue;
        WorldPackets::Item::BuyItem packet{WorldPacket(CMSG_BUY_ITEM)};
        packet.Item.ItemID = item;
        packet.VendorGUID = vendor.GetGUID();
        packet.ItemType = ITEM_VENDOR_TYPE_ITEM;
        packet.Muid = slot + 1;
        packet.Slot = NULL_SLOT;
        packet.Quantity = 1;
        player.GetSession()->HandleBuyItemOpcode(packet);
        Require(player.GetMoney() == beforeMoney - price && player.GetItemCount(item) == beforeCount + unsigned(price != 0),
            "Moorgoth sold at the wrong stage or price");
        return;
    }
    throw std::runtime_error("Expected stock item missing");
}

void CheckMemento()
{
    auto const migration = sConfigMgr->GetStringDefault("DarkMemento.Migration", "");
    LoadMemento(migration);
    Map map(BrokenIsles, 45392, 0, DIFFICULTY_NONE);
    auto* moorgoth = Placed(map, Moorgoth, 339138);
    auto* velonara = Placed(map, Velonara, 339182);
    Require(moorgoth && velonara && moorgoth->hasInvolvedQuest(DarkMementoQuest), "Original Lodge actors or turn-in missing");
    if (migration.empty())
    {
        LootPlayer baseline(KeepSession(map, "Dark Memento original"), map, 453990, moorgoth->GetPosition());
        baseline.SetClass(CLASS_HUNTER);
        PrepareVisitor(baseline, RACE_DWARF);
        baseline.SetLevel(100);
        MoveTo(baseline, *moorgoth);
        Require(!velonara->hasQuest(DarkMementoQuest) && !moorgoth->GetCreatureTemplate()->GossipMenuId, "Original missing route was not reproduced");
        std::cout << "BASELINE original Lodge data lack the two opening conversations and offer\n";
        return;
    }
    Require(velonara->hasQuest(DarkMementoQuest), "Dark Memento is not offered by its original Velonara");
    for (uint8 race : {RACE_DWARF, RACE_BLOODELF})
    {
        LootPlayer player(KeepSession(map, "Dark Memento"), map, 453920 + race, moorgoth->GetPosition());
        player.SetClass(CLASS_HUNTER);
        PrepareVisitor(player, race);
        player.SetLevel(100);
        player.SetMoney(100 * GOLD);
        MoveTo(player, *moorgoth);
        auto* quest = sQuestDataStore->GetQuestTemplate(DarkMementoQuest);
        Require(!player.CanTakeQuest(quest, false), "The quest is offered before the three genuine conversations");
        Buy(player, *moorgoth, Rose, 0);
        Buy(player, *moorgoth, Hood, 0);
        Open(player, *moorgoth);
        Require(player.InSamePhase(moorgoth), "Moorgoth is hidden to an eligible Hunter");
        Choose(player, *moorgoth, 55124, 0);
        Require(!player.GetQuestRewardStatus(FirstMeeting), "A fabricated menu skipped the conversation");
        for (auto menu : {55120,55121,55122,55123,55124})
            Progress(player, *moorgoth, menu);
        Require(player.GetQuestRewardStatus(FirstMeeting), "Completing Moorgoth's original dialogue did not open his shop");
        for (auto i = 0u; i < 12; ++i)
            Buy(player, *moorgoth, Rose, 20184);
        MoveTo(player, *velonara);
        Open(player, *velonara);
        Require(!Current(player).GetItem(0), "Twelve roses are enough to offer the gift");
        MoveTo(player, *moorgoth);
        Buy(player, *moorgoth, Rose, 20184);
        Buy(player, *moorgoth, Rose, 20184);
        MoveTo(player, *velonara);
        Open(player, *velonara);
        for (auto menu : {55130,55131,55132})
            Progress(player, *velonara, menu);
        if (race == RACE_DWARF)
        {
            player.DestroyItemCount(Rose, 2, true);
            Progress(player, *velonara, 55133);
            Require(player.GetItemCount(Rose) == 12 && !player.GetQuestRewardStatus(RosesDelivered),
                "Losing roses after opening the final menu consumed the remainder or granted progress");
            MoveTo(player, *moorgoth);
            Buy(player, *moorgoth, Rose, 20184);
            Buy(player, *moorgoth, Rose, 20184);
            MoveTo(player, *velonara);
            Open(player, *velonara);
            for (auto menu : {55130,55131,55132})
                Progress(player, *velonara, menu);
        }
        Progress(player, *velonara, 55133);
        Require(player.GetQuestRewardStatus(RosesDelivered) && player.GetItemCount(Rose) == 1,
            "Velonara did not consume exactly thirteen carried roses");
        Choose(player, *velonara, 55133, 0);
        Require(player.GetItemCount(Rose) == 1 && !player.CanTakeQuest(quest, false), "Repeated gift or early quest admission");
        MoveTo(player, *moorgoth);
        Open(player, *moorgoth);
        Progress(player, *moorgoth, 55120, 2);
        Progress(player, *moorgoth, 55126);
        Require(player.GetQuestRewardStatus(ReplyDelivered), "The real reply did not unlock the original quest");
        Buy(player, *moorgoth, Hood, 0);
        MoveTo(player, *velonara);
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = velonara->GetGUID();
        accept.QuestID = DarkMementoQuest;
        player.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(player.GetQuestStatus(DarkMementoQuest) == QUEST_STATUS_COMPLETE, "Velonara did not offer the original delivery");
        MoveTo(player, *moorgoth);
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = moorgoth->GetGUID();
        reward.QuestID = DarkMementoQuest;
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestRewardStatus(DarkMementoQuest), "The original Dark Memento turn-in failed");
        Buy(player, *moorgoth, Hood, 191216);
        std::cout << "PASS Dark Memento purchase, gift, report, quest and hood for race " << unsigned(race) << '\n';
    }

    LootPlayer legacy(KeepSession(map, "Previously rewarded Dark Memento"), map, 4539291, moorgoth->GetPosition());
    legacy.SetClass(CLASS_HUNTER);
    PrepareVisitor(legacy, RACE_DWARF);
    legacy.SetLevel(100);
    legacy.SetMoney(100 * GOLD);
    legacy.RewardQuest(sQuestDataStore->GetQuestTemplate(DarkMementoQuest), 0, moorgoth, false);
    Open(legacy, *moorgoth);
    Require(!legacy.GetQuestRewardStatus(FirstMeeting) && !Current(legacy).GetItem(0) && Current(legacy).GetItem(1),
        "A previously rewarded Hunter lost vendor access or was asked to repeat the introduction");
    Buy(legacy, *moorgoth, Rose, 20184);
    Buy(legacy, *moorgoth, Hood, 191216);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMemento, false); }
