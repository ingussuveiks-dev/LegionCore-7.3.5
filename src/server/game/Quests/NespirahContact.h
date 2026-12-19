#ifndef LEGION_NESPIRAH_CONTACT_H
#define LEGION_NESPIRAH_CONTACT_H

#include "Define.h"

namespace NespirahContact
{
constexpr uint32 QuestId = 25900;
constexpr uint32 Duarn = 41531;
constexpr uint32 DuarnSpawn = 160680;
constexpr float DialogueRange = 18.f;
constexpr uint32 ObjectiveId = 9025900;
constexpr uint32 AllianceRitual = 25916;
constexpr uint32 HordeRitual = 25990;
constexpr uint32 AllianceRitualObjective = 9025916;
constexpr uint32 HordeRitualObjective = 9025990;
constexpr uint32 Voice = 41633;
constexpr uint32 SummonVoice = 77621;

inline bool IsRitualQuest(uint32 questId) { return questId == AllianceRitual || questId == HordeRitual; }
inline bool IsDialogueQuest(uint32 questId) { return questId == QuestId || IsRitualQuest(questId); }
}

#endif
