#pragma once

#include "QuestObjectScope.h"
#include "ShattrathIronStarSteering.h"
#include "MoveSpline.h"
#include "Vehicle.h"
#include <bitset>

namespace ShattrathBattleship
{
    constexpr uint32 WeaponStep = 4;
    constexpr uint32 ConfrontationTree = 37500;
    constexpr uint32 ReachBattleshipEvent = 40692;
    constexpr uint32 DefeatMachinistEvent = 39193;
    constexpr uint32 KhadgarEntry = 77195;
    constexpr uint32 CannonEntry = 84229;
    constexpr uint32 MachinistEntry = 80962;
    constexpr uint32 VanguardEntry = 77202;
    constexpr uint32 GrenadierEntry = 84630;
    constexpr uint32 DeckBombEntry = 79443;
    constexpr uint32 CarryBomb = 169014;
    constexpr uint32 AimBomb = 169013;
    constexpr uint32 PlayerBombEntry = 84092;
    constexpr uint32 PlayerBombSummon = 168112;
    constexpr uint32 LockedFlags = UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE;
    inline Position const DeckLanding{3912.f, 2858.f, 19.0521f, 1.253f};
    inline Position const MachinistLanding{3918.f, 2952.f, 18.963f, 3.343f};
    inline Position const GuideOnDeck{3917.37f, 2941.37f, 18.963f, 5.015f};

    // Lifetime belongs to the instance. Its actor lifetimes stay with Map.
    class Encounter
    {
    public:
        Encounter(Map& map, ObjectGuid const& guide, ObjectGuid const& cannon)
            : _map(map), _guide(guide), _cannon(cannon) {}

        bool BindGuard(Creature const& guard, size_t slot)
        {
            if (slot >= _guards.size() || _guards[slot] || guard.GetMap() != &_map ||
                guard.GetEntry() != (slot % 2 ? GrenadierEntry : VanguardEntry) ||
                std::find(_guards.begin(), _guards.end(), guard.GetGUID()) != _guards.end())
                return false;
            _guards[slot] = guard.GetGUID();
            return true;
        }

        bool CanBeginTransfer(Player& rider, Creature const& guide) const
        {
            auto* scenario = GetWeaponStep();
            auto const* confrontation = sAchievementMgr->GetCriteriaTree(ConfrontationTree);
            return scenario && confrontation && scenario->GetAchievementMgr().IsCompletedCriteriaTree(confrontation) &&
                guide.GetMap() == &_map && guide.GetEntry() == KhadgarEntry && guide.GetGUID() == _guide &&
                guide.IsAlive() && rider.InSamePhase(&guide) && rider.IsWithinDistInMap(&guide, INTERACTION_DISTANCE) &&
                IsEligible(rider) && !rider.HasPendingTeleport() && rider.GetUnitBeingMoved() == &rider;
        }

        bool IsBoarded(Player& player) const
        {
            auto const boarded = _boarded.find(player.GetGUID());
            return GetWeaponStep() && IsEligible(player) && boarded != _boarded.end() &&
                StillAccepted(player, boarded->second) && !player.HasPendingTeleport();
        }

        bool BeginTransfer(Player& rider, Creature const& guide)
        {
            if (!CanBeginTransfer(rider, guide))
                return false;

            auto receipt = rider.GetQuestCancellationReceipt(QuestFor(rider));
            if (!receipt || receipt->load(std::memory_order_acquire) ||
                !rider.TeleportTo(_map.GetId(), &DeckLanding) || !rider.IsBeingTeleportedNear())
                return false;

            _transfers.insert_or_assign(rider.GetGUID(), std::move(receipt));
            return true;
        }

        bool FinishTransfer(Player& rider)
        {
            auto transfer = _transfers.find(rider.GetGUID());
            if (transfer == _transfers.end() || rider.HasPendingTeleport())
                return false;

            auto receipt = std::move(transfer->second);
            _transfers.erase(transfer);
            auto* scenario = GetWeaponStep();
            if (!scenario || !IsEligible(rider) || !StillAccepted(rider, receipt) ||
                rider.GetExactDist(&DeckLanding) > 1.f)
                return false;

            _boarded.insert_or_assign(rider.GetGUID(), std::move(receipt));
            scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, ReachBattleshipEvent, 1, 0, &rider, &rider);
            return true;
        }

        void OnDeath(Creature& actor, Unit* killer)
        {
            auto* scenario = GetWeaponStep();
            auto* player = EligibleKiller(killer);
            if (!scenario || !player || actor.GetMap() != &_map || actor.IsAlive() ||
                !IsEligible(*player) || !player->InSamePhase(&actor) || !player->IsWithinDistInMap(&actor, 100.f))
                return;

            if (!IsBoarded(*player))
                return;

            if (actor.GetGUID() == _fighter && _landed && !_defeated)
            {
                _defeated = true;
                scenario->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, DefeatMachinistEvent, 1, 0, &actor, player);
                if (auto* guide = _map.GetCreature(_guide); guide && guide->IsAlive())
                {
                    guide->SetHomePosition(GuideOnDeck);
                    guide->NearTeleportTo(GuideOnDeck);
                }
                return;
            }

            auto guard = std::find(_guards.begin(), _guards.end(), actor.GetGUID());
            if (guard != _guards.end())
                _guardDeaths.set(guard - _guards.begin());
        }

        TempSummon* TryLaunchMachinist()
        {
            if (_fighter || !_guardDeaths.all() || !GetWeaponStep())
                return nullptr;

            auto* cannon = _map.GetCreature(_cannon);
            auto* vehicle = cannon ? cannon->GetVehicleKit() : nullptr;
            auto* passenger = vehicle ? vehicle->GetPassenger(0) : nullptr;
            if (!cannon || cannon->GetEntry() != CannonEntry || !passenger || !passenger->IsAlive() ||
                passenger->GetEntry() != MachinistEntry || !passenger->HasUnitTypeMask(UNIT_MASK_ACCESSORY))
                return nullptr;

            auto* fighter = cannon->SummonCreature(MachinistEntry, passenger->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60000);
            if (!fighter)
                return nullptr;

            fighter->SetFlag(UNIT_FIELD_FLAGS, LockedFlags);
            fighter->SetReactState(REACT_PASSIVE);
            _fighter = fighter->GetGUID();
            passenger->ExitVehicle();
            fighter->SetHomePosition(MachinistLanding);
            fighter->GetMotionMaster()->MoveJump(MachinistLanding.GetPositionX(), MachinistLanding.GetPositionY(),
                MachinistLanding.GetPositionZ(), 14.f, 8.f);
            return fighter;
        }

        bool FinishJump(Creature& fighter)
        {
            if (_landed || fighter.GetGUID() != _fighter || fighter.GetMap() != &_map || !fighter.IsAlive() ||
                !GetWeaponStep() || !fighter.movespline->Finalized() || fighter.GetExactDist(&MachinistLanding) > 1.f)
                return false;

            _landed = true;
            fighter.RemoveFlag(UNIT_FIELD_FLAGS, LockedFlags);
            fighter.SetReactState(REACT_AGGRESSIVE);
            return true;
        }

    private:
        static Player* EligibleKiller(Unit* killer)
        {
            if (!killer)
                return nullptr;
            if (auto* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
                return player;

            auto* bomb = killer->ToTempSummon();
            if (!bomb || bomb->GetEntry() != PlayerBombEntry ||
                bomb->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != PlayerBombSummon)
                return nullptr;
            auto* summoner = bomb->GetSummoner();
            return summoner ? summoner->ToPlayer() : nullptr;
        }

        static uint32 QuestFor(Player const& player)
        {
            return player.GetTeam() == HORDE ? 33731 : 34099;
        }

        bool StillAccepted(Player& player, std::shared_ptr<QuestCancellationReceipt const> const& receipt) const
        {
            return receipt && !receipt->load(std::memory_order_acquire) && receipt == player.GetQuestCancellationReceipt(QuestFor(player));
        }

        bool IsEligible(Player& player) const
        {
            return player.IsInWorld() && player.GetMap() == &_map && player.IsAlive() && player.CanContact() &&
                !player.IsSpectator() && ShattrathIronStarSteering::HasBattleQuest(player);
        }

        Scenario* GetWeaponStep() const
        {
            if (_map.GetId() != ShattrathIronStarSteering::MapId)
                return nullptr;
            auto* scenario = sScenarioMgr->GetScenario(_map.GetInstanceId());
            return scenario && scenario->GetScenarioId() == ShattrathIronStarSteering::ScenarioId &&
                scenario->GetCurrentStep() == WeaponStep ? scenario : nullptr;
        }

        Map& _map;
        ObjectGuid _guide;
        ObjectGuid _cannon;
        ObjectGuid _fighter;
        std::array<ObjectGuid, 6> _guards{};
        std::bitset<6> _guardDeaths;
        std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> _transfers;
        std::unordered_map<ObjectGuid, std::shared_ptr<QuestCancellationReceipt const>> _boarded;
        bool _landed = false;
        bool _defeated = false;
    };
}
