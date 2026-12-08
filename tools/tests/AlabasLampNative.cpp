#define GRIFTAH_LAMP_NATIVE_SUPPORT_ONLY
#include "GriftahLampNative.cpp"
#include "AlabasLamp.h"
#include "AlabasCoins.h"
#include "GossipData.h"
#include "NPCPackets.h"

void AddSC_alabas_lamp();

namespace
{
constexpr uint32 Genie = AlabasLamp::Genie, GenieIntroduction = 47603, GeniePartnership = 47604, CoinsOfAir = 47605;
constexpr uint32 LampOfAlabas = 151131;
constexpr uint32 Loyalty = 47606, Finery = 47607, ShiningLamp = 151143, GleamingLamp = 151144;

void LoadGenie(std::string const& intro, std::string const& extension, bool testUpgrades, std::string const& upgrades)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(47591,47592,47603,47604,47605,47606,47607)");
    ShadowWorldTable("quest_template_addon", "ID IN(47591,47592,47603,47604,47605,47606,47607)");
    ShadowWorldTable("quest_objectives", "QuestID IN(47591,47592,47603,47604,47605,47606,47607)");
    char const* relations = testUpgrades ? "quest IN(47591,47592,47603,47604,47605,47606,47607)" : "quest IN(47591,47592,47603,47604,47605)";
    ShadowWorldTable("creature_queststarter", relations);
    ShadowWorldTable("creature_questender", relations);
    ShadowWorldTable("creature", "guid IN(273038,273747,273813,274352,274354,275396,275436) OR id=123087");
    ShadowWorldTable("creature_template", "entry IN(103792,123087,98555,108942,105752,109188,113707,105759)");
    ShadowWorldTable("npc_vendor", "entry=103792");
    ShadowWorldTable("npc_text", "ID=55200");
    ShadowWorldTable("gossip_menu", "MenuID=55200");
    ShadowWorldTable("gossip_menu_option", "MenuID=55200");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=19 AND SourceEntry IN(47591,47592,47603,47604,47605,47606,47607)) OR "
        "(SourceTypeOrReferenceId=25 AND SourceGroup=103792)");
    ApplyMigration(intro);
    if (!extension.empty())
    {
        ApplyMigration(extension);
        ApplyMigration(extension);
    }
    if (testUpgrades)
    {
        ShadowWorldTable("pickpocketing_loot_template", "(Entry=98555 AND Item=151160) OR (Entry=108942 AND Item=151158) OR "
            "(Entry=105752 AND Item=151115) OR (Entry=109188 AND Item=151161) OR (Entry=113707 AND Item=151159) OR "
            "(Entry=105759 AND Item IN(151162,151163))");
        WorldDatabase.DirectExecute("UPDATE pickpocketing_loot_template SET Chance=100");
        if (!upgrades.empty())
        {
            ApplyMigration(upgrades);
            ApplyMigration(upgrades);
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (testUpgrades)
        LoadBarrensQuests(
#include "AlabasUpgrades.inc"
            , 7, Finery);
    else
        LoadBarrensQuests(
#include "AlabasLamp.inc"
            , 5, CoinsOfAir);
    for (auto id : {GenieIntroduction, GeniePartnership})
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_SPEAKTO);
    auto classMasks = WorldDatabase.Query(testUpgrades ?
        "SELECT ID,AllowableClasses FROM quest_template_addon WHERE ID IN(47591,47592,47603,47604,47605,47606,47607)" :
        "SELECT ID,AllowableClasses FROM quest_template_addon WHERE ID IN(47591,47592,47603,47604,47605)");
    Require(bool(classMasks), "Rogue quest class restrictions could not be loaded");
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
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 275029);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadVendors();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadCreatureQuestRelations();
    if (!extension.empty())
    {
        sObjectMgr->LoadNPCText();
        sGossipDataStore->LoadGossipMenu();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_alabas_lamp();
        sScriptMgr->SwapScriptContext(true);
    }
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    if (testUpgrades)
        Require((LootTemplates_Pickpocketing.*Access(LoadLootTableTag{}))() == 7, "The seven original rare pocket rows did not load");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DalaranMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DalaranMap,{}}});
}

Creature* PersonalGenie(LootPlayer& player)
{
    for (auto const& guid : *player.GetSummonList(Genie))
        if (auto* genie = player.GetMap()->GetCreature(guid); genie && !genie->IsDespawn())
            return genie;
    return nullptr;
}

void MoveAt(LootPlayer& player, Position const& location)
{
    player.UpdatePosition(location, true);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void TickGenie(LootPlayer& player, uint32 duration)
{
    for (auto elapsed = 0u; elapsed < duration; elapsed += 100)
    {
        Advance(player, 100);
        if (auto* genie = PersonalGenie(player))
            genie->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void SpeakTo(LootPlayer& player, Creature const& genie)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = genie.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void PickTreasures(LootPlayer& player, uint64 spawn, uint32 entry, std::initializer_list<std::pair<uint32, uint32>> treasures)
{
    auto* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "Original rare pickpocket spawn missing");
    auto& map = *player.GetMap();
    map.LoadGrid(placement->posX, placement->posY);
    auto* victim = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DalaranMap, entry, spawn));
    Require(victim && victim->IsAlive() && !player.IsFriendlyTo(victim), "Original rare pickpocket target missing");
    MoveAt(player, victim->GetPosition());
    player.SetOrientation(player.GetAngle(victim));
    player.CastSpell(&player, 1784, true);
    auto const result = player.CastSpell(victim, 921, false);
    if (result != SPELL_CAST_OK)
        throw std::runtime_error("Native Pick Pocket failed for " + std::to_string(entry) + " with result " + std::to_string(result));
    Advance(player, 1500);
    auto& loot = victim->loot;
    Require(loot.loot_type == LOOT_PICKPOCKETING && loot.items.size() == treasures.size(), "Incorrect count from the actual pickpocket spell");
    for (auto const& [item, credit] : treasures)
    {
        auto const found = std::find_if(loot.items.begin(), loot.items.end(), [item](LootItem const& row) { return row.item.ItemID == item; });
        Require(found != loot.items.end(), "Missing original rare item from the actual pickpocket spell");
        player.StoreLootItem(uint8(found - loot.items.begin()), &loot);
        Require(player.GetQuestObjectiveData(Finery, credit) == 1 && !player.GetItemCount(item), "Original rare item did not award objective credit");
    }
}

void CheckUpgrades(LootPlayer& rogue, Creature& vendor, uint8 race)
{
    TickGenie(rogue, 600);
    auto* genie = PersonalGenie(rogue);
    Require(genie && genie->hasQuest(Loyalty), "The original lamp no longer opens Al'Abas's next offer");
    MoveAt(rogue, vendor.GetPosition());
    Purchase(rogue, vendor, LampOfAlabas, false);
    Purchase(rogue, vendor, ShiningLamp, false);
    rogue.DestroyItemCount(LampOfAlabas, 1, true);
    TickGenie(rogue, 600);
    Require(!PersonalGenie(rogue), "Al'Abas lingered without the actual lamp");
    Purchase(rogue, vendor, LampOfAlabas, true);
    TickGenie(rogue, 600);
    genie = PersonalGenie(rogue);
    Require(genie, "The replacement lamp did not recover its owner dialogue");
    MoveAt(rogue, genie->GetPosition());
    Accept(rogue, *genie, Finery);
    Require(rogue.GetQuestStatus(Finery) == QUEST_STATUS_NONE, "Both upgrades were offered together");
    Accept(rogue, *genie, Loyalty);
    Require(rogue.GetQuestStatus(Loyalty) == QUEST_STATUS_INCOMPLETE, "Loyalty could not be accepted");
    rogue.ModifyCurrency(AlabasCoins::Currency, 999, true);
    TurnIn(rogue, *genie, Loyalty);
    Require(!rogue.GetQuestRewardStatus(Loyalty) && rogue.GetCurrency(AlabasCoins::Currency) == 999,
        "Loyalty exchanged a lamp before reaching one thousand coins");
    rogue.ModifyCurrency(AlabasCoins::Currency, 1, true);
    Require(rogue.GetQuestStatus(Loyalty) == QUEST_STATUS_COMPLETE, "The thousandth coin did not finish Loyalty");
    rogue.ModifyCurrency(AlabasCoins::Currency, -1, true);
    Require(rogue.GetQuestStatus(Loyalty) == QUEST_STATUS_INCOMPLETE, "Spending a coin did not reopen Loyalty");
    rogue.ModifyCurrency(AlabasCoins::Currency, 1, true);
    TurnIn(rogue, *genie, Loyalty);
    Require(rogue.GetQuestRewardStatus(Loyalty) && !rogue.GetItemCount(LampOfAlabas) && rogue.GetItemCount(ShiningLamp) == 1 &&
        !rogue.GetCurrency(AlabasCoins::Currency), "The first native lamp and coin exchange did not settle once");
    Accept(rogue, *genie, Finery);
    Require(rogue.GetQuestStatus(Finery) == QUEST_STATUS_INCOMPLETE, "High Fash-Djinn could not be accepted");
    MoveAt(rogue, vendor.GetPosition());
    rogue.DestroyItemCount(ShiningLamp, 1, true);
    Purchase(rogue, vendor, LampOfAlabas, false);
    Purchase(rogue, vendor, ShiningLamp, true);
    Purchase(rogue, vendor, GleamingLamp, false);
    if (race == RACE_BLOODELF)
        PickTreasures(rogue, 274352, 105752, {{151115, 124864}});
    PickTreasures(rogue, 273813, 108942, {{151158, 124863}});
    PickTreasures(rogue, 275396, 113707, {{151159, 124865}});
    PickTreasures(rogue, 273747, 98555, {{151160, 124866}});
    PickTreasures(rogue, 274354, 109188, {{151161, 124867}});
    Require(rogue.GetQuestStatus(Finery) == QUEST_STATUS_INCOMPLETE, "The optional treasure replaced a required one");
    PickTreasures(rogue, 275436, 105759, {{151162, 124868}, {151163, 124869}});
    Require(rogue.GetQuestStatus(Finery) == QUEST_STATUS_COMPLETE, "Six required actual rare treasures did not finish the quest");
    MoveAt(rogue, vendor.GetPosition());
    TickGenie(rogue, 600);
    genie = PersonalGenie(rogue);
    Require(genie, "Al'Abas did not recover after the excursion into Suramar");
    MoveAt(rogue, genie->GetPosition());
    uint32 const before = rogue.GetCurrency(AlabasCoins::Currency);
    TurnIn(rogue, *genie, Finery);
    TurnIn(rogue, *genie, Finery);
    Require(rogue.GetQuestRewardStatus(Finery) && !rogue.GetItemCount(ShiningLamp) && rogue.GetItemCount(GleamingLamp) == 1 &&
        rogue.GetCurrency(AlabasCoins::Currency) == before, "The final lamp exchange changed the currency or repeated its reward");
    TickGenie(rogue, 600);
    Require(!PersonalGenie(rogue), "The private quest giver remained after the final upgrade");
    MoveAt(rogue, vendor.GetPosition());
    Purchase(rogue, vendor, GleamingLamp, false);
    rogue.DestroyItemCount(GleamingLamp, 1, true);
    Purchase(rogue, vendor, GleamingLamp, true);
    std::cout << "PASS two Al'Abas exchanges, scoped rare treasures and replacement stock for race " << unsigned(race) << '\n';
}

void CheckAlabas()
{
    auto const intro = sConfigMgr->GetStringDefault("AlabasLamp.Griftah", "");
    auto const extension = sConfigMgr->GetStringDefault("AlabasLamp.Migration", "");
    auto const testUpgrades = sConfigMgr->GetBoolDefault("AlabasLamp.TestUpgrades", false);
    auto const upgrades = sConfigMgr->GetStringDefault("AlabasLamp.Upgrades", "");
    LoadGenie(intro, extension, testUpgrades, upgrades);
    auto const* spawn = sObjectMgr->GetCreatureData(VendorSpawn);
    Require(spawn && spawn->id == Vendor, "Original Griftah placement missing");
    if (extension.empty())
    {
        auto offer = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE quest IN(47603,47604,47605)");
        Require(offer && offer->Fetch()[0].GetUInt64() == 0, "Original Al'Abas offer gap was not reproduced");
        std::cout << "BASELINE Griftah introduction works with no Al'Abas quest offers\n";
        return;
    }
    for (uint8 race : {RACE_HUMAN, RACE_BLOODELF})
    {
        Map map(DalaranMap, 47603 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(spawn->posX, spawn->posY);
        auto* vendor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DalaranMap, Vendor, VendorSpawn));
        Require(vendor && vendor->hasQuest(PurchaseQuest) && vendor->hasQuest(ShiningQuest), "Griftah setup is absent");
        LootPlayer rogue(KeepSession(map, "Al'Abas lamp route"), map, (testUpgrades ? 4760700 : 476030) + race, vendor->GetPosition());
        rogue.SetClass(CLASS_ROGUE);
        PrepareVisitor(rogue, race);
        rogue.SetLevel(100);
        rogue.SetMoney(4000 * GOLD);
        TickGenie(rogue, 600);
        Require(!PersonalGenie(rogue), "Al'Abas appeared before the actual polishing");
        Accept(rogue, *vendor, PurchaseQuest);
        Purchase(rogue, *vendor, DubiousLamp, true);
        TurnIn(rogue, *vendor, PurchaseQuest);
        Accept(rogue, *vendor, ShiningQuest);
        Purchase(rogue, *vendor, ShiningKit, true);
        PolishLamp(rogue);
        TickGenie(rogue, 500);
        auto* genie = PersonalGenie(rogue);
        Require(genie && rogue.GetItemCount(PolishedLamp) == 1 && genie->hasQuest(GenieIntroduction) &&
            rogue.GetSummonList(Genie)->size() == 1 && !rogue.CanTakeQuest(sQuestDataStore->GetQuestTemplate(GenieIntroduction), false),
            "The original polishing must publish one private guide and leave Griftah's turn-in pending");
        TurnIn(rogue, *vendor, ShiningQuest);
        if (race == RACE_BLOODELF)
        {
            rogue.DestroyItemCount(PolishedLamp, 1, true);
            TickGenie(rogue, 500);
            Require(!PersonalGenie(rogue), "Losing the original lamp left an active genie");
            Purchase(rogue, *vendor, PolishedLamp, true);
            TickGenie(rogue, 500);
            genie = PersonalGenie(rogue);
            Require(genie, "A genuine replacement lamp failed to restore Al'Abas");
        }
        {
            LootPlayer visitor(KeepSession(map, "Al'Abas foreign observer"), map, 476090 + race, genie->GetPosition());
            visitor.SetClass(CLASS_ROGUE);
            PrepareVisitor(visitor, race);
            visitor.SetLevel(100);
            Require(!visitor.CanInteractWithQuestGiver(genie), "A foreign Rogue could interact with another player's genie");
        }
        sScriptMgr->OnPlayerBeforeLogout(&rogue);
        map.RemoveAllObjectsInRemoveList();
        Require(!PersonalGenie(rogue), "A private genie persisted through logout");
        TickGenie(rogue, 600);
        genie = PersonalGenie(rogue);
        Require(genie, "Re-entry with the genuine lamp did not recover the dialogue");
        MoveAt(rogue, genie->GetPosition());
        Accept(rogue, *genie, GeniePartnership);
        Require(rogue.GetQuestStatus(GeniePartnership) == QUEST_STATUS_NONE, "Two introductory quests were offered together");
        Accept(rogue, *genie, GenieIntroduction);
        Require(rogue.GetQuestStatus(GenieIntroduction) == QUEST_STATUS_INCOMPLETE, "The original introduction was not accepted");
        SpeakTo(rogue, *genie);
        Require(rogue.GetQuestStatus(GenieIntroduction) == QUEST_STATUS_COMPLETE, "The actual Al'Abas dialogue did not award native talk credit");
        TurnIn(rogue, *genie, GenieIntroduction);
        Require(rogue.GetQuestRewardStatus(GenieIntroduction) && !rogue.GetItemCount(PolishedLamp),
            "The original introduction did not exchange the polished lamp");
        TickGenie(rogue, 300);
        genie = PersonalGenie(rogue);
        Require(genie, "The genie was lost during the original item exchange");
        MoveAt(rogue, genie->GetPosition());
        Accept(rogue, *genie, GeniePartnership);
        SpeakTo(rogue, *genie);
        Require(rogue.GetQuestStatus(GeniePartnership) == QUEST_STATUS_COMPLETE, "The second native Al'Abas conversation did not finish");
        TurnIn(rogue, *genie, GeniePartnership);
        Require(rogue.GetQuestRewardStatus(GeniePartnership), "The second quest turn-in failed");
        Accept(rogue, *genie, CoinsOfAir);
        Require(rogue.GetQuestStatus(CoinsOfAir) == QUEST_STATUS_COMPLETE, "The real Coins of Air offer did not become available");
        TurnIn(rogue, *genie, CoinsOfAir);
        Require(rogue.GetQuestRewardStatus(CoinsOfAir) && rogue.GetItemCount(LampOfAlabas) == 1 &&
            !rogue.GetItemCount(PolishedLamp), "The native reward did not grant one original Lamp of Al'Abas");
        TickGenie(rogue, 600);
        if (upgrades.empty())
        {
            Require(!PersonalGenie(rogue), "The introduction's genie remained without further offers");
            if (testUpgrades)
                std::cout << "BASELINE earned the original lamp but could not start either upgrade\n";
        }
        else
            CheckUpgrades(rogue, *vendor, race);
        std::cout << "PASS private Al'Abas visit, staged talk and original lamp reward for race " << unsigned(race) << '\n';
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAlabas, false); }
