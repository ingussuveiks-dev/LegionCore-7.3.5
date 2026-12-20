#define MULGORE_CARAVAN_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCaravan.cpp"
#undef MULGORE_CARAVAN_NATIVE_SUPPORT_ONLY

namespace
{
void CheckVentureCompany()
{
    char const* caravanMigration = std::getenv("LEGION_MULGORE_CARAVAN_UPDATE");
    char const* ventureMigration = std::getenv("LEGION_MULGORE_VENTURE_UPDATE");
    Require(caravanMigration, "The already released caravan route must be available to the Venture Company fixture");
    bool const fixed = bool(ventureMigration);
    LoadCaravan(caravanMigration, true, ventureMigration);

    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* morin = Spawn(map, 2988, 93809);
    LootPlayer player(KeepSession(map, "Mulgore Venture Company"), map, 361414, morin->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, *morin);

    Accept(player, *morin, CurrentVenture);
    Require(player.IsActiveQuest(CurrentVenture) != fixed, "Morin must wait for the real caravan hand-in before offering the seven-worker quest");
    Accept(player, *morin, Fizsprocket);
    Require(!player.IsActiveQuest(Fizsprocket), "The existing clipboard offer must remain gated by the documents reward");
    if (!fixed)
    {
        std::cout << "EXPECTED COUNTERFACTUAL the seven-worker quest was offered before the caravan documents" << std::endl;
        Abandon(player, CurrentVenture);
    }

    // Both ways of actually earning this receipt are covered by NativeMulgoreCaravan.
    player.SetRewardedQuest(Caravan);
    Accept(player, *morin, CurrentVenture);
    Accept(player, *morin, Fizsprocket);
    Require(player.IsActiveQuest(CurrentVenture) && player.IsActiveQuest(Fizsprocket), "The two current mine offers must open together");
    Accept(player, *morin, LegacyVenture);
    Require(player.IsActiveQuest(LegacyVenture) != fixed, "Morin must stop offering the superseded fourteen-worker quest");
    if (fixed)
    {
        // A character can already have accepted the old quest before this update.
        player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(LegacyVenture), nullptr);
        Require(player.IsActiveQuest(LegacyVenture) && morin->hasInvolvedQuest(LegacyVenture), "Saved earlier tasks must keep their actual turn-in");
    }
    else
        std::cout << "EXPECTED COUNTERFACTUAL Morin offered both the old and current Venture Company quests" << std::endl;

    std::span<uint32 const> workers(WorkerSpawns);
    HuntVentureCompany(player, map, player, 2978, workers.first(6));
    Require(player.GetQuestStatus(CurrentVenture) == QUEST_STATUS_INCOMPLETE && player.GetQuestObjectiveData(CurrentVenture, 2978) == 6,
        "Six worker deaths must leave the current offer one short");
    CaravanPet pet(player, map);
    HuntVentureCompany(player, map, pet, 2978, workers.subspan(6, 1));
    Require(player.GetQuestStatus(CurrentVenture) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(CurrentVenture, 2978) == 7,
        "The seventh worker's death to a pet must complete the current offer for its owner");
    Require(player.GetQuestStatus(LegacyVenture) == QUEST_STATUS_INCOMPLETE, "Seven kills must preserve the older log's separate objectives");

    HuntVentureCompany(player, map, pet, 2978, workers.last(7));
    Require(player.GetQuestStatus(LegacyVenture) == QUEST_STATUS_INCOMPLETE, "Fourteen workers must still leave the old supervisor requirement");
    HuntVentureCompany(player, map, pet, 2979, SupervisorSpawns);
    Require(player.GetQuestStatus(LegacyVenture) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(CurrentVenture, 2978) == 7,
        "The old quest must retain all twenty deaths and the current quest must stay at seven");

    LootMaterial(player, map, FizsprocketMaterials[0], 1);
    VisitMulgore(player, *morin);
    Reward(player, *morin, CurrentVenture);
    Reward(player, *morin, LegacyVenture);
    Reward(player, *morin, Fizsprocket);
    Require(player.GetQuestRewardStatus(CurrentVenture) && player.GetQuestRewardStatus(LegacyVenture) && player.GetQuestRewardStatus(Fizsprocket) && !player.GetItemCount(4819),
        "Morin must reward both current tasks and offer the original reward to the saved historical log");
    std::cout << "PASS seven worker deaths with a pet finisher, saved legacy turn-in, and original Fizsprocket loot and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckVentureCompany, false); }
