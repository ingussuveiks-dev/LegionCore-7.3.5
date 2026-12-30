#pragma once

#include "Define.h"

class Creature;
class Player;

namespace CookingTheBooks
{
constexpr uint32 MapId = 1116;
constexpr uint32 TowerArea = 7157;
constexpr uint32 Quest = 39003;
constexpr uint32 TravelCredit = 94052;
constexpr uint32 DeliveryCredit = 94053;
constexpr uint32 Cordana = 94054;
constexpr uint32 Tome = 94156;
constexpr uint32 Wrathion = 94123;
constexpr uint32 Felblind = 186481;
constexpr uint32 Retreat = 1;

bool CanReceiveConfrontation(Player const& player, Creature const* cordana);
}
