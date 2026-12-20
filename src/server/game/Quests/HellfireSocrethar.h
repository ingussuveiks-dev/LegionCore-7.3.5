#pragma once

#include "Define.h"

namespace HellfireSocrethar
{
constexpr uint32 MapId = 1448, Encounter = 1794;
constexpr uint32 Construct = 90296, ConstructSpawn = 503186, Soul = 92330;
constexpr uint32 ControlSpell = 190466, EjectSoul = 183023, EjectionConversation = 189861;
constexpr uint32 ExertDominance = 183331, Apocalypse = 183329;
constexpr uint32 Dominator = 92767, Shadowcaller = 91941, HauntingSoul = 91938, Soulstalker = 95101;
constexpr uint32 FelBarrier = 184053, GiftOfTheManari = 184124, ShadowWordAgony = 184239, ShadowBoltVolley = 182392;
constexpr uint32 GhastlyFixation = 182769, VirulentHaunt = 182900, EternalHunger = 188666, SoulRegeneration = 190413;
constexpr uint32 SummonSoulstalker = 188891, ApocalypticFelburst = 188693, BonusRoll = 188979;
constexpr uint32 DominatorWarning = 184230, RotatePortals = 1;
constexpr uint32 Trophies = 243568, EntranceNorth = 242360, EntranceSouth = 242361;
constexpr uint32 PhaseData = 1000010, ConstructDepleted = 1000011, ConstructActor = 1000012;
constexpr uint32 SoulActor = 1000013, VictoryChest = 1000014, PullPlayer = 1000015, PullGroup = 1000016;

enum Phase : uint32
{
    Bound,
    Exposed,
    Returning,
    Defeated
};
}
