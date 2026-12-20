#ifndef LEGION_TANAAN_INVASION_H
#define LEGION_TANAAN_INVASION_H

#include "Define.h"

class Creature;
class Player;

namespace TanaanInvasion
{
constexpr uint32 Map = 1464, LandingArea = 7514;
constexpr uint32 MeetCredit = 92213, ArrivalCredit = 90117;
constexpr uint32 DepartureGossip = 18490;
constexpr uint32 SceneRequested = 1, TransferAccepted = 2;
constexpr int8 SaveSlot = 127;

struct Route
{
    uint32 Quest, Captain, DockSpawn, ArrivalSpawn;
    uint32 MeetSpell, DepartureSpell, ArrivalSpell, DepartureScene, DeparturePackage;
};

constexpr Route Alliance{38435, 91913, 25394114, 11317729, 186011, 187403, 188712, 1012, 1441};
constexpr Route Horde{37889, 89822, 25394115, 11317730, 185994, 188862, 187413, 1032, 1444};

constexpr bool IsQuest(uint32 quest) { return quest == Alliance.Quest || quest == Horde.Quest; }
constexpr bool IsDepartureScene(uint32 scene) { return scene == Alliance.DepartureScene || scene == Horde.DepartureScene; }
Route const& For(Player const& player);
bool BeginDeparture(Player& player, Creature const& captain, uint32 menu, uint32 option);
bool CanCreditKhadgar(Player& player, Route const& route);
bool CanCreditArrival(Player& player, Route const& route);
bool CanReward(Player& player, uint32 quest);
void RegisterScripts();
}

#endif
