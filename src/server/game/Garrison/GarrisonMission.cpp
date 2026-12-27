
#include "GarrisonMission.h"
#include "DraenorNavalEquipment.h"
#include "DraenorShipwright.h"
#include "Garrison.h"
#include "GarrisonMgr.h"

void Mission::Start(Player* owner, std::vector<uint64> const &followers)
{
    /*
        GARRISON_ERROR_MISSION_REQUIRES_100_TO_START = 82,
        GARRISON_ERROR_INVALID_MISSION_BONUS_ABILITY = 76,
        GARRISON_ERROR_NO_MISSION_NPC = 51,
        GARRISON_ERROR_MISSION_NPC_NOT_AVAILABLE = 52,
        GARRISON_ERROR_NOT_ON_MISSION = 41,
        GARRISON_ERROR_ALREADY_COMPLETED_MISSION = 42,
        GARRISON_ERROR_MISSION_EXISTS = 33,
        GARRISON_ERROR_INVALID_MISSION = 34,
        GARRISON_ERROR_INVALID_MISSION_TIME = 35,
        GARRISON_ERROR_INVALID_MISSION_REWARD_INDEX = 36,
        GARRISON_ERROR_MISSION_NOT_OFFERED = 37,
        GARRISON_ERROR_MISSION_SIZE_INVALID = 39,
     */

    auto missionStartFailed([this, followers, owner](uint32 result) -> void
    {
        WorldPackets::Garrison::GarrisonStartMissionResult missionRes;
        missionRes.Result = result;
        missionRes.MissionData = PacketInfo;
        missionRes.FollowerDBIDs.insert(missionRes.FollowerDBIDs.begin(), followers.begin(), followers.end());
        owner->SendDirectMessage(missionRes.Write());
    });

    auto garrison = owner->GetGarrisonPtr();
    if (!garrison)
    {
        missionStartFailed(GARRISON_ERROR_NO_GARRISON);
        return;
    }

    if (PacketInfo.State != MISSION_STATE_AVAILABLE)
    {
        missionStartFailed(GARRISON_ERROR_MISSION_EXPIRED);
        return;
    }

    //if (PacketInfo.StartTime != time_t(0))
    //{
    //    missionStartFailed(GARRISON_ERROR_MISSION_EXPIRED);
    //    return;
    //}

    auto missionEntry = sGarrMissionStore.AssertEntry(PacketInfo.RecID);
    if (missionEntry->MissionCost && !owner->HasCurrency(missionEntry->MissionCostCurrencyTypesID, missionEntry->MissionCost))
    {
        missionStartFailed(GARRISON_ERROR_MISSION_START_CONDITION_FAILED);
        return;
    }

    if (followers.empty() || followers.size() > missionEntry->MaxFollowers)
    {
        missionStartFailed(GARRISON_ERROR_MISSION_MISSING_REQUIRED_FOLLOWER);
        return;
    }

    if (DraenorShipwright::IsNavalTutorialMission(PacketInfo.RecID))
    {
        auto const& tutorial = DraenorShipwright::NavalTutorialForPlayer(*owner);
        auto const* ship = garrison->GetFollower(followers.front());
        if (PacketInfo.RecID != tutorial.Mission || !DraenorShipwright::AtFirstTransportDock(*owner) ||
            owner->GetQuestStatus(tutorial.Quest) != QUEST_STATUS_INCOMPLETE ||
            !owner->GetQuestObjectiveData(tutorial.Quest, tutorial.MeetCredit) || !garrison->HasCollectedFirstTransport() ||
            !ship || ship->PacketInfo.GarrFollowerID != DraenorShipwright::HungryRiverbeast)
        {
            missionStartFailed(GARRISON_ERROR_MISSION_START_CONDITION_FAILED);
            return;
        }
    }

    if (DraenorShipwright::IsDestroyerTutorialMission(PacketInfo.RecID))
    {
        auto const& tutorial = DraenorShipwright::IsReplacementDestroyerMission(PacketInfo.RecID) ?
            DraenorShipwright::ReplacementDestroyerForPlayer(*owner) : DraenorShipwright::DestroyerTutorialForPlayer(*owner);
        if (PacketInfo.RecID != tutorial.Mission || !DraenorShipwright::AtFirstTransportDock(*owner) ||
            owner->GetQuestStatus(tutorial.Quest) != QUEST_STATUS_INCOMPLETE || !garrison->HasCollectedDestroyer(tutorial) ||
            std::none_of(followers.begin(), followers.end(), [garrison, &tutorial](uint64 followerId)
            {
                auto const* follower = garrison->GetFollower(followerId);
                return follower && follower->PacketInfo.GarrFollowerID == tutorial.Follower;
            }))
        {
            missionStartFailed(GARRISON_ERROR_MISSION_START_CONDITION_FAILED);
            return;
        }
    }

    std::vector<Follower*> assigned;
    assigned.reserve(followers.size());
    for (auto f : followers)
    {
        auto follower = garrison->GetFollower(f);
        if (!follower || follower->DbState == DB_STATE_REMOVED || std::find(assigned.begin(), assigned.end(), follower) != assigned.end())
        {
            missionStartFailed(GARRISON_ERROR_INVALID_FOLLOWER);
            return;
        }

        if (follower->PacketInfo.CurrentMissionID != 0)
        {
            missionStartFailed(GARRISON_ERROR_FOLLOWER_ALREADY_ON_MISSION); /// or GARRISON_ERROR_ALREADY_ON_MISSION ?
            return;
        }

        if (follower->PacketInfo.CurrentBuildingID != 0)
        {
            missionStartFailed(GARRISON_ERROR_FOLLOWER_IN_BUILDING);
            return;
        }

        if (follower->TypeID != missionEntry->GarrFollowerTypeID)
        {
            missionStartFailed(GARRISON_ERROR_FOLLOWER_TYPE_MISMATCH);
            return;
        }

        //@TODO GarrTypeID check here too?
        // if (missionEntry->TargetLevel && missionEntry->TargetLevel > follower->PacketInfo.FollowerLevel)
        // {
            // missionStartFailed(GARRISON_ERROR_INVALID_FOLLOWER_LEVEL);
            // return;
        // }

        if (follower->PacketInfo.FollowerStatus & GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_INACTIVE)
        {
            missionStartFailed(GARRISON_ERROR_FOLLOWER_INACTIVE);
            return;
        }

        assigned.push_back(follower);
    }

    bool const legendaryFleet = DraenorLegendaryFleet::Find(PacketInfo.RecID);
    if (!garrison->CanStartRegionalNavalBlockade(PacketInfo.RecID) || !garrison->CanStartRingMaterialMission(PacketInfo.RecID) ||
        (legendaryFleet && !garrison->CanStartLegendaryFleetMission(PacketInfo.RecID)))
    {
        missionStartFailed(GARRISON_ERROR_MISSION_START_CONDITION_FAILED);
        return;
    }

    if (DraenorNavalEquipment::IsBlockadeMission(PacketInfo.RecID))
    {
        auto const& tutorial = DraenorNavalEquipment::ForPlayer(*owner);
        if (PacketInfo.RecID != tutorial.BlockadeMission || !DraenorShipwright::AtFirstTransportDock(*owner) ||
            owner->GetQuestStatus(tutorial.CommanderQuest) != QUEST_STATUS_INCOMPLETE || !owner->GetQuestRewardStatus(tutorial.Quest) ||
            std::none_of(assigned.begin(), assigned.end(), [](Follower const* ship)
            {
                auto const& abilities = ship->PacketInfo.AbilityID;
                return std::find(abilities.begin(), abilities.end(), DraenorNavalEquipment::BlastFurnaceAbility) != abilities.end();
            }))
        {
            missionStartFailed(GARRISON_ERROR_MISSION_START_CONDITION_FAILED);
            return;
        }
    }

    for (auto* follower : assigned)
    {
        follower->DbState = DB_STATE_CHANGED;
        follower->PacketInfo.CurrentMissionID = PacketInfo.RecID;
        CurrentFollowerDBIDs.push_back(follower->PacketInfo.DbID);
    }

    PacketInfo.State = MISSION_STATE_IN_PROGRESS;
    PacketInfo.SuccesChance = garrison->GetMissionSuccessChance(this, missionEntry);
    PacketInfo.Duration = missionEntry->MissionDuration;
    PacketInfo.OfferDuration = missionEntry->OfferDuration;
    PacketInfo.StartTime = GameTime::GetGameTime();
    DbState = DB_STATE_CHANGED;

    WorldPackets::Garrison::GarrisonStartMissionResult missionRes;
    missionRes.Result = GARRISON_SUCCESS;
    missionRes.MissionData = PacketInfo;
    missionRes.FollowerDBIDs.insert(missionRes.FollowerDBIDs.begin(), followers.begin(), followers.end());
    owner->SendDirectMessage(missionRes.Write());

    if (missionEntry->MissionCost > 0)
        owner->ModifyCurrency(missionEntry->MissionCostCurrencyTypesID, missionEntry->MissionCost * -1);

    garrison->SendMissionListUpdate(false);

    owner->UpdateAchievementCriteria(CRITERIA_TYPE_START_GARRISON_MISSION, PacketInfo.RecID);
    if (legendaryFleet || DraenorLegendaryFleet::IsBlockade(PacketInfo.RecID, owner->GetTeamId() == TEAM_HORDE) ||
        DraenorShipwright::IsDestroyerTutorialMission(PacketInfo.RecID) ||
        DraenorNavalEquipment::IsBlockadeMission(PacketInfo.RecID))
        garrison->SaveDestroyerTutorialProgress();
}

namespace
{
bool IsMissionRewardPending(Mission const& mission)
{
    return mission.PacketInfo.State == MISSION_STATE_WAITING_BONUS ||
        mission.PacketInfo.State == MISSION_STATE_WAITING_OWERMAX_BONUS;
}

void SendMissionCompletion(Player& owner, Garrison& garrison, Mission const& mission, bool succeeded)
{
    WorldPackets::Garrison::GarrisonCompleteMissionResult result;
    result.Result = GARRISON_SUCCESS;
    result.MissionData = mission.PacketInfo;
    result.MissionRecID = mission.PacketInfo.RecID;
    result.Succeeded = succeeded;
    for (auto followerID : mission.CurrentFollowerDBIDs)
        if (auto* follower = garrison.GetFollower(followerID))
            result.followerData.push_back({follower->PacketInfo.DbID, 0});

    owner.SendDirectMessage(result.Write());
}
}

void Mission::Complete(Player* owner)
{
    auto garrison = owner->GetGarrisonPtr();
    if (!garrison)
        return;

    auto missionEntry = sGarrMissionStore.LookupEntry(PacketInfo.RecID);
    if (!missionEntry)
        return;

    if (IsMissionRewardPending(*this))
    {
        SendMissionCompletion(*owner, *garrison, *this, true);
        return;
    }

    if (PacketInfo.State != MISSION_STATE_IN_PROGRESS)
        return;

    bool const blockade = DraenorNavalEquipment::IsBlockadeMission(PacketInfo.RecID);
    if (blockade && (PacketInfo.RecID != DraenorNavalEquipment::ForPlayer(*owner).BlockadeMission ||
        !PacketInfo.StartTime || time_t(PacketInfo.StartTime) + PacketInfo.Duration > GameTime::GetGameTime()))
        return;

    //! just do it. should never do it.
    if (!PacketInfo.SuccesChance)
        PacketInfo.SuccesChance = garrison->GetMissionSuccessChance(this, missionEntry);

    bool const replacement = DraenorShipwright::IsReplacementDestroyerMission(PacketInfo.RecID);
    auto const& destroyerTutorial = replacement ? DraenorShipwright::ReplacementDestroyerForPlayer(*owner) :
        DraenorShipwright::DestroyerTutorialForPlayer(*owner);
    Follower* doomedDestroyer = nullptr;
    if (DraenorShipwright::IsDestroyerTutorialMission(PacketInfo.RecID))
    {
        if (PacketInfo.RecID != destroyerTutorial.Mission || !owner->IsActiveQuest(destroyerTutorial.Quest) ||
            !garrison->HasCollectedDestroyer(destroyerTutorial) || !PacketInfo.StartTime ||
            time_t(PacketInfo.StartTime) + PacketInfo.Duration > GameTime::GetGameTime())
            return;

        Follower* tutorialShip = nullptr;
        for (auto const followerId : CurrentFollowerDBIDs)
            if (auto* follower = garrison->GetFollower(followerId); follower && follower->DbState != DB_STATE_REMOVED &&
                follower->PacketInfo.GarrFollowerID == destroyerTutorial.Follower)
            {
                tutorialShip = follower;
                break;
            }
        if (!tutorialShip)
            return;
        if (!replacement)
            doomedDestroyer = tutorialShip;
    }

    // The opening battle is an authored defeat of the tutorial destroyer.
    bool const bonus = !doomedDestroyer && roll_chance_f(PacketInfo.SuccesChance);
    if (bonus)
    {
        PacketInfo.State = MISSION_STATE_WAITING_BONUS;

        if (PacketInfo.SuccesChance > 100 && sGarrisonMgr.GetMissionOwermaxRewardByRecID(PacketInfo.RecID) &&
            roll_chance_f(PacketInfo.SuccesChance - 100))
            PacketInfo.State = MISSION_STATE_WAITING_OWERMAX_BONUS;
    }
    else
        PacketInfo.State = MISSION_STATE_REWARD_CLAIMED;
    DbState = DB_STATE_CHANGED;

    for (auto f : CurrentFollowerDBIDs)
    {
        if (auto follower = garrison->GetFollower(f))
        {
            follower->DbState = DB_STATE_CHANGED;

            if (!bonus)
                follower->PacketInfo.CurrentMissionID = 0;

            auto followerEntry = sGarrFollowerStore.AssertEntry(follower->PacketInfo.GarrFollowerID);
            if (followerEntry->Vitality)
            {
                if (follower->PacketInfo.Vitality > 0)
                    follower->PacketInfo.Vitality -= 1;

                //remove.
                if (follower->PacketInfo.Vitality <= 0)
                {
                    ASSERT(followerEntry->Vitality < 5);
                    garrison->DecrementTroopCount(followerEntry->Vitality);

                    //! unlock 
                    for (auto& v : garrison->GetFollowers(GARRISON_TYPE_CLASS_ORDER))
                    {
                        if (v.second.PacketInfo.FollowerStatus & GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_INACTIVE)
                        {
                            v.second.PacketInfo.FollowerStatus = v.second.PacketInfo.FollowerStatus & ~GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_INACTIVE;
                            v.second.DbState = DB_STATE_CHANGED;

                            WorldPackets::Garrison::GarrisonFollowerChangedAbilities followers;
                            followers.Follower = v.second.PacketInfo;
                            owner->SendDirectMessage(followers.Write());
                            break;
                        }
                    }

                    WorldPackets::Garrison::GarrisonRemoveFollowerResult removeFollowerResult;
                    removeFollowerResult.FollowerDBID = follower->PacketInfo.DbID;
                    removeFollowerResult.GarrTypeID = followerEntry->GarrTypeID;
                    removeFollowerResult.Result = 3;
                    removeFollowerResult.Destroyed = 0;
                    owner->SendDirectMessage(removeFollowerResult.Write());

                    follower->DbState = DB_STATE_REMOVED;
                    //follower->PacketInfo.FollowerStatus != GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_EXHAUSTED;
                }
            }
        }
    }

    SendMissionCompletion(*owner, *garrison, *this, bonus);
    if (doomedDestroyer)
        garrison->LoseFirstDestroyer(*doomedDestroyer);

    for (auto followerID : CurrentFollowerDBIDs)
    {
        if (auto follower = garrison->GetFollower(followerID); follower && follower->DbState != DB_STATE_REMOVED)
        {
            WorldPackets::Garrison::GarrisonFollowerChangedXP data;
            data.TotalXp = missionEntry->BaseFollowerXP;
            data.Follower = follower->PacketInfo;

            follower->GiveXP(missionEntry->BaseFollowerXP);
            if (follower->TypeID != GarrisonConst::FollowerType::Shipyard)
                garrison->ReTrainFollower(nullptr, follower->PacketInfo.GarrFollowerID);

            data.Follower2 = follower->PacketInfo;
            owner->SendDirectMessage(data.Write());
        }
    }

    bool const naval = missionEntry->GarrFollowerTypeID == GarrisonConst::FollowerType::Shipyard;
    if (!naval || bonus)
    {
        owner->UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_GARRISON_MISSION, PacketInfo.RecID);
        owner->UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_GARRISON_MISSION_COUNT, naval ? PacketInfo.RecID : 1);
    }
    else if (doomedDestroyer)
        owner->UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_GARRISON_MISSION, PacketInfo.RecID);
    bool const recordedShipyardVictory = naval && bonus && garrison->RecordShipyardVictory(missionEntry->GarrMissionTypeID);
    bool const recordedSea = naval && bonus && garrison->RecordNavalBlockadeVictory(PacketInfo.RecID);
    bool const legendaryFleet = DraenorLegendaryFleet::Find(PacketInfo.RecID);
    bool const fleetBlockade = DraenorLegendaryFleet::IsBlockade(PacketInfo.RecID, owner->GetTeamId() == TEAM_HORDE);
    if (naval && bonus)
        owner->UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_NAVAL_MISSION, PacketInfo.RecID);
    if (recordedShipyardVictory)
        garrison->RefreshShipyardUpgradeObjectives();

    if (!bonus)
    {
        CurrentFollowerDBIDs.clear();
        if (doomedDestroyer)
            garrison->SaveDestroyerTutorialProgress();
        else
            garrison->RemoveMissionByGuid(PacketInfo.DbID);
        garrison->SendMissionListUpdate(true);
    }
    if (recordedSea || ((legendaryFleet || fleetBlockade) && !bonus))
        garrison->RefreshLegendaryFleetMissions();
    if (replacement || blockade || recordedShipyardVictory || fleetBlockade || legendaryFleet)
        garrison->SaveDestroyerTutorialProgress();
}

bool Mission::HasBonusRoll()
{
    return roll_chance_f(ComputeSuccessChance());
}

void Mission::BonusRoll(Player* owner)
{
    auto garrison = owner->GetGarrisonPtr();
    if (!garrison || !IsMissionRewardPending(*this))
        return;

    uint32 const record = PacketInfo.RecID;
    bool const legendaryFleet = DraenorLegendaryFleet::Find(record);
    if (legendaryFleet && !garrison->CanClaimLegendaryFleetMission(record))
        return;
    bool const chartReward = record == DraenorLegendaryFleet::Missions.back().Record;
    bool const retryableItemReward = chartReward || Garrison::IsRingMaterialMission(record);
    if (retryableItemReward && !garrison->RewardMission(record))
        return;

    bool const overmax = PacketInfo.State == MISSION_STATE_WAITING_OWERMAX_BONUS;
    PacketInfo.State = overmax ? MISSION_STATE_OWERMAX_REWARD_CLAIMED : MISSION_STATE_REWARD_CLAIMED;

    auto missionRewardEntry = sGarrisonMgr.GetMissionRewardByRecID(PacketInfo.RecID);
    for (auto f : CurrentFollowerDBIDs)
    {
        auto follower = garrison->GetFollower(f);
        if (!follower || follower->DbState == DB_STATE_REMOVED)
            continue;

        follower->DbState = DB_STATE_CHANGED;
        follower->PacketInfo.CurrentMissionID = 0;

        if (!missionRewardEntry || follower->PacketInfo.FollowerStatus & GarrisonConst::GarrisonFollowerFlags::FOLLOWER_STATUS_NO_XP_GAIN)
            continue;

        if (missionRewardEntry->HasFollowerXPReward())
        {
            WorldPackets::Garrison::GarrisonFollowerChangedXP data;
            data.TotalXp = missionRewardEntry->RewardXP;
            data.Follower = follower->PacketInfo;

            follower->GiveXP(missionRewardEntry->RewardXP);
            if (follower->TypeID != GarrisonConst::FollowerType::Shipyard)
                garrison->ReTrainFollower(nullptr, follower->PacketInfo.GarrFollowerID);

            data.Follower2 = follower->PacketInfo;
            owner->SendDirectMessage(data.Write());
        }
    }

    CurrentFollowerDBIDs.clear();

    if (!retryableItemReward)
        garrison->RewardMission(record);
    if (overmax)
        garrison->RewardMission(record, true);
    if (legendaryFleet)
    {
        garrison->RecordLegendaryFleetClaim(record);
        if (chartReward && owner->CanCompleteQuest(DraenorLegendaryFleet::MasterVsCommander))
            owner->CompleteQuest(DraenorLegendaryFleet::MasterVsCommander);
    }

    WorldPackets::Garrison::GarrisonMissionBonusRollResult result;
    result.MissionData = PacketInfo;
    result.MissionRecID = PacketInfo.RecID;
    result.Result = GARRISON_SUCCESS;
    owner->SendDirectMessage(result.Write());

    auto const& tutorial = DraenorShipwright::NavalTutorialForPlayer(*owner);
    auto const& replacement = DraenorShipwright::ReplacementDestroyerForPlayer(*owner);
    auto const& equipment = DraenorNavalEquipment::ForPlayer(*owner);
    bool const isReplacementMission = PacketInfo.RecID == replacement.Mission;
    bool const isBlockade = PacketInfo.RecID == equipment.BlockadeMission;
    bool const keepNavalReceipt = PacketInfo.RecID == tutorial.Mission && !owner->GetQuestRewardStatus(tutorial.Quest);
    bool const keepReplacementReceipt = isReplacementMission && !owner->GetQuestRewardStatus(replacement.Quest);
    if (!keepNavalReceipt && !keepReplacementReceipt && (!isBlockade || owner->GetQuestRewardStatus(equipment.CommanderQuest)))
        garrison->RemoveMissionByGuid(PacketInfo.DbID);
    else
        DbState = DB_STATE_CHANGED;
    if (legendaryFleet)
        garrison->RefreshLegendaryFleetMissions();
    if (isReplacementMission || isBlockade || legendaryFleet ||
        DraenorLegendaryFleet::IsBlockade(record, owner->GetTeamId() == TEAM_HORDE))
        garrison->SaveDestroyerTutorialProgress();
    garrison->SendMissionListUpdate(true);
}

float Mission::ComputeSuccessChance()
{
    return 100.0f;
}

float Mission::CalcChance(float a, float b, float c)
{
    float d = 0.0f;
    if (c >= 0)
        d = ((b - a) * c) + a;
    else
        d = (c + 1) * a;

    return d;
}

std::vector<Follower*> Mission::GetMissionFollowers(Garrison* garrison)
{
    std::vector<Follower*> missionFollowers;
    for (auto f : CurrentFollowerDBIDs)
        if (Follower* follower = garrison->GetFollower(f))
            missionFollowers.push_back(follower);
    return missionFollowers;
}

uint32 Mission::GetDuration(Player* owner)
{
    uint32 duration = PacketInfo.Duration;

    /*if (Garrison* garrison = owner->GetGarrisonPtr())
    {
    for (auto f : CurrentFollowerDBIDs)
    {
    if (Follower* follower = garrison->GetFollower(f))
    {
    // Epic Mount
    for (GarrAbilityEntry const* entry : follower->PacketInfo.AbilityID)
    {
    if (entry && entry->ID == 221)
    duration *= 0.5f;
    }
    }
    }
    }*/

    return duration;
}
