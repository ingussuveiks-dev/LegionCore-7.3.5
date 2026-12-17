#ifndef LEGIONCORE_TOTAL_WAR_H
#define LEGIONCORE_TOTAL_WAR_H

#include "Define.h"

class GameObject;
class Player;

namespace TotalWar
{
constexpr uint32 Keg = 206195;
constexpr uint32 Smash = 86855;
constexpr uint32 BreakKeg = 86872;
constexpr uint32 MissingCreditSpell = 86871;
constexpr uint32 Credit = 46551;

uint32 ActiveQuest(Player const* player);
bool CanSmash(GameObject const* keg, Player const* player);
}

#endif
