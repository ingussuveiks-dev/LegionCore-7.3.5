#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AchievementMgr.h"

namespace
{
constexpr uint32 CurrencyTestMap = 1220;
constexpr uint32 TimelessSecrets = 33098, TimelessCoin = 777;
constexpr uint32 OwnFortress = 36614, GarrisonResources = 824;

void CheckQuestCurrencyChange()
{
    LoadBarrensQuests(
#include "QuestCurrencyChange.inc"
        , 2);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sAchievementMgr->LoadCriteriaList();
    Map map(CurrencyTestMap, 33098, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(map, "Quest currency objective changes"), map, 3309801, Position(-840.5f, 4416.5f, 737.0f));
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(100);

    bool const baseline = sConfigMgr->GetBoolDefault("QuestCurrencyChange.OldLink", false);
    auto const* spend = sQuestDataStore->GetQuestTemplate(TimelessSecrets);
    auto const& spendObjective = spend->GetObjectives().front();
    Require(spendObjective.Type == QUEST_OBJECTIVE_CURRENCY && spendObjective.ObjectID == int32(TimelessCoin) && spendObjective.Amount == 5000,
        "Original Secrets of the Timeless Isle currency objective missing");
    player.AddQuestAndCheckCompletion(spend, nullptr);
    uint32 const coinPrecision = sDB2Manager.GetCurrencyPrecision(TimelessCoin);
    player.ModifyCurrency(TimelessCoin, int32(4999 * coinPrecision), true);
    Require(player.GetQuestStatus(TimelessSecrets) == QUEST_STATUS_INCOMPLETE, "The currency objective completed below the required amount");
    player.ModifyCurrency(TimelessCoin, int32(coinPrecision), true);
    Require(player.GetQuestStatus(TimelessSecrets) == (baseline ? QUEST_STATUS_INCOMPLETE : QUEST_STATUS_COMPLETE),
        "The existing currency requirement did not update at the actual threshold");
    if (!baseline)
    {
        player.ModifyCurrency(TimelessCoin, -int32(coinPrecision), true);
        Require(player.GetQuestStatus(TimelessSecrets) == QUEST_STATUS_INCOMPLETE, "Spending currency did not reopen the objective");
        player.ModifyCurrency(TimelessCoin, int32(coinPrecision), true);
        Require(player.CanRewardQuest(spend, false), "The restored balance did not make the quest rewardable");
    }
    else
        std::cout << "BASELINE existing type-4 currency quest stays incomplete at its threshold\n";

    auto const* balance = sQuestDataStore->GetQuestTemplate(OwnFortress);
    auto const& objectives = balance->GetObjectives();
    Require(std::any_of(objectives.begin(), objectives.end(), [](QuestObjective const& objective)
    {
        return objective.Type == QUEST_OBJECTIVE_HAVE_CURRENCY && objective.ObjectID == int32(GarrisonResources) && objective.Amount == 2000;
    }), "Original My Very Own Fortress balance objective missing");
    player.AddQuestAndCheckCompletion(balance, nullptr);
    uint32 const resourcePrecision = sDB2Manager.GetCurrencyPrecision(GarrisonResources);
    player.ModifyCurrency(GarrisonResources, int32(2000 * resourcePrecision), true);
    Require(player.GetQuestStatus(OwnFortress) == QUEST_STATUS_INCOMPLETE && player.GetQuestObjectiveData(OwnFortress, GarrisonResources) == 2000,
        "An existing have-currency quest lost its tracked balance or bypassed its other objective");
    player.ModifyCurrency(GarrisonResources, -int32(resourcePrecision), true);
    Require(player.GetQuestStatus(OwnFortress) == QUEST_STATUS_INCOMPLETE && player.GetQuestObjectiveData(OwnFortress, GarrisonResources) == 1999,
        "An existing have-currency quest lost its balance decrease");
    std::cout << "PASS prior type-16 currency behavior and quest-specific balance changes\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckQuestCurrencyChange, false); }
