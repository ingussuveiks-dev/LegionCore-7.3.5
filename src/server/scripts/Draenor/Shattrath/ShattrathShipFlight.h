#pragma once

#include "MoveSpline.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ShattrathShipFlightMovement.h"
#include <array>
#include <span>

namespace ShattrathShipFlight
{
    enum class Ship { Outer, Flagship };

    // Both routes clear the extracted ship geometry before descending onto the deck.
    // Their intermediate points are reconstructed from the visible approaches.
    inline std::array<G3D::Vector3, 7> const OuterApproach{{
        {3612.f, 3051.f, 12.f}, {3655.f, 3020.f, 23.f}, {3716.f, 2970.f, 28.f},
        {3782.f, 2914.f, 31.f}, {3846.f, 2861.f, 32.f}, {3890.f, 2852.f, 29.f},
        {3912.f, 2858.f, 24.f}
    }};
    inline std::array<G3D::Vector3, 6> const FlagshipApproach{{
        {3906.f, 2947.f, 24.f}, {3870.f, 2967.f, 31.f}, {3822.f, 2991.f, 32.f},
        {3778.f, 3022.f, 32.f}, {3731.f, 3053.f, 28.f}, {3696.30f, 3076.92f, 23.f}
    }};

    class Transfers
    {
    public:
        using Receipt = std::shared_ptr<QuestCancellationReceipt const>;

        Transfers(Ship ship, Position const& landing) : _ship(ship), _landing(landing) { }

        bool CanBegin(Player& player) const
        {
            return _flights.find(player.GetGUID()) == _flights.end() && player.GetUnitBeingMoved() == &player &&
                player.movespline->Finalized() && !player.HasPendingTeleport() && !player.GetVehicle() && !player.GetTransport() &&
                !player.IsMovementPreventedByCasting() && !player.HasUnitState(UNIT_STATE_NOT_MOVE | UNIT_STATE_CONTROLLED) &&
                !player.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL) &&
                !player.HasAura(OuterDisplacement) && !player.HasAura(FlagshipDisplacement);
        }

        bool Begin(Player& player, uint32 quest)
        {
            if (!CanBegin(player) || player.GetMapId() != MapId)
                return false;
            auto receipt = player.GetQuestCancellationReceipt(quest);
            if (!receipt || receipt->load(std::memory_order_acquire))
                return false;

            Position const departure = player.GetPosition();
            std::span<G3D::Vector3 const> const approach = _ship == Ship::Outer ?
                std::span<G3D::Vector3 const>(OuterApproach) : std::span<G3D::Vector3 const>(FlagshipApproach);
            Movement::PointsArray path{{departure.GetPositionX(), departure.GetPositionY(), departure.GetPositionZ()}};
            path.insert(path.end(), approach.begin(), approach.end());
            path.emplace_back(_landing.GetPositionX(), _landing.GetPositionY(), _landing.GetPositionZ());

            // These native auras transform the player and protect the cast from combat.
            if (!player.AddAura(Aura(), &player) || !player.HasAura(Aura(), player.GetGUID()))
                return false;
            player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL);
            player.SetClientControl(&player, false);

            Movement::MoveSplineInit spline(player);
            spline.MovebyPath(path);
            spline.SetFly();
            spline.SetUncompressed();
            // The WoD recording reaches the outer deck in about sixteen seconds and the flagship in seven.
            spline.SetVelocity(_ship == Ship::Outer ? 24.f : 36.f);
            spline.SetFacing(_landing.GetOrientation());
            int32 const duration = spline.Launch();
            if (duration <= 0)
            {
                Release(player);
                return false;
            }
            _flights.emplace(player.GetGUID(), Flight{departure, std::move(receipt), quest, player.movespline->GetId(), uint32(duration) + 2500});
            return true;
        }

        Receipt Update(Player& player, uint32 diff)
        {
            auto flight = _flights.find(player.GetGUID());
            if (flight == _flights.end())
                return {};
            auto& state = flight->second;
            bool const accepted = !state.Accepted->load(std::memory_order_acquire) &&
                state.Accepted == player.GetQuestCancellationReceipt(state.Quest);
            if (!accepted || !player.IsAlive() || player.GetUnitBeingMoved() != &player ||
                !player.HasAura(Aura(), player.GetGUID()) || diff >= state.Remaining)
            {
                Cancel(player, true);
                return {};
            }
            state.Remaining -= diff;

            if (state.LandingPending)
            {
                if (player.HasPendingTeleport())
                    return {};
                Receipt receipt;
                if (player.GetExactDist(&_landing) <= 1.f)
                    receipt = state.Accepted;
                Cancel(player, !receipt);
                return receipt;
            }

            if (player.HasPendingTeleport() || player.movespline->GetId() != state.SplineId)
            {
                Cancel(player, true);
                return {};
            }
            if (!player.movespline->Finalized())
                return {};

            if (player.movespline->GetTimePassed() != player.movespline->Duration() || player.GetExactDist(&_landing) > 1.f ||
                !player.TeleportTo(MapId, &_landing) || !player.IsBeingTeleportedNear())
            {
                Cancel(player, true);
                return {};
            }
            state.LandingPending = true;
            state.Remaining = 8000;
            return {};
        }

        void Cancel(Player& player, bool returnToDeparture, bool loggingOut = false)
        {
            auto flight = _flights.find(player.GetGUID());
            if (flight == _flights.end())
                return;
            auto const state = std::move(flight->second);
            _flights.erase(flight);

            if (player.movespline->GetId() == state.SplineId && !player.movespline->Finalized())
                Movement::MoveSplineInit(player).Stop();

            bool const ownsPendingLanding = state.LandingPending && player.IsBeingTeleportedNear() &&
                player.GetTeleportDest().GetExactDist(&_landing) < 0.1f;
            if (returnToDeparture && player.IsAlive() && player.IsInWorld() && player.GetMapId() == MapId &&
                (!player.HasPendingTeleport() || ownsPendingLanding) && player.GetUnitBeingMoved() == &player)
            {
                if (loggingOut)
                {
                    if (ownsPendingLanding)
                        player.SetSemaphoreTeleportNear(false);
                    auto const& start = state.Departure;
                    player.GetMap()->PlayerRelocation(&player, start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation());
                    player.SetFallInformation(0, start.GetPositionZ());
                }
                else
                    player.TeleportTo(MapId, &state.Departure);
            }
            Release(player);
        }

    private:
        struct Flight
        {
            Position Departure;
            Receipt Accepted;
            uint32 Quest;
            uint32 SplineId;
            uint32 Remaining;
            bool LandingPending = false;
        };

        uint32 Aura() const { return _ship == Ship::Outer ? OuterDisplacement : FlagshipDisplacement; }

        void Release(Player& player) const
        {
            player.RemoveAurasDueToSpell(Aura(), player.GetGUID());
            player.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL);
            if (player.GetUnitBeingMoved() == &player)
                player.SetClientControl(&player, true);
        }

        Ship _ship;
        Position const& _landing;
        std::unordered_map<ObjectGuid, Flight> _flights;
    };
}
