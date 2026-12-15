#pragma once

#include "Creature.h"
#include "Player.h"
#include "ScenarioMgr.h"
#include "TemporarySummon.h"

namespace ShattrathIronStarSteering
{
    constexpr uint32 MapId = 1207;
    constexpr uint32 ScenarioId = 331;
    constexpr uint32 EntryStep = 1;
    constexpr uint32 HarborStep = 2;
    constexpr uint32 EnterIronStarEvent = 42033;
    constexpr uint32 ReachHarborEvent = 42032;
    constexpr uint32 ReachHarborTree = 34947;
    constexpr float HarborRadius = 4.f;
    inline Position const HarborLanding{3379.769f, 3108.469f, 19.6654f, 0.f};
    constexpr uint32 SourceEntry = 86671;
    constexpr uint32 ControlledEntry = 86712;
    constexpr uint32 Controller = 173525;
    constexpr uint32 Summon = 173524;

    inline bool HasBattleQuest(Player const& rider)
    {
        return rider.GetQuestStatus(rider.GetTeam() == HORDE ? 33731 : 34099) == QUEST_STATUS_INCOMPLETE;
    }

    inline bool HarborReached(Scenario& scenario)
    {
        auto const* tree = sAchievementMgr->GetCriteriaTree(ReachHarborTree);
        return tree && scenario.GetAchievementMgr().IsCompletedCriteriaTree(tree);
    }

    inline bool MatchesSource(Creature const& source, TempSummon const& star)
    {
        return source.GetEntry() == SourceEntry && source.GetMapId() == MapId &&
            star.GetEntry() == ControlledEntry && star.GetMap() == source.GetMap() &&
            star.GetSummonerGUID() == source.GetGUID() && star.GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Summon;
    }

    inline bool Begin(Player& rider, Creature& source, TempSummon& star)
    {
        if (!MatchesSource(source, star) || !rider.IsInWorld() || !source.IsInWorld() || !star.IsInWorld() ||
            rider.GetMap() != source.GetMap() || !rider.IsAlive() || !source.IsAlive() || !star.IsAlive() ||
            !rider.CanContact() || rider.IsSpectator() || rider.HasPendingTeleport() || rider.GetVehicle() ||
            rider.GetTransport() || rider.GetCharmGUID() || rider.GetCharmerGUID() || star.GetCharmerGUID() ||
            star.IsVehicle() || !rider.InSamePhase(&source) || !rider.InSamePhase(&star) ||
            !rider.IsWithinDistInMap(&source, INTERACTION_DISTANCE) || !rider.IsWithinLOSInMap(&source) ||
            !source.HasAura(Controller, rider.GetGUID()))
            return false;

        auto* scenario = sScenarioMgr->GetScenario(source.GetInstanceId());
        if (!scenario || scenario->GetScenarioId() != ScenarioId || !HasBattleQuest(rider))
            return false;

        auto const step = scenario->GetCurrentStep();
        if (step != EntryStep && (step != HarborStep || HarborReached(*scenario)))
            return false;

        if (!star.SetCharmedBy(&rider, CHARM_TYPE_POSSESS))
            return false;

        if (step == EntryStep && rider.GetUnitBeingMoved() == &star && star.GetPlayerMovingMe() == &rider)
            scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, EnterIronStarEvent, 1, 0, &star, &rider);
        return true;
    }

    inline void End(Player& rider, Creature& source, TempSummon& star)
    {
        // A stale release must not revoke another player's active control.
        if (!MatchesSource(source, star) || star.GetCharmerGUID() != rider.GetGUID() ||
            rider.GetCharmGUID() != star.GetGUID())
            return;

        star.RemoveCharmedBy(&rider);
        source.RemoveAurasDueToSpell(Controller, rider.GetGUID());
    }

    // The scenario owns this receipt until the actual rider lands or leaves.
    struct HarborArrival
    {
        bool Start(Player& rider, Creature& source, TempSummon& star)
        {
            if (_rider || !MatchesSource(source, star) || !rider.IsInWorld() || !star.IsInWorld() ||
                rider.GetMap() != star.GetMap() || !rider.IsAlive() || !star.IsAlive() || !rider.CanContact() ||
                rider.HasPendingTeleport() || rider.GetUnitBeingMoved() != &star || star.GetPlayerMovingMe() != &rider ||
                rider.GetCharmGUID() != star.GetGUID() || star.GetCharmerGUID() != rider.GetGUID() ||
                !source.HasAura(Controller, rider.GetGUID()) || !HasBattleQuest(rider) ||
                star.GetExactDist(&HarborLanding) > HarborRadius)
                return false;

            auto* scenario = sScenarioMgr->GetScenario(star.GetInstanceId());
            if (!scenario || scenario->GetScenarioId() != ScenarioId || scenario->GetCurrentStep() != HarborStep ||
                HarborReached(*scenario))
                return false;

            End(rider, source, star);
            if (rider.GetUnitBeingMoved() != &rider || !rider.TeleportTo(MapId, &HarborLanding) ||
                !rider.HasPendingTeleport())
                return false;

            _rider = rider.GetGUID();
            _instance = rider.GetInstanceId();
            return true;
        }

        bool Finish(Player& rider)
        {
            if (_rider != rider.GetGUID() || !_rider || rider.HasPendingTeleport())
                return false;

            _rider.Clear();
            if (!rider.IsInWorld() || rider.GetMapId() != MapId || rider.GetInstanceId() != _instance ||
                !rider.IsAlive() || !HasBattleQuest(rider) || rider.GetUnitBeingMoved() != &rider ||
                rider.GetExactDist(&HarborLanding) > HarborRadius)
                return false;

            auto* scenario = sScenarioMgr->GetScenario(_instance);
            if (!scenario || scenario->GetScenarioId() != ScenarioId || scenario->GetCurrentStep() != HarborStep ||
                HarborReached(*scenario))
                return false;

            scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, ReachHarborEvent, 1, 0, &rider, &rider);
            return HarborReached(*scenario);
        }

        void Cancel(Player const& rider)
        {
            if (rider.GetGUID() == _rider)
                _rider.Clear();
        }

    private:
        ObjectGuid _rider;
        uint32 _instance = 0;
    };
}
