#define SCALLION_HARVEST_NATIVE_SUPPORT_ONLY
#include "NativeScallionHarvest.cpp"
#include "LoginQueryHolder.h"

#ifndef SCALLION_DAILY_BASELINE_LINK
struct DailyScallionSaveTag { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(DailyScallionSaveTag); };
struct DailyScallionLoadTag { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(DailyScallionLoadTag); };
template struct FixtureAccess<DailyScallionSaveTag, &Player::_SaveDailyScallionBed>;
template struct FixtureAccess<DailyScallionLoadTag, &Player::_LoadDailyScallionBed>;
#endif

namespace
{
using namespace SunsongRanch;

#ifndef SCALLION_DAILY_BASELINE_LINK
void CheckSavedDailyBed(LootPlayer& player, uint32 expected)
{
    auto save = CharacterDatabase.BeginTransaction();
    (player.*Access(DailyScallionSaveTag{}))(save);
    CharacterDatabase.CommitTransaction(save);

    auto holder = std::make_shared<LoginQueryHolder>(player.GetSession()->GetAccountId(), player.GetGUID());
    Require(holder->Initialize(), "The native login query holder did not prepare the bed query");
    auto query = CharacterDatabase.DelayQueryHolder(holder);
    query.AfterComplete([&](SQLQueryHolderBase const& results)
    {
        auto bed = results.GetPreparedResult(PLAYER_LOGIN_QUERY_LOAD_SUNSONG_SCALLION_BED);
        Require(bool(bed) == bool(expected), "Saved bed presence did not match the planted or harvested state");
        player.SetDailyScallionBedProgress(0);
        (player.*Access(DailyScallionLoadTag{}))(bed);
        Require(player.GetDailyScallionBedProgress() == expected, "The native player login query lost the daily bed's recorded state");
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading the daily bed with the native character queries");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}
#endif

void CheckDailyScallions()
{
    LoadScallions();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto yoon = FindActor(map, 58646, 207177);
    auto merchant = FindActor(map, Merchant, MerchantSpawn);
    LootPlayer farmer(KeepSession(map, "Farmer Yoon daily Scallions"), map, 725, yoon->GetPosition());
    PrepareVisitor(farmer, RACE_HUMAN);
    farmer.SetLevel(89);
    farmer.SetPhaseId({6800}, false);
    WalkTo(farmer, yoon->GetPosition());
    Accept(farmer, *yoon, WhyNotScallions);
    Require(farmer.GetQuestStatus(WhyNotScallions) == QUEST_STATUS_INCOMPLETE && farmer.GetQuestStatus(GinasVote) == QUEST_STATUS_NONE,
        "The original Farmer Yoon did not offer the independent planting daily");
    WalkTo(farmer, Plots[DailyScallionBed]);
    Advance(farmer, 1500);
#ifdef SCALLION_DAILY_BASELINE_LINK
    Require(!Owned(farmer, ScallionCrops[ScallionSoil].Entry), "The prior tutorial-only implementation unexpectedly published the daily bed");
    std::cout << "EXPECTED COUNTERFACTUAL: Farmer Yoon's original daily had no usable bed\n";
#else
    auto soil = Owned(farmer, ScallionCrops[ScallionSoil].Entry);
    Require(soil && PlotIndex(*soil) == DailyScallionBed && soil->HasQuestObjectScope(), "The original daily did not publish its owned soil");
    BuyFromGreenfield(farmer, *merchant, ScallionSeeds);
    farmer.AddItem(WateringCan, 1);
    WalkTo(farmer, soil->GetPosition());
    Click(farmer, *soil, TillScallionBed);
    auto tilled = Owned(farmer, ScallionCrops[ScallionTilled].Entry);
    Require(tilled && PlotIndex(*tilled) == DailyScallionBed, "The native click did not till the independent daily bed");
    farmer.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(PlantScallions));
    Require(farmer.CastSpell(tilled, PlantScallions, false, farmer.GetItemByEntry(ScallionSeeds)) == SPELL_CAST_OK,
        "The merchant's actual seed item did not cast on the daily bed");
    Advance(farmer, 2000);
    auto parched = Owned(farmer, ScallionCrops[ScallionParched].Entry);
    Require(parched && farmer.GetQuestStatus(WhyNotScallions) == QUEST_STATUS_COMPLETE && !farmer.GetItemCount(ScallionSeeds),
        "The actual planting did not consume the seed and complete Why Not Scallions");
    ObjectGuid const questCrop = parched->GetGUID();
    WalkTo(farmer, yoon->GetPosition());
    Reward(farmer, *yoon, WhyNotScallions);
    Require(!farmer.SatisfyQuestDay(sQuestDataStore->GetQuestTemplate(WhyNotScallions), false),
        "The native reward packet did not record the completed daily");
    WalkTo(farmer, Plots[DailyScallionBed]);
    Advance(farmer, 1500);
    parched = Owned(farmer, ScallionCrops[ScallionParched].Entry);
    Require(parched && parched->GetGUID() != questCrop && !parched->HasQuestObjectScope() &&
        parched->IsInPersonnalVisibilityList(farmer.GetGUID()) && farmer.GetDailyScallionBedProgress() == ScallionParched,
        "The crop did not persist privately after retiring the completed quest's actor");
    CheckSavedDailyBed(farmer, ScallionParched);

    Position source = parched->GetPosition();
    source.m_positionX -= 2.0f;
    source.SetOrientation(0.0f);
    WalkTo(farmer, source);
    time_t const originalTime = GameTime::GetGameTime();
    time_t const reset = (originalTime / MINUTE + 60) * MINUTE;
    sWorld->*Access(ScallionResetTag{}) = reset;
    farmer.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(SunsongRanch::Water));
    Require(farmer.CastSpell(&farmer, SunsongRanch::Water, false, farmer.GetItemByEntry(WateringCan)) == SPELL_CAST_OK,
        "The native can did not start watering the already rewarded daily crop");
    Advance(farmer, 2000);
    Require(Owned(farmer, ScallionCrops[ScallionGrowing].Entry), "Watering an unscoped personal crop did not start growth");
    CheckSavedDailyBed(farmer, uint32(reset / MINUTE) + FirstGrowthMinute);
    GameTime::GameTime = reset - 1;
    Advance(farmer, 1500);
    Require(!Owned(farmer, ScallionCrops[ScallionRipe].Entry), "The restored daily crop ripened before the recorded time");
    GameTime::GameTime = reset;
    Advance(farmer, 1500);
    auto ripe = Owned(farmer, ScallionCrops[ScallionRipe].Entry);
    Require(ripe && PlotIndex(*ripe) == DailyScallionBed, "The restored daily crop did not ripen at its actual reset");
    WalkTo(farmer, ripe->GetPosition());
    Click(farmer, *ripe, HarvestScallions);
    Require(farmer.GetItemCount(Scallions) == ScallionHarvestAmount && !farmer.GetQuestObjectiveData(GinasVote, ScallionHarvested) &&
        !Owned(farmer, ScallionCrops[ScallionRipe].Entry), "The daily crop did not yield five ordinary Scallions independently of Gina's quest");
    CheckSavedDailyBed(farmer, 0);
    GameTime::GameTime = originalTime;
    std::cout << "PASS Farmer Yoon's daily reward, independent private crop, native login query, saved reset and ordinary harvest\n";
#endif
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckDailyScallions);
}
