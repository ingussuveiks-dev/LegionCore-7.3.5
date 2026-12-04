#ifndef TRINITY_QUEST_ITEM_OBJECT_USE_H
#define TRINITY_QUEST_ITEM_OBJECT_USE_H

#include "Define.h"

class Creature;
class GameObject;
class Item;
class Player;
class Unit;
struct Position;

namespace StagnantOasis
{
constexpr uint32 Quest = 877;
constexpr uint32 Fissure = 3737;
constexpr uint32 FissureSpawn = 32492;
constexpr uint32 Seeds = 5068;
constexpr uint32 PlantSeeds = 5206;
}

namespace AmaniCatacombs
{
constexpr uint32 Quest = 9193;
constexpr uint32 Remains = 181148;
constexpr uint32 Torch = 22755;
constexpr uint32 BurnRemains = 28451;
constexpr uint32 Entrance = 4071;

void RestoreIncompleteQuest(Player& player);
}

namespace RavagerCage
{
constexpr uint32 Quest = 9582;
constexpr uint32 Cage = 181849;
constexpr uint32 CageSpawn = 7903;
constexpr uint32 Key = 23925;
constexpr uint32 OpenCage = 30767;
constexpr uint32 Ravager = 17556;
constexpr uint32 RavagerSpawn = 35799;
}

namespace ProphecyOfAkida
{
constexpr uint32 Quest = 9544;
constexpr uint32 Cage = 181714;
constexpr uint32 Captive = 17375;
constexpr uint32 Key = 23801;
constexpr uint32 OpenCage = 30406;
constexpr uint32 CaptiveReady = 1;

bool IsPlacedPair(GameObject const& cage, Creature const& captive);
Creature* FindCaptive(GameObject const& cage);
}

namespace SavingPrincessStillpine
{
constexpr uint32 Quest = 9667;
constexpr uint32 Cage = 181928;
constexpr uint32 CageSpawn = 19182;
constexpr uint32 Princess = 17682;
constexpr uint32 PrincessSpawn = 17225;
constexpr uint32 Key = 24099;
constexpr uint32 OpenCage = 31003;
constexpr uint32 ReadyForRescue = 1;

Creature* FindPrincess(GameObject const& cage);
}

namespace BloodcupBraid
{
constexpr uint32 Quest = 13875;
constexpr uint32 Plant = 194997;
constexpr uint32 Flower = 46315;
constexpr uint32 HairBraid = 46316;
constexpr uint32 WovenBraid = 46314;
constexpr uint32 Weave = 65001;

bool CanGather(GameObject const& plant, Player const& player);
}

namespace SamophlangeManual
{
constexpr uint32 Quest = 14006;
constexpr uint32 LegacyQuest = 3924;
constexpr uint32 Cover = 11147;
constexpr uint32 Manual = 11149;
constexpr uint32 Assemble = 13714;
}

namespace ThelgenSeismograph
{
constexpr uint32 Quest = 25734;
constexpr uint32 Seismograph = 203184;
constexpr uint32 Spawn = 37153;
constexpr uint32 Record = 55242;

bool CanRead(GameObject const& seismograph, Player const& player);
}

namespace DarkmoonCrafting
{
constexpr uint16 Faire = 75;
constexpr uint32 Island = 974;

struct MaterialSource
{
    uint32 Object;
    uint32 Quest;
    uint32 Material;
    uint32 Result;
    uint32 Quantity;
};

MaterialSource const* FindMaterialSource(uint32 entry);
bool CanGather(GameObject const& object, Player const& player, MaterialSource const& source);
}

namespace DarkmoonBanner
{
constexpr uint32 Quest = 29520;
constexpr uint32 Kit = 72048;
constexpr uint32 FoldedBanner = 72049;
constexpr uint32 Sew = 101993;
constexpr uint32 Plant = 101992;
constexpr uint32 LooseStones = 209288;
constexpr uint32 RaisedBanner = 179965;
constexpr uint32 Credit = 54545;

bool IsPlantingSpot(GameObject const& object);
bool CanPlant(Player const& player);
}

namespace IronforgeBait
{
constexpr uint32 Quest = 29350;
constexpr uint32 Blueprint = 69979;
constexpr uint32 Assemble = 99474;
constexpr uint32 Trap = 208864;
constexpr uint32 TrapItem = 69980;

bool CanGather(GameObject const& trap, Player const& player);
}

namespace IronforgeRations
{
constexpr uint32 Quest = 29351;
constexpr uint32 Item = 69981;
constexpr uint32 Feed = 99479;
constexpr uint32 WellFed = 99478;
constexpr uint32 Guard = 5595;
constexpr uint32 Credit = 53564;
}

namespace LiberationDay
{
constexpr uint32 Quest = 24575;
constexpr uint32 Key = 49881;
constexpr uint32 OpenChain = 3366;
constexpr uint32 Chain = 201775;
constexpr uint32 Captive = 37694;
}

namespace IncendiciteOre
{
constexpr uint32 Quest = 25735;
constexpr uint32 Vein = 203188;
constexpr uint32 Pick = 55240;
constexpr uint32 Ore = 55241;
constexpr uint32 Mine = 77020;
}

namespace HotLava
{
constexpr uint32 Quest = 13880;
constexpr uint32 Fissure = 195002;
constexpr uint32 Gift = 46352;
constexpr uint32 Fill = 65115;
constexpr uint32 MapId = 1;
constexpr uint32 Area = 4690;

GameObject* FindFissure(Player const& player, Position const& destination);
}

namespace Siegebreaker
{
constexpr uint32 Quest = 24569;
constexpr uint32 Engine = 201792;
constexpr uint32 Stickybombs = 49874;
constexpr uint32 Tinkering = 6477;

bool CanSabotage(GameObject const& engine, Player const& player);
}

namespace PricelessTreasures
{
constexpr uint32 Quest = 25937;
constexpr uint32 Deposit = 203385;
constexpr uint32 Artifact = 56225;
constexpr uint32 Pick = 56226;
constexpr uint32 Dig = 77821;
}

namespace KneeDeep
{
constexpr uint32 Quest = 24678;
constexpr uint32 Torch = 50220;
constexpr uint32 Swing = 70631;

bool CanSwing(Player const* player);
bool IsTunnelVermin(Creature const* creature);
}

namespace KorothBanner
{
constexpr uint32 Quest = 24472;
constexpr uint32 Banner = 49742;
constexpr uint32 Swiped = 69858;

bool IsBanner(GameObject const& object);
bool CanLoot(GameObject const& object, Player const& player);
}

namespace WoodsEndCoffer
{
constexpr uint32 Quest = 24646;
constexpr uint32 Artifact = 50086;
constexpr uint32 Horn = 50134;
constexpr uint32 BlowHorn = 71061;
constexpr uint32 Rally = 71011;
constexpr uint32 SummonTracker = 71008;
constexpr uint32 Retreat = 71018;
constexpr uint32 WarStomp = 71019;
constexpr uint32 Ranger = 38022;
constexpr uint32 Tracker = 38027;
constexpr uint32 Tobias = 38029;

bool IsCoffer(GameObject const& object);
bool CanLoot(GameObject const& object, Player const& player);
bool IsAtCabin(Player const* player);
bool IsTobias(Creature const* creature);
Creature* FindTobias(Player const* player);
bool CanRally(Player* player);
}

namespace GilneanMastiff
{
constexpr uint32 Quest = 14204;
constexpr uint32 Collar = 48707;
constexpr uint32 Summon = 67807;
constexpr uint32 AttackLurker = 67805;
constexpr uint32 Mastiff = 35631;
constexpr uint32 Lurker = 35463;

bool IsCityAttempt(Player const* owner);
bool CanSummon(Player* owner);
bool IsQuestMastiff(Creature const* creature);
}

namespace Volcanoth
{
constexpr uint32 Quest = 24958;
constexpr uint32 Bootzooka = 52043;
constexpr uint32 Fire = 73066;

bool CanFire(Player const* player, Unit const* target);
}

namespace NoTanks
{
constexpr uint32 Quest = 26333;
constexpr uint32 Grenade = 58200;
constexpr uint32 ThrowGrenade = 79751;
constexpr uint32 Tank = 42224;

bool CanThrow(Player const* player, Unit const* target);
}

namespace PaintItBlack
{
    constexpr uint32 Quest = 26342;
    constexpr uint32 Paintinator = 58203;
    constexpr uint32 BlindSentry = 79781;
    constexpr uint32 Sentry = 42291;
    constexpr uint32 BlindedCredit = 42796;

    bool CanPaint(Player const* player, Unit* target);
}

namespace CrushcogAssault
{
    constexpr uint32 Quest = 26364;
    constexpr uint32 OrbitalDevice = 58253;
    constexpr uint32 OrbitalTarget = 80101;
    constexpr uint32 OrbitalMarker = 42929;
    constexpr uint32 OrbitalProperties = 1362;
    constexpr uint32 Razlo = 42839;
    constexpr uint32 RazloSpawn = 84395;

    bool CanPlaceMarker(Player const* player, Position const& destination);
}

namespace ChallengerFires
{
constexpr uint32 Quest = 29664;
constexpr uint32 UnlitTorch = 75008;
constexpr uint32 LitTorch = 75000;
constexpr uint32 LightTorch = 105151;
constexpr uint32 TorchCredit = 56048;
}

namespace QuestItemObjectUse
{
struct Binding
{
    uint32 ObjectEntry;
    uint32 Spawn;
    uint32 MapId;
    uint32 AreaId;
    uint32 Quest;
    uint32 ItemEntry;
    uint32 Spell;
    bool SharedSpell = false;
    bool AllowsCompletedQuest = false;
    uint32 AlternateQuest = 0;
    bool RequiresCarriedItem = false;
};

Binding const* ForObject(uint32 entry);
Binding const* ForSpell(uint32 spellId, uint32 itemEntry);
uint32 ActiveQuest(Player const* player, Binding const& binding);
Item* FindUsableItem(Player const& player, Binding const& binding);
bool CanUse(GameObject const* object, Player const* player, Binding const& binding);
}

namespace QuestionTheSlaves
{
constexpr uint32 MapId = 646, Zone = 5042, Quest = 26261, Chain = 205098, Key = 60739, OpenChain = 83522, Lock = 1932;
constexpr uint32 Miner = 44768, Freedom = 44772;
constexpr uint32 Coffer = 205097, CofferSpawn = 49137;
enum MinerAction : uint32 { InChains = 1, ReleasedBy = 2 };
}

namespace LegionObelisks
{
constexpr uint32 MapId = 530, Quest = 10821, Key = 31536, Open = 38746, Lock = 1722, Doomcryer = 19963;
constexpr QuestItemObjectUse::Binding Sites[] =
{
    {185193, 11318, MapId, 0, Quest, Key, Open, false, false, 0, true},
    {185195, 11320, MapId, 0, Quest, Key, Open, false, false, 0, true},
    {185196, 11321, MapId, 0, Quest, Key, Open, false, false, 0, true},
    {185197, 11322, MapId, 0, Quest, Key, Open, false, false, 0, true},
    {185198, 11323, MapId, 0, Quest, Key, Open, false, false, 0, true}
};
}

#endif
