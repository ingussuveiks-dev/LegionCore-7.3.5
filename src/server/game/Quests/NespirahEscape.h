#ifndef LEGION_NESPIRAH_ESCAPE_H
#define LEGION_NESPIRAH_ESCAPE_H

#include "Define.h"

namespace NespirahEscape
{
constexpr uint32 AllianceQuest = 25922;
constexpr uint32 HordeQuest = 25996;
constexpr uint32 AllianceSeahorse = 41785;
constexpr uint32 HordeSeahorse = 41778;
constexpr uint32 SummonAllianceSeahorse = 77920;
constexpr uint32 SummonHordeSeahorse = 77915;
constexpr uint32 Launch = 77927;
constexpr uint32 MountInstruction = 86358;
constexpr uint32 Board = 77901;
constexpr uint32 Departure = 41776;
constexpr uint32 DepartureSpawn = 161779;
constexpr uint32 Erunak = 41788;
constexpr uint32 Voice = 41801;
constexpr uint32 CallForEscape = 77945;
constexpr uint32 SummonErunak = 77936;
constexpr uint32 SummonVoice = 77959;
constexpr uint32 SeahorseProperties = 161;
constexpr uint32 ConversationProperties = 492;

inline bool IsQuest(uint32 quest) { return quest == AllianceQuest || quest == HordeQuest; }
inline bool IsSeahorse(uint32 entry) { return entry == AllianceSeahorse || entry == HordeSeahorse; }
}

#endif
