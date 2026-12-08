#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "DB2Stores.h"
#include "GameObject.h"
#include "QuestPackets.h"
#include "ObjectAccessor.h"

namespace
{
struct Recipe
{
    uint32 Quest;
    uint32 Spell;
    uint32 Item;
    uint32 Credit;
    uint32 Prerequisite;
    uint32 TeachingSpell;
};

constexpr Recipe Recipes[] =
{
    {33024, 145038, 101630, 73389, 33022, 149108},
    {33026, 145061, 101661, 73390, 33024, 149110}
};
constexpr uint32 Steak = 101776;

void LoadSteakItem(std::string const& migration)
{
    Require(sItemStore.LookupEntry(Steak) && !sItemSparseStore.LookupEntry(Steak), "Original sparse item failure did not reproduce");
    HotfixDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    HotfixDatabase.DirectExecute("CREATE TEMPORARY TABLE native_halfhill_item LIKE legion_hotfixes.item_sparse");
    HotfixDatabase.DirectExecute("CREATE TEMPORARY TABLE native_halfhill_notice LIKE legion_hotfixes.hotfix_data");
    HotfixDatabase.DirectExecute("CREATE TEMPORARY TABLE item_sparse LIKE native_halfhill_item");
    HotfixDatabase.DirectExecute("CREATE TEMPORARY TABLE hotfix_data LIKE native_halfhill_notice");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        std::ifstream input(migration);
        Require(input.is_open(), "Cannot open the supplemental item migration");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                HotfixDatabase.DirectExecute(statement.c_str());
        Require(input.eof(), "Cannot read the supplemental item migration");
    }
    HotfixDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto notice = HotfixDatabase.Query("SELECT COUNT(*) FROM hotfix_data WHERE TableHash=2442913102 AND RecordID=101776 AND Deleted=0");
    Require(notice && notice->Fetch()[0].GetUInt32() == 1, "The supplemental ItemSparse record has no unique client notification");
    sItemSparseStore.LoadFromDB();
    sDB2Manager.LoadHotfixData();
    auto const* item = sItemSparseStore.LookupEntry(Steak);
    Require(item && item->MaxCount == 60 && item->Stackable == 50 && item->Bonding == BIND_QUEST_ITEM &&
        (item->Flags[0] & ITEM_FLAG_MULTI_DROP), "The native loader did not publish the supplemental quest item");
    auto const& notifications = sDB2Manager.GetHotfixData();
    Require(std::count_if(notifications.begin(), notifications.end(), [](auto const& notification)
    {
        return PAIR64_HIPART(notification.first) == 2442913102 && notification.second == Steak;
    }) == 1, "The native hotfix manager did not admit the ItemSparse notification");
    ByteBuffer encoded;
    sItemSparseStore.WriteRecord(Steak, LOCALE_enUS, encoded);
    Require(encoded.size() > 0, "The server could not serialize the supplemental item for the client");
}

void LoadRecipes(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33022,33024,33026)");
    ShadowWorldTable("quest_template_addon", "ID IN(33022,33024,33026)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33022,33024,33026)");
    ShadowWorldTable("gameobject", "guid=76023 AND id=214058 AND map=870");
    ShadowWorldTable("creature_loot_template", "Entry IN(72763,72764,72765) AND Item=101776");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "NativeHalfhillCartQuests.inc"
        " WHERE ID IN(33022,33024,33026) ORDER BY ID"
        , 3);
    sObjectMgr->LoadScriptNames();
    if (!migration.empty())
        LoadSteakItem(sConfigMgr->GetStringDefault("HalfhillCarts.Hotfix", ""));
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 76030);
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    if (!migration.empty())
        Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 3, "The three original turtle sources did not load");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{870,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{870,{}}});
}

void Supply(LootPlayer& player, uint32 item, uint32 count)
{
    ItemPosCountVec destination;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, item, count) == EQUIP_ERR_OK, "Could not place native ingredients");
    Require(player.StoreNewItem(destination, item, true), "Could not store native ingredients");
}

void Stock(LootPlayer& player, SpellInfo const& recipe, uint32 portions)
{
    for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        if (recipe.Reagents.Reagent[i] > 0)
            Supply(player, recipe.Reagents.Reagent[i], recipe.Reagents.ReagentCount[i] * portions);
}

void Begin(LootPlayer& cook, Recipe const& route)
{
    cook.SetRewardedQuest(route.Prerequisite);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest && cook.CanTakeQuest(quest, false), "The matching cart quest is not admissible");
    cook.AddQuestAndCheckCompletion(quest, nullptr);
    Require(cook.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The cart quest completed before any creation");
    if (route.Quest == 33024)
        Supply(cook, 103651, 20);
}

uint32 TakeSteaks(LootPlayer& cook, uint32 turtle, uint32 attempts, bool expected)
{
    for (uint32 attempt = 0; attempt < attempts; ++attempt)
    {
        Loot loot;
        if (!loot.FillLoot(turtle, LootTemplates_Creature, &cook, true))
            continue;
        for (uint32 slot = 0; slot < loot.GetMaxSlotInLootFor(&cook); ++slot)
            if (auto* item = loot.LootItemInSlot(slot, &cook); item && item->item.ItemID == Steak)
            {
                Require(expected, "An inactive player could loot quest steaks");
                auto const count = item->count;
                auto const before = cook.GetItemCount(Steak);
                cook.StoreLootItem(slot, &loot);
                Require(cook.GetItemCount(Steak) == before + count, "Native turtle loot did not enter carried inventory");
                cook.StoreLootItem(slot, &loot);
                Require(cook.GetItemCount(Steak) == before + count, "A reopened turtle loot slot duplicated items");
                return count;
            }
    }
    Require(!expected, "The native turtle source gave no steak in its bounded sampling");
    return 0;
}

void CheckCart(Recipe const& route, bool restored)
{
    Map map(870, 300, 0, DIFFICULTY_NONE);
    LootPlayer cook(KeepSession(map, "Halfhill cart cook"), map, route.Quest, {-244.863f,575.955f,167.548f,2.0f});
    PrepareVisitor(cook, route.Quest == 33024 ? RACE_HUMAN : RACE_ORC);
    cook.SetLevel(90);
    cook.SetSkill(SKILL_COOKING, 1, 600, 600);
    auto const* recipe = sSpellMgr->GetSpellInfo(route.Spell);
    Require(recipe && recipe->GetEffect(EFFECT_0)->ItemType == route.Item, "The original recipe does not create its expected cart");
    auto const* nativeCredit = recipe->GetEffect(EFFECT_1);
    Require(nativeCredit && nativeCredit->IsEffect(SPELL_EFFECT_KILL_CREDIT) &&
        uint32(nativeCredit->MiscValue) == route.Credit, "The native recipe no longer carries its personal quest credit");
    map.LoadGrid(cook.GetPositionX(), cook.GetPositionY());
    auto* stove = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(870, 214058, 76023));
    Require(stove && stove->GetGOInfo()->spellFocus.spellFocusType == recipe->CastingReq.RequiresSpellFocus,
        "The original Halfhill stove was not loaded as the native recipe focus");
    auto const* prior = sQuestDataStore->GetQuestTemplate(route.Prerequisite);
    Require(prior && uint32(prior->RewardSpell) == route.TeachingSpell &&
        sSpellMgr->GetSpellInfo(route.TeachingSpell)->GetEffect(EFFECT_0)->TriggerSpell == route.Spell,
        "The original prerequisite reward no longer teaches the matching recipe");
    cook.CastSpell(&cook, route.TeachingSpell, true);
    Advance(cook, 500);
    Require(cook.HasSpell(route.Spell), "The actual teaching spell did not teach the recipe");

    // A genuine craft completed before acceptance is not a quest receipt.
    Stock(cook, *recipe, 1);
    auto const first = cook.CastSpell(&cook, route.Spell, false);
    std::cout << "DATA first recipe " << route.Spell << " cast result " << unsigned(first) << '\n';
    Require(first == SPELL_CAST_OK, "Unlocked cart recipe failed before acceptance");
    Advance(cook, 8000);
    auto const yield = cook.GetItemCount(route.Item);
    std::cout << "DATA cart output " << route.Item << " quantity " << yield << '\n';
    Require(yield == 5, "The native recipe did not produce its normal five carts");
    bool const deluxe = route.Quest == 33026;
    if (deluxe && restored)
        TakeSteaks(cook, 72763, 1, false);
    Begin(cook, route);
    Require(!cook.GetQuestObjectiveData(route.Quest, route.Credit), "The previously stored cart counted for a new quest");
    cook.DestroyItemCount(route.Item, yield, true);

    Require(cook.CastSpell(&cook, route.Spell, false) != SPELL_CAST_OK &&
        !cook.GetQuestObjectiveData(route.Quest, route.Credit), "Crafting without ordinary materials gave credit");
    Stock(cook, *recipe, 3);
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < cook.GetInventoryEndSlot(); ++slot)
        if (!cook.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec destination;
            destination.emplace_back(uint16(INVENTORY_SLOT_BAG_0 << 8) | slot, 1);
            Require(cook.StoreNewItem(destination, 2589, true), "Could not fill the native backpack");
        }
    cook.CastSpell(&cook, route.Spell, false);
    Advance(cook, 8000);
    Require(!cook.GetItemCount(route.Item) && !cook.GetQuestObjectiveData(route.Quest, route.Credit),
        "A full backpack granted a cart or quest credit");
    cook.DestroyItemCount(2589, cook.GetItemCount(2589), true);

    Require(cook.CastSpell(&cook, route.Spell, false) == SPELL_CAST_OK, "The normal craft cast was not accepted");
    Advance(cook, 8000);
    std::cout << "DATA quest " << route.Quest << " inventory " << cook.GetItemCount(route.Item) << " credit "
        << cook.GetQuestObjectiveData(route.Quest, route.Credit) << " status " << unsigned(cook.GetQuestStatus(route.Quest)) << '\n';
    Require(cook.GetItemCount(route.Item) == yield && cook.GetQuestObjectiveData(route.Quest, route.Credit) == 1,
        "Creation and its matching objective receipt diverged");
    if (deluxe && restored)
    {
        Require(cook.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE &&
            !cook.CanRewardQuest(sQuestDataStore->GetQuestTemplate(route.Quest), false), "The deluxe cart alone skipped the missing steaks");
        Require(TakeSteaks(cook, 72763, 1, true) == 1 && TakeSteaks(cook, 72764, 120, true) == 2 &&
            TakeSteaks(cook, 72765, 2000, true) == 5, "Turtle loot quantities diverge from the archived sources");
        while (cook.GetItemCount(Steak) < 49)
            TakeSteaks(cook, 72763, 1, true);
        Require(cook.GetQuestObjectiveData(route.Quest, Steak) == 49 && cook.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
            "The restored material objective finished before the fiftieth real steak");
        TakeSteaks(cook, 72763, 1, true);
        Require(cook.GetQuestObjectiveData(route.Quest, Steak) == 50, "The fiftieth steak was not recorded");
    }
    else if (deluxe)
        std::cout << "BASELINE the existing recipe completed 33026 without any Fatty Turtle Steaks\n";

    Require(cook.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The original quest did not complete");
    Require(cook.CanRewardQuest(sQuestDataStore->GetQuestTemplate(route.Quest), false), "The completed craft was not eligible for native turn-in");
    Require(cook.CastSpell(&cook, route.Spell, false) == SPELL_CAST_OK, "The regular recipe stopped working after credit");
    Advance(cook, 8000);
    Require(cook.GetItemCount(route.Item) == 2 * yield && cook.GetQuestObjectiveData(route.Quest, route.Credit) == 1,
        "A second successful craft duplicated progress");
    if (deluxe && restored)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = cook.FindQuestSlot(route.Quest);
        cook.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(cook.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && !cook.GetItemCount(Steak) &&
            cook.GetItemCount(route.Item) == 2 * yield, "Abandonment retained quest steaks or removed independently crafted carts");
        TakeSteaks(cook, 72763, 1, false);
        Begin(cook, route);
        Require(cook.GetQuestObjectiveData(route.Quest, Steak) == 0 && !cook.GetQuestObjectiveData(route.Quest, route.Credit),
            "Re-accepting the quest retained cancelled objectives");
    }
    if (!deluxe || restored)
        std::cout << "PASS Halfhill quest " << route.Quest << " native cart creation, prior ownership and matching objectives\n";
}

void CheckCarts()
{
    auto const migration = sConfigMgr->GetStringDefault("HalfhillCarts.Migration", "");
    LoadRecipes(migration);
    for (auto const& recipe : Recipes)
        CheckCart(recipe, !migration.empty());
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCarts, false); }
