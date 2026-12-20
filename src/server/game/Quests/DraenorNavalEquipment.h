#pragma once

#include "Define.h"

class Creature;
class Player;

namespace DraenorNavalEquipment
{
constexpr uint32 BlueprintObject = 243938, BlueprintItem = 128274, MeetCredit = 96582;
constexpr uint32 MeetText = 98453, VendorText = 95559;
constexpr uint32 BlastFurnaceItem = 127882, BlastFurnaceSpell = 188252, BlastFurnaceAbility = 269, InstallCredit = 96537;
constexpr uint32 RareEquipmentSlot = 299, EpicEquipmentSlot = 300;

struct EquipmentTutorial
{
    uint32 Quest, Specialist, SpecialistSpawn;
    float BlueprintX, BlueprintY, BlueprintZ;
    uint32 CommanderQuest, BlockadeMission, BlockadeTree;
};

constexpr EquipmentTutorial Alliance{39666, 93812, 25394139, 2165.0f, 327.0f, 1.48f, 39665, 729, 45333};
constexpr EquipmentTutorial Horde{39675, 94801, 25394140, 5309.0f, 5156.0f, 6.51f, 39676, 733, 45353};

constexpr bool IsQuest(uint32 quest)
{
    return quest == Alliance.Quest || quest == Horde.Quest;
}

constexpr bool IsCommanderQuest(uint32 quest)
{
    return quest == Alliance.CommanderQuest || quest == Horde.CommanderQuest;
}

constexpr bool IsBlockadeMission(uint32 mission)
{
    return mission == Alliance.BlockadeMission || mission == Horde.BlockadeMission;
}

EquipmentTutorial const& ForPlayer(Player const& player);
bool IsSpecialist(Player const& player, Creature const& creature, uint32 quest);
}
