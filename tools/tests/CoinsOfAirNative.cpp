#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AlabasCoins.h"

namespace
{
constexpr uint32 SuramarMap = 1220, BasicVictim = 98555, RareVictim = 100237;
constexpr uint64 BasicSpawn = 273747, RareSpawn = 279601;
constexpr uint32 LearnCoins = 47605, Loyalty = 47606, Finery = 47607;
constexpr uint32 Lamp = 151131, ShiningLamp = 151143, GleamingLamp = 151144;
constexpr uint32 Band = 151146, Charm = 151147, Locket = 151163, Ordinary = 136567;
constexpr uint32 PickPocket = 921;

void LoadPockets()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("creature", "guid IN(273747,279601)");
    ShadowWorldTable("creature_template", "entry IN(98555,100237)");
    ShadowWorldTable("quest_template", "ID IN(47605,47606,47607)");
    ShadowWorldTable("quest_template_addon", "ID IN(47605,47606,47607)");
    ShadowWorldTable("quest_objectives", "QuestID IN(47605,47606,47607)");
    ShadowWorldTable("pickpocketing_loot_template", "(Entry=98555 AND Item IN(151146,151147,136567)) OR (Entry=100237 AND Item IN(151163,136567))");
    WorldDatabase.DirectExecute("UPDATE pickpocketing_loot_template SET Chance=100");
    WorldDatabase.DirectExecute("UPDATE pickpocketing_loot_template SET MinCount=2,MaxCount=2 WHERE Entry=98555 AND Item=151146");
    WorldDatabase.DirectExecute("UPDATE pickpocketing_loot_template SET MinCount=4,MaxCount=4 WHERE Entry=98555 AND Item=151147");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "CoinsOfAir.inc"
        , 3, Finery);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 279602);
    sObjectMgr->LoadCreatures();
    Require((LootTemplates_Pickpocketing.*Access(LoadLootTableTag{}))() == 5, "Expected five real Suramar pickpocket rows");
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{SuramarMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{SuramarMap,{}}});
}

Creature& FindVictim(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "Real Suramar pickpocket spawn missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* victim = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(SuramarMap, entry, spawn));
    Require(victim && victim->IsAlive(), "The real pickpocket victim did not load");
    return *victim;
}

void PlaceRogue(LootPlayer& player, Creature const& victim, uint8 race)
{
    player.SetClass(CLASS_ROGUE);
    PrepareVisitor(player, race);
    player.SetLevel(110);
    player.SetOrientation(player.GetAngle(&victim));
}

Loot& OpenPocket(LootPlayer& player, Creature& victim)
{
    Require(!player.IsFriendlyTo(&victim), "Expected a normal hostile pickpocket victim");
    player.CastSpell(&player, 1784, true);
    auto const result = player.CastSpell(&victim, PickPocket, false);
    if (result != SPELL_CAST_OK)
        throw std::runtime_error("Native Pick Pocket returned " + std::to_string(result));
    Advance(player, 1500);
    Require(victim.lootForPickPocketed && victim.loot.loot_type == LOOT_PICKPOCKETING, "Native pickpocket loot did not open");
    return victim.loot;
}

uint32 FindSlot(Loot const& loot, uint32 item)
{
    auto const slot = std::find_if(loot.items.begin(), loot.items.end(), [item](LootItem const& row) { return row.item.ItemID == item; });
    return uint32(slot - loot.items.begin());
}

void RewardLamp(LootPlayer& player, uint32 quest)
{
    // Load the historical quest reward boundary already covered by the lamp-route probe.
    player.RewardQuest(sQuestDataStore->GetQuestTemplate(quest), 0, &player, false);
    Require(player.GetQuestRewardStatus(quest), "Test Rogue could not load a historical lamp reward");
}

void CheckNoLamp(bool baseline)
{
    Map map(SuramarMap, 14160, 0, DIFFICULTY_NONE);
    auto& victim = FindVictim(map, BasicVictim, BasicSpawn);
    LootPlayer player(KeepSession(map, "Suramar pockets without a lamp"), map, 4760601, victim.GetPosition());
    PlaceRogue(player, victim, RACE_HUMAN);
    Require(player.AddItem(Lamp, 1), "Could not load a pre-existing lamp without progression");
    Loot& loot = OpenPocket(player, victim);
    auto const ordinary = FindSlot(loot, Ordinary);
    auto const charm = FindSlot(loot, Band);
    Require(ordinary < loot.items.size() && (charm < loot.items.size()) == baseline &&
        (FindSlot(loot, Charm) < loot.items.size()) == baseline, "Missing lamp admission or ordinary loot");
    player.StoreLootItem(uint8(ordinary), &loot);
    Require(player.GetItemCount(Ordinary) == 1, "The ordinary pocket item was changed");
    if (baseline)
    {
        player.StoreLootItem(uint8(charm), &loot);
        Require(player.GetItemCount(Band) == 2 && !player.GetCurrency(AlabasCoins::Currency), "Original ordinary inventory bug did not reproduce");
        std::cout << "BASELINE original Pick Pocket stored the raw trinket and gave no Coins of Air\n";
    }
}

void CheckBasic()
{
    Map map(SuramarMap, 14161, 0, DIFFICULTY_NONE);
    auto& victim = FindVictim(map, BasicVictim, BasicSpawn);
    LootPlayer player(KeepSession(map, "Suramar pockets with the original lamp"), map, 4760602, victim.GetPosition());
    PlaceRogue(player, victim, RACE_HUMAN);
    RewardLamp(player, LearnCoins);
    Loot& loot = OpenPocket(player, victim);
    auto const bandSlot = FindSlot(loot, Band);
    auto const charmSlot = FindSlot(loot, Charm);
    Require((bandSlot < loot.items.size()) != (charmSlot < loot.items.size()), "The cap did not apply across trinket types");
    auto const slot = std::min(bandSlot, charmSlot);
    auto const expected = slot == bandSlot ? 5 : 10;
    Require(loot.items[slot].count == 1, "The original lamp must loot at most one trinket");
    LootPlayer visitor(KeepSession(map, "Another Rogue near the same pocket"), map, 4760605, victim.GetPosition());
    PlaceRogue(visitor, victim, RACE_HUMAN);
    RewardLamp(visitor, LearnCoins);
    visitor.StoreLootItem(uint8(slot), &loot);
    Require(!visitor.GetCurrency(AlabasCoins::Currency) && !loot.items[slot].is_looted, "A second Rogue claimed the pickpocket owner's trinket");
    Require(player.AddItem(ShiningLamp, 1), "Could not test carrying more than one lamp");
    player.StoreLootItem(uint8(slot), &loot);
    Require(!loot.items[slot].is_looted && !player.GetCurrency(AlabasCoins::Currency), "Multiple lamps granted Coins of Air");
    player.DestroyItemCount(ShiningLamp, 1, true);
    while (player.AddItem(25, 1)) { }
    ItemPosCountVec destinations;
    Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, Band, 1) == EQUIP_ERR_INV_FULL,
        "The inventory must be full before crediting Coins of Air");
    player.StoreLootItem(uint8(slot), &loot);
    Require(loot.items[slot].is_looted && player.GetCurrency(AlabasCoins::Currency) == expected &&
        !player.GetItemCount(Band) && !player.GetItemCount(Charm), "The picked item did not convert directly into coins with full bags");
    player.StoreLootItem(uint8(slot), &loot);
    Require(player.GetCurrency(AlabasCoins::Currency) == expected, "A repeated loot selection minted coins twice");
    std::cout << "PASS original lamp, multiple-lamp rejection, full bags and exactly-once currency\n";
}

void CheckShining()
{
    Map map(SuramarMap, 14162, 0, DIFFICULTY_NONE);
    auto& victim = FindVictim(map, RareVictim, RareSpawn);
    LootPlayer player(KeepSession(map, "Suramar rare trinket"), map, 4760603, victim.GetPosition());
    PlaceRogue(player, victim, RACE_BLOODELF);
    RewardLamp(player, LearnCoins);
    player.ModifyCurrency(AlabasCoins::Currency, 1000, true);
    RewardLamp(player, Loyalty);
    Require(!player.GetItemCount(Lamp) && player.GetItemCount(ShiningLamp) == 1, "The original lamp exchange did not load");
    auto* quest = sQuestDataStore->GetQuestTemplate(Finery);
    player.AddQuestAndCheckCompletion(quest, nullptr);
    auto const before = player.GetCurrency(AlabasCoins::Currency);
    Loot& loot = OpenPocket(player, victim);
    auto const slot = FindSlot(loot, Locket);
    Require(slot < loot.items.size(), "The appropriate upgraded lamp did not reveal the original rare trinket");
    player.StoreLootItem(uint8(slot), &loot);
    Require(player.GetCurrency(AlabasCoins::Currency) == before + 5000 && player.GetQuestObjectiveData(Finery, 124869) == 1 &&
        !player.GetItemCount(Locket), "The genuinely looted locket did not award native rare credit and coins");
    std::cout << "PASS upgraded lamp and original High Fash-Djinn locket spell\n";
}

void CheckGleaming()
{
    Map map(SuramarMap, 14163, 0, DIFFICULTY_NONE);
    auto& victim = FindVictim(map, BasicVictim, BasicSpawn);
    LootPlayer player(KeepSession(map, "Suramar pockets with the Gleaming Lamp"), map, 4760604, victim.GetPosition());
    PlaceRogue(player, victim, RACE_BLOODELF);
    RewardLamp(player, LearnCoins);
    player.ModifyCurrency(AlabasCoins::Currency, 1000, true);
    RewardLamp(player, Loyalty);
    RewardLamp(player, Finery);
    Require(!player.GetItemCount(ShiningLamp) && player.GetItemCount(GleamingLamp) == 1, "The highest lamp exchange did not load");
    Loot& loot = OpenPocket(player, victim);
    uint32 count = 0;
    uint32 expected = 0;
    for (uint32 id : {Band, Charm})
    {
        auto const slot = FindSlot(loot, id);
        if (slot == loot.items.size())
            continue;
        count += loot.items[slot].count;
        expected += (id == Band ? 5 : 10) * loot.items[slot].count;
        player.StoreLootItem(uint8(slot), &loot);
    }
    Require(count == 4 && player.GetCurrency(AlabasCoins::Currency) == expected && !player.GetItemCount(Band) && !player.GetItemCount(Charm),
        "The highest lamp did not convert up to four trinkets");
    std::cout << "PASS Gleaming Lamp cap across original trinkets\n";
}

void CheckCoins()
{
    LoadPockets();
    bool const baseline = sConfigMgr->GetBoolDefault("CoinsOfAir.OldLink", false);
    CheckNoLamp(baseline);
    if (!baseline)
    {
        CheckBasic();
        CheckShining();
        CheckGleaming();
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCoins, false); }
