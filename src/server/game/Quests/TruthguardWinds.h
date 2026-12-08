#ifndef LEGIONCORE_TRUTHGUARD_WINDS_H
#define LEGIONCORE_TRUTHGUARD_WINDS_H

#include "Position.h"

namespace TruthguardWinds
{
constexpr uint32 Map = 1495;
constexpr uint32 Scenario = 1082;
constexpr uint32 Phase = 6383;
constexpr uint32 Emitter = 64367;
constexpr uint64 Source = 382200;
constexpr uint32 SpiritWinds = 210880;
constexpr uint32 FierceWinds = 210975;
constexpr uint32 Tornado = 106432;
constexpr float Floor = -28.978f;

// Map 1495's collision surface marks the foot of the stairs. Face the floor
// kit perpendicular to that edge and use the edge for the force boundary.
constexpr float FirstStepX = 4828.64f;
constexpr float FirstStepY = 259.65f;
constexpr float ForwardX = -0.190869f;
constexpr float ForwardY = -0.981615f;
constexpr float Facing = 4.520341f;
constexpr float Front = 51.64349f;
constexpr float OriginX = FirstStepX - Front * ForwardX;
constexpr float OriginY = FirstStepY - Front * ForwardY;

// Turtle_Zone_Wind spans 18.78 yards from its center along either model axis.
// The native Fierce Winds visual attachment is rendered at half scale.
constexpr float TornadoVisualHalfWidth = 9.4f;

inline Position VisualOrigin()
{
    // The visible texture fades before the model's outer vertices. Align the
    // visible edge with the end of the wind corridor at the foot of the stairs.
    constexpr float transparentEdge = 4.5f;
    // At floor height, the lowest 0.5-yard attachment clears the center stone,
    // which reaches 0.48 yards above the surrounding floor.
    return {OriginX + transparentEdge * ForwardX, OriginY + transparentEdge * ForwardY, Floor, Facing};
}

inline float Along(float x, float y)
{
    return (x - OriginX) * ForwardX + (y - OriginY) * ForwardY;
}

inline bool InCorridor(Position const& position)
{
    float const x = position.GetPositionX();
    float const y = position.GetPositionY();
    float const along = Along(x, y);
    float const across = (y - OriginY) * ForwardX - (x - OriginX) * ForwardY;
    float const z = position.GetPositionZ();
    // Restrict the wind to the one visible assembly and to the tomb floor.
    // The outermost model attachments extend four yards sideways near the stairs.
    float const sideOffset = along >= 18.27f ? 4.0f : along >= 8.27f ? 3.0f : 0.0f;
    return along >= -16.73f && along <= Front &&
        across >= -21.41f - sideOffset && across <= 15.66f + sideOffset &&
        z >= Floor - 0.75f && z <= Floor + 2.25f;
}

inline Position LastTornadoCenter(Position const& nativeEnd)
{
    // Keep the edge of the visible tornado by the first step.
    float const trim = Along(nativeEnd.GetPositionX(), nativeEnd.GetPositionY()) - Front + TornadoVisualHalfWidth;
    return {nativeEnd.GetPositionX() - trim * ForwardX, nativeEnd.GetPositionY() - trim * ForwardY, Floor + 0.01f};
}
}

#endif
