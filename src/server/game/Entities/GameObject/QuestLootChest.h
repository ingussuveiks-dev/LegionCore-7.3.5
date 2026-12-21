#pragma once

#include "Define.h"

class GameObject;
class Player;

namespace QuestLootChest
{
    bool IsEyeHolder(GameObject const& object);
    bool IsBlackMarketShipment(GameObject const& object);
    bool IsUnavailable(GameObject const& object, Player* player);
}

namespace LivingIreThyme
{
    constexpr uint32 Quest = 14263;
    constexpr uint32 LegacyQuest = 14231;
    constexpr uint32 Item = 49082;
    constexpr uint32 Plant = 195587;
}
