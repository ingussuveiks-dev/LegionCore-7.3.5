#ifndef BLADEFURY_INFILTRATION_H
#define BLADEFURY_INFILTRATION_H

#include "Define.h"

class Creature;
class Player;

namespace BladefuryInfiltration
{
constexpr uint32 MapId = 1116, Compound = 7389, Quest = 37837, TravelQuest = 37964;
constexpr uint32 Khadgar = 90233, KhadgarSpawn = 25394103, Garona = 90138;
constexpr uint32 Cover = 179738, Movie = 270, Infiltrated = 90234, Intel = 239978, HidingSpot = 240010;
constexpr uint32 GaronaRecruit = 90237, GaronaRecruitSpawn = 25394106, GaronaRecruitQuest = 37838;
constexpr uint32 GaronaRecruitSpell = 180057, GaronaFollower = 466;
constexpr int32 MovieComplete = 1, MovieCanceled = 2;

constexpr bool IsGuard(uint32 entry)
{
    return entry == 85450 || (entry >= 85454 && entry <= 85460);
}

constexpr bool IsRecruiter(uint32 map, uint32 entry, uint64 spawn)
{
    return map == MapId && entry == GaronaRecruit && spawn == GaronaRecruitSpawn;
}

TC_GAME_API Creature* FindGuide(Player& player);
TC_GAME_API bool IsPrivateGuard(Creature const& creature);
TC_GAME_API void AcknowledgeMovie(Player& player, bool complete);
TC_GAME_API void RestoreGaronaRecruitment(Player& player);
}

#endif
