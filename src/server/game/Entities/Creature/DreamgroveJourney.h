#ifndef TRINITY_DREAMGROVE_JOURNEY_H
#define TRINITY_DREAMGROVE_JOURNEY_H

#include "Define.h"

namespace DreamgroveJourney
{
constexpr uint32 QuestId = 40645;
constexpr uint32 Dreamway = 1540;
constexpr uint32 EscortGuide = 103489;
constexpr uint32 SummonEscortGuide = 204836;
constexpr uint32 NightmareBlight = 103246;
constexpr uint32 Echo = 101091;
constexpr uint32 Growth = 103240;
constexpr uint32 Screecher = 103742;

inline bool IsNightmareActor(uint32 entry)
{
    return entry == NightmareBlight || entry == Echo || entry == Growth || entry == Screecher;
}
}

#endif
