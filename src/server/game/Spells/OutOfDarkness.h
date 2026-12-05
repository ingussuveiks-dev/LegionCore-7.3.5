#ifndef LEGION_OUT_OF_DARKNESS_H
#define LEGION_OUT_OF_DARKNESS_H

#include "Define.h"

class Creature;
class Player;

namespace OutOfDarkness
{
constexpr uint32 Resurrection = 2006;
constexpr uint32 Quest = 41967;
constexpr uint32 Alora = 105649;

bool IsAloraCorpse(Creature const* target);
bool CanResurrectAlora(Player const* priest, Creature const* target);
}

#endif
