#define GRIFTAH_LAMP_NATIVE_SUPPORT_ONLY
#include "GriftahLampNative.cpp"
#include "AlabasCoins.h"
#include "AlabasLamp.h"

namespace
{
using namespace AlabasLamp;
constexpr uint32 Coins = AlabasCoins::Currency;
constexpr uint64 WeeklyGold = 49999980, AdditionalGold = 500000;

void LoadExchanges(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(47594,47595,47605)");
    ShadowWorldTable("quest_template_addon", "ID IN(47594,47595,47605)");
    ShadowWorldTable("quest_objectives", "QuestID IN(47594,47595,47605)");
    ShadowWorldTable("creature_queststarter", "quest IN(47594,47595,47605)");
    ShadowWorldTable("creature_questender", "quest IN(47594,47595,47605)");
    ShadowWorldTable("creature", "guid=273038");
    ShadowWorldTable("creature_template", "entry=103792");
    ShadowWorldTable("conditions", "SourceTypeOrReferenceId=19 AND SourceEntry IN(47594,47595,47605)");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "GriftahExchanges.inc"
        , 3, CoinIntroduction);
    auto addons = WorldDatabase.Query("SELECT ID,AllowableClasses,SpecialFlags FROM quest_template_addon WHERE ID IN(47594,47595)");
    Require(bool(addons), "The weekly Griftah definition is missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->AllowableClasses = fields[1].GetInt32();
        quest->SetSpecialFlag(fields[2].GetUInt8());
    } while (addons->NextRow());
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 273039);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!migration.empty())
    {
        sQuestDataStore->LoadCreatureQuestRelations();
        sConditionMgr->LoadConditions();
    }
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DalaranMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DalaranMap,{}}});
}

void CheckMenu(LootPlayer& rogue, Creature const& vendor, bool weekly, bool additional)
{
    rogue.PrepareQuestMenu(vendor.GetGUID());
    auto const& menu = rogue.PlayerTalkClass->GetQuestMenu();
    Require(menu.HasItem(WeeklyExchange) == weekly && menu.HasItem(AdditionalExchange) == additional,
        "Griftah's normal menu did not reflect the character's current week");
}

void CheckExchangeForRace(Map& map, Creature& vendor, uint8 race)
{
    LootPlayer rogue(KeepSession(map, "Griftah's weekly exchanges"), map, 4759400 + race, vendor.GetPosition());
    rogue.SetClass(CLASS_ROGUE);
    PrepareVisitor(rogue, race);
    uint8 const level = race == RACE_HUMAN ? 100 : 110;
    rogue.SetLevel(level);
    rogue.SetMoney(10 * GOLD);
    uint64 const startingGold = rogue.GetMoney();
    uint32 zone, area;
    rogue.GetZoneAndAreaId(zone, area);
    rogue.UpdateZone(zone, area);
    Require(rogue.GetAreaId() == HallOfShadows, "Griftah must use the original Hall of Shadows area");
    auto const* repeat = sQuestDataStore->GetQuestTemplate(AdditionalExchange);
    Require(repeat->IsAutoComplete() && repeat->IsRepeatable(), "The repeat exchange lost its native form");
    rogue.ModifyCurrency(Coins, 9999, true);
    CheckMenu(rogue, vendor, false, false);
    Require(!rogue.CanRewardQuest(repeat, false), "Griftah made an exchange before the introduction");

    rogue.RewardQuest(sQuestDataStore->GetQuestTemplate(CoinIntroduction), 0, &rogue, false);
    CheckMenu(rogue, vendor, true, false);
    Require(!rogue.CanRewardQuest(repeat, false), "The smaller exchange was eligible before the weekly one");
    rogue.SetLevel(99);
    Accept(rogue, vendor, WeeklyExchange);
    Require(rogue.GetQuestStatus(WeeklyExchange) == QUEST_STATUS_NONE, "A level-99 Rogue could take the weekly");
    rogue.SetLevel(level);
    rogue.SetClass(CLASS_WARRIOR);
    CheckMenu(rogue, vendor, false, false);
    rogue.SetClass(CLASS_ROGUE);

    Accept(rogue, vendor, WeeklyExchange);
    Require(rogue.GetQuestStatus(WeeklyExchange) == QUEST_STATUS_INCOMPLETE, "The weekly did not require 10000 Coins of Air");
    TurnIn(rogue, vendor, WeeklyExchange);
    Require(rogue.GetMoney() == startingGold && rogue.GetCurrency(Coins) == 9999, "An incomplete weekly altered the balances");
    rogue.ModifyCurrency(Coins, 1, true);
    Require(rogue.GetQuestStatus(WeeklyExchange) == QUEST_STATUS_COMPLETE, "The original weekly did not react to its last coin");
    TurnIn(rogue, vendor, WeeklyExchange);
    Require(rogue.IsQuestWeekRewarded(WeeklyExchange) && rogue.GetMoney() == startingGold + WeeklyGold && !rogue.GetCurrency(Coins),
        "The 7.3.5 weekly amount or receipt differs");

    rogue.ModifyCurrency(Coins, 9998, true);
    CheckMenu(rogue, vendor, false, true);
    Require(!rogue.CanRewardQuest(repeat, false), "The smaller exchange was eligible with too few coins");
    rogue.ModifyCurrency(Coins, 10000, true);
    TurnIn(rogue, vendor, WeeklyExchange);
    Require(rogue.GetMoney() == startingGold + WeeklyGold && rogue.GetCurrency(Coins) == 19998, "The weekly could be handed in twice");
    for (uint32 count : {1u, 2u})
    {
        Require(rogue.CanRewardQuest(repeat, false), "The current-week repeat exchange lost its eligibility");
        TurnIn(rogue, vendor, AdditionalExchange);
        if (rogue.GetCurrency(Coins) != 19998 - count * 9999 || rogue.GetMoney() != startingGold + WeeklyGold + count * AdditionalGold)
            throw std::runtime_error("Repeat exchange " + std::to_string(count) + " left coins=" +
                std::to_string(rogue.GetCurrency(Coins)) + " and copper=" + std::to_string(rogue.GetMoney()));
    }

    rogue.ResetWeeklyQuestStatus();
    rogue.ModifyCurrency(Coins, 10000, true);
    CheckMenu(rogue, vendor, true, false);
    Require(!rogue.CanRewardQuest(repeat, false), "The repeat exchange was still eligible after resetting the week");
    Accept(rogue, vendor, WeeklyExchange);
    TurnIn(rogue, vendor, WeeklyExchange);
    Require(rogue.IsQuestWeekRewarded(WeeklyExchange) && !rogue.GetCurrency(Coins) &&
        rogue.GetMoney() == startingGold + 2 * WeeklyGold + 2 * AdditionalGold, "The next weekly exchange did not settle once");
    std::cout << "PASS Griftah's original exchange prices, repeat admission and weekly reset for race " << unsigned(race) << '\n';
}

void CheckExchanges()
{
    auto const migration = sConfigMgr->GetStringDefault("GriftahExchanges.Migration", "");
    LoadExchanges(migration);
    Map map(DalaranMap, 47594, 0, DIFFICULTY_NONE);
    auto const* spawn = sObjectMgr->GetCreatureData(VendorSpawn);
    Require(spawn && spawn->id == Vendor, "Native Griftah placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DalaranMap, Vendor, VendorSpawn));
    Require(actor && actor->hasInvolvedQuest(WeeklyExchange) && actor->hasInvolvedQuest(AdditionalExchange), "The original Griftah receivers are missing");
    if (migration.empty())
    {
        Require(!actor->hasQuest(WeeklyExchange) && !actor->hasQuest(AdditionalExchange), "The original missing offers were not reproduced");
        std::cout << "BASELINE two original turn-ins and neither exchange offer\n";
        return;
    }
    sWorld->setRate(RATE_DROP_MONEY, 1.f);
    for (uint8 race : {RACE_HUMAN, RACE_BLOODELF})
        CheckExchangeForRace(map, *actor, race);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckExchanges, false); }
