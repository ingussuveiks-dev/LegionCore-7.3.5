#ifndef LEGIONCORE_AZRAJAR_STANDARD_H
#define LEGIONCORE_AZRAJAR_STANDARD_H

#include "Creature.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "Player.h"

namespace AzrajarStandard
{
constexpr uint32 Azrajar = 41590;
constexpr uint64 AzrajarSpawn = 162889;
constexpr uint32 BannerCredit = 41782;

struct Objective
{
    uint32 Spell;
    uint32 Quest;
    uint32 ItemEntry;
    uint32 Banner;
    Team Faction;
};

constexpr Objective Alliance{77935, 25977, 56250, 203408, ALLIANCE};
constexpr Objective Horde{77951, 25980, 56255, 203411, HORDE};

inline Objective const* ForSpell(uint32 spell)
{
    switch (spell)
    {
        case Alliance.Spell: return &Alliance;
        case Horde.Spell: return &Horde;
        default: return nullptr;
    }
}

inline bool CanPlant(Player const* player, Item const* item, Objective const& objective)
{
    return player && player->IsInWorld() && player->IsAlive() && player->GetMapId() == 0 && player->GetTeam() == objective.Faction &&
        player->GetQuestStatus(objective.Quest) == QUEST_STATUS_INCOMPLETE && item && item->IsInWorld() &&
        item->GetEntry() == objective.ItemEntry && item->GetOwnerGUID() == player->GetGUID() &&
        Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot());
}

inline Creature* FindCorpse(Player const& player, float range)
{
    auto const guid = ObjectGuid::Create<HighGuid::Creature>(0, Azrajar, AzrajarSpawn);
    auto corpse = ObjectAccessor::GetCreature(player, guid);
    if (!corpse || corpse->getDeathState() != CORPSE || !player.InSamePhase(corpse) ||
        !player.IsWithinDistInMap(corpse, range) || !player.IsWithinLOSInMap(corpse))
        return nullptr;
    return corpse;
}
}

#endif
