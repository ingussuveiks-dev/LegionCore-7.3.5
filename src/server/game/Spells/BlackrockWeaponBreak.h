#ifndef BLACKROCK_WEAPON_BREAK_H
#define BLACKROCK_WEAPON_BREAK_H

#include "Define.h"

class GameObject;
class Player;

namespace BlackrockWeaponBreak
{
constexpr uint32 Spell = 90332;
constexpr uint32 Weapon = 64313;

uint32 ActiveQuest(Player const* player);
bool IsAnvil(GameObject const& object);
}

#endif
