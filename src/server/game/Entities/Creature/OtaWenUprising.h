#ifndef LEGIONCORE_OTA_WEN_UPRISING_H
#define LEGIONCORE_OTA_WEN_UPRISING_H

#include "Creature.h"
#include "Player.h"

namespace OtaWenUprising
{
constexpr uint32 QuestId = 26482;
constexpr uint32 Rod = 46781;
constexpr uint32 Disguise = 65752;
constexpr uint32 Reveal = 65756;
constexpr uint32 Signal = 65757;
constexpr uint32 Hidden = 65758;
constexpr uint32 Ota = 34618;
constexpr uint32 OtaSpawn = 112437;
constexpr uint32 Rebel = 34620;
constexpr uint32 Defender = 34621;
constexpr uint32 Credit = 43105;
constexpr uint32 SummonProperties = 64;
constexpr int32 Duration = 25000;

inline bool CanSpeak(Player const& player, Creature const& ota)
{
    return ota.GetEntry() == Ota && ota.GetDBTableGUIDLow() == OtaSpawn && ota.GetMapId() == 1 &&
        ota.GetZoneId() == 331 && ota.IsAlive() && player.IsAlive() && player.GetTeam() == ALLIANCE &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Rod, 1) &&
        player.HasAura(Disguise) && player.IsWithinDistInMap(&ota, INTERACTION_DISTANCE) && player.InSamePhase(&ota);
}
}

#endif
