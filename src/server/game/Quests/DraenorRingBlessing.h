#pragma once

#include "Define.h"

namespace DraenorRingBlessing
{
constexpr uint32 MapId = 1116;
constexpr uint32 LightBeWithYou = 37839;
constexpr uint32 DraenorsBlessing = 37840;
constexpr uint32 DarknessIncarnate = 39004;
constexpr uint32 BlessingCredit = 94087;
constexpr uint32 Acknowledged = 1;
constexpr uint32 Kneel = 186573;
constexpr uint32 KaraborKhadgarSpawn = 25394254;

struct Route
{
    uint32 Quest;
    uint32 Speaker, SpeakerSpawn, Receiver, ReceiverSpawn;
    uint32 CrowdSpell, CrowdScene, CrowdPackage;
    uint32 RitualSpell, RitualScene, RitualPackage, FinishSpell, BlessingSpell, ReadyText;
};

constexpr Route Alliance{LightBeWithYou, 91913, 25394251, 91913, 25394251,
    186525, 1003, 1408, 186555, 1004, 1409, 186593, 186708, 95896};
constexpr Route Horde{DraenorsBlessing, 82070, 25394252, 92213, 25394253,
    186782, 1006, 1412, 186809, 1007, 1413, 186787, 186756, 96070};

constexpr Route const* ForQuest(uint32 quest)
{
    if (quest == LightBeWithYou)
        return &Alliance;
    if (quest == DraenorsBlessing)
        return &Horde;
    return nullptr;
}

constexpr bool IsRitualScene(uint32 scene)
{
    return scene == Alliance.RitualScene || scene == Horde.RitualScene;
}
}
