#include "AlabasCoins.h"
#include "LootMgr.h"
#include "Map.h"
#include "Player.h"
#include "Random.h"
#include <algorithm>
#include <array>

namespace AlabasCoins
{
namespace
{
constexpr std::array<Reward, 21> Rewards{{
    {151146, 5, 1, 0}, {151147, 10, 1, 0}, {151148, 20, 1, 0}, {151149, 30, 1, 0},
    {151150, 40, 1, 0}, {151151, 50, 1, 0}, {151152, 60, 1, 0}, {151153, 70, 1, 0},
    {151154, 80, 1, 0}, {151155, 90, 1, 0}, {151156, 100, 1, 0}, {151157, 200, 1, 0},
    {151115, 250, 2, 248012}, {151158, 400, 2, 248014}, {151159, 600, 2, 248018},
    {151160, 800, 2, 248015}, {151161, 1000, 2, 248017}, {151162, 2500, 2, 248013},
    {151163, 5000, 2, 248016}, {151164, 10000, 2, 0}, {151165, 20000, 2, 0}
}};
}

Reward const* FindReward(uint32 item)
{
    auto const reward = std::find_if(Rewards.begin(), Rewards.end(), [item](Reward const& row) { return row.Item == item; });
    return reward != Rewards.end() ? &*reward : nullptr;
}

uint8 LampTier(Player const& player)
{
    if (player.getClass() != CLASS_ROGUE || player.getLevel() < 100 || !player.GetMap() ||
        player.GetMap()->GetEntry()->ExpansionID != EXPANSION_LEGION || !player.GetQuestRewardStatus(47605))
        return 0;

    uint32 const basic = player.GetItemCount(151131, false);
    uint32 const shining = player.GetItemCount(151143, false);
    uint32 const gleaming = player.GetItemCount(151144, false);
    if (basic + shining + gleaming != 1)
        return 0;
    if (gleaming)
        return player.GetQuestRewardStatus(TreasureQuest) ? 3 : 0;
    if (shining)
        return player.GetQuestRewardStatus(47606) ? 2 : 0;
    return 1;
}

void FilterPocketLoot(Loot& loot, Player const& player)
{
    auto const tier = LampTier(player);
    std::vector<LootItem*> candidates;
    for (auto& item : loot.items)
        if (auto const* reward = FindReward(item.item.ItemID))
        {
            if (tier >= reward->RequiredTier)
                candidates.push_back(&item);
            else
                item.count = 0;
        }

    if (!candidates.empty())
    {
        std::rotate(candidates.begin(), candidates.begin() + urand(0, uint32(candidates.size() - 1)), candidates.end());
        uint32 remaining = 1u << (tier - 1);
        for (auto* item : candidates)
        {
            item->count = std::min(item->count, remaining);
            remaining -= item->count;
        }
    }

    loot.items.erase(std::remove_if(loot.items.begin(), loot.items.end(), [&loot](LootItem const& item)
    {
        if (item.count || !FindReward(item.item.ItemID))
            return false;
        // FillLoot has not attached conditional and free-for-all slots yet.
        if (item.conditions.empty() && !item.freeforall && item.type == LOOT_ITEM_TYPE_ITEM)
            --loot.unlootedCount;
        return true;
    }), loot.items.end());
}
}
