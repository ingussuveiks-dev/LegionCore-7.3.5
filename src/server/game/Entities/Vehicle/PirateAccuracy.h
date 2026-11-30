#ifndef PIRATE_ACCURACY_H
#define PIRATE_ACCURACY_H

#include "Creature.h"
#include "Player.h"
#include "Vehicle.h"

namespace PirateAccuracy
{
constexpr uint32 MapId = 1;
constexpr uint32 Dock = 5041;
constexpr uint32 Boat = 40663;
constexpr uint32 FrostCannon = 40743;
constexpr uint32 Fire = 203009;
constexpr uint32 RequiredFires = 15;
constexpr uint32 Launch = 75859;
constexpr uint32 LaunchProperties = 827;
constexpr uint32 MoveToFrostCannon = 75912;
constexpr uint32 FrostShot = 75833;
constexpr uint32 Eject = 76161;
constexpr uint32 Lifetime = 360000;
Position const DockExit{-6116.30f, -3877.27f, 6.195f, 1.9366f};

struct Guide
{
    uint32 Entry;
    uint64 Spawn;
    uint32 Menu;
    uint32 Quest;
};

inline Guide const& GetGuide(Player const& player)
{
    static constexpr Guide AllianceGuide{40726, 140413, 11428, 25532};
    static constexpr Guide HordeGuide{40727, 140406, 11427, 25533};
    return player.GetTeam() == ALLIANCE ? AllianceGuide : HordeGuide;
}

inline bool CanLaunch(Player const& player, Creature const& creature)
{
    Guide const& guide = GetGuide(player);
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && !player.GetVehicle() &&
        !player.IsBeingTeleported() && !player.isInCombat() && player.GetMapId() == MapId &&
        player.GetQuestStatus(guide.Quest) == QUEST_STATUS_INCOMPLETE && creature.IsAlive() &&
        creature.GetEntry() == guide.Entry && creature.GetDBTableGUIDLow() == guide.Spawn &&
        creature.GetAreaId() == Dock && player.IsWithinDistInMap(&creature, INTERACTION_DISTANCE) &&
        player.IsWithinLOSInMap(&creature);
}

inline bool CanReward(Player const& player, uint32 quest)
{
    if (quest != 25532 && quest != 25533)
        return true;
    Guide const& guide = GetGuide(player);
    return guide.Quest == quest && player.GetQuestObjectiveData(quest, guide.Entry) >= 1 &&
        player.GetQuestObjectiveData(quest, Fire) >= RequiredFires;
}

inline Player* FrostCannonRider(Unit* cannon)
{
    if (!cannon || cannon->GetEntry() != FrostCannon || cannon->GetMapId() != MapId || !cannon->GetVehicleKit())
        return nullptr;

    Unit* boat = cannon->GetVehicleBase();
    auto scope = cannon->GetQuestObjectScope().lock();
    if (!boat || boat->GetEntry() != Boat || !boat->GetVehicleKit() ||
        boat->GetVehicleKit()->GetPassenger(1) != cannon || !scope || cannon->IsQuestObjectExpired() ||
        boat->GetQuestObjectScope().lock() != scope)
        return nullptr;

    Unit* rider = cannon->GetVehicleKit()->GetPassenger(0);
    Player* player = rider ? rider->ToPlayer() : nullptr;
    if (!player || !player->IsAlive() || player->GetGUID() != scope->Owner || player->GetVehicleBase() != cannon)
        return nullptr;
    return player;
}
}

#endif
