#pragma once

#include "Define.h"

class Creature;
class Player;

namespace DraenorNavalEquipment
{
constexpr uint32 BlueprintObject = 243938, BlueprintItem = 128274, MeetCredit = 96582;
constexpr uint32 MeetText = 98453, VendorText = 95559;

struct EquipmentTutorial
{
    uint32 Quest, Specialist, SpecialistSpawn;
    float BlueprintX, BlueprintY, BlueprintZ;
};

constexpr EquipmentTutorial Alliance{39666, 93812, 25394139, 2165.0f, 327.0f, 1.48f};
constexpr EquipmentTutorial Horde{39675, 94801, 25394140, 5309.0f, 5156.0f, 6.51f};

constexpr bool IsQuest(uint32 quest)
{
    return quest == Alliance.Quest || quest == Horde.Quest;
}

EquipmentTutorial const& ForPlayer(Player const& player);
bool IsSpecialist(Player const& player, Creature const& creature, uint32 quest);
}
