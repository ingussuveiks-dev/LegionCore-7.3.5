#ifndef KHADGAR_TASK_H
#define KHADGAR_TASK_H

#include "Define.h"

namespace KhadgarTask
{
constexpr uint32 AllianceScene = 825;
constexpr uint32 HordeScene = 876;
constexpr uint32 ScryingScene = 840;
constexpr uint32 UpgradeScene = 841;

constexpr bool RequiresPlaybackCompletion(uint32 scene)
{
    return scene == AllianceScene || scene == HordeScene || scene == ScryingScene || scene == UpgradeScene;
}
}

#endif
