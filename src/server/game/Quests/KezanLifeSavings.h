#ifndef KEZAN_LIFE_SAVINGS_H
#define KEZAN_LIFE_SAVINGS_H

#include "Define.h"

class GameObject;
class Player;
class WorldObject;

namespace KezanLifeSavings
{
constexpr uint32 MapId = 648, Quest = 14126, Savings = 49866;
constexpr uint32 Gallywix = 35222, GallywixOnYacht = 189977;
constexpr uint32 Mortar = 207355, MortarSpawn = 101187, MortarCover = 92629, MortarJump = 92633;
constexpr uint32 Ladder = 201791, LadderSpawn = 223113, LadderCover = 70389, LadderJump = 70390;
constexpr uint32 HotRod = 34840, HotRodSummon = 66393;
constexpr uint32 RewardSpell = 91847, Movie = 22, Travel = 74100, ArrivalArea = 4721;

bool IsYachtReceiver(WorldObject const* receiver);
bool CanBoard(Player const& player, GameObject const& source);
bool CanDepart(Player const& player);
bool MovieStarting(Player& player, uint32 movie);
void MovieCompleted(Player& player);
void ResumeDeparture(Player& player);
}

#endif
