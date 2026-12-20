#ifndef LEGIONCORE_MOSH_OGG_BOUNTY_H
#define LEGIONCORE_MOSH_OGG_BOUNTY_H

#include <array>
#include <cstdint>

class Creature;

namespace MoshOggBounty
{
constexpr std::uint32_t UniversalKey = 26400;
constexpr std::uint32_t SealedBounty = 58205;
constexpr std::uint32_t OpenedBounty = 58490;
constexpr std::uint32_t OpenBounty = 80277;
constexpr std::uint32_t Shredder = 4260;
constexpr std::uint32_t Sawblade = 43003;
constexpr std::array<std::uint32_t, 4> BountyQuests{26399, 26412, 26782, 26783};
constexpr std::array<std::uint32_t, 5> OpenedDeliveries{26435, 26821, 26824, 26825, 26826};

bool IsMillActor(Creature const* actor, std::uint32_t entry);
}

#endif
