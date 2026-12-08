#pragma once

#include "ObjectGuid.h"

class Creature;
class Player;

namespace BlackMarketeering
{
    bool IsRepresentative(Creature const& creature);
    bool CanSeeRepresentative(Player const& viewer, Creature const& creature);
    Creature* FindAuctioneer(Player& player, ObjectGuid guid, bool allowView);
}
