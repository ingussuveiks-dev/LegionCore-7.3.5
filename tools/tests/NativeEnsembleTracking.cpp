#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "CollectionMgr.h"
#include "DB2Stores.h"
#include "AchievementMgr.h"

namespace
{
constexpr uint32 DreadfulSet = 187, DreadfulQuest = 45583, DreadfulItem = 138718;

void CheckEnsembleUse(Map& map, uint8 race, uint64 guid, uint32 itemId, uint32 setId, uint32 questId)
{
    LootPlayer player(KeepSession(map, "PvP ensemble wearer"), map, guid, {5478,470,150,0});
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    PrepareVisitor(player, race);
    player.SetLevel(110);
    player.SetSkill(413, 1, 1, 1);
    player.GetAchievementMgr()->m_canUpdateAchiev = 1;

    Require(player.AddItem(itemId, 1), "The authored ensemble could not be stored");
    auto* item = player.GetItemByEntry(itemId);
    Require(item, "The authored ensemble is missing from inventory");
    SpellCastTargets targets;
    targets.SetUnitTarget(&player);
    int32 misc[2]{};
    player.CastItemUseSpell(item, targets, misc, ObjectGuid::Empty);
    Advance(player, 3000);
    auto* collection = player.GetCollectionMgr();
    auto const* pieces = sDB2Manager.GetTransmogSetItems(setId);
    Require(pieces && !pieces->empty() && std::all_of(pieces->begin(), pieces->end(), [collection](auto const* piece)
        { return collection->HasTransmog(piece->ItemModifiedAppearanceID); }), "The actual item did not teach all authored appearances");
    Require(!player.GetItemCount(itemId), "The successful native use did not consume the ensemble");
#ifdef ENSEMBLE_TRACKING_BASELINE
    Require(!collection->IsSetCompleted(setId) && !player.GetQuestRewardStatus(questId),
        "Original code unexpectedly recognized the permanently collected set");
    std::cout << "EXPECTED COUNTERFACTUAL the native ensemble grants pieces without its set receipt " << questId << '\n';
#else
    Require(collection->IsSetCompleted(setId) && player.GetQuestRewardStatus(questId),
        "Permanent appearances did not complete their authored hidden quest");
    collection->RefreshTransmogSetTracking();
    Require(player.GetQuestRewardStatus(questId), "Refreshing the account collection lost its native receipt");
    std::cout << "PASS item-use, native appearance and hidden set receipt " << questId << '\n';
#endif
}

#ifndef ENSEMBLE_TRACKING_BASELINE
void CheckTemporaryAppearances(Map& map, uint8 classId, uint64 guid, uint8 level)
{
    LootPlayer player(KeepSession(map, "PvP ensemble receipt fixture"), map, guid, {5478,470,150,0});
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(level);
    player.GetAchievementMgr()->m_canUpdateAchiev = 1;
    auto* collection = player.GetCollectionMgr();
    auto const* pieces = sDB2Manager.GetTransmogSetItems(DreadfulSet);
    Require(pieces && !pieces->empty(), "Native Dreadful set has no appearances");
    for (auto const* piece : *pieces)
        collection->AddTransmog(piece->ItemModifiedAppearanceID, piece->ItemModifiedAppearanceID);
    Require(!collection->IsSetCompleted(DreadfulSet) && !player.GetQuestRewardStatus(DreadfulQuest),
        "Refundable appearances counted as permanent ownership");
    auto const first = pieces->front()->ItemModifiedAppearanceID;
    collection->RemoveTransmogCondition(first, false);
    collection->AddTransmog(first, first);
    for (auto const* piece : *pieces)
        collection->RemoveTransmogCondition(piece->ItemModifiedAppearanceID, true);
    Require(collection->IsSetCompleted(DreadfulSet), "The permanent set did not survive re-acquisition of a refunded piece");
    bool const eligible = classId == CLASS_HUNTER && level >= 90;
    Require(player.GetQuestRewardStatus(DreadfulQuest) == eligible, "Set tracking ignored the native class/level gates");
    if (classId == CLASS_HUNTER && !eligible)
    {
        player.SetLevel(90);
        collection->RefreshTransmogSetTracking();
        Require(player.GetQuestRewardStatus(DreadfulQuest), "A previously collected eligible set was not restored on refresh");
    }
    std::cout << "PASS refundable, removed and permanent appearances with native class " << unsigned(classId) << " and level " << unsigned(level) << '\n';
}
#endif

void CheckEnsembles()
{
    LoadBarrensQuests(
#include "EnsembleTrackingQuests.inc"
        , 3, 45602);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    for (auto const* sql : {"SET SESSION TRANSACTION READ WRITE", "CREATE TEMPORARY TABLE ensemble_characters_seed LIKE characters",
        "CREATE TEMPORARY TABLE characters LIKE ensemble_characters_seed"})
    {
        CharacterDatabase.DirectExecute(sql);
        CharacterDatabase.Execute(sql);
    }
    Map map(1220, 300, 4558300, DIFFICULTY_NONE);
    CheckEnsembleUse(map, RACE_HUMAN, 4558301, DreadfulItem, DreadfulSet, DreadfulQuest);
    CheckEnsembleUse(map, RACE_ORC, 4558302, 138668, 198, 45601);
    CheckEnsembleUse(map, RACE_HUMAN, 4558303, 138667, 199, 45602);
#ifndef ENSEMBLE_TRACKING_BASELINE
    CheckTemporaryAppearances(map, CLASS_HUNTER, 4558304, 90);
    CheckTemporaryAppearances(map, CLASS_WARRIOR, 4558305, 110);
    CheckTemporaryAppearances(map, CLASS_HUNTER, 4558306, 89);
#endif
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEnsembles, false); }
