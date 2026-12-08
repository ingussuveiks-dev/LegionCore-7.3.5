#ifndef PRIMAL_FURY_H
#define PRIMAL_FURY_H

#include "Creature.h"
#include "Player.h"

namespace PrimalFury
{
constexpr uint32 MapId = 1116;
constexpr uint32 Gorgorek = 85042;
constexpr uint32 GorgorekSpawn = 25394054;
constexpr uint32 Azuka = 85046;
constexpr uint32 AzukaSpawn = 25394055;
constexpr uint32 Sanketsu = 87764;
constexpr uint32 SanketsuSpawn = 25394058;
constexpr uint32 Initiate = 87267;
constexpr uint32 Sacrifice = 174604;
constexpr uint32 Witness = 85238;
constexpr uint32 WitnessSpell = 170316;
constexpr uint32 Scene = 854;
constexpr uint32 ScenePackage = 1009;
constexpr uint32 SummonProperties = 3348;
constexpr uint32 WitnessReady = 1;

inline Position const WitnessPoint(4056.f, 1703.f, 131.398f);

struct Route
{
    uint32 Quest;
    uint32 Officer;
    uint32 OfficerSpawn;
    uint32 Guide;
    uint32 GuideSpawn;
    uint32 SummonGuide;
    uint32 SceneAura;
    uint32 SideQuest;
};

inline constexpr Route Alliance{36341, 85053, 25394052, 85252, 25394056, 170311, 170312, 37191};
inline constexpr Route Horde{36342, 85054, 25394053, 85334, 25394057, 170413, 178459, 37192};

inline uint32 FinaleConversation(Route const& route) { return route.Quest == Alliance.Quest ? 102 : 104; }
inline uint32 FinaleConversationSpell(Route const& route) { return route.Quest == Alliance.Quest ? 170315 : 170419; }

inline Route const& For(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? Alliance : Horde;
}

inline bool BattleActive(Player const& player)
{
    return player.GetMapId() == MapId && player.GetQuestStatus(For(player).Quest) == QUEST_STATUS_INCOMPLETE;
}

inline bool DefeatedAzuka(Player const& player)
{
    auto const& route = For(player);
    return player.GetQuestRewardStatus(route.Quest) ||
        (player.GetQuestObjectiveData(route.Quest, route.Officer) && player.GetQuestObjectiveData(route.Quest, Gorgorek) &&
            player.GetQuestObjectiveData(route.Quest, Azuka));
}

inline bool IsBoss(Creature const& creature, uint32 entry)
{
    return creature.GetMapId() == MapId && creature.GetEntry() == entry &&
        creature.GetDBTableGUIDLow() == (entry == Gorgorek ? GorgorekSpawn : AzukaSpawn);
}

inline bool CanFight(Player const& player, uint32 entry)
{
    auto const& route = For(player);
    return BattleActive(player) && player.GetQuestObjectiveData(route.Quest, route.Officer) &&
        !player.GetQuestObjectiveData(route.Quest, entry) &&
        (entry == Gorgorek || player.GetQuestObjectiveData(route.Quest, Gorgorek));
}

inline bool CanStartFinale(Player const& player)
{
    return BattleActive(player) && DefeatedAzuka(player) && !player.GetQuestObjectiveData(For(player).Quest, Witness);
}

TC_GAME_API Creature* FindEscort(Player& player);
TC_GAME_API bool ReadyToWitness(Player& player);
}

#endif
