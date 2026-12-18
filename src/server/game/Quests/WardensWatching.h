#ifndef WardensWatching_h_
#define WardensWatching_h_

#include "Define.h"

class Creature;
class GameObject;
class Player;
class Unit;

namespace WardensWatching
{
constexpr uint32 MapId = 861;
constexpr uint32 QuestId = 29192;
constexpr uint32 WardenEntry = 52804;
constexpr uint32 Credit = 52815;
constexpr uint32 SummonWarden = 97561;
constexpr uint32 WardenProperties = 713;
constexpr uint32 SetTrap = 97564;
constexpr uint32 Trap = 208440;
constexpr uint32 TrapRoot = 97565;
constexpr uint32 Chains = 97586;
constexpr float TrapRadius = 3.0f;
constexpr uint32 CaptureHealth = 50;

inline bool IsDruid(uint32 entry)
{
    return entry == 52871 || entry == 52872 || entry == 52936;
}

Player* GetOwner(Unit const* warden);
Creature* GetTrapVictim(GameObject const& trap);
}

#endif
