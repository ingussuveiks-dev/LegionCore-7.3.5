#pragma once

class GameObject;
class Player;

namespace QuestLootChest
{
    bool IsEyeHolder(GameObject const& object);
    bool IsBlackMarketShipment(GameObject const& object);
    bool IsUnavailable(GameObject const& object, Player* player);
}
