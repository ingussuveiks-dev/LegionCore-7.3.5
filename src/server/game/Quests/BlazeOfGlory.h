#ifndef TRINITY_BLAZE_OF_GLORY_H
#define TRINITY_BLAZE_OF_GLORY_H

#include "Position.h"
#include <array>

namespace BlazeOfGlory
{
constexpr uint32 MapId = 1265, Area = 7041, QuestId = 34422, Credit = 81760;
constexpr uint32 WesternHutArea = 7038;
constexpr uint32 HoldoutScene = 770, TrailScene = 771, TrailAura = 164611, TorchBar = 165991, Inferno = 165988;
constexpr int8 HutSaveSlot = 127; // Server-only field for this quest, outside its native storage slots.
inline std::array<Position, 12> const Huts = {{
    {3868.43359f, -2528.57812f, 70.916f, 0.0f},
    {3843.52246f, -2514.01611f, 70.445f, 0.0f},
    {3828.47827f, -2535.94336f, 70.293f, 0.0f},
    {3757.28833f, -2577.18408f, 62.871f, 0.0f},
    {3932.47949f, -2642.95117f, 59.639f, 0.0f},
    {3936.78638f, -2671.04248f, 59.854f, 0.0f},
    {3956.86279f, -2680.87158f, 60.014f, 0.0f},
    {3988.88574f, -2680.49023f, 50.846f, 0.0f},
    {4007.76562f, -2678.39575f, 51.153f, 0.0f},
    {4019.35889f, -2582.479f, 57.049f, 0.0f},
    {4038.10132f, -2575.72559f, 57.215f, 0.0f},
    {4056.23877f, -2582.73633f, 57.021f, 0.0f}
}};
constexpr uint16 AllHuts = (1u << std::tuple_size_v<decltype(Huts)>) - 1;
}

#endif
