#ifndef DRAENOR_SHIPWRIGHT_H
#define DRAENOR_SHIPWRIGHT_H

#include "Define.h"

class GameObject;
class Creature;
class Player;

namespace DraenorShipwright
{
struct Council
{
    uint32 Map, Area, Leader, Quest, LegacyQuest, Offer, LegacyOffer, ShipwrightQuest;
};

constexpr Council AllianceCouncil{1159, 7086, 92219, 40418, 38253, 197203, 184570, 38257};
constexpr Council HordeCouncil{1153, 7103, 92400, 40417, 38567, 197204, 184577, 38568};
constexpr uint32 DraenorMap = 1116, IronDocksArea = 7520;
constexpr uint32 AllianceDerailment = 38254, HordeDerailment = 38570;
constexpr uint32 ChargeChest = 240517, DetonatorChest = 240518;
constexpr uint32 ChargeItem = 122515, DetonatorItem = 122516;

struct TrainDetonator
{
    uint32 Entry, Spawn, Quest, Spell;
};

constexpr TrainDetonator AllianceTrain{240525, 25145617, 38255, 181691};
constexpr TrainDetonator HordeTrain{241428, 25145616, 38571, 183148};
constexpr uint32 HordeTrainEvent = 44220, HordeTrainCleanup = 189878;
constexpr uint32 AllianceHook = 38256, HordeHook = 38572;
constexpr uint32 Grapple = 241130, GrappleSpawn = 25145620;
constexpr uint32 GrappleLaunch = 182725, GrappleJump = 182745, GrappleActor = 92109, GrappleCredit = 92112;

constexpr TrainDetonator const* TrainForDetonator(uint32 entry)
{
    if (entry == AllianceTrain.Entry)
        return &AllianceTrain;
    if (entry == HordeTrain.Entry)
        return &HordeTrain;
    return nullptr;
}

constexpr Council const* CouncilForQuest(uint32 quest)
{
    if (quest == AllianceCouncil.Quest || quest == AllianceCouncil.LegacyQuest)
        return &AllianceCouncil;
    if (quest == HordeCouncil.Quest || quest == HordeCouncil.LegacyQuest)
        return &HordeCouncil;
    return nullptr;
}

constexpr Council const* CouncilForOffer(uint32 spell)
{
    if (spell == AllianceCouncil.Offer || spell == AllianceCouncil.LegacyOffer)
        return &AllianceCouncil;
    if (spell == HordeCouncil.Offer || spell == HordeCouncil.LegacyOffer)
        return &HordeCouncil;
    return nullptr;
}

bool AtOwnCouncil(Player const& player, Council const& council);
bool CanOpenCouncil(Player const& player, Council const& council, uint32 spell);
uint32 GetDerailmentSupply(GameObject const& chest);
bool NeedsDerailmentSupply(Player const& player, uint32 item);
bool HasPlantedTrainCharges(Player const& player, uint32 quest);
bool CanRunHordeTrainEvent(Player const& player);
uint32 ActiveGrappleQuest(Player const& player);
Creature* FindGrappleAnchor(Player& player);
bool CanUseGrapple(Player& player, GameObject const& grapple);
void CreditGrappleLanding(Player& player);
}

#endif
