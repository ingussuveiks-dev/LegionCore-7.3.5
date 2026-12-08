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
constexpr float TornadoRadius = 3.5f;

// The front edge of the native floor kit lies 51.64 yards from its origin.
// Face it perpendicular to the line joining the three original tornado ends.
constexpr float ForwardX = -0.239912f;
constexpr float ForwardY = -0.970795f;
constexpr float Front = 51.64349f;
constexpr float OriginX = 4841.030f;
constexpr float OriginY = 311.615f;

inline Position VisualOrigin()
{
    // The broad floor meshes sit 0.5 yards above the source, plus mesh height.
    // Lowering by the raised front attachments buried the broad meshes in the floor.
    return {OriginX, OriginY, Floor - 0.4f, 4.470114f};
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
    // Stop the center before the last step so its contact radius ends at the floor edge.
    float const trim = Along(nativeEnd.GetPositionX(), nativeEnd.GetPositionY()) - Front + TornadoRadius;
    return {nativeEnd.GetPositionX() - trim * ForwardX, nativeEnd.GetPositionY() - trim * ForwardY, Floor + 0.01f};
}
}

#endif
