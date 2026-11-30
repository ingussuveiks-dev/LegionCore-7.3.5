#ifndef PIRATE_ACCURACY_H
#define PIRATE_ACCURACY_H

#include "Creature.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace PirateAccuracy
{
constexpr uint32 MapId = 1;
constexpr uint32 Zone = 400;
constexpr uint32 Dock = 5041;
constexpr uint32 Holdfast = 5028;
constexpr uint32 Boat = 40663;
constexpr uint32 FrostCannon = 40743;
constexpr uint32 FireCannon = 40745;
constexpr uint32 Fire = 203009;
constexpr uint32 Rowboat = 40707;
constexpr uint32 HoldfastCannon = 40869;
constexpr uint32 PersonalBoat = 40854;
constexpr uint32 RiverBoatItem = 55121;
constexpr uint32 Sail = 76203;
constexpr uint32 SailRide = 76204;
constexpr uint32 RequiredFires = 15;
constexpr uint32 RequiredRowboats = 15;
constexpr uint32 Launch = 75859;
constexpr uint32 CircleLaunch = 75976;
constexpr uint32 LaunchProperties = 827;
constexpr uint32 MoveToFrostCannon = 75912;
constexpr uint32 MoveToFireCannon = 76003;
constexpr uint32 FrostShot = 75833;
constexpr uint32 FireShot = 75849;
constexpr uint32 FireImpact = 66728;
constexpr uint32 Eject = 76161;
constexpr uint32 Lifetime = 360000;
constexpr float BoatZ = 0.55f;
Position const DockExit{-6116.30f, -3877.27f, 6.195f, 1.9366f};

struct Guide
{
    uint32 Entry;
    uint64 Spawn;
    uint32 Menu;
    uint32 Quest;
    uint32 Circle;
    uint32 Retry;
    uint32 Quiet;
};

inline Guide const& GetGuide(Player const& player)
{
    static constexpr Guide AllianceGuide{40726, 140413, 11428, 25532, 25542, 25561, 25585};
    static constexpr Guide HordeGuide{40727, 140406, 11427, 25533, 25543, 25562, 25586};
    return player.GetTeam() == ALLIANCE ? AllianceGuide : HordeGuide;
}

inline uint32 GetCircleQuest(Player const& player)
{
    Guide const& guide = GetGuide(player);
    for (uint32 quest : {guide.Circle, guide.Retry})
        if (player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            return quest;
    return 0;
}

inline bool CanBoard(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && !player.GetVehicle() &&
        !player.IsBeingTeleported() && !player.isInCombat() && player.GetMapId() == MapId;
}

inline bool CanLaunchPersonalBoat(Player const& player)
{
    if (!CanBoard(player) || player.GetZoneId() != Zone)
        return false;
    ZLiquidStatus const liquid = player.GetMap()->getLiquidStatus(player.GetPositionX(), player.GetPositionY(),
        player.GetPositionZ(), MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN);
    return liquid & (LIQUID_MAP_WATER_WALK | LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER);
}

inline bool CanLaunch(Player const& player, Creature const& creature)
{
    Guide const& guide = GetGuide(player);
    return CanBoard(player) && (player.GetQuestStatus(guide.Quest) == QUEST_STATUS_INCOMPLETE || GetCircleQuest(player)) &&
        creature.IsAlive() &&
        creature.GetEntry() == guide.Entry && creature.GetDBTableGUIDLow() == guide.Spawn &&
        creature.GetAreaId() == Dock && player.IsWithinDistInMap(&creature, INTERACTION_DISTANCE) &&
        player.IsWithinLOSInMap(&creature);
}

inline bool CanSwitchCannons(Player const& player, Position const& start)
{
    return player.GetQuestRewardStatus(GetGuide(player).Quest) &&
        player.GetQuestStatus(GetGuide(player).Circle) == QUEST_STATUS_INCOMPLETE &&
        player.GetExactDist2d(&start) < 4.0f && std::abs(start.GetPositionZ() - BoatZ) < 0.05f &&
        start.GetExactDist2d(-6148.0f, -3838.0f) < 142.0f;
}

inline bool HasLiveBoat(Player& player, ObjectGuid const& except = ObjectGuid::Empty)
{
    for (ObjectGuid const& guid : *player.GetSummonList(Boat))
        if (Creature const* boat = ObjectAccessor::GetCreature(player, guid); guid != except && boat &&
            !boat->IsDespawn() && !boat->IsQuestObjectExpired())
            return true;
    return false;
}

inline bool CanReward(Player const& player, uint32 quest)
{
    if (quest != 25532 && quest != 25533)
        return true;
    Guide const& guide = GetGuide(player);
    return guide.Quest == quest && player.GetQuestObjectiveData(quest, guide.Entry) >= 1 &&
        player.GetQuestObjectiveData(quest, Fire) >= RequiredFires;
}

inline bool IsQuestVehicle(Unit const& unit)
{
    return unit.GetMapId() == MapId && unit.HasQuestObjectScope() &&
        (unit.GetEntry() == Boat || unit.GetEntry() == FrostCannon || unit.GetEntry() == FireCannon);
}

inline Player* CannonRider(Unit* cannon, bool fire)
{
    if (!cannon || cannon->GetEntry() != (fire ? FireCannon : FrostCannon) ||
        cannon->GetMapId() != MapId || !cannon->GetVehicleKit())
        return nullptr;

    Unit* boat = cannon->GetVehicleBase();
    auto scope = cannon->GetQuestObjectScope().lock();
    if (!boat || boat->GetEntry() != Boat || !boat->GetVehicleKit() ||
        boat->GetVehicleKit()->GetPassenger(fire ? 2 : 1) != cannon || !scope || cannon->IsQuestObjectExpired() ||
        boat->GetQuestObjectScope().lock() != scope)
        return nullptr;

    Unit* rider = cannon->GetVehicleKit()->GetPassenger(0);
    Player* player = rider ? rider->ToPlayer() : nullptr;
    if (!player || !player->IsAlive() || player->GetGUID() != scope->Owner || player->GetVehicleBase() != cannon)
        return nullptr;
    return player;
}

inline Player* FrostCannonRider(Unit* cannon) { return CannonRider(cannon, false); }

inline bool IsOwnRowboat(Unit const& rowboat, Unit const& boat)
{
    auto summon = rowboat.ToTempSummon();
    return rowboat.GetEntry() == Rowboat && summon && summon->GetSummonerGUID() == boat.GetGUID() &&
        rowboat.HasQuestObjectScope() && !rowboat.IsQuestObjectExpired() &&
        rowboat.GetQuestObjectScope().lock() == boat.GetQuestObjectScope().lock();
}

inline bool CanSabotage(Player const* player, Creature const& cannon)
{
    return player && player->IsInWorld() && player->IsAlive() && !player->IsSpectator() &&
        !player->IsBeingTeleported() && !player->GetVehicle() && cannon.IsAlive() &&
        cannon.GetDBTableGUIDLow() && player->GetQuestStatus(GetGuide(*player).Quiet) == QUEST_STATUS_INCOMPLETE &&
        player->InSamePhase(&cannon) && player->IsWithinDistInMap(&cannon, INTERACTION_DISTANCE) &&
        player->IsWithinLOSInMap(&cannon);
}
}

#endif
