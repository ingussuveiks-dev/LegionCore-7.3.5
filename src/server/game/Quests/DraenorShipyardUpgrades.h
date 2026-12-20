#pragma once

#include "Player.h"

namespace DraenorShipyardUpgrades
{
struct Upgrade
{
    uint32 Quest;
    uint32 PreviousQuest;
    uint32 CriteriaTree;
    uint32 RequiredVictories;
    uint32 RewardSpell;
    uint8 Level;
};

constexpr Upgrade AllianceFleet{39067, 39665, 43930, 15, 187787, 2};
constexpr Upgrade AllianceDomination{39068, 39067, 45233, 25, 187788, 3};
constexpr Upgrade HordeFleet{39245, 39676, 43998, 15, 187787, 2};
constexpr Upgrade HordeDomination{39246, 39245, 43928, 25, 187788, 3};
constexpr uint32 TreasureMissionType = 40;
constexpr uint32 CommandOfTheSeas = 39057, DocksUpgraded = 96725;

inline Upgrade const& ForLevel(Player const& player, uint8 level)
{
    if (player.GetTeamId() == TEAM_HORDE)
        return level == 3 ? HordeDomination : HordeFleet;
    return level == 3 ? AllianceDomination : AllianceFleet;
}

constexpr bool IsQuest(uint32 quest)
{
    return quest == AllianceFleet.Quest || quest == AllianceDomination.Quest ||
        quest == HordeFleet.Quest || quest == HordeDomination.Quest;
}

constexpr bool IsCriteriaTree(uint32 tree)
{
    return tree == AllianceFleet.CriteriaTree || tree == AllianceDomination.CriteriaTree ||
        tree == HordeFleet.CriteriaTree || tree == HordeDomination.CriteriaTree;
}

inline Upgrade const* ForQuest(Player const& player, uint32 quest)
{
    auto const& fleet = ForLevel(player, 2);
    if (quest == fleet.Quest)
        return &fleet;
    auto const& domination = ForLevel(player, 3);
    return quest == domination.Quest ? &domination : nullptr;
}

constexpr bool CountsForUpgrade(uint32 navalMissionType)
{
    return (navalMissionType >= 37 && navalMissionType <= 42) ||
        (navalMissionType >= 47 && navalMissionType <= 50);
}
}
