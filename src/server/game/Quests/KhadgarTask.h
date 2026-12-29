#ifndef KHADGAR_TASK_H
#define KHADGAR_TASK_H

#include "Define.h"

class Player;
class GameObject;

namespace KhadgarTask
{
constexpr uint32 AllianceScene = 825;
constexpr uint32 HordeScene = 876;
constexpr uint32 ScryingQuest = 35994;
constexpr uint32 ScryingScene = 840;
constexpr uint32 ScryingCredit = 84690;
constexpr uint32 UpgradeScene = 841;
constexpr uint32 ReturnToTower = 84792;
constexpr uint32 UpgradeComplete = 84794;
constexpr uint32 SecondScryingScene = 845;
constexpr uint32 SecondScryingQuest = 36005;
constexpr uint32 SecondScryingCredit = 84931;
constexpr uint32 SecondScryingCleanup = 169746;
constexpr uint32 HunterHunted = 36006;
constexpr uint32 KirinTorQuest = 36007;
constexpr uint32 KirinTorScene = 853;
constexpr uint32 KirinTorCredit = 85198;
constexpr uint32 UnbrokenCircleQuest = 36016;
constexpr uint32 UnbrokenCircleScene = 857;
constexpr uint32 UnbrokenCircleCredit = 85406;
constexpr uint32 PrisonerQuest = 36017;
constexpr uint32 PrisonerScene = 858;
constexpr uint32 PrisonerCredit = 85444;
constexpr uint32 OrbQuest = 37834;
constexpr uint32 DenDiscovered = 90464;
constexpr uint32 DenOrb = 240124;
constexpr uint32 DenOrbSpawn = 25800024;
constexpr uint32 BreakingBadnessQuest = 37836;
constexpr uint32 BreakingBadnessScene = 950;
constexpr uint32 BreakingBadnessCredit = 90465;
constexpr uint32 Cordana = 83929;
constexpr uint32 TowerMap = 1116;

TC_GAME_API bool CanMeetCordana(Player const& player);
TC_GAME_API bool HasUpgradeObjectives(Player const& player);
TC_GAME_API bool HasUnbrokenCirclePrerequisites(Player const& player);
TC_GAME_API bool HasPrisonerPrerequisites(Player const& player);
TC_GAME_API bool IsDenOrb(GameObject const& object);

constexpr bool RequiresPlaybackCompletion(uint32 scene)
{
    return scene == AllianceScene || scene == HordeScene || scene == ScryingScene || scene == UpgradeScene ||
        scene == SecondScryingScene || scene == KirinTorScene || scene == UnbrokenCircleScene || scene == PrisonerScene || scene == BreakingBadnessScene;
}
}

namespace HunterHunted
{
constexpr uint32 Quest = KhadgarTask::HunterHunted;
constexpr uint32 FindTrail = 84938, TrackGarona = 84939, CornerGarona = 84940, DefeatGarona = 84941, CaptureGarona = 84942;

TC_GAME_API bool HasAllObjectives(Player const& player);
}

#endif
