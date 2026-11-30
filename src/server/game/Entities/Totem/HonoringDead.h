#ifndef LEGIONCORE_HONORING_DEAD_H
#define LEGIONCORE_HONORING_DEAD_H

#include "Creature.h"
#include "Player.h"

namespace HonoringDead
{
constexpr uint32 QuestId = 24573;
constexpr uint32 TotemItem = 49880;
constexpr uint32 RitesSpell = 70476;
constexpr uint32 CorpseAura = 29266;
constexpr uint32 SpiritAura = 22650;
constexpr uint32 OmusaSpirit = 37759;
constexpr uint32 OmusaMountDisplay = 6851;
constexpr float Range = 5.0f;

struct Rite
{
    uint32 Corpse;
    uint32 Spawn;
    uint32 Spirit;
    uint32 SummonSpell;
    int32 BroadcastText;
};

constexpr Rite Rites[] = {
    {3703, 90499, 37747, 70479, 37319},
    {6387, 90454, 37756, 70480, 37322},
    {5944, 90502, 37758, 70481, 37323},
    {10378, 90484, OmusaSpirit, 70482, 37324}
};

inline bool NeedsRite(Player const* player, Creature const* corpse, Rite const& rite)
{
    return player && player->IsAlive() && player->GetMapId() == 1 && player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        player->HasItemCount(TotemItem, 1) && !player->GetQuestObjectiveData(QuestId, rite.Spirit) && corpse &&
        corpse->GetEntry() == rite.Corpse && corpse->GetDBTableGUIDLow() == rite.Spawn && corpse->HasAura(CorpseAura) &&
        player->IsWithinDistInMap(corpse, Range) && player->IsWithinLOSInMap(corpse);
}
}

#endif
