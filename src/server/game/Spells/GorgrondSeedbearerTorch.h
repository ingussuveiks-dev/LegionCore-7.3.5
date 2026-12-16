#ifndef GORGROND_SEEDBEARER_TORCH_H
#define GORGROND_SEEDBEARER_TORCH_H

#include "Define.h"

class Creature;
class Player;
class Unit;

namespace GorgrondSeedbearerTorch
{
constexpr uint32 Torch = 114967;
constexpr uint32 ThrowTorch = 169216;
constexpr uint32 BurnCorpse = 167108;

uint32 ActiveQuest(Player const* player);
Creature* FindCorpse(Player const* player, Unit* target);
}

#endif
