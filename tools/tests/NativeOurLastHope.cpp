#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Conversation.h"
#include "ConversationData.h"
#include "CreatureTextMgr.h"
#include "ItemPackets.h"

void AddSC_warden_prison();

namespace
{
constexpr uint32 Prison = 1468, Zone = 7814, Cells = 7873;
constexpr uint32 Previous = 38668, QuestId = 38669, Next = 38672;
constexpr uint32 Maiev = 92718, Rack = 241553;
constexpr uint32 MainHand = 128956, OffHand = 132243, MainCredit = 97574, OffCredit = 98369;
constexpr uint32 WarglaivePresentation = 193284;
constexpr uint32 PrisonIntro = 191649, PrisonIntroReceipt = 40422, AwakeningConversation = 492;

void LoadPrisonWeapons(bool baseline, int32 presentation)
{
    LoadBarrensQuests(
#include "NativeOurLastHope.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=366418");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=131121");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=241553");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=241553");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38669,38672)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=38669");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=7814 AND entry IN(20,101)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN(191649,193284,193228,193780)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_data AS SELECT * FROM legion_world.conversation_data WHERE entry=492");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_actor AS SELECT * FROM legion_world.conversation_actor WHERE entry=492");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_creature AS SELECT * FROM legion_world.conversation_creature WHERE entry=492");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=92718");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=7814 AND SourceEntry IN(20,101)) OR "
        "(SourceTypeOrReferenceId=17 AND SourceEntry=191649) OR "
        "(SourceTypeOrReferenceId=4 AND SourceGroup=241553)");
    if (baseline)
        WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=4");
    if (presentation == 0)
    {
        WorldDatabase.DirectExecute("UPDATE spell_area SET quest_start=38669,quest_end=38669,classmask=0,autocast=1,"
            "quest_start_status=1,quest_end_status=64 WHERE spell IN (191649,193284) AND area=7873");
        WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=191649");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::Conversation, 1);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sConversationDataStore->LoadConversationData();
    sObjectMgr->LoadPhaseDefinitions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 2, "The original warglaive loot rows did not load");
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellAreas();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Prison,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Prison,{}}});
    if (presentation >= 0)
    {
        sCreatureTextMgr->LoadCreatureTexts();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_warden_prison();
        sScriptMgr->SwapScriptContext(true);
    }
}

std::vector<uint16> FillBags(LootPlayer& player)
{
    std::vector<uint16> fillers;
    for (unsigned count = 0; count < 200; ++count)
    {
        ItemPosCountVec position;
        auto const result = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, 25, 1);
        if (result == EQUIP_ERR_INV_FULL)
            return fillers;
        Require(result == EQUIP_ERR_OK && !position.empty() && player.StoreNewItem(position, 25, true),
            "The native inventory filler failed");
        fillers.push_back(position.front().pos);
    }
    throw std::runtime_error("The native inventory filler did not exhaust the bags");
}

void Take(LootPlayer& player, Loot& loot, uint32 item)
{
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto drop = std::find_if(response.Items.begin(), response.Items.end(),
        [item](auto const& row) { return row.Loot.ItemID == item; });
    Require(drop != response.Items.end(), "The real warglaive rack did not contain the promised weapon");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot.GetGUID(), drop->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Advance(player, 400);
}

Loot& OpenRack(LootPlayer& player, GameObject& rack)
{
    Advance(player, 500);
    Require(rack.InSamePhase(&player), "The original active-quest phase did not show the rack");
    Require(player.CastSpell(&rack, 6477, false) == SPELL_CAST_OK, "Opening the original warglaive rack failed");
    Advance(player, 7000);
    auto loot = rack.IsPersonal() ? player.GetPersonalLoot(rack.GetGUID()) : &rack.loot;
    Require(loot && player.GetLootGUID() == rack.GetGUID(), "Opening the rack failed to publish native loot");
    return *loot;
}

void CloseRack(LootPlayer& player, GameObject const& rack)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = rack.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void CheckWeapons()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeOurLastHope.Baseline", false);
    int32 const presentation = sConfigMgr->GetIntDefault("NativeOurLastHope.Presentation", -1);
    LoadPrisonWeapons(baseline, presentation);
    for (uint8 race : {RACE_NIGHTELF, RACE_BLOODELF})
    {
        Map map(Prison, 386690 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(4325.95f, -605.75f);
        auto maiev = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Prison, Maiev, 366418));
        auto rack = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Prison, Rack, 131121));
        Require(maiev && rack && rack->GetGOInfo()->GetLockId() == 93, "The original Maiev or locked warglaive rack did not publish");
        auto* const stories = sObjectMgr->GetGenerator<HighGuid::Conversation>();
        auto const firstStory = stories->GetNextAfterMaxUsed();
        LootPlayer player(KeepSession(map, "Illidari prison weapons"), map, 386690 + race, maiev->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
        PrepareVisitor(player, race);
        player.SetLevel(98);
        uint32 const specialization = race == RACE_NIGHTELF ? 577 : 581;
        player.SetPrimarySpecialization(specialization);
        player.SetUInt32Value(PLAYER_FIELD_CURRENT_SPEC_ID, specialization);
        player.SetLootSpecID(specialization);
        player.SetSkill(SKILL_WARGLAIVES, 0, 1, 1);
        player.SetSkill(SKILL_SWORDS, 0, 1, 1);
        player.SetCanDualWield(true);
        player.UpdateZone(Zone, Cells);
        if (presentation >= 0)
        {
            Require(!player.HasAura(PrisonIntro) && !player.GetQuestRewardStatus(PrisonIntroReceipt),
                "A raw area update consumed the awakening before the actor was visible");
            Advance(player, 200);
            Require(player.FindNearestCreature(Maiev, 25.0f) == maiev, "The player could not resolve the original Maiev actor");
            maiev->AI()->MoveInLineOfSight_Safe(&player);
            Advance(player, 100);
            auto* conversation = ObjectAccessor::GetConversation(player, ObjectGuid::Create<HighGuid::Conversation>(Prison, AwakeningConversation, firstStory));
            std::cout << "Awakening on entry: spell=" << player.HasAura(PrisonIntro) << " overlay=" << player.HasAura(WarglaivePresentation)
                      << " tracking=" << player.GetQuestRewardStatus(PrisonIntroReceipt) << " conversation=" << bool(conversation)
                      << " attempts=" << stories->GetNextAfterMaxUsed() - firstStory << '\n';
            Require(player.HasAura(PrisonIntro) == bool(presentation) &&
                player.HasAura(WarglaivePresentation) == bool(presentation) &&
                player.GetQuestRewardStatus(PrisonIntroReceipt) == bool(presentation) && bool(conversation) == bool(presentation),
                "The native awakening and its tracking receipt did not match the loaded area rule");
            if (conversation)
            {
                Require(conversation->GetCasterGUID() == player.GetGUID(), "The Awakening was not published for its actual player");
                auto const afterAwakening = stories->GetNextAfterMaxUsed();
                conversation->Remove();
                map.RemoveAllObjectsInRemoveList();
                player.RemoveAurasDueToSpell(PrisonIntro);
                player.UpdateZone(Zone, Cells);
                maiev->AI()->MoveInLineOfSight_Safe(&player);
                Advance(player, 100);
                Require(!player.HasAura(PrisonIntro) && stories->GetNextAfterMaxUsed() == afterAwakening,
                    "The recorded awakening restarted on repeat area entry");
            }
            player.SetQuestStatus(Previous, QUEST_STATUS_INCOMPLETE);
            Require(!player.HasAura(PrisonIntro), "Accepting the first Maiev quest retained the awakening stun");
            player.RemoveActiveQuest(Previous);
        }
        player.SetRewardedQuest(Previous);
        Advance(player, 500);
        Require(maiev->InSamePhase(&player), "The original starting phase did not show Maiev");
        Accept(player, *maiev, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Maiev did not start Our Last Hope");
        if (presentation >= 0)
            Require(player.HasAura(WarglaivePresentation) == bool(presentation), "Accepting the weapons quest lost the retained awakening overlay");
        Move(player, rack->GetPosition());
        rack->Update(5000);
        auto& loot = OpenRack(player, *rack);

        auto fillers = FillBags(player);
        Require(!fillers.empty(), "The participant did not reach full bags");
        Take(player, loot, MainHand);
        Require(!player.HasItemCount(MainHand), "The failed loot attempt added an item to full bags");
        auto count = [&player](uint32 credit) { return player.GetQuestObjectiveData(QuestId, credit); };
        if (baseline)
        {
            Require(count(MainCredit) == 1, "The old native code did not reproduce credit for an unreceived weapon");
            continue;
        }
        Require(!count(MainCredit) && !count(OffCredit), "Full bags granted progress without an equipped weapon");
        if (presentation >= 0)
            Require(player.HasAura(WarglaivePresentation) == bool(presentation), "A failed loot attempt removed the awakening overlay");
        CloseRack(player, *rack);
        auto const quest = sQuestDataStore->GetQuestTemplate(QuestId);
        for (auto const& objective : quest->GetObjectives())
            player.SetQuestObjectiveData(quest, &objective, 1);
        player.SetQuestStatus(QuestId, QUEST_STATUS_COMPLETE);
        player.AddPlayerLootCooldown(Rack, rack->GetGUIDLow(), TYPE_GO, false);
        Require(!player.CanRewardQuest(quest, false) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            !count(MainCredit) && !count(OffCredit), "The old false completion did not regain the original rack phase");
        for (auto position : fillers)
            player.DestroyItem(uint8(position >> 8), uint8(position), true);

        uint32 const first = race == RACE_NIGHTELF ? MainHand : OffHand;
        uint32 const second = first == MainHand ? OffHand : MainHand;
        auto& firstLoot = OpenRack(player, *rack);
        Take(player, firstLoot, first);
        if (count(first == MainHand ? MainCredit : OffCredit) != 1)
        {
            auto item = player.GetItemByEntry(first);
            uint16 destination = 0;
            std::cout << "weapon diagnostic race=" << unsigned(race) << " first=" << first
                << " count=" << player.GetItemCount(first) << " quest=" << unsigned(player.GetQuestStatus(QuestId))
                << " source=" << firstLoot.objEntry << '/' << firstLoot.objGuid.GetCounter()
                << " inventoryType=" << (item ? unsigned(item->GetTemplate()->GetInventoryType()) : 0)
                << " slot=" << (item ? unsigned(item->GetSlot()) : 0)
                << " canEquip=" << (item ? unsigned(player.CanEquipItem(NULL_SLOT, destination, item, true)) : 0)
                << " destination=" << destination << '\n';
        }
        Require(player.GetItemCount(first) == 1 && count(first == MainHand ? MainCredit : OffCredit) == 1 &&
            player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The first acquired weapon did not equip and credit its own slot");
        if (presentation >= 0)
            Require(player.HasAura(WarglaivePresentation) == (presentation && first == OffHand),
                "Only a native main-hand cast may remove the retained awakening overlay");
        CloseRack(player, *rack);
        auto& reopened = OpenRack(player, *rack);
        WorldPackets::Loot::LootResponse response;
        reopened.BuildLootResponse(response, &player, ALL_PERMISSION);
        Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == second,
            "Reopening duplicated a warglaive that the player already owned");
        Take(player, reopened, second);
        Require(player.GetItemCount(MainHand) == 1 && player.GetItemCount(OffHand) == 1 &&
            count(MainCredit) == 1 && count(OffCredit) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
            "Both real weapons did not equip and complete Our Last Hope");
        if (presentation >= 0)
            Require(!player.HasAura(WarglaivePresentation), "The native main-hand cast did not remove the retained awakening overlay");

        CloseRack(player, *rack);
        auto weapon = player.GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        Require(weapon && weapon->GetEntry() == MainHand, "The accepted main-hand weapon was missing");
        player.SwapItem(weapon->GetPos(), (INVENTORY_SLOT_BAG_0 << 8) | INVENTORY_SLOT_ITEM_START);
        Require(!player.CanRewardQuest(quest, false) && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
            "A carried but unequipped glaive did not defer the turn-in");
        WorldPackets::Item::AutoEquipItem equip{WorldPacket(CMSG_AUTO_EQUIP_ITEM)};
        equip.PackSlot = INVENTORY_SLOT_BAG_0;
        equip.Slot = INVENTORY_SLOT_ITEM_START;
        equip.Inv.Items.resize(1);
        player.GetSession()->HandleAutoEquipItem(equip);
        Move(player, maiev->GetPosition());
        Reward(player, *maiev, QuestId);
        Require(player.GetQuestRewardStatus(QuestId), "Maiev did not reward the fully equipped participant");
        Require(!player.HasAura(WarglaivePresentation), "The weapon presentation remained after the quest turn-in");
        Accept(player, *maiev, Next);
        Require(player.GetQuestStatus(Next) == QUEST_STATUS_INCOMPLETE, "Maiev did not offer Breaking Out after the reward");
    }
    if (presentation >= 0)
        std::cout << (presentation ? "PASS Maiev published one native Awakening and the main hand removed its overlay for both races\n" :
            "EXPECTED COUNTERFACTUAL: the original area masks block the Awakening and its overlay\n");
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: full bags granted a warglaive objective without an item\n" :
        "PASS Our Last Hope: real rack, full-bag retry, both equip orders, reward and next quest for both races\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWeapons, false); }
