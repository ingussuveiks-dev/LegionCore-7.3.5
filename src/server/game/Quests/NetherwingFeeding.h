#ifndef NETHERWING_FEEDING_H
#define NETHERWING_FEEDING_H

#include "GameObject.h"
#include "Item.h"
#include "Player.h"

namespace NetherwingFeeding
{
    constexpr uint32 MapId = 530;
    constexpr uint32 Quest = 10804;
    constexpr uint32 Place = 38439;
    constexpr uint32 ItemEntry = 31372;
    constexpr uint32 Food = 185155;
    constexpr uint32 Drake = 21648;
    constexpr uint32 Credit = 22131;

    inline bool CanFeed(Player const* player)
    {
        return player && player->IsAlive() && player->GetMapId() == MapId &&
            player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
    }

    inline bool CanPlace(Player const* player, Item const* item)
    {
        if (!CanFeed(player) || !item || item->GetEntry() != ItemEntry || item->GetOwnerGUID() != player->GetGUID() ||
            !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()))
            return false;

        GameObject const* previous = player->GetGameObject(Place);
        return !previous || previous->IsQuestObjectExpired() || !previous->GetCustomData();
    }
}

#endif
