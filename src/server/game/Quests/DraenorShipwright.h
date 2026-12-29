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

    constexpr uint32 OtherQuest(uint32 quest) const { return quest == Quest ? LegacyQuest : Quest; }
};

constexpr Council AllianceCouncil{1159, 7086, 92219, 40418, 38253, 197203, 184570, 38257};
constexpr Council HordeCouncil{1153, 7103, 92400, 40417, 38567, 197204, 184577, 38568};
constexpr uint32 DraenorMap = 1116, IronDocksArea = 7520;
constexpr uint32 AllianceShipyardMap = 1473, HordeShipyardMap = 1474;
constexpr uint32 Roark = 91242;
constexpr uint32 FinalAssault = 37841, ShipyardCredit = 85462, DockKhadgar = 92213;
constexpr uint32 LunarfallKhadgarSpawn = 25394107, FrostwallKhadgarSpawn = 25394108;
constexpr uint32 FirstTransportOrder = 222, FirstTransportContainer = 109, FirstTransportObject = 243699;
constexpr uint32 FirstTransportStartSpell = 188361, FirstTransportPickupSpell = 191189, FirstTransportRecruitSpell = 191942;
constexpr uint32 FirstTransportStarted = 94415, FirstTransportCollected = 97186, HungryRiverbeast = 529;

struct ShipwrightWorkshop
{
    uint32 Quest, Starter, Spawn, CompletionTree;
    float ShipX, ShipY, ShipZ, ShipOrientation;
};

constexpr ShipwrightWorkshop LunarfallWorkshop{39055, 95002, 25394113, 44444, 2191.42f, 258.75f, 0.6f, 1.57f};
constexpr ShipwrightWorkshop FrostwallWorkshop{39242, 94429, 25394112, 43797, 5420.85f, 5017.62f, 3.1f, 2.92f};

struct Shipyard
{
    uint32 Quest, Report, HomeMap, ShoreArea, Surveyor, DockMap, DockArea, ConstructionSpell;
    float DockX, DockY, DockZ, DockOrientation;
};

constexpr Shipyard AllianceShipyard{38259, 38258, AllianceCouncil.Map, 7760, 11317734,
    AllianceShipyardMap, 7706, 185915, 2168.0f, 380.0f, 6.05f, 1.57f};
constexpr Shipyard HordeShipyard{38574, 38573, HordeCouncil.Map, 7765, 11039635,
    HordeShipyardMap, 7703, 186007, 5394.0f, 4996.0f, 5.65f, 0.55f};

struct NavalTutorial
{
    uint32 Quest, Mission, Table, TableSpawn, Foreman, StarterSpawn, ForemanSpawn, MeetCredit, StartTree, CompleteTree;
};

constexpr NavalTutorial AllianceNavalTutorial{39056, 637, 94399, 25394125, 93822, 25394109, 25394126, 94473, 43988, 43990};
constexpr NavalTutorial HordeNavalTutorial{39243, 639, 94398, 25394127, 94789, 25394111, 25394128, 94926, 43829, 43823};

constexpr uint32 DestroyerBlueprint = 126900, LearnDestroyerBlueprintSpell = 185609;
constexpr uint32 FirstDestroyerFollower = 473, RecruitFirstDestroyerSpell = 191981, CollectFirstDestroyerSpell = 191190;
constexpr uint32 FirstDestroyerCollected = 97239;
constexpr uint32 ReplacementDestroyerFollower = 491, RecruitReplacementDestroyerSpell = 188127, CollectReplacementDestroyerSpell = 191191;
constexpr uint32 ReplacementDestroyerCollected = 97240, FelsmokeLauncher = 272;

struct DestroyerTutorial
{
    uint32 Quest, Order, Container, Ship, Mission, BlueprintTree, BuildTree, MissionTree;
    uint32 Follower, RecruitSpell, PickupSpell;
    constexpr bool IsReplacement() const { return Follower == ReplacementDestroyerFollower; }
};

constexpr DestroyerTutorial AllianceDestroyerTutorial{39404, 227, 114, 243702, 636, 44593, 44467, 44492,
    FirstDestroyerFollower, RecruitFirstDestroyerSpell, CollectFirstDestroyerSpell};
constexpr DestroyerTutorial HordeDestroyerTutorial{39401, 228, 115, 243701, 638, 44465, 44423, 44490,
    FirstDestroyerFollower, RecruitFirstDestroyerSpell, CollectFirstDestroyerSpell};
constexpr DestroyerTutorial AllianceReplacementDestroyer{39655, 232, 119, 243935, 523, 0, 45327, 45329,
    ReplacementDestroyerFollower, RecruitReplacementDestroyerSpell, CollectReplacementDestroyerSpell};
constexpr DestroyerTutorial HordeReplacementDestroyer{39674, 234, 121, 243961, 522, 0, 45349, 45351,
    ReplacementDestroyerFollower, RecruitReplacementDestroyerSpell, CollectReplacementDestroyerSpell};

constexpr bool IsNavalTutorialQuest(uint32 quest)
{
    return quest == AllianceNavalTutorial.Quest || quest == HordeNavalTutorial.Quest;
}

constexpr bool IsNavalTutorialMission(uint32 mission)
{
    return mission == AllianceNavalTutorial.Mission || mission == HordeNavalTutorial.Mission;
}

constexpr bool IsReplacementDestroyerQuest(uint32 quest)
{
    return quest == AllianceReplacementDestroyer.Quest || quest == HordeReplacementDestroyer.Quest;
}

constexpr bool IsReplacementDestroyerMission(uint32 mission)
{
    return mission == AllianceReplacementDestroyer.Mission || mission == HordeReplacementDestroyer.Mission;
}

constexpr bool IsReplacementDestroyerOrder(uint32 order)
{
    return order == AllianceReplacementDestroyer.Order || order == HordeReplacementDestroyer.Order;
}

constexpr bool IsDestroyerTutorialQuest(uint32 quest)
{
    return quest == AllianceDestroyerTutorial.Quest || quest == HordeDestroyerTutorial.Quest || IsReplacementDestroyerQuest(quest);
}

constexpr bool IsDestroyerTutorialMission(uint32 mission)
{
    return mission == AllianceDestroyerTutorial.Mission || mission == HordeDestroyerTutorial.Mission || IsReplacementDestroyerMission(mission);
}

constexpr bool IsDestroyerTutorialOrder(uint32 order)
{
    return order == AllianceDestroyerTutorial.Order || order == HordeDestroyerTutorial.Order || IsReplacementDestroyerOrder(order);
}

constexpr Shipyard const* ShipyardForConstruction(uint32 quest)
{
    if (quest == AllianceShipyard.Quest)
        return &AllianceShipyard;
    if (quest == HordeShipyard.Quest)
        return &HordeShipyard;
    return nullptr;
}

constexpr bool IsShipyardMap(uint32 map)
{
    return map == AllianceShipyardMap || map == HordeShipyardMap;
}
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
Shipyard const& ShipyardForPlayer(Player const& player);
ShipwrightWorkshop const& WorkshopForPlayer(Player const& player);
NavalTutorial const& NavalTutorialForPlayer(Player const& player);
DestroyerTutorial const& DestroyerTutorialForPlayer(Player const& player);
DestroyerTutorial const& ReplacementDestroyerForPlayer(Player const& player);
bool AtFirstTransportDock(Player const& player);
bool HasShipyardSite(Player const& player, Shipyard const& shipyard);
bool OwnsShipyard(Player const& player, Shipyard const& shipyard);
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
