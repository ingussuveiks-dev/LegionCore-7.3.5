#pragma once

#include "Define.h"

class Player;
struct Loot;

namespace AlabasCoins
{
constexpr uint32 Currency = 1416;
constexpr uint32 TreasureQuest = 47607;

struct Reward
{
    uint32 Item;
    uint32 Coins;
    uint8 RequiredTier;
    uint32 QuestSpell;
};

Reward const* FindReward(uint32 item);
uint8 LampTier(Player const& player);
void FilterPocketLoot(Loot& loot, Player const& player);
}
