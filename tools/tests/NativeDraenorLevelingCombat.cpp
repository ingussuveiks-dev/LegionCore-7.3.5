#define main LegionBonusObjectiveMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "ConditionMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "GroupMgr.h"
#include "LootPackets.h"
#include "MiscPackets.h"
#include "MoveSplineInit.h"
#include "NPCPackets.h"
#include "PathGenerator.h"
#include "QuestPackets.h"
#include "ScenePackets.h"
#include "ScriptsData.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_SmartScripts();
void AddSC_gorgrond_beatface_boulder();
void AddSC_gorgrond_saberon_vines();
void AddSC_terokk_fall();
void AddSC_talador_final_step();
void AddSC_wod_bleeding_hollow_cages();
void AddSC_wod_dark_portal();

struct CostOfWarSceneInstancesTag
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(CostOfWarSceneInstancesTag);
};
template struct FixtureAccess<CostOfWarSceneInstancesTag, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Draenor = 1116, BurningSky = 33740, Echoes = 35023;
constexpr uint32 Tanaan = 1464;
constexpr uint32 TanaanIntro = 1265;
constexpr uint32 CostOfWar = 34420, RunAway = 158985, RunAwayScene = 621, BlazeOfGlory = 34422;
constexpr uint32 HordeBledDry = 34421, AllianceBledDry = 35240;
constexpr ObjectGuid::LowType SouthCage = 105871, EastCage = 105872;
constexpr uint32 ArrowheadOverlook = 34717, ArrowheadGarrison = 34720, SurpriseParty = 34682;
constexpr uint32 PlantPruning = 33689;
constexpr uint32 HordeEngineering = 33730, AllianceEngineering = 34098, Ketya = 75986;
constexpr uint16 KetyaPhase = 4231;
constexpr ObjectGuid::LowType KetyaSpawn = 377223;
constexpr uint32 HighmaulPortal = 81374, Firebomb = 81632;
constexpr uint32 MoreLazyPeons = 34808, LazyPeon = 79906;
constexpr uint32 HordeSupplyRecovery = 34860, AllianceSupplyRecovery = 34977, GarrisonResources = 824;
constexpr uint32 SporeBeGone = 35079, SporeTurret = 81135;
constexpr uint32 IyunWeald = 36571, ThornyLeafling = 85809, PodlingPunt = 85815;
constexpr uint32 SteamwheedlePreservation = 1711;
constexpr uint32 CrippledCaravan = 33786, Fiona = 76204;
constexpr uint32 GunpowderPlot = 34987;
constexpr uint32 HordeHomeStretch = 34446, AllianceHomeStretch = 35884, KhadgarWatch = 167421;
constexpr uint32 HordePotentialAlly = 34427, AlliancePotentialAlly = 34478;
constexpr uint32 OutpostChoice = 34769, DraftingTable = 230741;
constexpr uint32 FinalStep = 34890, ArcaneNexus = 231056;
constexpr ObjectGuid::LowType DraftingTableSpawn = 139538;
constexpr ObjectGuid::LowType PowderKeg = 105947, MakeshiftPlunger = 105949;
constexpr uint16 FirebombPhase = 3432;
constexpr ObjectGuid::LowType FirebombSpawn = 343431;
constexpr uint32 CharmingDeceptionQuest = 34756, IllusionCharm = 230714;
constexpr uint32 TerokkFall = 35895;

struct Route
{
    uint32 Quest;
    uint8 Race, Level;
    ObjectGuid::LowType Giver, Receiver;
    std::vector<uint32> Prerequisites;
    std::vector<uint32> Credits;
    uint32 ClickActor = 0;
    uint32 ClickCredit = 0;
    std::vector<uint32> PhaseHistory = {};
    ObjectGuid::LowType ObjectSpawn = 0;
    bool TalkObjectives = false;
    uint32 GossipMenu = 0;
    uint32 MapId = Draenor;
};

std::vector<Route> const CharmingDeceptionRoutes =
{
    {CharmingDeceptionQuest, RACE_HUMAN, 96, 326147, 343366, {34659}, {IllusionCharm}, 0, 0, {35668}, 122696},
    {CharmingDeceptionQuest, RACE_ORC, 96, 326147, 343366, {34659}, {IllusionCharm}, 0, 0, {35668}, 122696},
};

std::vector<Route> const TerokkFallRoutes =
{
    {TerokkFall, RACE_HUMAN, 96, 343496, 343366, {35734, 35897}, {83599, 83647, 83600, 233382}, 0, 0, {34942, 35668}, 25147045},
    {TerokkFall, RACE_ORC, 96, 343496, 343366, {35734, 35897}, {83599, 83647, 83600, 233382}, 0, 0, {34942, 35668}, 25147045},
};

std::vector<Route> const Routes =
{
    {33120, RACE_HUMAN, 90, 308419, 308419, {33113}, {73101}},
    {33582, RACE_HUMAN, 94, 330449, 330449, {33581}, {75353}},
    {33582, RACE_ORC, 94, 330449, 330449, {33581}, {75353}},
    {BurningSky, RACE_HUMAN, 94, 329640, 377216, {}, {75283}},
    {BurningSky, RACE_ORC, 94, 329640, 377216, {}, {75283}},
    {33828, RACE_ORC, 90, 1000013, 1000013, {33785, 33826}, {76594}},
    {33884, RACE_HUMAN, 94, 331617, 331617, {}, {76685, 76687}},
    {33884, RACE_ORC, 94, 331617, 331617, {}, {76685, 76687}},
    {34066, RACE_ORC, 90, 333405, 333405, {34063}, {77147}},
    {34075, RACE_ORC, 90, 333405, 333405, {34073}, {77104}},
    {Echoes, RACE_HUMAN, 98, 376878, 376878, {35393}, {80905}},
    {Echoes, RACE_ORC, 98, 376878, 376878, {35231}, {80905}},
    {35024, RACE_HUMAN, 98, 376877, 376877, {35022, Echoes}, {80747}},
    {35024, RACE_ORC, 98, 376877, 376877, {35022, Echoes}, {80747}},
    {35259, RACE_HUMAN, 96, 323035, 323276, {}, {81933, 81934}},
    {35259, RACE_ORC, 96, 323035, 323276, {}, {81933, 81934}},
    {35640, RACE_HUMAN, 92, 303708, 12849319, {}, {80714}},
    {35644, RACE_HUMAN, 92, 12849319, 12849319, {}, {80721}},
};

std::vector<Route> const FollowupRoutes =
{
    {PlantPruning, RACE_ORC, 92, 305679, 1000024, {}, {81721}},
    {33722, RACE_ORC, 94, 326544, 378783, {33754}, {75752}},
    {HordeEngineering, RACE_ORC, 94, 377222, 378787, {33729}, {Ketya}},
    {AllianceEngineering, RACE_HUMAN, 94, 377220, 378795, {34097}, {Ketya}},
    {34122, RACE_ORC, 94, 378826, 338262, {34326}, {77352}},
    {34144, RACE_ORC, 94, 378826, 338262, {34092}, {77489}},
    {34407, RACE_HUMAN, 94, 330962, 330962, {34981}, {76883}},
    {34407, RACE_HUMAN, 94, 330962, 330962, {34711}, {76883}},
    {34418, RACE_ORC, 94, 330953, 330953, {34696, 34971}, {76883}},
    {34418, RACE_ORC, 94, 330953, 330953, {34696, 34712}, {76883}},
    {34572, RACE_HUMAN, 98, 376909, 376910, {35148}, {79023}},
    {ArrowheadOverlook, RACE_HUMAN, 98, 376905, 376904, {SurpriseParty}, {79744}},
    {ArrowheadGarrison, RACE_HUMAN, 98, 376904, 376904, {SurpriseParty}, {79744}},
    {34803, RACE_ORC, 94, 329249, 329249, {34766}, {80053}},
    {34804, RACE_HUMAN, 94, 329550, 329550, {34773}, {80058}},
    {34826, RACE_ORC, 98, 315595, 315595, {34818}, {80191}},
    {34915, RACE_ORC, 98, 318013, 318013, {34914}, {79744}},
    {34950, RACE_ORC, 94, 378783, 378787, {33722, 35226}, {80576}},
    {34952, RACE_HUMAN, 98, 376907, 376907, {34769}, {80191}},
    {34995, RACE_HUMAN, 90, 314584, 314584, {33788}, {80606}},
    {34996, RACE_HUMAN, 90, 312355, 312355, {}, {80752}},
    {35155, RACE_ORC, 98, 316890, 316996, {35150}, {79023}},
    {35227, RACE_HUMAN, 94, 378827, 338264, {34508}, {77352}},
    {35254, RACE_HUMAN, 94, 378827, 338264, {34092}, {77489}},
    {35400, RACE_ORC, 92, 369391, 369391, {36474}, {81617}},
    {35879, RACE_ORC, 96, 326330, 326330, {}, {82722}},
    {37296, RACE_ORC, 96, 324077, 324077, {37326}, {84866}},
};

std::vector<Route> const CampaignRoutes =
{
    {34234, RACE_HUMAN, 94, 378825, 378825, {34240}, {77022}},
    {34234, RACE_ORC, 94, 378825, 378825, {34242}, {77022}},
    {34612, RACE_HUMAN, 94, 338167, 338167, {34815}, {79330}, 79330},
    {34619, RACE_HUMAN, 94, 338167, 338167, {34815}, {79389}, 79390},
    {34636, RACE_ORC, 94, 338137, 338137, {34814}, {79389}, 79390},
    {MoreLazyPeons, RACE_ORC, 98, 315595, 315602, {34795}, {LazyPeon}, LazyPeon},
    {34877, RACE_HUMAN, 98, 376910, 317828, {34572, 34593}, {80357}, HighmaulPortal},
    {34893, RACE_HUMAN, 98, 319758, 319758, {35331}, {80374, 80375, 80376, 80377}},
    {34893, RACE_ORC, 98, 319758, 319758, {34965}, {80374, 80375, 80376, 80377}},
    {34918, RACE_ORC, 98, 318013, 315595, {34915}, {79839, 80457}, 80457, 80457},
    {35159, RACE_ORC, 98, 316996, 315602, {35155, 35157}, {HighmaulPortal}, HighmaulPortal},
    {35170, RACE_ORC, 98, 319864, 321352, {35167}, {82702}},
    {35211, RACE_HUMAN, 96, 324571, 324571, {35089, 35090, 36384}, {Firebomb}, Firebomb},
    {35211, RACE_ORC, 96, 324571, 324571, {35089, 35090, 36384}, {Firebomb}, Firebomb},
    {36273, RACE_HUMAN, 98, 318370, 318370, {}, {84832}},
    {36273, RACE_ORC, 98, 318370, 318370, {}, {84832}},
    {36790, RACE_HUMAN, 96, 324386, 343521, {}, {80447}},
    {36790, RACE_ORC, 96, 324386, 343521, {}, {80447}},
};

std::vector<Route> const PhasedRoutes =
{
    {34829, RACE_HUMAN, 96, 343445, 343445, {34827}, {80178}},
    {34829, RACE_ORC, 96, 343445, 343445, {34827}, {80178}},
    {34860, RACE_ORC, 94, 377175, 377175, {34840}, {80323}, 80323},
    {34885, RACE_HUMAN, 96, 325890, 343440, {34884}, {80224, 78931}, 0, 0, {35611}},
    {34885, RACE_ORC, 96, 325890, 343440, {34884}, {80224, 78931}, 0, 0, {35611}},
    {34888, RACE_ORC, 94, 377211, 377211, {34879}, {80294, 80292, 80295}},
    {34953, RACE_HUMAN, 98, 316531, 376907, {}, {80191}, 0, 0, {34951}},
    {34977, RACE_HUMAN, 94, 377177, 377177, {34976}, {80957}, 80957},
    {34979, RACE_HUMAN, 94, 377177, 377177, {34976}, {80294, 80292, 80295}},
    {34980, RACE_HUMAN, 94, 377177, 377196, {34977, 34978, 34979}, {80335}, 0, 0, {34976}},
    {35015, RACE_HUMAN, 90, 354437, 354437, {35014}, {80662}},
    {35027, RACE_ORC, 92, 11752505, 11752505, {}, {80721}, 0, 0, {35016}},
    {35031, RACE_ORC, 92, 11752505, 11752507, {}, {231229}, 0, 0, {35016}, 117171},
    {35061, RACE_HUMAN, 98, 321486, 376911, {35060}, {80264}},
    {35068, RACE_HUMAN, 98, 338239, 320024, {35060}, {80254}},
    {SporeBeGone, RACE_HUMAN, 96, 324899, 324899, {}, {SporeTurret}, SporeTurret, 0, {35619}},
    {SporeBeGone, RACE_ORC, 96, 324899, 324899, {}, {SporeTurret}, SporeTurret, 0, {35620}},
    {35081, RACE_HUMAN, 96, 343409, 343409, {35080}, {81168}},
    {35081, RACE_ORC, 96, 343409, 343409, {35080}, {81168}},
    {35097, RACE_ORC, 98, 321486, 321275, {35096}, {80264}},
    {35100, RACE_ORC, 98, 321484, 321349, {35096}, {80254}},
    {35128, RACE_HUMAN, 92, 343645, 343647, {36209}, {81043, 81240}, 0, 0, {36508, 36223}},
    {35128, RACE_ORC, 92, 343651, 343647, {35041}, {81043, 81240}, 0, 0, {35036, 36223}},
    {35143, RACE_ORC, 98, 316531, 315595, {}, {80191}, 0, 0, {34818}},
    {35206, RACE_HUMAN, 92, 343611, 343611, {35216}, {81575}, 0, 0, {35212}},
    {35214, RACE_HUMAN, 92, 343610, 343610, {}, {81617}, 0, 0, {35212}},
    {35229, RACE_HUMAN, 92, 343615, 343615, {35225}, {81690}},
    {35432, RACE_ORC, 92, 343570, 343573, {35406}, {81575}, 0, 0, {36474, 35429}},
    {35433, RACE_ORC, 92, 343573, 343573, {35536}, {81553}, 0, 0, {35429, 35432}},
    {35507, RACE_ORC, 92, 343576, 343576, {36488}, {81690}},
    {35524, RACE_ORC, 92, 303341, 343565, {35505}, {82360}, 0, 0, {35707}},
    {35527, RACE_ORC, 92, 303341, 343565, {35505}, {82372}, 0, 0, {35707}},
    {35650, RACE_HUMAN, 92, 303341, 343607, {36368}, {82360}, 0, 0, {35652}},
    {35651, RACE_HUMAN, 92, 303341, 343607, {36368}, {82372}, 0, 0, {35652}},
    {35656, RACE_HUMAN, 92, 11752485, 11752506, {}, {233046}, 0, 0, {35633}, 25166503},
    {35693, RACE_HUMAN, 92, 343639, 343639, {35686}, {88169}},
    {35934, RACE_HUMAN, 92, 343645, 343645, {}, {75091}, 0, 0, {36508}},
    {35934, RACE_ORC, 92, 343651, 343651, {}, {75091}, 0, 0, {35036}},
    {36022, RACE_ORC, 96, 343400, 343400, {35924}, {83749, 83706, 83760}},
    {36023, RACE_HUMAN, 96, 343406, 343406, {35926}, {83749, 83706, 83760}},
};

std::vector<Route> const ExplorationRoutes =
{
    {35213, RACE_HUMAN, 92, 343612, 343612, {35212}, {81676, 81675, 81659}, 0, 0, {}, 0, true},
    {35399, RACE_ORC, 92, 343569, 343569, {36474}, {82215, 82217, 82193}, 0, 0, {}, 0, true},
    {35402, RACE_ORC, 92, 343569, 343569, {36474}, {81634}},
    {35659, RACE_HUMAN, 92, 11752506, 343582, {35656}, {86282}, 0, 0, {35033}},
    {36460, RACE_ORC, 92, 302881, 343562, {36434}, {234558}, 0, 0, {}, 117488},
    {35275, RACE_ORC, 96, 325809, 343371, {35272}, {}, 0, 0, {35671}},
    {35276, RACE_HUMAN, 96, 343390, 343391, {35274}, {}, 0, 0, {35671}},
    {35285, RACE_HUMAN, 96, 343409, 343429, {35081, 35082}, {}, 0, 0, {35080}},
    {35285, RACE_ORC, 96, 343409, 343429, {35081, 35082}, {}, 0, 0, {35080}},
    {35380, RACE_HUMAN, 96, 343376, 323789, {35353}, {}},
    {35380, RACE_ORC, 96, 343376, 323789, {35353}, {}},
    {35596, RACE_HUMAN, 98, 320974, 320974, {}, {}},
    {35596, RACE_ORC, 98, 320974, 320974, {}, {}},
    {35611, RACE_HUMAN, 96, 323120, 343440, {35286}, {}},
    {35611, RACE_ORC, 96, 323120, 343440, {35277}, {}},
    {35718, RACE_ORC, 96, 326330, 325680, {35706}, {}},
    {36165, RACE_HUMAN, 96, 343407, 343404, {36048}, {84289}, 84261, 84289, {36029}, 0, false, 16854},
    {36166, RACE_ORC, 96, 343401, 343398, {36047}, {84289}, 84259, 84289, {36028, 37328}, 0, false, 16855},
};

std::vector<Route> const AreaRoutes =
{
    {35379, 0, 98, 0, 0, {}, {81902, 82202, 82205, 82209}},
    {36480, 0, 92, 0, 0, {}, {81246, 81775, 85567}},
    {36504, 0, 92, 0, 0, {35064, 35149}, {81575, 82062, 81553}},
    {IyunWeald, 0, 92, 0, 0, {}, {80744, PodlingPunt, 85807}, ThornyLeafling, PodlingPunt},
    {36603, 0, 92, 0, 0, {}, {85924, 85960, 85942}},
    {36792, 0, 96, 0, 0, {}, {86399, 86294, 86455, 86461, 86482, 86524}},
    {37280, 0, 98, 0, 0, {}, {88511, 88361, 88819}},
    {37421, 0, 94, 0, 0, {34567, 34561}, {80072, 80013}},
    {37422, 0, 94, 0, 0, {34568, 34560}, {79335, 79333}},
};

std::vector<Route> const DeliveryRoutes =
{
    {33586, RACE_HUMAN, 90, 11075607, 309860, {33059, 33081}, {}},
    {34240, RACE_HUMAN, 94, 378821, 378823, {33958, 33967, 33969}, {}},
    {34242, RACE_ORC, 94, 330779, 378823, {33970, 33971, 33972}, {}},
    {34326, RACE_HUMAN, 94, 332008, 378828, {33976}, {}},
    {34326, RACE_ORC, 94, 332008, 378828, {33976}, {}},
    {34451, RACE_ORC, 94, 330953, 330779, {33530, 33917, 33920, 34351, 34418}, {}},
    {34508, RACE_HUMAN, 94, 378823, 332008, {34240}, {}},
    {34508, RACE_ORC, 94, 378823, 332008, {34242}, {}},
    {34578, RACE_HUMAN, 94, 377178, 377176, {34624}, {}, 0, 0, {35045}},
    {34631, RACE_HUMAN, 94, 377171, 377200, {34558}, {}},
    {34635, RACE_ORC, 94, 338137, 338137, {34814}, {79330}, 79330},
    {34657, RACE_HUMAN, 96, 323121, 323121, {34655}, {79598}},
    {34657, RACE_ORC, 96, 323121, 323121, {34655}, {79598}},
    {34707, RACE_HUMAN, 94, 338264, 378816, {}, {}},
    {34751, RACE_ORC, 94, 330353, 330353, {}, {111637}},
    {34810, RACE_HUMAN, 98, 318329, 318748, {}, {}},
    {34810, RACE_ORC, 98, 318329, 318748, {}, {}},
    {34818, RACE_ORC, 98, 315602, 316531, {34808}, {}},
    {34855, RACE_ORC, 94, 377175, 377175, {34840}, {80294, 80292, 80295}},
    {34910, RACE_HUMAN, 94, 377205, 377205, {34913}, {80294, 80292, 80295}},
    {34914, RACE_ORC, 98, 315597, 318013, {34899}, {}},
    {34938, RACE_HUMAN, 96, 325049, 343518, {34922, 34923}, {80502}, 0, 0, {34921}},
    {34938, RACE_ORC, 96, 325049, 343518, {34922, 34923}, {80502}, 0, 0, {34921}},
    {34954, RACE_HUMAN, 98, 316531, 316531, {34951}, {111938}},
    {34959, RACE_HUMAN, 94, 378795, 378795, {34088}, {80576}},
    {35000, RACE_HUMAN, 96, 326363, 326363, {34998}, {80759}},
    {35000, RACE_ORC, 96, 326363, 326363, {34998}, {80759}},
    {35004, RACE_HUMAN, 96, 343499, 343501, {}, {80640, 80638}, 0, 0, {35001, 35002}},
    {35004, RACE_ORC, 96, 343499, 343501, {}, {80640, 80638}, 0, 0, {35001, 35002}},
    {35096, RACE_ORC, 98, 321275, 321486, {35095}, {}},
    {35144, RACE_ORC, 98, 376766, 376766, {35232}, {83662}},
    {35145, RACE_ORC, 98, 376766, 376766, {35232}, {81309, 83712}},
    {35148, RACE_HUMAN, 98, 376907, 376909, {34769}, {}},
    {35150, RACE_ORC, 98, 315607, 316890, {34899}, {}},
    {35167, RACE_HUMAN, 98, 321352, 319864, {}, {}},
    {35167, RACE_ORC, 98, 321352, 319864, {}, {}},
    {35248, RACE_ORC, 92, 301833, 301833, {35880}, {88169}},
    {34094, RACE_HUMAN, 94, 377220, 377220, {34091}, {107843}},
    {34264, RACE_ORC, 90, 333405, 333405, {}, {109055}},
    {35202, RACE_ORC, 92, 343652, 343652, {35036}, {112786}},
    {35375, RACE_ORC, 98, 315612, 315612, {35374}, {113105}},
    {35378, RACE_ORC, 98, 315613, 315613, {35377}, {113104}},
    {35922, RACE_ORC, 98, 315651, 318290, {}, {}},
    {36062, RACE_HUMAN, 96, 343437, 343437, {35298}, {}},
    {36062, RACE_ORC, 96, 343437, 343437, {35298}, {}},
    {37327, RACE_HUMAN, 96, 343394, 324077, {35286}, {}},
    {37328, RACE_ORC, 96, 324077, 323911, {37296}, {}},
    {37329, RACE_HUMAN, 96, 324077, 343394, {37296}, {}},
};

std::vector<Route> const TrophyRoutes =
{
    {37210, 0, 98, 322078, 322078, {}, {86774}},
    {37211, 0, 98, 322078, 322078, {}, {86732}},
    {37221, 0, 98, 322078, 322078, {}, {86743}},
    {37222, 0, 98, 322078, 322078, {}, {86729}},
    {37223, 0, 98, 322078, 322078, {}, {86771}},
    {37224, 0, 98, 322078, 322078, {}, {87666}},
    {37225, 0, 98, 322078, 322078, {}, {86750}},
    {37226, 0, 98, 322078, 322078, {}, {86835}},
    {37520, 0, 98, 322078, 322078, {}, {88951}},
};

std::vector<Route> const AdditionalStoryRoutes =
{
    {33454, RACE_HUMAN, 90, 1000015, 1000015, {33450}, {74672}},
    {33454, RACE_ORC, 90, 1000015, 1000015, {33450}, {74672}},
    {CrippledCaravan, RACE_HUMAN, 90, 312116, 314581, {}, {76225}, 0, 0, {33075, 34019, 35450}},
    {33765, RACE_HUMAN, 90, 314149, 352534, {}, {80162}, 0, 0, {33075}},
    {33728, RACE_ORC, 94, 377222, 377222, {33724}, {88847}, 0, 0, {}, 123203},
    {33754, RACE_ORC, 94, 326544, 326544, {34683}, {88849}, 0, 0, {}, 122884},
    {34088, RACE_HUMAN, 94, 378795, 378795, {34087}, {75752}},
    {34452, RACE_HUMAN, 94, 330962, 378821, {33530, 33917, 33920, 34351, 34407}, {}},
    {34685, RACE_HUMAN, 94, 377215, 329640, {}, {}},
    {34685, RACE_ORC, 94, 377214, 329640, {}, {}},
    {34696, RACE_ORC, 94, 378815, 330953, {34971}, {}},
    {34697, RACE_ORC, 92, 343637, 343622, {}, {}, 0, 0, {35151}},
    {34701, RACE_HUMAN, 94, 378816, 330962, {34981}, {}},
    {34704, RACE_HUMAN, 92, 343636, 343623, {}, {}, 0, 0, {35063}},
    {34711, RACE_HUMAN, 94, 377206, 377207, {34912}, {}},
    {34712, RACE_ORC, 94, 377212, 377213, {34890}, {}},
    {34971, RACE_ORC, 94, 377197, 377198, {34870}, {}},
    {34981, RACE_HUMAN, 94, 377196, 377199, {34980}, {}},
    {35026, RACE_HUMAN, 92, 343641, 343643, {35730}, {113009}, 0, 0, {35665}},
    {35026, RACE_ORC, 92, 343649, 343643, {35730}, {113009}, 0, 0, {35025}},
    {35091, RACE_HUMAN, 96, 343430, 343430, {35089, 35090, 36384}, {82265}},
    {35091, RACE_ORC, 96, 343430, 343430, {35089, 35090, 36384}, {82265}},
    {35231, RACE_ORC, 98, 376766, 376877, {35232}, {}},
    {35293, RACE_HUMAN, 96, 343393, 343395, {35286}, {}},
    {35393, RACE_HUMAN, 98, 376769, 376877, {35372}, {}},
    {35407, RACE_HUMAN, 96, 323789, 323789, {35380}, {82230}, 0, 0, {35353}},
    {35407, RACE_ORC, 96, 323789, 323789, {35380}, {82230}, 0, 0, {35353}},
    {35430, RACE_ORC, 92, 343569, 343572, {35406}, {}, 0, 0, {36474}},
    {35397, RACE_HUMAN, 98, 376769, 376770, {35372}, {81309, 83712}},
    {35398, RACE_HUMAN, 98, 376769, 376769, {35372}, {83662}},
    {35450, RACE_HUMAN, 90, 352237, 312116, {33256}, {}, 0, 0, {34054}},
    {36179, RACE_HUMAN, 96, 324860, 324899, {}, {81138}, 0, 0, {35619}},
    {36179, RACE_ORC, 96, 324860, 324899, {}, {81138}, 0, 0, {35620}},
    {36368, RACE_HUMAN, 92, 343605, 303341, {35708}, {}},
    {36434, RACE_HUMAN, 92, 343555, 302881, {33593}, {}, 0, 0, {33544}},
    {36434, RACE_ORC, 92, 343555, 302881, {33593}, {}, 0, 0, {33544}},
    {36474, RACE_ORC, 92, 343563, 369391, {35151}, {}},
    {36488, RACE_ORC, 92, 343575, 343576, {35429, 35433, 35434}, {}, 0, 0, {35432}},
    {36843, RACE_HUMAN, 94, 328934, 329640, {}, {}},
    {36843, RACE_ORC, 94, 328934, 329640, {}, {}},
    {37326, RACE_ORC, 96, 323911, 324077, {35277}, {}},
};

constexpr uint32 FarmerGehaarBreadcrumb = 35444;
constexpr ObjectGuid::LowType AncestorsTotem = 118731;

std::vector<Route> const ResumedStoryRoutes =
{
    {FarmerGehaarBreadcrumb, RACE_HUMAN, 90, 314800, 312116, {}, {}},
    {33082, RACE_HUMAN, 90, 309860, 356729, {33586}, {76224}, 0, 0, {}, AncestorsTotem},
};

std::vector<Route> const ItemStartRoutes =
{
    {35813, RACE_HUMAN, 92, 300853, 303888, {}, {113453}, 0, 0, {}},
    {35816, RACE_HUMAN, 92, 300823, 303888, {}, {113457}, 0, 0, {}},
    {35944, RACE_HUMAN, 92, 305128, 343636, {}, {113586}, 0, 0, {35063}},
    {35948, RACE_ORC, 92, 305128, 343637, {}, {113590}, 0, 0, {35151}},
    {36075, RACE_HUMAN, 92, 305149, 343636, {}, {114018}, 0, 0, {35063}},
    {36076, RACE_ORC, 92, 305149, 343637, {}, {114019}, 0, 0, {35151}},
    {36078, RACE_HUMAN, 92, 301835, 343636, {}, {114020}, 0, 0, {35063}},
    {36080, RACE_ORC, 92, 301835, 343637, {}, {114021}, 0, 0, {35151}},
    {36081, RACE_HUMAN, 92, 301665, 343636, {}, {114022}, 0, 0, {35063}},
    {36083, RACE_ORC, 92, 301665, 343637, {}, {114023}, 0, 0, {35151}},
    {36084, RACE_HUMAN, 92, 301829, 343636, {}, {114024}, 0, 0, {35063}},
    {36086, RACE_ORC, 92, 301829, 343637, {}, {114025}, 0, 0, {35151}},
    {36090, RACE_HUMAN, 92, 302668, 343636, {}, {114026}, 0, 0, {35063}},
    {36091, RACE_ORC, 92, 302668, 343637, {}, {114027}, 0, 0, {35151}},
    {36092, RACE_HUMAN, 92, 302670, 343636, {}, {114029}, 0, 0, {35063}},
    {36094, RACE_ORC, 92, 302670, 343637, {}, {114030}, 0, 0, {35151}},
    {36096, RACE_HUMAN, 92, 302658, 343636, {}, {114031}, 0, 0, {35063}},
    {36097, RACE_ORC, 92, 302658, 343637, {}, {114032}, 0, 0, {35151}},
    {36098, RACE_HUMAN, 92, 303009, 343636, {}, {114033}, 0, 0, {35063}},
    {36101, RACE_ORC, 92, 303009, 343637, {}, {114034}, 0, 0, {35151}},
    {36103, RACE_HUMAN, 92, 303019, 343636, {}, {114035}, 0, 0, {35063}},
    {36104, RACE_ORC, 92, 303019, 343637, {}, {114036}, 0, 0, {35151}},
    {36105, RACE_HUMAN, 92, 301700, 343636, {}, {114037}, 0, 0, {35063}},
    {36106, RACE_ORC, 92, 301700, 343637, {}, {114038}, 0, 0, {35151}},
    {36502, RACE_HUMAN, 92, 303524, 303888, {}, {116159}, 0, 0, {}},
    {36503, RACE_ORC, 92, 303524, 369393, {}, {116160}, 0, 0, {}},
};

std::vector<Route> const TanaanStoryRoutes =
{
    {38001, RACE_ORC, 100, 297987, 299610, {38577}, {90581, 90563, 90548}, 0, 0, {}, 0, true, 0, Tanaan},
    {38446, RACE_HUMAN, 100, 297955, 299518, {38581}, {91942, 91945, 91968}, 0, 0, {}, 0, true, 0, Tanaan},
    {38581, RACE_HUMAN, 100, 299518, 297955, {38445}, {90960, 91935}, 0, 0, {}, 0, true, 0, Tanaan},
};

std::vector<Route> const TanaanIntroRoutes =
{
    {34420, RACE_HUMAN, 90, 258186, 258487, {34393}, {}, 0, 0, {35933, 34392}, 0, false, 0, TanaanIntro},
    {34420, RACE_ORC, 90, 258186, 258487, {34393}, {}, 0, 0, {35933, 34392}, 0, false, 0, TanaanIntro},
    {HordeBledDry, RACE_ORC, 90, 259642, 258487, {}, {78529, 85141}, 0, 0,
        {35933, 34392, 34393, 34420}, SouthCage, false, 0, TanaanIntro},
    {34431, RACE_HUMAN, 90, 258874, 259655, {34429}, {79583, 79585, 79593}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425}, 0, false, 0, TanaanIntro},
    {34432, RACE_HUMAN, 90, 258870, 259654, {34429}, {79589}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425}, 0, false, 0, TanaanIntro},
    {34437, RACE_HUMAN, 90, 11075371, 259221, {34925}, {}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34434, 34436, 35019, 34439, 34442}, 0, false, 0, TanaanIntro},
    {34437, RACE_ORC, 90, 11075371, 259221, {34925}, {}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34740, 34741, 35005, 34439, 34442}, 0, false, 0, TanaanIntro},
    {34439, RACE_HUMAN, 90, 258964, 259221, {}, {80786, 80775}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34434, 34436, 35019}, 0, false, 0, TanaanIntro},
    {34439, RACE_ORC, 90, 258964, 259221, {}, {80786, 80775}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34740, 34741, 35005}, 0, false, 0, TanaanIntro},
    {34442, RACE_ORC, 90, 259221, 11075371, {34439}, {}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34741, 35005}, 0, false, 0, TanaanIntro},
    {34737, RACE_ORC, 90, 258874, 258900, {34429}, {79583, 79585, 79593}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425}, 0, false, 0, TanaanIntro},
    {34739, RACE_ORC, 90, 258876, 258895, {34429}, {79589}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425}, 0, false, 0, TanaanIntro},
    {34925, RACE_HUMAN, 90, 11075371, 11075371, {34442}, {112243}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34434, 34436, 35019, 34439}, 0, false, 0, TanaanIntro},
    {34925, RACE_ORC, 90, 11075371, 11075371, {34442}, {112243}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34740, 34741, 35005, 34439}, 0, false, 0, TanaanIntro},
    {34958, RACE_HUMAN, 90, 259313, 259313, {34439}, {117978}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34436, 35019, 34442}, 0, false, 0, TanaanIntro},
    {34958, RACE_ORC, 90, 259313, 259313, {34439}, {117978}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34741, 35005, 34442}, 0, false, 0, TanaanIntro},
    {GunpowderPlot, RACE_HUMAN, 90, 259262, 259262, {34439}, {112323, 80520}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34434, 34436, 35019, 34442}, PowderKeg, false, 0, TanaanIntro},
    {GunpowderPlot, RACE_ORC, 90, 259262, 259262, {34439}, {112323, 80520}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34740, 34741, 35005, 34442}, PowderKeg, false, 0, TanaanIntro},
    {AllianceBledDry, RACE_HUMAN, 90, 259643, 258487, {}, {82871, 85142}, 0, 0,
        {35933, 34392, 34393, 34420}, SouthCage, false, 0, TanaanIntro},
    {35241, RACE_ORC, 90, 259641, 258486, {}, {78507}, 0, 0, {35933, 34392, 34393, 34420}, 0, false, 0, TanaanIntro},
    {35242, RACE_HUMAN, 90, 259644, 258483, {}, {78507}, 0, 0, {35933, 34392, 34393, 34420}, 0, false, 0, TanaanIntro},
    {35933, RACE_HUMAN, 90, 258186, 258186, {34398}, {113579}, 0, 0, {}, 0, false, 0, TanaanIntro},
    {35933, RACE_ORC, 90, 258186, 258186, {34398}, {113579}, 0, 0, {}, 0, false, 0, TanaanIntro},
};

std::vector<Route> const HomeStretchRoutes =
{
    {HordeHomeStretch, RACE_ORC, 90, 259443, 259628, {34445}, {81024}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34740, 34741, 35005, 34439, 34442, 34925, 34437, 35747},
        0, false, 0, TanaanIntro},
    {AllianceHomeStretch, RACE_HUMAN, 90, 259443, 259628, {34445}, {81024}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423, 34425, 34429, 34434, 34436, 35019, 34439, 34442, 34925, 34437, 35747},
        0, false, 0, TanaanIntro},
};

std::vector<Route> const PotentialAllyRoutes =
{
    {HordePotentialAlly, RACE_ORC, 90, 258695, 258738, {34425}, {78996}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423}, 0, false, 0, TanaanIntro},
    {AlliancePotentialAlly, RACE_HUMAN, 90, 258695, 258737, {34425}, {79537}, 0, 0,
        {35933, 34392, 34393, 34420, 34422, 34423}, 0, false, 0, TanaanIntro},
};

std::vector<Route> const OutpostChoiceRoute =
{
    {OutpostChoice, RACE_HUMAN, 100, 317828, 376904, {34746}, {79679}, 0, 0, {}, DraftingTableSpawn},
};

std::vector<Route> const CopterRoute =
{
    {SurpriseParty, RACE_HUMAN, 100, 317828, 376905, {34678}, {79677}, 79676, 79676, {}, 0, true},
};

std::vector<Route> const BeatfaceRoutes =
{
    {33662, RACE_ORC, 94, 1000024, 1000018, {33685, 33689}, {82368}},
    {36438, RACE_HUMAN, 94, 146980574, 146980574, {36437, 36436}, {82368}},
};

std::vector<Route> const SaberonVinesRoute =
{
    {33663, RACE_ORC, 94, 1000024, 1000018, {33685, 33689}, {82369}},
    {36439, RACE_HUMAN, 94, 146980574, 0, {36437, 36436}, {82369}},
};

std::vector<Route> const FinalStepRoute =
{
    {FinalStep, RACE_ORC, 100, 377211, 377212, {34887, 34888, 34889}, {80335, 112196}, 0, 0, {34879}, 124433},
};

std::vector<Route> const WolfRoute =
{
    {33826, RACE_ORC, 94, 347609, 0, {32993}, {72864, 72500}},
};

struct CombatGuardian : DungeonGuardian
{
    CombatGuardian(DungeonPlayer& owner, Map& map) : DungeonGuardian(owner, map)
    {
        // A live player-owned minion receives this flag during SetMinion.
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
    }
};

std::string SqlIds(std::set<uint64> const& ids)
{
    std::string result;
    for (uint64 id : ids)
    {
        if (!result.empty())
            result += ',';
        result += std::to_string(id);
    }
    return result;
}

void LoadCombatFixture(std::vector<Route> const& routes, bool phased, bool itemStart, bool naturalItemLoot,
    std::set<uint64> const& additionalCreatureSpawns = {}, std::set<uint64> const& additionalSpellTargets = {},
    void (*prepareConditions)() = nullptr, std::set<uint64> const& additionalObjectSpawns = {},
    void (*prepareContent)() = nullptr, std::set<uint64> const& additionalSpellCasts = {})
{
    std::set<uint64> quests, questgivers, objectives, clickActors, smartActors, objectSpawns, gossipMenus;
    for (Route const& route : routes)
    {
        quests.insert(route.Quest);
        questgivers.insert({route.Giver, route.Receiver});
        objectives.insert(route.Credits.begin(), route.Credits.end());
        if (route.TalkObjectives)
            smartActors.insert(route.Credits.begin(), route.Credits.end());
        if (route.ObjectSpawn)
            objectSpawns.insert(route.ObjectSpawn);
        if (route.ClickActor)
        {
            if (route.GossipMenu)
                gossipMenus.insert(route.GossipMenu);
            else
                clickActors.insert(route.ClickActor);
            smartActors.insert(route.ClickActor);
            objectives.insert(route.ClickActor);
        }
    }
    bool const costOfWar = quests.count(CostOfWar);
    bool const homeStretch = quests.count(HordeHomeStretch) || quests.count(AllianceHomeStretch);
    bool const potentialAlly = quests.count(HordePotentialAlly) || quests.count(AlliancePotentialAlly);
    bool const outpostChoice = quests.count(OutpostChoice);
    bool const copter = quests.count(SurpriseParty) && clickActors.count(79676);
    if (quests.count(CrippledCaravan))
        smartActors.insert(Fiona);
    if (costOfWar)
        quests.insert(BlazeOfGlory);
    bool const farmerGehaar = quests.count(FarmerGehaarBreadcrumb);
    if (farmerGehaar)
        quests.insert({CrippledCaravan, 35450});
    std::string const questIds = SqlIds(quests);
    auto spawnGuids = questgivers;
    spawnGuids.insert(additionalCreatureSpawns.begin(), additionalCreatureSpawns.end());
    std::string const objectiveIds = objectives.empty() ? "0" : SqlIds(objectives);
    std::string const clickIds = SqlIds(clickActors);
    bool const ketya = objectives.count(Ketya);
    bool const bombs = clickActors.count(Firebomb);
    bool const gazloweTelescope = objectSpawns.count(123203) || objectSpawns.count(122884);
    bool const ancestorsTotem = objectSpawns.count(AncestorsTotem);
    bool const bledDry = objectSpawns.count(SouthCage);
    if (bledDry)
        objectSpawns.insert(EastCage);
    bool const gunpowder = objectSpawns.count(PowderKeg);
    bool const finalStep = quests.count(FinalStep);
    bool const saberonVines = quests.count(33663) || quests.count(36439);
    bool const charmingDeception = quests.count(CharmingDeceptionQuest);
    bool const terokkFall = quests.count(TerokkFall);
    if (terokkFall)
    {
        gossipMenus.insert(16737);
        smartActors.insert({81770, 82813, 83557, 83599, 83647});
    }
    if (gunpowder)
        objectSpawns.insert(MakeshiftPlunger);
    objectSpawns.insert(additionalObjectSpawns.begin(), additionalObjectSpawns.end());
    uint32 const mapId = routes.front().MapId;
    char const* phaseZones = terokkFall ? "6720,6722" : mapId == Tanaan ? "6723" : mapId == TanaanIntro ? "7025" : "6662,6719,6721,6722,6755,6878,7270,7299,7317";
    std::string const smartIds = SqlIds(smartActors);
    std::string const gossipIds = SqlIds(gossipMenus);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon AS SELECT * FROM legion_world.quest_template_addon");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=19 AND SourceEntry IN(" + questIds + "))" +
        " OR (SourceTypeOrReferenceId=1 AND SourceEntry IN(" + objectiveIds + "))" +
        (saberonVines ? " OR (SourceTypeOrReferenceId=13 AND SourceEntry=170025)" : "") +
        (costOfWar ? " OR (SourceTypeOrReferenceId=17 AND SourceEntry=158985)" : "") +
        (potentialAlly ? " OR (SourceTypeOrReferenceId=17 AND SourceEntry=159942)" : "") +
        (ancestorsTotem ? " OR (SourceTypeOrReferenceId=17 AND SourceEntry=153947)" : "") +
        (ketya ? " OR (SourceTypeOrReferenceId=23 AND SourceGroup=6662 AND SourceEntry=32)" : "") +
        (bombs ? " OR (SourceTypeOrReferenceId=23 AND SourceGroup=6722 AND SourceEntry=36)" : "") +
        (phased ? std::string(" OR (SourceTypeOrReferenceId=23 AND SourceGroup IN(") + phaseZones + "))" : "") +
        (additionalSpellTargets.empty() ? "" : " OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(" + SqlIds(additionalSpellTargets) + "))") +
        (additionalSpellCasts.empty() ? "" : " OR (SourceTypeOrReferenceId=17 AND SourceEntry IN(" + SqlIds(additionalSpellCasts) + "))") +
        (smartIds.empty() ? "" : " OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(" + smartIds + "))") +
        (gossipIds.empty() ? "" : " OR (SourceTypeOrReferenceId=15 AND SourceGroup IN(" + gossipIds + "))") +
        (clickIds.empty() ? "" : " OR (SourceTypeOrReferenceId=18 AND SourceGroup IN(" + clickIds + "))")).c_str());
    if (prepareConditions)
        prepareConditions();
    if (copter)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=79677");
    if (!smartIds.empty())
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
            "WHERE source_type=0 AND entryorguid IN(" + smartIds + ")").c_str());
    if (!clickIds.empty())
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells "
            "WHERE npc_entry IN(" + clickIds + ")").c_str());
    if (!gossipIds.empty())
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(" + gossipIds + ")").c_str());
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(" + gossipIds + ")").c_str());
    }
    if (costOfWar)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=158985");
    if (terokkFall)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (167316,167335,167317,178403)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN (167335,167522,167458,167883,167884,167885)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=83557");
    }
    if (costOfWar || bledDry)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(621,624,625)");
    if (homeStretch)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN(167421,163618,178256,167212,167213)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(740,817,818)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(740,817,818)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=167421");
    }
    if (potentialAlly)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN(159904,159942)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=648");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=648");
    }
    if (outpostChoice)
    {
        for (char const* table : {"playerchoice", "playerchoice_response", "playerchoice_response_reward",
            "playerchoice_response_reward_item", "playerchoice_response_reward_currency", "playerchoice_response_reward_faction"})
            WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ChoiceId=53", table, table);
    }
    for (char const* setting : {"LEGION_DRAENOR_ECHOES_SQL", "LEGION_DRAENOR_BURNING_SKY_SQL", "LEGION_DRAENOR_ARROWHEAD_SQL",
        "LEGION_DRAENOR_HIGHMAUL_PORTAL_SQL", "LEGION_DRAENOR_LAZY_PEON_SQL",
        "LEGION_DRAENOR_SHIPMENTS_SQL", "LEGION_DRAENOR_SPORE_TURRETS_SQL", "LEGION_DRAENOR_LEAFLING_SQL",
        "LEGION_DRAENOR_TROPHIES_SQL", "LEGION_DRAENOR_COST_OF_WAR_SQL", "LEGION_DRAENOR_COST_OF_WAR_REENTRY_SQL",
        "LEGION_DRAENOR_POTENTIAL_ALLY_SQL"})
        if (char const* migration = std::getenv(setting))
        {
            std::ifstream sql(migration);
            Require(bool(sql), "A scoped quest migration is missing");
            for (std::string statement; std::getline(sql, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE creature AS SELECT c.* FROM legion_world.creature c "
        "WHERE c.map=") + std::to_string(mapId) + " AND (c.guid IN(" + SqlIds(spawnGuids) + ") OR (" + (phased ? "c.phaseMask=1" : "c.phaseId=''") +
        " AND (c.id IN (SELECT w.Entry FROM legion_world.creature_template_wdb w WHERE w.Entry IN(" + objectiveIds + ") "
        "OR w.KillCredit1 IN(" + objectiveIds + ") OR w.KillCredit2 IN(" + objectiveIds + ")) "
        "OR c.id IN (SELECT t.Entry FROM legion_world.creature_template t JOIN legion_world.creature_loot_template l ON l.Entry=t.lootid "
        "WHERE l.Item IN (SELECT ObjectID FROM legion_world.quest_objectives WHERE Type=1 AND QuestID IN(" + questIds + "))))))" +
        (ketya ? " OR (c.map=1116 AND c.guid=377223 AND c.id=75986 AND c.phaseId='4231')" : "") +
        (bombs ? " OR (c.map=1116 AND c.id=81632 AND c.areaId=7163 AND c.phaseId='3432')" : "")).c_str());
    if (phased)
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(") + phaseZones + ")").c_str());
    else if (ketya || bombs)
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE ") +
            (ketya ? "zoneId=6662 AND entry=32" : "zoneId=6722 AND entry=36")).c_str());
    if (!objectSpawns.empty())
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=" +
            std::to_string(mapId) + " AND (guid IN(" + SqlIds(objectSpawns) + ")" +
            (charmingDeception ? " OR id=230714" : "") + ")").c_str());
    if (gunpowder)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=231119");
    if (saberonVines)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=117663");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(170688,170026,170025)");
        if (char const* migration = std::getenv("LEGION_DRAENOR_SABERON_SQL"))
        {
            for (auto table : {"gameobject", "gameobject_template", "creature_template", "spell_script_names", "conditions"})
            {
                auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
                Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                    "The Saberon migration requires isolated SQL shadow tables");
            }
            std::ifstream sql(migration);
            Require(bool(sql), "The Saberon migration is missing");
            std::stringstream statements;
            for (std::string line; std::getline(sql, line);)
                if (!line.starts_with("--"))
                    statements << line << '\n';
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
        sObjectMgr->LoadScriptNames();
        sObjectMgr->LoadCreatureTemplates();
        sObjectMgr->LoadGameObjectTemplate();
    }
    if (finalStep)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=231056");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(164202,162329,162328)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(80335,80389,81505,81507)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry IN(6969,6973)");
        WorldDatabase.DirectExecute("ALTER TABLE areatrigger_scripts ADD PRIMARY KEY (entry)");
        if (char const* migration = std::getenv("LEGION_DRAENOR_FINAL_STEP_SQL"))
        {
            for (auto table : {"creature_template", "spell_script_names", "areatrigger_scripts"})
            {
                auto result = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
                Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                    "The Final Step migration requires isolated SQL shadow tables");
            }
            std::ifstream sql(migration);
            Require(bool(sql), "The Final Step migration is missing");
            std::stringstream statements;
            for (std::string line; std::getline(sql, line);)
                if (!line.starts_with("--"))
                    statements << line << '\n';
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
        sObjectMgr->LoadScriptNames();
        sObjectMgr->LoadCreatureTemplates();
    }
    if (!additionalObjectSpawns.empty())
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT l.* FROM legion_world.gameobject_loot_template l "
            "WHERE l.Entry IN(SELECT DISTINCT t.Data1 FROM gameobject g JOIN legion_world.gameobject_template t ON t.entry=g.id WHERE t.type=3)");
    if (gazloweTelescope)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(465,476)");
    if (ancestorsTotem)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=424");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(" + questIds + ")").c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(" + questIds + ")").c_str());
    if (farmerGehaar)
        if (char const* migration = std::getenv("LEGION_DRAENOR_SOUTHERN_WILDS_SQL"))
        {
            std::ifstream sql(migration);
            Require(bool(sql), "The Southern Wilds migration is missing");
            std::stringstream statements;
            for (std::string line; std::getline(sql, line);)
                if (line.compare(0, 2, "--") != 0)
                    statements << line << '\n';
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT l.* FROM legion_world.creature_loot_template l "
        "WHERE l.Entry IN(SELECT DISTINCT t.lootid FROM creature c JOIN legion_world.creature_template t ON t.entry=c.id WHERE t.lootid>0)");
    if (itemStart && !naturalItemLoot)
        // Make the original positive loot rolls deterministic in this session's temporary table.
        for (Route const& route : routes)
            WorldDatabase.DirectPExecute("UPDATE creature_loot_template l JOIN legion_world.creature_template t ON l.Entry=t.lootid "
                "JOIN creature c ON c.id=t.Entry SET l.Chance=100 WHERE c.guid=%llu AND l.Item=%u "
                "AND l.Reference=0 AND l.QuestRequired=0 AND l.Chance>0", uint64(route.Giver), route.Credits.front());
    if (prepareContent)
        prepareContent();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sQuestDataStore->LoadQuests();
    if (outpostChoice)
        sObjectMgr->LoadDisplayChoiceData();
    if (copter)
        sSmartWaypointMgr->LoadFromDB();
    auto largest = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
    Require(bool(largest), "The scoped native creature placements are missing");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, largest->Fetch()[0].GetUInt64() + 1);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    if (!objectSpawns.empty())
    {
        auto largestObject = WorldDatabase.Query("SELECT MAX(guid) FROM gameobject");
        Require(bool(largestObject), "The scoped quest object placements are missing");
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, largestObject->Fetch()[0].GetUInt64() + 1);
        sObjectMgr->LoadGameobjects();
    }
    if (*questgivers.rbegin())
    {
        if (!itemStart)
            sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
    }
    if (gazloweTelescope || ancestorsTotem || costOfWar || bledDry || homeStretch || potentialAlly)
        sSpellMgr->LoadSpellScene();
    if (terokkFall)
        sSpellMgr->LoadSpellTargetPositions();
    if (costOfWar || homeStretch || potentialAlly || terokkFall)
        sSpellMgr->LoadSpellAreas();
    if (homeStretch || terokkFall || finalStep || saberonVines)
        sScriptDataStore->LoadSpellScriptNames();
    if (finalStep)
    {
        ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 2000000);
        sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
        sAreaTriggerDataStore->LoadAreaTriggerScripts();
    }
    (LootTemplates_Creature.*Access(BonusLootTableTag{}))();
    if (gunpowder || finalStep || !additionalObjectSpawns.empty())
        (LootTemplates_Gameobject.*Access(BonusLootTableTag{}))();
    if (ketya || bombs || phased)
        sObjectMgr->LoadPhaseDefinitions();
    if (!clickIds.empty())
        sObjectMgr->LoadNPCSpellClickSpells();
    if (!gossipIds.empty())
    {
        sObjectMgr->LoadNPCText();
        sGossipDataStore->LoadGossipMenuItems();
        sGossipDataStore->LoadGossipMenu();
    }
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    if (!smartIds.empty() || bledDry || homeStretch || quests.count(33662) || finalStep || saberonVines)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        if (!smartIds.empty())
            AddSC_SmartScripts();
        if (bledDry)
            AddSC_wod_bleeding_hollow_cages();
        if (homeStretch)
            AddSC_wod_dark_portal();
        if (quests.count(33662))
            AddSC_gorgrond_beatface_boulder();
        if (saberonVines)
            AddSC_gorgrond_saberon_vines();
        if (terokkFall)
            AddSC_terokk_fall();
        if (finalStep)
            AddSC_talador_final_step();
        sScriptMgr->SwapScriptContext(true);
    }
    if (homeStretch || terokkFall || finalStep || saberonVines)
        sScriptDataStore->ValidateSpellScripts();
    if (terokkFall || finalStep)
        sCreatureTextMgr->LoadCreatureTexts();
    if (!smartIds.empty())
        sSmartScriptMgr->LoadSmartAIFromDB();
}

void KillWithGuardian(DungeonPlayer& player, Map& map, Creature& enemy)
{
    Approach(player, map, enemy);
    CombatGuardian guardian(player, map);
    double const damage = std::ceil(double(enemy.GetHealth(&guardian)) * enemy.GetHealthMultiplierForTarget(&guardian)) + 1;
    Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid scaled guardian damage");
    guardian.DealDamage(&enemy, uint32(damage));
    Require(!enemy.IsAlive(), "The guardian did not deal the lethal hit");
    (player.*Access(BonusKillQueueTag{})).Update(100);
}

uint32 LootCreatureItem(DungeonPlayer& player, Creature& source, uint32 itemId)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = source.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    uint32 const before = player.GetItemCount(itemId);
    for (Loot* loot : {&source.loot, player.GetPersonalLoot(source.GetGUID())})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, loot->personal ? ALL_PERMISSION : OWNER_PERMISSION);
        for (auto const& item : response.Items)
            if (item.Loot.ItemID == itemId)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({loot->GetGUID(), item.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
            }
    }
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(release);
    return player.GetItemCount(itemId) - before;
}

void CheckTrophyRoute(Route const& route, uint8 race, bool baseline)
{
    Map map(Draenor, route.Quest + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2620000 + route.Quest * 4 + race);
    Prepare(player);
    player.SetLevel(route.Level);
    player.GetReputationMgr().LoadFromDB({});
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest && quest->IsAutoComplete() && quest->GetObjectives().size() == 1, "The original trophy turn-in shape changed");
    auto const& objective = quest->GetObjectives().front();
    Require(objective.Type == QUEST_OBJECTIVE_ITEM && objective.Amount == 1, "A trophy turn-in did not require one carried item");
    auto spawn = WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid LIMIT 1", route.Credits.front());
    Require(bool(spawn), "The matching rare spawn is missing");
    auto& rare = FindEnemy(map, spawn->Fetch()[0].GetUInt64());
    auto& gazmolf = FindEnemy(map, route.Receiver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = gazmolf.GetGUID();
    uint64 const money = player.GetMoney();
    int32 const reputation = player.GetReputationMgr().GetReputation(SteamwheedlePreservation);
    auto turnIn = [&] {
        Approach(player, map, gazmolf);
        player.GetSession()->HandleQuestGiverChooseReward(reward);
    };
    turnIn();
    Require(player.GetMoney() == money && player.GetReputationMgr().GetReputation(SteamwheedlePreservation) == reputation,
        "Gazmolf granted a reward before the trophy was carried");
    for (unsigned delivery = 1; delivery <= 2; ++delivery)
    {
        // The production loot odds stay intact. A failed roll can be retried on a fresh spawn of the same rare.
        bool looted = false;
        for (unsigned roll = 0; roll < 4 && !looted; ++roll)
        {
            if (!rare.IsAlive())
            {
                rare.RemoveCorpse(false);
                rare.Respawn(false);
            }
            Require(rare.IsAlive(), "The original rare was unavailable for a fresh loot roll");
            if (delivery == 2)
                KillWithGuardian(player, map, rare);
            else
                Kill(player, map, rare, race == RACE_ORC);
            uint32 const count = LootCreatureItem(player, rare, objective.ObjectID);
            Require(count <= 1, "The original creature generated multiple copies of a trophy");
            looted = count == 1;
        }
        Require(looted, "The native rare corpse did not deliver the matching trophy");
        uint64 const before = player.GetMoney();
        int32 const beforeRep = player.GetReputationMgr().GetReputation(SteamwheedlePreservation);
        turnIn();
        uint64 const paid = player.GetMoney();
        int32 const afterRep = player.GetReputationMgr().GetReputation(SteamwheedlePreservation);
        if (delivery == 2 && baseline)
        {
            Require(player.HasItemCount(objective.ObjectID, 1) && paid == before && afterRep == beforeRep,
                "The original one-time trophy restriction did not reproduce");
            player.DestroyItemCount(objective.ObjectID, 1, true);
            std::cout << "EXPECTED COUNTERFACTUAL quest " << route.Quest << " race " << unsigned(race) <<
                " blocked a genuine second trophy at Gazmolf\n";
            return;
        }
        Require(!player.HasItemCount(objective.ObjectID, 1) && paid > before && afterRep == beforeRep + 500,
            "Gazmolf did not exchange one actual trophy for money and 500 reputation");
        turnIn();
        Require(player.GetMoney() == paid && player.GetReputationMgr().GetReputation(SteamwheedlePreservation) == afterRep,
            "A repeated request paid for an already consumed trophy");
    }
    std::cout << "PASS quest " << route.Quest << " race " << unsigned(race) <<
        " credited 2 trophy turn-ins and received the reward\n";
}

uint32 ChooseReward(Player const& player, Quest const& quest)
{
    for (uint32 item : quest.RewardChoiceItemId)
        if (item)
            return item;
    if (auto options = sDB2Manager.GetQuestPackageItems(quest.PackageID))
        for (auto option : *options)
            if (player.CanSelectQuestPackageItem(option))
                return option->ItemID;
    if (auto options = sDB2Manager.GetQuestPackageItemsFallback(quest.PackageID); options && !options->empty())
        return options->front()->ItemID;
    return 0;
}

void AcceptAt(DungeonPlayer& player, Map& map, Creature& giver, uint32 quest)
{
    Approach(player, map, giver);
    WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    packet.QuestGiverGUID = giver.GetGUID();
    packet.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(packet);
}

void Click(DungeonPlayer& player, Creature& target)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = target.GetGUID();
    GameTime::UpdateGameTimers();
    player.GetSession()->HandleSpellClick(packet);
    for (uint32 t = 0; t < 6000; t += 50)
        player.Unit::Update(50);
}

void CheckPortalAdmission(bool baseline)
{
    Map map(Draenor, 35159, 0, DIFFICULTY_NONE);
    DungeonPlayer visitor(map, RACE_HUMAN, 2700021);
    Prepare(visitor);
    auto& portal = FindEnemy(map, 317011);
    auto guid = portal.GetGUID();
    Approach(visitor, map, portal);
    Click(visitor, portal);
    Creature* active = map.GetCreature(guid);
    Require(active, "The original portal disappeared without its delay");
    active->Update(5100);
    map.RemoveAllObjectsInRemoveList();
    Creature const* remaining = map.GetCreature(guid);
    bool const available = remaining && remaining->IsVisible() && remaining->IsAlive();
    Require(available != baseline, "Unexpected Highmaul portal availability after a click without either quest");
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL the shared Highmaul portal was consumed by a visitor without either quest\n";
    else
        std::cout << "PASS shared Highmaul portal stayed available after a visit without either quest\n";
}

void CheckPeonAdmission(bool baseline)
{
    Map map(Draenor, MoreLazyPeons, 0, DIFFICULTY_NONE);
    DungeonPlayer visitor(map, RACE_ORC, 2700021);
    DungeonPlayer actor(map, RACE_ORC, 2700022);
    DungeonPlayer bystander(map, RACE_ORC, 2700023);
    Prepare(visitor);
    Prepare(actor);
    Prepare(bystander);
    auto& first = FindEnemy(map, 315601);
    Approach(visitor, map, first);
    Click(visitor, first);
    first.Update(5100);
    Require(first.IsVisible() != baseline, "Unexpected Lazy Peon availability after clicking without a quest");
    auto& giver = FindEnemy(map, 315595);
    for (DungeonPlayer* participant : {&actor, &bystander})
    {
        participant->SetRewardedQuest(34795);
        AcceptAt(*participant, map, giver, MoreLazyPeons);
        Require(participant->GetQuestStatus(MoreLazyPeons) == QUEST_STATUS_INCOMPLETE, "Thrall did not offer More Lazy Peons");
    }
    auto& peon = FindEnemy(map, 315603);
    Approach(visitor, map, giver);
    Approach(bystander, map, peon);
    Approach(actor, map, peon, 2.f);
    Click(actor, peon);
    Require(actor.GetQuestObjectiveData(MoreLazyPeons, LazyPeon) == (baseline ? 0 : 1) &&
        bystander.GetQuestObjectiveData(MoreLazyPeons, LazyPeon) == (baseline ? 1 : 0),
        "Lazy Peon did not credit the expected player with a closer unrelated participant");
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL an unrelated visitor consumed a Lazy Peon and the closest player took another clicker's credit\n";
    else
    {
        Click(actor, peon);
        Require(actor.GetQuestObjectiveData(MoreLazyPeons, LazyPeon) == 1, "The same Lazy Peon was counted twice");
        peon.Update(5100);
        Require(!peon.IsVisible(), "A successfully handled Lazy Peon did not follow its original despawn");
        std::cout << "PASS Lazy Peon rejected a visitor and credited the actual clicker once\n";
    }
}

void CheckActorPhase(DungeonPlayer& player, Map& map, ObjectGuid::LowType spawn, uint16 phase, bool visible)
{
    auto& actor = FindEnemy(map, spawn);
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Approach(player, map, actor);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    Require(zone == placement->zoneId && area == placement->areaId, "The phased actor is outside its authored zone and area");
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.HasPhaseId(phase) == visible && player.InSamePhase(&actor) == visible,
        "The native phase did not match the quest state");
}

void CheckArrowheadAdmission(bool baseline)
{
    Map map(Draenor, ArrowheadGarrison, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2700010);
    Prepare(player);
    player.SetLevel(98);
    auto& overlook = FindEnemy(map, 376905);
    auto& garrison = FindEnemy(map, 376904);
    AcceptAt(player, map, garrison, ArrowheadGarrison);
    Require(player.IsActiveQuest(ArrowheadGarrison) == baseline, "Unexpected garrison offer before Operation: Surprise Party");
    player.SetRewardedQuest(SurpriseParty);
    if (baseline)
    {
        AcceptAt(player, map, overlook, ArrowheadOverlook);
        Require(player.IsActiveQuest(ArrowheadOverlook), "The original simultaneous Arrowhead offers did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 34720 offered before 34682 and coexisted with 34717\n";
        return;
    }

    auto abandon = [&](uint32 quest)
    {
        WorldPackets::Quest::QuestLogRemoveQuest packet{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        packet.Entry = player.FindQuestSlot(quest);
        player.GetSession()->HandleQuestLogRemoveQuest(packet);
        Require(!player.IsActiveQuest(quest), "The active Arrowhead variant could not be abandoned");
    };
    AcceptAt(player, map, overlook, ArrowheadOverlook);
    Require(player.IsActiveQuest(ArrowheadOverlook), "The overlook variant was unavailable after Surprise Party");
    AcceptAt(player, map, garrison, ArrowheadGarrison);
    Require(!player.IsActiveQuest(ArrowheadGarrison), "The garrison variant coexisted with the active overlook variant");
    abandon(ArrowheadOverlook);
    AcceptAt(player, map, garrison, ArrowheadGarrison);
    Require(player.IsActiveQuest(ArrowheadGarrison), "The garrison variant was unavailable after abandoning the overlook variant");
    AcceptAt(player, map, overlook, ArrowheadOverlook);
    Require(!player.IsActiveQuest(ArrowheadOverlook), "The overlook variant coexisted with the active garrison variant");
    abandon(ArrowheadGarrison);
    AcceptAt(player, map, overlook, ArrowheadOverlook);
    Require(player.IsActiveQuest(ArrowheadOverlook), "The overlook variant was unavailable after abandoning the garrison variant");
    std::cout << "PASS Arrowhead variants require Surprise Party and are exclusive while active in either order\n";
}

void UpdateQuestPhase(DungeonPlayer& player, Map& map, WorldObject& actor)
{
    Approach(player, map, actor);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void CheckCostOfWar(Route const& route, bool baseline)
{
    Map map(TanaanIntro, route.Quest + route.Race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + route.Quest * 4 + route.Race);
    Prepare(player);
    player.SetLevel(route.Level);
    for (uint32 prerequisite : route.PhaseHistory)
        player.SetRewardedQuest(prerequisite);

    Creature& giver = FindEnemy(map, route.Giver);
    UpdateQuestPhase(player, map, giver);
    AcceptAt(player, map, giver, CostOfWar);
    Require(!player.IsActiveQuest(CostOfWar) && !player.HasSceneStatus(RunAwayScene, SCENE_LAUNCH),
        "Cost of War began before the Portal's Power reward");
    player.SetRewardedQuest(route.Prerequisites.front());
    UpdateQuestPhase(player, map, giver);
    Require(player.InSamePhase(&giver) && !player.HasSceneStatus(RunAwayScene, SCENE_LAUNCH),
        "The initial Khadgar phase or quest admission changed");
    AcceptAt(player, map, giver, CostOfWar);
    Require(player.GetQuestStatus(CostOfWar) == QUEST_STATUS_COMPLETE && player.GetQuestStatus(BlazeOfGlory) == QUEST_STATUS_NONE,
        "Khadgar did not accept the original Cost of War quest before Blaze of Glory");

    Creature& receiver = FindEnemy(map, route.Receiver);
    UpdateQuestPhase(player, map, receiver);
    Require(!player.InSamePhase(&receiver), "The destination Khadgar appeared without a completed scene");
    if (baseline)
    {
        Require(!player.HasAura(RunAway) && !player.HasSceneStatus(RunAwayScene, SCENE_LAUNCH),
            "The expected old Run Away scene lockout did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 34420 race " << uint32(route.Race) <<
            " Khadgar remains hidden when Blaze of Glory is not started\n";
        return;
    }

    Require(player.HasAura(RunAway) && player.HasSceneStatus(RunAwayScene, SCENE_LAUNCH),
        "The original Run Away scene did not launch");
    uint32 instance = 0;
    for (auto const& [id, scene] : player.*Access(CostOfWarSceneInstancesTag{}))
        if (scene == RunAwayScene)
            instance = std::max(instance, id);
    Require(instance != 0, "No original Run Away scene instance was published to the player");
    WorldPackets::Scene::SceneInstance playback{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    playback.SceneInstanceID = instance;
    if (route.Race == RACE_ORC)
        player.GetSession()->HandleScenePlaybackCanceled(playback);
    else
        player.GetSession()->HandleScenePlaybackComplete(playback);
    UpdateQuestPhase(player, map, receiver);
    Require(player.HasSceneStatus(RunAwayScene, SCENE_COMPLETE) && !player.HasAura(RunAway) && player.InSamePhase(&receiver),
        "The acknowledged Run Away scene did not reveal the original destination Khadgar");

    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = CostOfWar;
    reward.QuestGiverGUID = receiver.GetGUID();
    uint64 const before = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const after = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(CostOfWar) && after > before && player.GetMoney() == after,
        "The original Khadgar did not reward Cost of War exactly once");
    AcceptAt(player, map, receiver, BlazeOfGlory);
    Require(player.IsActiveQuest(BlazeOfGlory) && !player.HasAura(RunAway),
        "The normal Blaze of Glory follow-up was not available after the reward");

    DungeonPlayer returning(map, route.Race, 2700071 + route.Race);
    Prepare(returning);
    returning.SetLevel(route.Level);
    for (uint32 prerequisite : route.PhaseHistory)
        returning.SetRewardedQuest(prerequisite);
    returning.SetRewardedQuest(route.Prerequisites.front());
    returning.SetRewardedQuest(CostOfWar);
    UpdateQuestPhase(returning, map, receiver);
    Require(!returning.HasSceneStatus(RunAwayScene, SCENE_LAUNCH), "A rewarded quest replayed the Run Away scene on entry");
    if (std::getenv("LEGION_DRAENOR_COST_OF_WAR_REENTRY_BASELINE"))
    {
        Require(!returning.InSamePhase(&receiver), "The expected old Khadgar re-entry lockout did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 34420 race " << uint32(route.Race) <<
            " Khadgar is hidden after re-entry with a rewarded quest and no scene receipt\n";
        return;
    }
    Require(returning.InSamePhase(&receiver), "A player who already rewarded Cost of War cannot see the follow-up on re-entry");
    AcceptAt(returning, map, receiver, BlazeOfGlory);
    Require(returning.IsActiveQuest(BlazeOfGlory), "A returning player could not accept Blaze of Glory");
    UpdateQuestPhase(returning, map, receiver);
    Require(!returning.InSamePhase(&receiver) && !returning.HasAura(RunAway),
        "The restored handoff phase remained after the returned player began Blaze of Glory");
    std::cout << "PASS quest 34420 race " << uint32(route.Race) <<
        " credited 1 original scene and received the reward\n";
}

void CheckItemStartRoute(Route const& route, bool naturalItemLoot)
{
    Map map(Draenor, route.Quest + route.Race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + route.Quest * 4 + route.Race);
    Prepare(player);
    player.SetLevel(route.Level);
    for (uint32 prerequisite : route.PhaseHistory)
        player.SetRewardedQuest(prerequisite);

    Quest const* definition = sQuestDataStore->GetQuestTemplate(route.Quest);
    uint32 const itemId = route.Credits.front();
    ItemTemplate const* item = sObjectMgr->GetItemTemplate(itemId);
    Require(definition && definition->GetObjectives().empty() && definition->SourceItemId == itemId &&
        item && item->GetStartQuestID() == route.Quest, "The native quest-starting item relationship changed");
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The quest was active before looting its starter");

    Creature& source = FindEnemy(map, route.Giver);
    UpdateQuestPhase(player, map, source);
    Require(player.InSamePhase(&source), "The original loot source is outside the player's story phase");
    unsigned const attempts = naturalItemLoot ? 48 : 1;
    for (unsigned attempt = 0; attempt < attempts && !player.IsActiveQuest(route.Quest); ++attempt)
    {
        if (!source.IsAlive())
        {
            source.RemoveCorpse(false);
            source.Respawn(false);
        }
        Kill(player, map, source, route.Race == RACE_ORC);
        LootCreatureItem(player, source, itemId);
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasItemCount(itemId, 1),
        "Native loot did not start the quest and consume the original starter");

    Creature& receiver = FindEnemy(map, route.Receiver);
    UpdateQuestPhase(player, map, receiver);
    Require(player.InSamePhase(&receiver), "The original quest receiver is outside its story phase");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = receiver.GetGUID();
    uint64 const before = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const after = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.IsActiveQuest(route.Quest) && after > before &&
        player.GetMoney() == after, "The original actor did not grant the item-started reward exactly once");
    source.RemoveCorpse(false);
    source.Respawn(false);
    Kill(player, map, source, route.Race != RACE_ORC);
    LootCreatureItem(player, source, itemId);
    Require(!player.IsActiveQuest(route.Quest) && !player.HasItemCount(itemId, 1), "The rewarded starter dropped again");
    std::cout << "PASS quest " << route.Quest << " race " << uint32(route.Race) <<
        " credited 1 original quest starter and received the reward\n";
}

void CollectQuestItems(DungeonPlayer& player, Map& map, QuestObjective const& objective)
{
    uint32 const item = objective.ObjectID;
    auto placements = WorldDatabase.PQuery("SELECT DISTINCT c.guid FROM creature c "
        "JOIN legion_world.creature_template t ON t.Entry=c.id JOIN creature_loot_template l ON l.Entry=t.lootid "
        "WHERE l.Item=%u ORDER BY c.guid", item);
    Require(bool(placements), "The original quest item has no loaded loot source");
    std::vector<Creature*> sources;
    do
        sources.push_back(&FindEnemy(map, placements->Fetch()[0].GetUInt64()));
    while (placements->NextRow());
    uint32 const required = uint32(objective.Amount);
    uint32 count = player.GetItemCount(item);
    // Retry genuine deaths at their original spawns when the ordinary loot rolls fall short.
    for (unsigned attempt = 0; attempt < 12 && count < required; ++attempt)
    {
        for (Creature* creature : sources)
        {
            Creature& source = *creature;
            UpdateQuestPhase(player, map, source);
            if (!player.InSamePhase(&source))
                continue;
            if (!source.IsAlive())
            {
                source.RemoveCorpse(false);
                source.Respawn(false);
            }
            Kill(player, map, source, attempt % 2 == 1);
            count += LootCreatureItem(player, source, item);
            if (count >= required)
                break;
        }
    }
    if (count && count < required)
        player.DestroyItemCount(item, count, true);
    Require(count >= required, "The original loot sources did not provide the required quantity");
}

void UseQuestObject(DungeonPlayer& player, Map& map, ObjectGuid::LowType spawn, QuestObjective const& objective)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == uint32(objective.ObjectID) && placement->mapid == map.GetId(),
        "The original quest object placement changed");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), placement->id, spawn));
    Require(object && object->GetGoType() == GAMEOBJECT_TYPE_GOOBER && objective.Amount == 1, "The original quest object was not available");
    object->Update(5100);
    UpdateQuestPhase(player, map, *object);
    Require(player.InSamePhase(object), "The original quest object is outside the player's story phase");
    Use(player, *object);
    Require(player.GetQuestObjectiveData(objective.QuestID, objective.ObjectID) == 1, "The original use did not credit the quest");
}

void TalkToObjective(DungeonPlayer& player, Map& map, QuestObjective const& objective)
{
    auto placement = WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid LIMIT 1", objective.ObjectID);
    Require(bool(placement), "The original conversation actor is missing");
    auto& actor = FindEnemy(map, placement->Fetch()[0].GetUInt64());
    UpdateQuestPhase(player, map, actor);
    Require(player.InSamePhase(&actor), "The original conversation actor is outside the player's story phase");
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    Require(player.GetQuestObjectiveData(objective.QuestID, objective.ObjectID) == 1, "The original conversation did not credit the quest");
}

void UseGazloweTelescope(DungeonPlayer& player, Map& map, ObjectGuid::LowType spawn, QuestObjective const& objective)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->mapid == map.GetId(), "The original telescope placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* telescope = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), placement->id, spawn));
    Require(telescope && telescope->GetGoType() == GAMEOBJECT_TYPE_GOOBER && objective.Amount == 1,
        "The original telescope is not available");
    auto const& goober = telescope->GetGOInfo()->goober;
    auto const* spell = sSpellMgr->GetSpellInfo(goober.spell);
    auto const* scene = spell ? spell->GetEffect(EFFECT_0) : nullptr;
    auto const* credit = spell ? spell->GetEffect(EFFECT_1) : nullptr;
    Require(goober.questID == int32(objective.QuestID) && scene && scene->ApplyAuraName == SPELL_AURA_ACTIVATE_SCENE &&
        credit && credit->Effect == SPELL_EFFECT_KILL_CREDIT && credit->MiscValue == objective.ObjectID,
        "The original telescope spell does not match the scene and objective");
    telescope->Update(5100);
    UpdateQuestPhase(player, map, *telescope);
    Require(player.InSamePhase(telescope), "The original telescope is outside the player's story phase");
    Use(player, *telescope);
    for (uint32 t = 0; t < 5000 && player.IsNonMeleeSpellCast(false); t += 50)
        player.Unit::Update(50);
    Require(player.GetQuestObjectiveData(objective.QuestID, objective.ObjectID) == 1 &&
        player.HasSceneStatus(scene->MiscValue, SCENE_LAUNCH), "The original telescope did not publish its scene and quest credit");
}

void UseBleedingHollowCage(DungeonPlayer& player, Map& map, QuestObjective const& objective)
{
    bool const south = objective.ObjectID == 82871 || objective.ObjectID == 85141;
    ObjectGuid::LowType const spawn = south ? SouthCage : EastCage;
    uint32 const entry = south ? 229352 : 229353;
    uint32 const scene = south ? 625 : 624;
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original slave cage placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* cage = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(cage && cage->GetGoType() == GAMEOBJECT_TYPE_GOOBER && cage->GetGOInfo()->GetLockId() == 93 && objective.Amount == 1,
        "The original slave cage is not available");
    cage->Update(5100);
    UpdateQuestPhase(player, map, *cage);
    Require(player.InSamePhase(cage), "The original slave cage is outside the player's story phase");
    auto const sceneCount = [&]
    {
        auto const& instances = player.*Access(CostOfWarSceneInstancesTag{});
        return std::count_if(instances.begin(), instances.end(), [scene](auto const& instance) { return instance.second == scene; });
    };
    auto const opening = [&]
    {
        constexpr uint32 Tinkering = 6477;
        WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
        packet.Cast.SpellID = Tinkering;
        packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(map.GetId(), Tinkering,
            sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
        packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
        packet.Cast.Target.Unit = cage->GetGUID();
        player.GetSession()->HandleCastSpellOpcode(packet);
        for (uint32 t = 0; t < 6000; t += 50)
            player.Unit::Update(50);
    };
    auto const credit = [&] { return player.GetQuestObjectiveData(objective.QuestID, objective.ObjectID); };
    Approach(player, map, *cage, 35.f);
    opening();
    Require(!credit() && !sceneCount(), "A distant cast opened the original slave cage");
    Approach(player, map, *cage);
    Use(player, *cage);
    WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    report.Guid = cage->GetGUID();
    player.GetSession()->HandleGameobjectReportUse(report);
    Require(!credit() && !sceneCount() && cage->getLootState() == GO_READY, "A click bypassed the cage lock");
    opening();
    if (!player.IsActiveQuest(objective.QuestID))
    {
        Require(!credit() && !sceneCount() && cage->getLootState() == GO_READY, "The cage opened before quest acceptance");
        return;
    }
    Require(credit() == 1 && sceneCount() == 1 && player.HasSceneStatus(scene, SCENE_LAUNCH),
        "The original opening spell did not publish the slave scene and quest credit");
    opening();
    Require(credit() == 1 && sceneCount() == 1, "The cage opening repeated a scene or quest credit");
}

GameObject& FindOriginalGameObject(Map& map, ObjectGuid::LowType spawn, uint32 entry)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original object placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, spawn));
    Require(object, "The original object is unavailable");
    object->Update(5100);
    return *object;
}

void OpenQuestObject(DungeonPlayer& player, GameObject& object, uint32 spell)
{
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(object.GetMapId(), spell,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    packet.Cast.Target.Unit = object.GetGUID();
    player.GetSession()->HandleCastSpellOpcode(packet);
    for (uint32 t = 0; t < 6000; t += 50)
        player.Unit::Update(50);
}

void TakeQuestObjectLoot(DungeonPlayer& player, Map& map, GameObject& chest, uint32 item,
    uint32 quantity = 1, uint32 lock = 43, uint32 openSpell = 6478)
{
    UpdateQuestPhase(player, map, chest);
    Require(chest.GetGoType() == GAMEOBJECT_TYPE_CHEST && chest.GetGOInfo()->GetLockId() == lock &&
        player.InSamePhase(&chest), "The original quest chest is outside the player's story phase");
    OpenQuestObject(player, chest, openSpell);
    Require(player.GetLootGUID() == chest.GetGUID() && chest.getLootState() == GO_ACTIVATED,
        "The original chest did not publish its loot");
    auto* loot = chest.IsPersonal() ? player.GetPersonalLoot(chest.GetGUID()) : &chest.loot;
    Require(loot, "The original chest had no loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto slot = std::find_if(response.Items.begin(), response.Items.end(),
        [item](auto const& loot) { return loot.Loot.ItemID == item; });
    Require(slot != response.Items.end() && slot->Quantity == quantity, "The original chest did not contain the expected quest items");
    uint32 const before = player.GetItemCount(item);
    WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
    request.Loot.push_back({loot->GetGUID(), slot->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(request);
    Require(player.GetItemCount(item) == before + quantity, "The original chest items were not stored");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = chest.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckDraftingTable(Route const& route, uint32 response, uint32 chosen, uint32 alternative)
{
    Map map(Draenor, OutpostChoice + response, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2790000 + response);
    Prepare(player);
    player.SetLevel(route.Level);
    constexpr uint32 ChoiceCredit = 79679;
    struct RemoveRewardItem
    {
        DungeonPlayer& Player;
        ~RemoveRewardItem()
        {
            if (Player.HasItemCount(116395, 1))
                Player.DestroyItemCount(116395, Player.GetItemCount(116395), true);
        }
    } cleanup{player};
    auto& thaelin = FindEnemy(map, route.Giver);
    UpdateQuestPhase(player, map, thaelin);
    AcceptAt(player, map, thaelin, OutpostChoice);
    Require(!player.IsActiveQuest(OutpostChoice), "Thaelin allowed the choice before its quest prerequisite");
    player.SetRewardedQuest(route.Prerequisites.front());
    AcceptAt(player, map, thaelin, OutpostChoice);
    Require(player.GetQuestStatus(OutpostChoice) == QUEST_STATUS_INCOMPLETE, "Thaelin did not offer A Choice to Make");
    auto& table = FindOriginalGameObject(map, route.ObjectSpawn, DraftingTable);
    UpdateQuestPhase(player, map, table);
    Require(player.InSamePhase(&table) && table.GetGoType() == GAMEOBJECT_TYPE_GOOBER && table.GetGOInfo()->GetLockId() == 93 &&
        table.GetGOInfo()->goober.spell == 160921, "The original drafting table is not available");
    OpenQuestObject(player, table, 6477);
    Require(table.getLootState() == GO_ACTIVATED, "The original spell did not open the table");
    Require(player.GetQuestObjectiveData(OutpostChoice, ChoiceCredit) == 0, "Opening the choice was credited as selection");
    WorldPackets::Misc::ChoiceResponse selection{WorldPacket(CMSG_CHOICE_RESPONSE)};
    selection.ChoiceID = 53;
    selection.ResponseID = response;
    player.GetSession()->HandleChoiceResponse(selection);
    for (uint32 t = 0; t < 3000; t += 50)
        player.Unit::Update(50);
    Require(player.GetQuestObjectiveData(OutpostChoice, ChoiceCredit) == 1 &&
        player.GetQuestStatus(OutpostChoice) == QUEST_STATUS_COMPLETE, "The original selection did not complete A Choice to Make");
    auto& receiver = FindEnemy(map, route.Receiver);
    UpdateQuestPhase(player, map, receiver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = OutpostChoice;
    reward.QuestGiverGUID = receiver.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(OutpostChoice) && !player.IsActiveQuest(OutpostChoice) && player.GetMoney() == money, "D'kaan did not give one reward");
    Require(player.GetQuestRewardStatus(chosen) && player.GetQuestStatus(alternative) == QUEST_STATUS_NONE,
        "The table choice did not persist just the selected outpost");
    std::cout << "PASS choice quest " << OutpostChoice << " response " << response << " was rewarded\n";
}

void CheckCopter(Route const& route)
{
    constexpr uint32 Copter = 79677;
    Map map(Draenor, SurpriseParty, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2790082);
    Prepare(player);
    player.SetLevel(route.Level);
    auto& thaelin = FindEnemy(map, route.Giver);
    UpdateQuestPhase(player, map, thaelin);
    AcceptAt(player, map, thaelin, SurpriseParty);
    Require(!player.IsActiveQuest(SurpriseParty), "Thaelin allowed the operation before 34678");
    player.SetRewardedQuest(route.Prerequisites.front());
    player.SetRewardedQuest(34674);
    AcceptAt(player, map, thaelin, SurpriseParty);
    Require(player.GetQuestStatus(SurpriseParty) == QUEST_STATUS_INCOMPLETE, "Thaelin did not offer the operation");
    auto& launch = FindEnemy(map, 317829);
    UpdateQuestPhase(player, map, launch);
    Require(player.InSamePhase(&launch), "The original copter is not available in phase 3282");
    auto const* path = sSmartWaypointMgr->GetPath(Copter);
    Require(path && path->size() == 8, "The original copter route does not have eight waypoints");
    Click(player, launch);
    bool boarded = false;
    bool released = false;
    for (uint32 t = 0; t < 95000; t += 50)
    {
        player.Unit::Update(50);
        auto const summoned = *player.GetSummonList(Copter);
        for (auto guid : summoned)
            if (auto* aircraft = map.GetCreature(guid))
                aircraft->Update(50);
        map.MoveAllCreaturesInMoveList();
        auto* vehicle = player.GetVehicleCreatureBase();
        if (vehicle && vehicle->GetEntry() == Copter && vehicle->GetVehicleKit() &&
            vehicle->GetVehicleKit()->GetPassenger(0) == &player)
            boarded = true;
        if (boarded && !player.GetVehicleBase())
        {
            released = true;
            break;
        }
    }
    Require(boarded && released && player.GetDistance2d(2312.75f, 5603.13f) < 35.0f,
        "Thaelin's copter did not board the owner and dismount at its original endpoint");
    Require(player.GetQuestObjectiveData(SurpriseParty, route.ClickCredit) == 1, "The original route did not give one copter credit");
    auto& receiver = FindEnemy(map, route.Receiver);
    UpdateQuestPhase(player, map, receiver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = SurpriseParty;
    reward.QuestGiverGUID = receiver.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(SurpriseParty) && !player.IsActiveQuest(SurpriseParty) && player.GetMoney() == money, "Ogir did not give one reward");
    std::cout << "PASS the original copter boarding, movement, dismount and reward\n";
}

int32 AvailableQuestPackageReward(Player const& player, Quest const& quest)
{
    if (auto const* items = sDB2Manager.GetQuestPackageItems(quest.PackageID))
        for (auto item : *items)
            if (player.CanSelectQuestPackageItem(item))
                return item->ItemID;
    if (auto const* fallback = sDB2Manager.GetQuestPackageItemsFallback(quest.PackageID); fallback && !fallback->empty())
        return fallback->front()->ItemID;
    return 0;
}

void LoadWolfFixture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(347609,347684,333598,1000013)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32993,33826)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(32993,33826)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6720 AND entry IN(48,49)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE (source_type=0 AND entryorguid IN(72373,72500,72864,73097)) OR (source_type=9 AND entryorguid IN(7286400,7309700,7309701,7309702,7309703))");
    if (char const* migration = std::getenv("LEGION_DRAENOR_WOLF_SQL"))
    {
        std::ifstream sql(migration);
        Require(bool(sql), "The scoped Torash migration is missing");
        for (std::string statement; std::getline(sql, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=72500");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6720 AND SourceEntry IN(48,49)) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(72373,72500,72864,73097)) OR (SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry=149340) OR (SourceTypeOrReferenceId=18 AND SourceGroup=72500) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(32993,33826))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sQuestDataStore->LoadQuests();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1000014);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckWolf(bool guardianKiller, bool baseline)
{
    constexpr uint32 Prior = 32993, Quest = 33826, Durkath = 73097, Torash = 72864, Nerok = 72500;
    Map map(Draenor, Quest, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_ORC, guardianKiller ? 2790027 : 2790026);
    Prepare(player);
    player.SetLevel(94);
    player.SetRewardedQuest(32992);
    auto* prior = sQuestDataStore->GetQuestTemplate(Prior);
    player.AddQuestAndCheckCompletion(prior, nullptr);
    // Begin at the earlier quest's handoff with its located-Karg objective already earned.
    player.SetQuestObjectiveData(prior, &prior->GetObjectives().front(), 1);
    player.CompleteQuest(Prior);
    auto& karg = FindEnemy(map, 347609);
    UpdateQuestPhase(player, map, karg);
    Require(player.InSamePhase(&karg) && karg.hasInvolvedQuest(Prior), "The original preceding Karg handoff is unavailable");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Prior;
    reward.QuestGiverGUID = karg.GetGUID();
    auto const* items = sDB2Manager.GetQuestPackageItems(prior->PackageID);
    if (items)
        for (auto item : *items)
            if (player.CanSelectQuestPackageItem(item))
            {
                reward.ItemChoiceID = item->ItemID;
                break;
            }
    if (!reward.ItemChoiceID)
        if (auto* const fallback = sDB2Manager.GetQuestPackageItemsFallback(prior->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    struct RemoveEarlierReward
    {
        DungeonPlayer& Player;
        uint32 Item;
        ~RemoveEarlierReward()
        {
            if (Item && Player.HasItemCount(Item, 1))
                Player.DestroyItemCount(Item, Player.GetItemCount(Item), true);
        }
    } earlier{player, uint32(reward.ItemChoiceID)};
    Require(reward.ItemChoiceID, "There is no original reward choice for the Karg handoff");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Prior), "The preceding original Karg turn-in was not rewarded");
    Creature* companion = nullptr;
    for (uint32 t = 0; t < 12000 && !companion; t += 50)
    {
        player.Unit::Update(50);
        for (auto guid : *player.GetSummonList(Durkath))
            if (auto* spawned = map.GetCreature(guid); spawned && spawned->IsAlive())
            {
                companion = spawned;
                break;
            }
    }
    Require(companion && companion->GetOwnerGUID() == player.GetGUID(), "The real Karg reward did not produce the private companion");
    auto const companionGuid = companion->GetGUID();
    AcceptAt(player, map, *companion, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Durkath did not offer Where's My Wolf?!");
    auto& cage = FindEnemy(map, 347684);
    UpdateQuestPhase(player, map, cage);
    Require(!player.InSamePhase(&cage), "Nerok was visible before Torash's defeat");
    auto& master = FindEnemy(map, 333598);
    UpdateQuestPhase(player, map, master);
    CombatGuardian guardian(player, map);
    Unit& attacker = guardianKiller ? static_cast<Unit&>(guardian) : static_cast<Unit&>(player);
    master.AI()->AttackStart(&attacker);
    Require(master.getVictim() == &attacker, "Torash did not engage the actual attacker");
    double const damage = std::ceil(double(master.GetHealth(&attacker)) * master.GetHealthMultiplierForTarget(&attacker)) + 1;
    if (!guardianKiller)
        attacker.DealDamage(&master, 1);
    attacker.DealDamage(&master, uint32(damage));
    for (uint32 t = 0; t < 23000 && master.IsAlive(); t += 50)
    {
        master.Update(50);
        player.Unit::Update(50);
        if (auto* active = map.GetCreature(companionGuid))
            active->Update(50);
    }
    (player.*Access(BonusKillQueueTag{})).Update(100);
    Require(!master.IsAlive(), "The scripted Torash surrender did not end his encounter");
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(Quest, Torash), "The original Torash credit failure did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL Torash surrendered and died without credit\n";
        return;
    }
    Require(player.GetQuestObjectiveData(Quest, Torash) == 1, "The original Beastmaster did not give Torash credit");
    UpdateQuestPhase(player, map, cage);
    Require(player.InSamePhase(&cage), "Nerok did not appear after Torash's defeat");
    Click(player, cage);
    for (uint32 t = 0; t < 5000; t += 50)
        player.Unit::Update(50);
    Require(player.GetQuestObjectiveData(Quest, Nerok) == 1 && player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE,
        "Clicking the original Nerok did not give rescue credit");
    auto const* wolves = player.GetSummonList(76528);
    Require(std::any_of(wolves->begin(), wolves->end(), [&](auto guid)
    {
        auto* wolf = map.GetCreature(guid);
        return wolf && wolf->IsAlive() && wolf->GetOwnerGUID() == player.GetGUID();
    }), "The original click did not summon the player's Nerok");
    companion = map.GetCreature(companionGuid);
    Require(companion && companion->IsAlive(), "The same private companion is missing at turn-in");
    UpdateQuestPhase(player, map, *companion);
    reward.QuestID = Quest;
    reward.QuestGiverGUID = companionGuid;
    reward.ItemChoiceID = 0;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Quest) && !player.IsActiveQuest(Quest) && player.GetMoney() == money, "Durkath did not give one reward");
    std::cout << "PASS original Karg reward, Torash " << (guardianKiller ? "guardian" : "player")
        << ", Nerok freeing and one reward\n";
}

void CheckBeatface(Route const& route)
{
    constexpr uint32 Boulder = 232258, Beatface = 82296, Breach = 82368;
    Position const approach{6787.30f, 919.80f, 145.5f, 1.9f};
    Position const camp{6788.28f, 904.531f, 148.969f, 1.90987f};
    Map map(Draenor, 300, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + route.Quest * 4 + route.Race);
    DungeonPlayer visitor(map, route.Race, 2620000 + route.Quest * 4 + route.Race + 24);
    Prepare(player);
    Prepare(visitor);
    player.SetLevel(route.Level);
    visitor.SetLevel(route.Level);
    auto& guide = FindEnemy(map, route.Giver);
    UpdateQuestPhase(player, map, guide);
    AcceptAt(player, map, guide, route.Quest);
    Require(!player.IsActiveQuest(route.Quest), "Beatface was offered without its prerequisites");
    for (uint32 prerequisite : route.Prerequisites)
        player.SetRewardedQuest(prerequisite);
    AcceptAt(player, map, guide, route.Quest);
    Require(player.IsActiveQuest(route.Quest), "The original guide did not offer Beatface");

    auto enter = [&](DungeonPlayer& actor, Position const& position)
    {
        map.LoadGrid(position.GetPositionX(), position.GetPositionY());
        map.PlayerRelocation(&actor, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
        uint32 zone = 0, area = 0;
        actor.GetZoneAndAreaId(zone, area);
        actor.UpdateZone(zone, area);
        actor.GetPhaseMgr().Recalculate();
        actor.GetPhaseMgr().Update();
        sScriptMgr->OnUpdate(&actor, 500);
    };
    auto findStone = [&]()
    {
        std::list<GameObject*> stones;
        player.GetGameObjectListWithEntryInGrid(stones, Boulder, 12.0f);
        for (auto* stone : stones)
            if (auto scope = stone->GetQuestObjectScope().lock(); scope && scope->Owner == player.GetGUID())
                return stone;
        return static_cast<GameObject*>(nullptr);
    };
    auto report = [](DungeonPlayer& actor, ObjectGuid guid)
    {
        WorldPackets::GameObject::GameObjReportUse request{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        request.Guid = guid;
        actor.GetSession()->HandleGameobjectReportUse(request);
    };
    auto tick = [&](uint32 duration)
    {
        for (uint32 passed = 0; passed < duration; passed += 50)
        {
            GameTime::UpdateGameTimers();
            player.Unit::Update(50);
            std::list<Creature*> beatfaces;
            player.GetCreatureListWithEntryInGrid(beatfaces, Beatface, 32.0f);
            for (auto* actor : beatfaces)
                actor->Update(50);
            map.MoveAllCreaturesInMoveList();
            map.RemoveAllObjectsInRemoveList();
        }
    };

    enter(player, approach);
    enter(visitor, approach);
    auto* stone = findStone();
    Require(stone && stone->CanCollideWith(&player) && !stone->CanCollideWith(&visitor),
        "The original boulder must provide collision only to its quest owner");
    ObjectGuid const first = stone->GetGUID();
    report(visitor, first);
    Require(visitor.GetSummonList(Beatface)->empty(), "A bystander used another player's boulder");
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = first;
    player.GetSession()->HandleGameObjectUse(use);
    report(player, first);
    tick(250);
    auto const* summons = player.GetSummonList(Beatface);
    Require(summons->size() == 1, "The two interaction packets must publish exactly one native Beatface");
    auto* ally = map.GetCreature(*summons->begin());
    Require(ally && ally->HasQuestObjectScope() && !player.GetQuestObjectiveData(route.Quest, Breach),
        "The boulder must wait for the real scoped ally's impact");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(route.Quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    tick(2000);
    Require(!map.GetGameObject(first) && !player.IsActiveQuest(route.Quest), "Abandonment retained the quest boulder");

    UpdateQuestPhase(player, map, guide);
    AcceptAt(player, map, guide, route.Quest);
    enter(player, approach);
    stone = findStone();
    Require(stone && stone->GetGUID() != first, "A new quest attempt did not publish its own boulder");
    auto const retry = stone->GetGUID();
    report(player, retry);
    tick(5000);
    Require(!map.GetGameObject(retry) && player.GetQuestObjectiveData(route.Quest, Breach) == 1 &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "Beatface's completed movement and impact did not open the path");
    report(player, retry);
    enter(player, camp);
    uint32 const receiverEntry = route.Quest == 33662 ? 82222 : 85431;
    std::list<Creature*> receivers;
    player.GetCreatureListWithEntryInGrid(receivers, receiverEntry, 12.0f);
    auto receiver = std::find_if(receivers.begin(), receivers.end(), [&](Creature* actor)
    {
        auto* summon = actor->ToTempSummon();
        return summon && summon->GetSummonerGUID() == player.GetGUID() && actor->hasInvolvedQuest(route.Quest);
    });
    Require(receiver != receivers.end(), "The original quest receiver was missing behind the boulder");
    UpdateQuestPhase(player, map, **receiver);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = (*receiver)->GetGUID();
    reward.ItemChoiceID = ChooseReward(player, *quest);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    auto const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetMoney() == money, "Beatface did not reward exactly once");
    for (uint32 item : quest->RewardItemId)
        if (item && player.GetItemCount(item))
            player.DestroyItemCount(item, player.GetItemCount(item), true);
    if (reward.ItemChoiceID && player.GetItemCount(reward.ItemChoiceID))
        player.DestroyItemCount(reward.ItemChoiceID, player.GetItemCount(reward.ItemChoiceID), true);
    std::cout << "PASS quest " << route.Quest << " authentic boulder, native summon, movement, abandon/retry and original reward\n";
}

void CheckSaberonVines(Route const& route)
{
    constexpr uint32 Vine = 235381, Shredder = 85275, Breach = 82369, Altauur = 85431;
    bool const alliance = route.Race == RACE_HUMAN;
    Position const approach{6940.5f, 795.0f, 148.8f, 3.4f};
    Position const camp{6921.21f, 789.775f, 155.946f, 1.87658f};
    Map map(Draenor, route.Quest, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2877010);
    DungeonPlayer visitor(map, route.Race, 2877011);
    Prepare(player);
    Prepare(visitor);
    player.SetLevel(route.Level);
    visitor.SetLevel(route.Level);
    auto& guide = FindEnemy(map, route.Giver);
    UpdateQuestPhase(player, map, guide);
    AcceptAt(player, map, guide, route.Quest);
    Require(!player.IsActiveQuest(route.Quest), "The original Shredder offer lacks its prerequisites");
    for (uint32 prerequisite : route.Prerequisites)
    {
        player.SetRewardedQuest(prerequisite);
        visitor.SetRewardedQuest(prerequisite);
    }
    AcceptAt(player, map, guide, route.Quest);
    Require(player.IsActiveQuest(route.Quest), "The original Shredder offer is missing");
    UpdateQuestPhase(visitor, map, guide);
    AcceptAt(visitor, map, guide, route.Quest);
    Require(visitor.IsActiveQuest(route.Quest), "The second player could not accept the same quest");
    auto enter = [&](DungeonPlayer& actor, Position const& point)
    {
        map.LoadGrid(point.GetPositionX(), point.GetPositionY());
        map.PlayerRelocation(&actor, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
        uint32 zone = 0, area = 0;
        actor.GetZoneAndAreaId(zone, area);
        actor.UpdateZone(zone, area);
        actor.GetPhaseMgr().Recalculate();
        actor.GetPhaseMgr().Update();
        sScriptMgr->OnUpdate(&actor, 500);
    };
    auto findVines = [&](DungeonPlayer& owner)
    {
        std::list<GameObject*> barriers;
        owner.GetGameObjectListWithEntryInGrid(barriers, Vine, 12.0f);
        auto it = std::find_if(barriers.begin(), barriers.end(), [&](GameObject const* barrier)
        {
            auto scope = barrier->GetQuestObjectScope().lock();
            return scope && scope->Owner == owner.GetGUID() && !scope->Cancelled;
        });
        return it == barriers.end() ? nullptr : *it;
    };
    auto tick = [&](uint32 duration)
    {
        bool satInVehicle = false;
        for (uint32 passed = 0; passed < duration; passed += 50)
        {
            GameTime::UpdateGameTimers();
            player.Unit::Update(50);
            if (auto* vehicle = player.GetVehicle(); vehicle && vehicle->GetBase()->GetEntry() == Shredder &&
                vehicle->GetPassenger(0) == &player)
                satInVehicle = true;
            std::list<Creature*> shredders;
            player.GetCreatureListWithEntryInGrid(shredders, Shredder, 36.0f);
            for (auto* shredder : shredders)
                shredder->Update(50);
            map.MoveAllCreaturesInMoveList();
            map.RemoveAllObjectsInRemoveList();
        }
        return satInVehicle;
    };
    auto use = [](DungeonPlayer& actor, GameObject const& barrier)
    {
        WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        report.Guid = barrier.GetGUID();
        actor.GetSession()->HandleGameobjectReportUse(report);
    };
    auto findAltauur = [&](DungeonPlayer& owner) -> Creature*
    {
        std::list<Creature*> receivers;
        owner.GetCreatureListWithEntryInGrid(receivers, Altauur, 20.0f);
        for (auto* receiver : receivers)
            if (owner.canSeeOrDetect(receiver) && receiver->IsAlive() && !receiver->IsDespawn())
                return receiver;
        return nullptr;
    };

    enter(player, camp);
    Require(!player.GetQuestObjectiveData(route.Quest, Breach), "Entering without cutting granted credit");
    Require(!alliance || !findAltauur(player), "Altauur appeared before camp entry with a real breach");
    enter(player, approach);
    enter(visitor, approach);
    auto* barrier = findVines(player);
    auto* visitorBarrier = findVines(visitor);
    Require(barrier && barrier->CanCollideWith(&player) && !barrier->CanCollideWith(&visitor),
        "The original vine placement needs owner-only collision");
    Require(visitorBarrier && visitorBarrier->CanCollideWith(&visitor) && !visitorBarrier->CanCollideWith(&player),
        "The second player has no independent vine barrier");
    use(visitor, *barrier);
    Require(visitor.GetSummonList(Shredder)->empty(), "A visitor used another player's vine barrier");
    ObjectGuid const abandoned = barrier->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(route.Quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    tick(250);
    Require(!map.GetGameObject(abandoned), "Abandonment retained the old vines");
    UpdateQuestPhase(player, map, guide);
    AcceptAt(player, map, guide, route.Quest);
    enter(player, approach);
    barrier = findVines(player);
    Require(barrier && barrier->GetGUID() != abandoned, "Retry did not publish new vines");
    auto const cutBarrier = barrier->GetGUID();
    use(player, *barrier);
    use(player, *barrier);
    Require(tick(3500), "The original click did not seat the player in the Shredder");
    barrier = map.GetGameObject(cutBarrier);
    Require(barrier && barrier->GetGoState() == GO_STATE_ACTIVE && barrier->GetCustomData() == 170025 &&
        !player.GetVehicle() && player.GetSummonList(Shredder)->empty(),
        "Cutting did not open the vines and dismount the Shredder");
    Require(!player.GetQuestObjectiveData(route.Quest, Breach), "Cutting without entering the camp granted credit");
    Require(visitorBarrier->GetGoState() == GO_STATE_READY && !visitor.GetQuestObjectiveData(route.Quest, Breach),
        "Opening the owner's vines affected a second player's barrier");

    PathGenerator wayIntoCamp(&player);
    Require(wayIntoCamp.CalculatePath(camp) && (wayIntoCamp.GetPathType() & PATHFIND_NORMAL) &&
        !(wayIntoCamp.GetPathType() & (PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)),
        "The original vine entrance did not lead into Steamscar Rise by a ground route");
    auto const end = wayIntoCamp.GetActualEndPosition();
    Require(camp.GetExactDist(end.x, end.y, end.z) < 3.0f && wayIntoCamp.GetTotalLength() > 10.0f,
        "The ground route did not reach the camp beyond the barrier");
    Movement::MoveSplineInit walk(player);
    walk.MovebyPath(wayIntoCamp.GetPath());
    walk.SetVelocity(player.GetSpeed(MOVE_WALK));
    auto const duration = walk.Launch();
    Require(duration > 0, "The ground approach spline did not launch");
    for (uint32 elapsed = 0; elapsed < uint32(duration) + 100; elapsed += 50)
    {
        tick(50);
        sScriptMgr->OnUpdate(&player, 50);
    }
    Require(player.GetExactDist(&camp) < 3.0f, "The movement spline did not carry the player into the camp");
    Require(player.GetQuestObjectiveData(route.Quest, Breach) == 1 &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "Entering after the cut did not give one credit");
    Creature* firstReceiver = alliance ? findAltauur(player) : nullptr;
    ObjectGuid const firstReceiverGuid = firstReceiver ? firstReceiver->GetGUID() : ObjectGuid::Empty;
    enter(player, guide.GetPosition());
    Require(player.GetAreaId() != 7304 && player.GetQuestObjectiveData(route.Quest, Breach) == 1,
        "Leaving Steamscar Rise lost earned quest credit");
    if (firstReceiver)
    {
        firstReceiver->Update(120100);
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetCreature(firstReceiverGuid), "The first personal turn-in actor did not expire while the player was away");
    }
    enter(player, camp);
    Creature* receiver = alliance ? findAltauur(player) : &FindEnemy(map, route.Receiver);
    if (alliance && std::getenv("LEGION_DRAENOR_SABERON_RECEIVER_BASELINE"))
    {
        Require(!receiver, "The prior server unexpectedly published an Altauur receiver for the vine path");
        std::cout << "EXPECTED COUNTERFACTUAL quest 36439 retained the camp credit but had no receiver\n";
        return;
    }
    Require(receiver && player.IsWithinDistInMap(receiver, INTERACTION_DISTANCE),
        "The faction turn-in actor was absent after coming back to the camp");
    if (alliance)
    {
        Require(receiver->ToTempSummon() && receiver->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
            firstReceiverGuid && receiver->GetGUID() != firstReceiverGuid && !visitor.canSeeOrDetect(receiver),
            "The original player did not regain a new private Altauur after leaving");
        sScriptMgr->OnUpdate(&player, 50);
        Require(findAltauur(player) == receiver, "Rechecking Camp replaced the current personal receiver");
    }
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = receiver->GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    auto const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetMoney() == money, "The faction receiver did not reward the quest exactly once");
    std::cout << "PASS quest " << route.Quest << " real Shredder seat, private cut, native ground route, return to camp and one faction reward\n";
}

void CheckMorkurkCombat(Creature& boss, DungeonPlayer& protectedPlayer, DungeonPlayer& exposedPlayer,
    DungeonPlayer& outsider, Creature& protectedEmitter, Creature& exposedEmitter)
{
    constexpr uint32 Warning = 162586, Annihilation = 162597, Shield = 162625;
    Require(!protectedEmitter.GetAreaObject(Shield) && !exposedEmitter.GetAreaObject(Shield),
        "Morkurk's shields appeared as soon as the scroll was read");

    Map& map = *boss.GetMap();
    auto const originalEmitter = protectedEmitter.GetPosition();
    auto const arenaCenter = boss.GetPosition();
    // Sample genuine damage protection with an explicit overlap, even when the
    // original dome is completely outside the polygon at this facing.
    map.CreatureRelocation(&protectedEmitter, arenaCenter.GetPositionX() + 8.0f, arenaCenter.GetPositionY(),
        arenaCenter.GetPositionZ(), originalEmitter.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    Approach(protectedPlayer, map, protectedEmitter);
    Approach(exposedPlayer, map, boss, -4.0f);
    Approach(outsider, map, boss, -3.0f);
    for (auto* subject : {&protectedPlayer, &exposedPlayer, &outsider})
    {
        subject->SetMaxHealth(10000000);
        subject->SetFullHealth();
    }

    boss.AddThreat(&protectedPlayer, 100.0f);
    boss.AddThreat(&exposedPlayer, 1.0f);
    boss.CombatStart(&protectedPlayer);
    auto advanceToAnnihilation = [&]()
    {
        for (uint32 t = 0; t < 45000; t += 100)
        {
            boss.Unit::Update(100);
            boss.AI()->UpdateAI(100);
            if (auto* cast = boss.GetCurrentSpell(CURRENT_GENERIC_SPELL); cast &&
                cast->getState() == SPELL_STATE_PREPARING && cast->GetSpellInfo()->Id == Annihilation)
                return;
        }
        Require(false, "Morkurk did not begin his native five-second attack");
    };

    advanceToAnnihilation();
    auto* warning = boss.GetAreaObject(Warning);
    auto* shield = protectedEmitter.GetAreaObject(Shield);
    auto* otherShield = exposedEmitter.GetAreaObject(Shield);
    Require(warning, "Morkurk's cast did not publish its warning before impact");
    Require(shield && otherShield && shield->GetRealEntry() == 2403 && otherShield->GetRealEntry() == 2403,
        "Morkurk did not create both engaged players' native domes");
    Require(shield->GetDuration() == 6000 && shield->HasQuestObjectScope(),
        "The dome did not receive its finite duration and owner's scope");
    Require(protectedPlayer.canSeeOrDetect(shield) && !exposedPlayer.canSeeOrDetect(shield) &&
        !outsider.canSeeOrDetect(shield) && exposedPlayer.canSeeOrDetect(otherShield) &&
        protectedPlayer.canSeeOrDetect(warning), "A dome was visible outside its owning player's scope");

    Require(shield->IsInArea(&protectedPlayer) && !otherShield->IsInArea(&exposedPlayer),
        "The fixture did not place one combatant inside a dome and the other outside");

    auto const protectedHealth = protectedPlayer.GetHealth();
    auto const exposedHealth = exposedPlayer.GetHealth();
    auto const outsiderHealth = outsider.GetHealth();
    for (uint32 t = 0; t < 6000 && !boss.GetAreaObject(Annihilation); t += 100)
        boss.Unit::Update(100);
    auto* impact = boss.GetAreaObject(Annihilation);
    Require(impact && impact->IsInArea(&protectedPlayer) && impact->IsInArea(&exposedPlayer) && impact->IsInArea(&outsider),
        "The actual impact did not cover the protected, exposed and unrelated players");
    Require(protectedPlayer.GetHealth() == protectedHealth && exposedPlayer.IsAlive() &&
        exposedPlayer.GetHealth() < exposedHealth && outsider.GetHealth() == outsiderHealth &&
        !protectedEmitter.GetAreaObject(Shield) && !exposedEmitter.GetAreaObject(Shield),
        "The actual impact did not hit only the exposed combatant or left a completed cast's shield active");
    std::cout << "PASS Morkurk's real impact hit only the exposed combatant inside the native polygon\n";

    advanceToAnnihilation();
    Require(boss.GetAreaObject(Warning) && protectedEmitter.GetAreaObject(Shield) && exposedEmitter.GetAreaObject(Shield),
        "Morkurk could not create fresh domes for the next cast");
    auto const beforeInterrupt = exposedPlayer.GetHealth();
    boss.InterruptNonMeleeSpells(false, Annihilation);
    boss.AI()->UpdateAI(100);
    for (uint32 t = 0; t < 500; t += 50)
        boss.Unit::Update(50);
    Require(!boss.GetAreaObject(Warning) && !protectedEmitter.GetAreaObject(Shield) && !exposedEmitter.GetAreaObject(Shield) &&
        exposedPlayer.GetHealth() == beforeInterrupt, "The interrupted cast did damage or left an active area");
    map.CreatureRelocation(&protectedEmitter, originalEmitter.GetPositionX(), originalEmitter.GetPositionY(),
        originalEmitter.GetPositionZ(), originalEmitter.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    std::cout << "PASS interrupting Morkurk removed the warning and both private domes\n";
}

void CheckFinalStep(Route const& route)
{
    constexpr uint32 NexusLoot = 112196, Morkurk = 80335, Scroll = 112542, ScrollSpell = 164202;
    Map map(Draenor, FinalStep, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2790090);
    std::unique_ptr<DungeonPlayer> member;
    std::unique_ptr<DungeonPlayer> outsider;
    std::unique_ptr<Group, decltype([](Group* group) { group->Disband(true); })> party;
    Prepare(player);
    player.SetLevel(route.Level);
    struct RemoveTestItems
    {
        DungeonPlayer* Player;
        uint32 Reward = 0;
        ~RemoveTestItems()
        {
            if (Player)
                for (uint32 item : {Scroll, NexusLoot, Reward})
                    if (item && Player->HasItemCount(item, 1))
                        Player->DestroyItemCount(item, Player->GetItemCount(item), true);
        }
    } cleanup{&player};
    auto& krelas = FindEnemy(map, route.Giver);
    auto accept = [&](DungeonPlayer& subject)
    {
        for (uint32 history : route.PhaseHistory)
            subject.SetRewardedQuest(history);
        UpdateQuestPhase(subject, map, krelas);
        Require(subject.InSamePhase(&krelas), "The original Krelas was outside the quest phase");
        for (uint32 prerequisite : route.Prerequisites)
            subject.SetRewardedQuest(prerequisite);
        AcceptAt(subject, map, krelas, FinalStep);
        Require(subject.GetQuestStatus(FinalStep) == QUEST_STATUS_INCOMPLETE, "Krelas did not offer The Final Step");
    };
    if (std::getenv("LEGION_DRAENOR_FINAL_STEP_PARTY"))
    {
        member = std::make_unique<DungeonPlayer>(map, route.Race, 2790091);
        outsider = std::make_unique<DungeonPlayer>(map, route.Race, 2790092);
        Prepare(*member);
        Prepare(*outsider);
        member->SetLevel(route.Level);
        outsider->SetLevel(route.Level);
        player.SetName("TaladorLeader");
        member->SetName("TaladorMember");
        for (auto* subject : {&player, member.get()})
            sWorld->AddCharacterInfo(subject->GetGUID(), subject->GetSession()->GetAccountId(), subject->GetName(),
                GENDER_MALE, subject->getRace(), subject->getClass(), route.Level);
        auto group = std::make_unique<Group>();
        Require(group->Create(&player), "Could not create the isolated Talador party");
        sGroupMgr->AddGroup(group.get());
        party.reset(group.release());
        Require(party->AddMember(member.get()), "Could not add the second player to the Talador party");
        accept(*member);
        accept(*outsider);
    }
    RemoveTestItems memberCleanup{member.get()};
    RemoveTestItems outsiderCleanup{outsider.get()};
    accept(player);
    auto findOwned = [&](DungeonPlayer& owner, uint32 entry, uint32 spell)
    {
        Creature* found = nullptr;
        size_t count = 0;
        for (auto const& guid : *owner.GetSummonList(entry))
            if (auto* creature = map.GetCreature(guid); creature && creature->IsAlive() && creature->HasQuestObjectScope() &&
                !creature->IsQuestObjectExpired() &&
                creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spell)
            {
                found = creature;
                ++count;
            }
        Require(count <= 1, "The Final Step duplicated a player-owned actor");
        return found;
    };
    auto owns = [&](uint32 entry, uint32 spell) { return findOwned(player, entry, spell); };
    for (uint32 t = 0; t < 1000; t += 50)
        player.Unit::Update(50);
    Require(player.HasAura(162326) && owns(80389, 162328), "The accepted quest did not publish the real Krelas companion");
    auto& boss = FindEnemy(map, 378813);
    UpdateQuestPhase(player, map, boss);
    auto readScroll = [&](DungeonPlayer& subject)
    {
        Item* scroll = subject.GetItemByEntry(Scroll);
        Require(scroll, "The original quest did not provide the Mass Teleportation scroll");
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = scroll->GetGUID();
        use.bagIndex = scroll->GetBagSlot();
        use.slot = scroll->GetSlot();
        use.Cast.SpellID = ScrollSpell;
        subject.GetSession()->HandleUseItemOpcode(use);
        for (uint32 t = 0; t < 3500; t += 50)
            subject.Unit::Update(50);
    };
    auto const roster = {81500u,81503u,81504u,81505u,81507u,81508u,81509u,81511u,81512u,81513u,81434u};
    if (std::getenv("LEGION_DRAENOR_FINAL_STEP_RETRY"))
    {
        readScroll(player);
        auto* firstKrelas = owns(80389, 162328);
        Require(firstKrelas, "Krelas did not appear before abandoning");
        auto const firstKrelasGuid = firstKrelas->GetGUID();
        std::vector<ObjectGuid> firstRoster;
        for (auto entry : roster)
        {
            auto* ally = owns(entry, 164202);
            Require(ally, "First acceptance did not publish the complete roster");
            firstRoster.push_back(ally->GetGUID());
        }

        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(FinalStep);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(!player.IsActiveQuest(FinalStep) && !player.HasItemCount(Scroll, 1),
            "Abandonment retained the quest or its scroll");
        auto canceled = [&](ObjectGuid const& guid)
        {
            auto const* actor = map.GetCreature(guid);
            return !actor || actor->IsQuestObjectExpired();
        };
        Require(canceled(firstKrelasGuid) && std::all_of(firstRoster.begin(), firstRoster.end(), canceled),
            "Abandonment retained a live first-attempt actor scope");

        UpdateQuestPhase(player, map, krelas);
        AcceptAt(player, map, krelas, FinalStep);
        for (uint32 t = 0; t < 1000; t += 50)
            player.Unit::Update(50);
        auto* newKrelas = owns(80389, 162328);
        Require(newKrelas && newKrelas->GetGUID() != firstKrelasGuid && player.HasAura(162326),
            "Reacceptance did not publish a new Krelas companion");
        UpdateQuestPhase(player, map, boss);
        Require(!player.GetQuestObjectiveData(FinalStep, Morkurk),
            "Reacceptance carried over old Morkurk credit");
        std::cout << "PASS The Final Step abandonment cleared the old actor scopes and reacceptance supplied fresh Krelas and scroll\n";
    }

    bool const guardianFinisher = !std::getenv("LEGION_DRAENOR_FINAL_STEP_PLAYER_KILL");
    if (guardianFinisher)
        boss.AI()->AttackStart(&player);
    readScroll(player);
    if (member)
    {
        UpdateQuestPhase(*member, map, boss);
        UpdateQuestPhase(*outsider, map, boss);
        readScroll(*member);
        auto checkVisibility = [&](uint32 entry, uint32 spell)
        {
            auto* leaderActor = owns(entry, spell);
            auto* memberActor = findOwned(*member, entry, spell);
            Require(leaderActor && memberActor && leaderActor != memberActor &&
                player.canSeeOrDetect(leaderActor) && member->canSeeOrDetect(memberActor) &&
                !player.canSeeOrDetect(memberActor) && !member->canSeeOrDetect(leaderActor) &&
                !outsider->canSeeOrDetect(leaderActor) && !outsider->canSeeOrDetect(memberActor),
                "The Talador actors did not stay visible only to their owners");
        };
        checkVisibility(80389, 162328);
        for (uint32 entry : roster)
            checkVisibility(entry, 164202);
        std::cout << "PASS The Final Step party sees each own Krelas and eleven allies, including the shield emitter\n";

        auto* memberKrelas = findOwned(*member, 80389, 162328);
        UpdateQuestPhase(player, map, *memberKrelas);
        Require(player.IsWithinDistInMap(memberKrelas, INTERACTION_DISTANCE) && player.InSamePhase(memberKrelas),
            "The other player's Krelas must be nearby in the shared phase to check interaction ownership");
        Require(!player.CanInteractWithQuestGiver(memberKrelas),
            "The native quest interaction accepted the other player's invisible Krelas");
        UpdateQuestPhase(player, map, boss);
        std::cout << "PASS The Final Step quest interaction refused the other player's Krelas\n";

        if (std::getenv("LEGION_DRAENOR_FINAL_STEP_COMBAT"))
            CheckMorkurkCombat(boss, player, *member, *outsider, *owns(81434, ScrollSpell), *findOwned(*member, 81434, ScrollSpell));
    }

    for (auto entry : roster)
        Require(owns(entry, 164202), "The native 40876 event did not publish the original Horde roster");
    auto* grunt = owns(81507, 164202);
    auto* shield = owns(81434, 164202);
    Require(grunt && grunt->GetExactDist(1178.24f, 1993.77f, 356.69f) < 1.0f &&
        shield && shield->GetExactDist(1170.92f, 1996.84f, 356.691f) < 1.0f, "The Horde anchor positions changed");
    auto const originalGrunt = grunt->GetGUID();
    readScroll(player);
    Require(owns(81507, 164202) && owns(81507, 164202)->GetGUID() == originalGrunt,
        "Repeating the scroll replaced the active reinforcement");
    Require(player.CastSpell(&player, 164202, false) != SPELL_CAST_OK, "The scroll cast accepted an absent item");
    if (!guardianFinisher)
        boss.AI()->AttackStart(&player);
    grunt->Update(500);
    Require(grunt->getVictim() == &boss || grunt->isInCombat(), "The real Horde reinforcement did not join the boss fight");
    if (guardianFinisher)
        KillWithGuardian(player, map, boss);
    else
    {
        Approach(player, map, boss);
        double const damage = std::ceil(double(boss.GetHealth(&player)) * boss.GetHealthMultiplierForTarget(&player)) + 1;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid scaled Morkurk damage");
        player.DealDamage(&boss, uint32(damage));
        (player.*Access(BonusKillQueueTag{})).Update(100);
    }
    Require(player.GetQuestObjectiveData(FinalStep, Morkurk) == 1 &&
        player.GetQuestStatus(FinalStep) == QUEST_STATUS_INCOMPLETE, "Morkurk credit or two-objective gate is missing");
    if (member)
    {
        (member.get()->*Access(BonusKillQueueTag{})).Update(100);
        (outsider.get()->*Access(BonusKillQueueTag{})).Update(100);
        Require(member->GetQuestObjectiveData(FinalStep, Morkurk) == 1 &&
            member->GetQuestStatus(FinalStep) == QUEST_STATUS_INCOMPLETE &&
            !outsider->GetQuestObjectiveData(FinalStep, Morkurk),
            "The native Morkurk death did not distinguish an eligible member and a nearby unrelated player");
        std::cout << "PASS The Final Step awarded one Morkurk credit to each eligible party member\n";
    }
    TakeQuestObjectLoot(player, map, FindOriginalGameObject(map, route.ObjectSpawn, ArcaneNexus), NexusLoot);
    Require(player.GetQuestStatus(FinalStep) == QUEST_STATUS_COMPLETE, "Morkurk and the Arcane Nexus did not complete the quest");
    bool const useCompanion = std::getenv("LEGION_DRAENOR_FINAL_STEP_COMPANION_REWARD") != nullptr;
    Creature* receiver = useCompanion ? owns(80389, 162328) : &FindEnemy(map, route.Receiver);
    Require(receiver && receiver->hasInvolvedQuest(FinalStep), "The original post-combat Krelas had no turn-in");
    UpdateQuestPhase(player, map, *receiver);
    Require(player.InSamePhase(receiver), "The original post-combat Krelas was not visible");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.ItemChoiceID = AvailableQuestPackageReward(player, *sQuestDataStore->GetQuestTemplate(FinalStep));
    Require(reward.ItemChoiceID, "No original class-eligible QuestPackageItem for The Final Step");
    cleanup.Reward = uint32(reward.ItemChoiceID);
    reward.QuestID = FinalStep;
    reward.QuestGiverGUID = receiver->GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const money = player.GetMoney();
    uint32 const items = player.GetItemCount(cleanup.Reward);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(FinalStep) && player.GetMoney() == money && !player.HasItemCount(NexusLoot, 1) &&
        items == 1 && player.GetItemCount(cleanup.Reward) == items, "The original post-combat Krelas did not take the Nexus and give one reward");
    Require(!player.HasAura(162326), "Krelas's summon controller remained after the original reward");
    if (member)
    {
        TakeQuestObjectLoot(*member, map, FindOriginalGameObject(map, route.ObjectSpawn, ArcaneNexus), NexusLoot);
        Require(member->GetQuestStatus(FinalStep) == QUEST_STATUS_COMPLETE,
            "The second player could not complete the shared fight with their own Nexus");
        auto* ownReceiver = findOwned(*member, 80389, 162328);
        Require(ownReceiver && ownReceiver->hasInvolvedQuest(FinalStep), "The party member had no personal Krelas turn-in");
        UpdateQuestPhase(*member, map, *ownReceiver);
        reward.QuestGiverGUID = ownReceiver->GetGUID();
        reward.ItemChoiceID = AvailableQuestPackageReward(*member, *sQuestDataStore->GetQuestTemplate(FinalStep));
        Require(reward.ItemChoiceID, "The party member had no native reward choice");
        memberCleanup.Reward = uint32(reward.ItemChoiceID);
        member->GetSession()->HandleQuestGiverChooseReward(reward);
        auto const memberMoney = member->GetMoney();
        member->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(member->GetQuestRewardStatus(FinalStep) && !member->HasAura(162326) &&
            member->GetItemCount(memberCleanup.Reward) == 1 && member->GetMoney() == memberMoney &&
            !member->HasItemCount(NexusLoot, 1) && !outsider->GetQuestRewardStatus(FinalStep),
            "Party reward or personal companion cleanup did not occur exactly once per eligible player");
        std::cout << "PASS The Final Step party members each collected a Nexus and one quest reward\n";
    }
    std::cout << "PASS The Final Step real scroll, Horde roster, Krelas, Morkurk, Arcane Nexus and one reward\n";
    if (useCompanion)
        std::cout << "PASS The Final Step accepted one reward from the player's summoned Krelas\n";
}

void SelectQuestDialogue(DungeonPlayer& player, Creature& target, uint32 menuId, uint32 option = 0)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = target.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    GossipMenu& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == menuId && menu.GetItem(option), "The original dialogue choice was not offered");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = target.GetGUID();
    select.GossipID = menuId;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
    for (uint32 t = 0; t < 6000; t += 50)
        player.Unit::Update(50);
}

void CheckTerokkFall(Route const& route)
{
    constexpr uint32 Avatar = 83554, Guide = 83557, Lithic = 83599, Outcast = 83600, Guard = 83647, Eye = 233382;
    uint32 const questId = route.Quest;
    Map map(Draenor, 300, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + questId * 4 + route.Race);
    Prepare(player);
    player.SetLevel(route.Level);
    for (auto prior : route.Prerequisites)
        player.SetRewardedQuest(prior);
    for (auto prior : route.PhaseHistory)
        player.SetRewardedQuest(prior);
    auto& effigy = FindEnemy(map, route.Giver);
    UpdateQuestPhase(player, map, effigy);
    AcceptAt(player, map, effigy, questId);
    Require(player.IsActiveQuest(questId), "Effigy did not offer Terokk's Fall");
    auto acknowledge = [&]
    {
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
    };
    SelectQuestDialogue(player, effigy, 16737, 1);
    acknowledge();
    Require(player.GetExactDist(-176.038f, 857.701f, 122.305f) < 5.0f, "Original Effigy did not teleport into the memory");
    Creature* avatar = nullptr;
    auto tick = [&](uint32 duration)
    {
        for (auto elapsed = 0u; elapsed < duration; elapsed += 50)
        {
            GameTime::UpdateGameTimers();
            player.Unit::Update(50);
            if (avatar && avatar->IsInWorld() && !avatar->IsDespawn())
                avatar->Update(50);
            map.MoveAllCreaturesInMoveList();
        }
    };
    tick(2000);
    avatar = player.GetVehicleCreatureBase();
    auto const avatarGuid = avatar ? avatar->GetGUID() : ObjectGuid::Empty;
    Require(avatar && avatar->GetEntry() == Avatar && avatar->HasQuestObjectScope() &&
        player.GetSummonList(Avatar)->size() == 1, "The native ride did not publish exactly one scoped Terokk");
    tick(1000);
    Require(player.FindNearestCreature(Guide, 150.f, true), "The native ride did not publish its narrator");
    player.CastSpell(&player, 167335, true);
    tick(1000);
    Require(player.GetVehicleCreatureBase() == avatar && player.GetSummonList(Avatar)->size() == 1,
        "An area autocast replaced or duplicated the vehicle");
    auto rideTo = [&](WorldObject const& point)
    {
        map.LoadGrid(point.GetPositionX(), point.GetPositionY());
        map.CreatureRelocation(avatar, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        map.PlayerRelocation(&player, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
        uint32 zone = 0, area = 0;
        player.GetZoneAndAreaId(zone, area);
        player.UpdateZone(zone, area);
        player.GetPhaseMgr().Recalculate();
        player.GetPhaseMgr().Update();
        Require(player.GetVehicleCreatureBase() == avatar && player.InSamePhase(&point), "The native memory lost its ride or phase");
    };
    auto& eye = FindOriginalGameObject(map, 25147045, Eye);
    auto clickEye = [&]
    {
        WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        report.Guid = eye.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(report);
    };
    rideTo(eye);
    clickEye();
    Require(!player.GetQuestObjectiveData(questId, Eye), "The Eye granted credit before the required milestones");
    auto& lithic = FindEnemy(map, 11297175);
    rideTo(lithic);
    tick(30000);
    Require(avatar->HasAura(167408) && player.GetQuestObjectiveData(questId, Lithic) == 1 &&
        avatar->m_templateSpells[0] && avatar->m_templateSpells[1] == 167522 && !avatar->m_templateSpells[2],
        "The actual Lithic arrival did not transform the vehicle and publish the two abilities");
    unsigned rallied = 0;
    for (auto spawn : {11297179u, 11297189u, 11297195u, 11297200u, 11297201u})
    {
        auto& marker = FindEnemy(map, spawn);
        rideTo(marker);
        avatar->RemoveCreatureSpellCooldown(167522);
        auto const result = avatar->CastSpell(avatar, 167522, true);
        tick(100);
        Require(result == SPELL_CAST_OK && player.GetQuestObjectiveData(questId, Guard) == ++rallied,
            "Talon King's Command did not rally the nearby personal guard");
    }
    Creature* ally = nullptr;
    for (auto const& guid : *player.GetSummonList(83716))
        if (auto* creature = map.GetCreature(guid); creature && creature->IsAlive())
        {
            ally = creature;
            break;
        }
    Require(ally && ally->HasQuestObjectScope(), "The player has no original rallied guard");

    constexpr uint32 enemies[]{11297176, 11297177, 11297178, 11297180, 11297181, 11297182, 11297183,
        11297186, 11297188, 11297190, 11297191, 11297196, 11297197, 11297198, 11297199, 11297202, 11297203,
        11297204, 11297205, 11297206};
    auto damage = [](Creature& enemy, Unit& dealer)
    {
        double const scaled = std::ceil(double(enemy.GetHealth(&dealer)) * enemy.GetHealthMultiplierForTarget(&dealer)) + 1;
        return uint32(std::min<double>(scaled, std::numeric_limits<uint32>::max()));
    };
    unsigned killed = 0;
    for (auto spawn : enemies)
    {
        auto& enemy = FindEnemy(map, spawn);
        rideTo(enemy);
        if (!killed)
        {
            enemy.AI()->AttackStart(avatar);
            ally->GetMotionMaster()->Clear();
            ally->StopMoving();
            map.CreatureRelocation(ally, enemy.GetPositionX() + 1.0f, enemy.GetPositionY(), enemy.GetPositionZ(), enemy.GetOrientation());
            map.MoveAllCreaturesInMoveList();
            for (auto elapsed = 0u; elapsed < 2500 && ally->getVictim() != &enemy; elapsed += 50)
                ally->Update(50);
            Require(ally->getVictim() == &enemy, "A real rallied guard did not help the avatar in combat");
            ally->DealDamage(&enemy, damage(enemy, *ally));
        }
        else if (killed == 1)
        {
            CombatGuardian guardian(player, map);
            guardian.DealDamage(&enemy, damage(enemy, guardian));
        }
        else
            avatar->DealDamage(&enemy, damage(enemy, *avatar));
        (player.*Access(BonusKillQueueTag{})).Update(100);
        ++killed;
        Require(!enemy.IsAlive() && player.GetQuestObjectiveData(questId, Outcast) == killed,
            "An actual Outcast death did not count for the rider");
    }
    rideTo(eye);
    if (route.Race == RACE_ORC)
    {
        WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
        use.Guid = eye.GetGUID();
        player.GetSession()->HandleGameObjectUse(use);
    }
    else
        clickEye();
    clickEye();
    Require(player.GetQuestObjectiveData(questId, Eye) == 1 && player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE,
        "The native Eye interaction did not grant exactly one final objective");
    tick(36000);
    Require(!player.GetVehicle() && player.IsBeingTeleportedNear(), "The actual outro did not dismount and request the return");
    acknowledge();
    Require(player.GetExactDist(-503.786f, 1858.94f, 44.7815f) < 4.0f && !player.HasAura(167901),
        "The native return did not land back outside the memory");
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(avatarGuid), "The avatar survived the private memory cleanup");
    auto& receiver = FindEnemy(map, route.Receiver);
    UpdateQuestPhase(player, map, receiver);
    Require(player.InSamePhase(&receiver) && receiver.hasInvolvedQuest(questId), "Reshad or his turn-in phase was missing");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = questId;
    reward.QuestGiverGUID = receiver.GetGUID();
    reward.ItemChoiceID = ChooseReward(player, *sQuestDataStore->GetQuestTemplate(questId));
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    auto const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(questId) && player.GetMoney() == money, "Reshad did not reward exactly once");
    std::cout << "PASS quest 35895 race " << int(route.Race) << " native Effigy, one ride, Lithic, five guards, twenty deaths, Eye, return and Reshad reward\n";
}

void CheckAreaRoute(Route const& route, uint8 race)
{
    Map map(Draenor, route.Quest + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2620000 + route.Quest * 4 + race);
    Prepare(player);
    player.SetLevel(route.Level);
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest && quest->Type == QUEST_TYPE_TASK && !quest->IsWorld() && quest->AreaGroupID, "The original regional task is missing");
    auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
    if (!route.Prerequisites.empty())
    {
        uint32 const prerequisite = route.Prerequisites.at(race == RACE_ORC ? 1 : 0);
        player.SetRewardedQuest(prerequisite);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(prerequisite), true);
    }
    if (task)
        for (int32 prerequisite : task->FiltCompletedQuest)
            if (prerequisite > 0)
                player.SetRewardedQuest(prerequisite);
    auto const areas = sDB2Manager.GetAreasForGroup(quest->AreaGroupID);
    Require(!areas.empty(), "The 7.3.5 task has no areas in its group");
    uint32 currentArea = 0, kills = 0;
    uint64 const before = player.GetMoney();
    for (auto const& objective : quest->GetObjectives())
    {
        uint32 const credit = objective.ObjectID;
        Require(objective.Type == QUEST_OBJECTIVE_MONSTER && std::find(route.Credits.begin(), route.Credits.end(), credit) != route.Credits.end(),
            "The original area has an objective that requires a different interaction");
        int32 count = player.GetQuestObjectiveData(route.Quest, credit);
        if (count >= objective.Amount)
            continue;
        bool const usesClick = route.ClickActor && credit == route.ClickCredit;
        auto placements = usesClick ? WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid", route.ClickActor) :
            WorldDatabase.PQuery("SELECT c.guid FROM creature c JOIN creature_template_wdb w ON w.Entry=c.id "
            "WHERE (c.id=%u OR w.KillCredit1=%u OR w.KillCredit2=%u) "
            "ORDER BY ROW_NUMBER() OVER (PARTITION BY c.id ORDER BY c.guid), c.id", credit, credit, credit);
        std::string const failure = "Original actors for credit " + std::to_string(credit);
        Require(bool(placements), (failure + " are missing").c_str());
        do
        {
            auto& target = FindEnemy(map, placements->Fetch()[0].GetUInt64());
            uint32 zone = 0, area = 0;
            target.GetZoneAndAreaId(zone, area);
            if (std::find(areas.begin(), areas.end(), area) == areas.end())
                continue;
            UpdateQuestPhase(player, map, target);
            if (!player.InSamePhase(&target))
                continue;
            if (area != currentArea)
            {
                player.UpdateAreaQuestTasks(area, currentArea);
                Require(player.IsActiveQuest(route.Quest), "The original area did not start its bonus task");
                currentArea = area;
            }
            if (usesClick)
            {
                Click(player, target);
                ++kills;
            }
            else if (kills++ % 3 == 2)
                KillWithGuardian(player, map, target);
            else
                Kill(player, map, target, kills % 3 == 1);
            ++count;
            if (!player.GetQuestRewardStatus(route.Quest))
                Require(player.GetQuestObjectiveData(route.Quest, credit) == count,
                    (failure + " failed to award the next objective receipt").c_str());
        } while (count < objective.Amount && placements->NextRow());
        Require(count == objective.Amount, (failure + " supplied only " + std::to_string(count) +
            " out of " + std::to_string(objective.Amount) + " within the original visible areas").c_str());
    }
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetMoney() > before, "The ordinary area task did not grant its reward");
    uint64 const paid = player.GetMoney();
    player.UpdateAreaQuestTasks(0, currentArea);
    player.UpdateAreaQuestTasks(currentArea, 0);
    Require(!player.IsActiveQuest(route.Quest) && player.GetMoney() == paid, "An area task started or paid twice");
    std::cout << "PASS quest " << route.Quest << " race " << unsigned(race) << " credited " << kills <<
        " original area objectives and received the reward of " << paid - before << " copper\n";
}

void CheckLeaflingAdmission(uint8 race, bool baseline)
{
    Map map(Draenor, IyunWeald + race, 0, DIFFICULTY_NONE);
    DungeonPlayer visitor(map, race, 2700060 + race);
    DungeonPlayer clicker(map, race, 2700062 + race);
    DungeonPlayer nearby(map, race, 2700064 + race);
    Prepare(visitor);
    Prepare(clicker);
    Prepare(nearby);
    visitor.SetLevel(91);
    clicker.SetLevel(92);
    nearby.SetLevel(92);
    auto& first = FindEnemy(map, 303722);
    UpdateQuestPhase(visitor, map, first);
    Require(!visitor.IsActiveQuest(IyunWeald), "The below-level visitor entered the Iyun Weald objective");
    Click(visitor, first);
    first.Update(5100);
    bool const inactiveConsumed = !first.IsVisible();
    auto& actor = FindEnemy(map, 303728);
    for (DungeonPlayer* participant : {&nearby, &clicker})
    {
        UpdateQuestPhase(*participant, map, actor);
        participant->UpdateAreaQuestTasks(6893, 0);
        Require(participant->IsActiveQuest(IyunWeald), "The original Iyun Weald task did not start");
    }
    Approach(visitor, map, first);
    Approach(clicker, map, actor, 2.f);
    Click(clicker, actor);
    auto const clickerCredit = clicker.GetQuestObjectiveData(IyunWeald, PodlingPunt);
    auto const nearbyCredit = nearby.GetQuestObjectiveData(IyunWeald, PodlingPunt);
    std::string const status = "Leafling clicker credit=" + std::to_string(clickerCredit) +
        " nearby credit=" + std::to_string(nearbyCredit) + " inactive consumption=" + std::to_string(inactiveConsumed);
    Require(baseline ? clickerCredit + nearbyCredit == 1 : clickerCredit == 1 && nearbyCredit == 0, status.c_str());
    Click(clicker, actor);
    bool const repeated = clicker.GetQuestObjectiveData(IyunWeald, PodlingPunt) > 1 ||
        nearby.GetQuestObjectiveData(IyunWeald, PodlingPunt) > 1;
    if (baseline)
    {
        Require(nearbyCredit || inactiveConsumed || repeated, "The original Leafling interaction defect did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 36571 race " << unsigned(race) << ' ' << status <<
            " repeated credit=" << repeated << '\n';
        return;
    }
    Require(!inactiveConsumed && !repeated, "An ineligible or repeated Leafling click consumed or credited the actor");
    actor.Update(5100);
    Require(!actor.IsVisible(), "The successfully punted Leafling did not follow its original despawn");
    std::cout << "PASS quest 36571 credited the actual clicker once and rejected an inactive visitor\n";
}

void CheckShipmentAdmission(Route const& route, bool baseline)
{
    Map map(Draenor, route.Quest + 5, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2700040 + route.Race);
    Prepare(player);
    auto& first = FindEnemy(map, route.Race == RACE_ORC ? 377189 : 377182);
    UpdateQuestPhase(player, map, first);
    Click(player, first);
    bool const inactiveConsumed = !first.IsAlive();
    Require(!inactiveConsumed || baseline, "An inactive player consumed an Iron Horde shipment");
    auto& giver = FindEnemy(map, route.Giver);
    for (uint32 prerequisite : route.Prerequisites)
        player.SetRewardedQuest(prerequisite);
    UpdateQuestPhase(player, map, giver);
    Require(player.InSamePhase(&giver), "The shipment questgiver did not enter the original phase");
    AcceptAt(player, map, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Shipment quest acceptance failed");
    auto& shipment = FindEnemy(map, route.Race == RACE_ORC ? 377190 : 377183);
    UpdateQuestPhase(player, map, shipment);
    Require(player.InSamePhase(&shipment), "The original shipment phase did not activate");
    Approach(player, map, shipment, 35.f);
    Click(player, shipment);
    if (baseline)
    {
        bool const distantConsumed = !shipment.IsAlive();
        Require(inactiveConsumed || distantConsumed, "The shipment access bug did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest " << route.Quest << " shipment consumed without quest="
            << inactiveConsumed << " at 35 yards=" << distantConsumed << '\n';
        return;
    }
    Require(shipment.IsAlive() && !player.GetQuestObjectiveData(route.Quest, route.ClickActor), "A distant player used an Iron Horde shipment");
    Approach(player, map, shipment);
    Click(player, shipment);
    Require(!shipment.IsAlive() && player.GetQuestObjectiveData(route.Quest, route.ClickActor) == 1, "The shipment did not grant its native credit");
    Click(player, shipment);
    Require(player.GetQuestObjectiveData(route.Quest, route.ClickActor) == 1, "The shipment gave a second credit");
    std::cout << "PASS quest " << route.Quest << " rejected ineligible shipment clicks and credited the eligible click once\n";
}

void CheckTurretAdmission(Route const& route, bool baseline)
{
    Map map(Draenor, SporeBeGone + route.Race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2700044 + route.Race);
    Prepare(player);
    auto& first = FindEnemy(map, 324734);
    auto const activated = [](Creature const& turret) { return turret.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE); };
    Require(!activated(first), "An original turret started in its activated state");
    Approach(player, map, first);
    Click(player, first);
    bool const inactiveActivated = activated(first);
    for (uint32 prerequisite : route.PhaseHistory)
        player.SetRewardedQuest(prerequisite);
    auto& giver = FindEnemy(map, route.Giver);
    UpdateQuestPhase(player, map, giver);
    Require(player.InSamePhase(&giver), "Gazwitz did not enter the original phase");
    AcceptAt(player, map, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Gazwitz did not offer Spore-be-Gone");
    auto& second = FindEnemy(map, 324744);
    Approach(player, map, second, 35.f);
    Click(player, second);
    bool const distantActivated = activated(second);
    auto const before = player.GetQuestObjectiveData(route.Quest, SporeTurret);
    auto& third = FindEnemy(map, 324748);
    Approach(player, map, third);
    Click(player, third);
    Require(activated(third) && player.GetQuestObjectiveData(route.Quest, SporeTurret) == before + 1,
        "A nearby eligible click did not activate and credit the original turret");
    Click(player, third);
    bool const repeatedCredit = player.GetQuestObjectiveData(route.Quest, SporeTurret) != before + 1;
    if (baseline)
    {
        Require(inactiveActivated || distantActivated || repeatedCredit, "The original turret interaction defect did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 35079 turret activated without quest=" << inactiveActivated
            << " at 35 yards=" << distantActivated << " repeated credit=" << repeatedCredit << '\n';
        return;
    }
    Require(!inactiveActivated && !distantActivated && !repeatedCredit, "An ineligible turret click still activated or counted");
    third.Update(5100);
    Require(!third.IsVisible(), "The activated turret did not follow its original despawn");
    std::cout << "PASS quest 35079 rejected ineligible clicks and activated the original turret once\n";
}

void CheckIllusionCharm(DungeonPlayer& player, Map& map, QuestObjective const& objective)
{
    constexpr uint32 Harrier = 82563;
    constexpr uint32 Illusion = 166203, BreakIllusion = 166212;
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    DungeonPlayer outsider(map, player.getRace(), 2620000 + CharmingDeceptionQuest * 4 + 3);
    Prepare(outsider);
    auto placements = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=%u ORDER BY guid", IllusionCharm);
    Require(bool(placements), "No original Illusion Charm placements were loaded");
    auto& first = FindOriginalGameObject(map, placements->Fetch()[0].GetUInt64(), IllusionCharm);
    UpdateQuestPhase(outsider, map, first);
    Require(first.GetGOInfo()->GetLockId() == 1690, "The Illusion Charm lock changed");
    OpenQuestObject(outsider, first, 3365);
    Require(!outsider.HasAura(Illusion) && outsider.GetSummonList(Harrier)->empty(), "An outsider triggered the quest ambush");

    int32 credits = 0;
    do
    {
        auto& charm = FindOriginalGameObject(map, placements->Fetch()[0].GetUInt64(), IllusionCharm);
        UpdateQuestPhase(player, map, charm);
        UpdateQuestPhase(outsider, map, charm);
        std::set<ObjectGuid> before(player.GetSummonList(Harrier)->begin(), player.GetSummonList(Harrier)->end());
        Require(charm.GetGOInfo()->GetLockId() == 1690, "The Illusion Charm lock changed");
        OpenQuestObject(player, charm, 3365);
        Require(player.GetQuestObjectiveData(CharmingDeceptionQuest, IllusionCharm) == ++credits, "The original charm did not add one objective");
        Require(player.HasAura(Illusion), "The original charm did not apply the Reshad illusion");

        Creature* ambusher = nullptr;
        for (auto const& guid : *player.GetSummonList(Harrier))
            if (!before.count(guid))
            {
                Require(!ambusher, "One Illusion Charm spawned multiple Harriers");
                ambusher = map.GetCreature(guid);
            }
        Require(ambusher && ambusher->HasQuestObjectScope() && ambusher->AI() && ambusher->getVictim() == &player &&
            ambusher->CanTargetQuestObject(&player) && !ambusher->CanTargetQuestObject(&outsider),
            "The original summon did not attack its own player privately");

        auto const count = player.GetSummonList(Harrier)->size();
        OpenQuestObject(player, charm, 3365);
        Require(player.GetQuestObjectiveData(CharmingDeceptionQuest, IllusionCharm) == credits && player.GetSummonList(Harrier)->size() == count,
            "Repeating the same active charm gave duplicate credit or combat");

        Approach(player, map, *ambusher, 2.f);
        player.CastSpell(&player, BreakIllusion, true);
        player.Unit::Update(200);
        Require(!player.HasAura(Illusion) && (!ambusher->IsAlive() || ambusher->HasAura(166211)),
            "Shatter Illusion did not end the disguise and stop its Harrier");
        if (ambusher->IsAlive())
            Kill(player, map, *ambusher, credits % 2 == 0);
    } while (credits < objective.Amount && placements->NextRow());
    Require(credits == objective.Amount, "There were not enough original charms for completion");
}

void CheckRoute(Route const& route, bool baseline, bool patched, bool alternateKiller, bool phased)
{
    Map map(route.MapId, route.Quest + route.Race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + route.Quest * 4 + route.Race);
    Prepare(player);
    player.SetLevel(route.Prerequisites.empty() ? route.Level - 1 : route.Level);
    for (uint32 prerequisite : route.PhaseHistory)
        player.SetRewardedQuest(prerequisite);
    auto& giver = FindEnemy(map, route.Giver);
    Quest const* definition = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(definition, "The original quest definition is missing");
    if (route.Quest == FarmerGehaarBreadcrumb)
    {
        player.SetLevel(route.Level);
        auto& reenu = FindEnemy(map, route.Receiver);
        AcceptAt(player, map, reenu, CrippledCaravan);
        Require(!player.IsActiveQuest(CrippledCaravan), "Reenu offered the caravan before the breadcrumb reward");
        player.SetLevel(route.Level - 1);
    }
    auto accept = [&] {
        if (phased)
        {
            UpdateQuestPhase(player, map, giver);
            if (!player.InSamePhase(&giver))
                return;
        }
        AcceptAt(player, map, giver, route.Quest);
    };
    bool const engineering = route.Quest == HordeEngineering || route.Quest == AllianceEngineering;
    uint16 const requiredPhase = engineering ? KetyaPhase : route.ClickActor == Firebomb ? FirebombPhase : 0;
    auto const phaseSpawn = engineering ? KetyaSpawn : FirebombSpawn;
    if (requiredPhase)
        CheckActorPhase(player, map, phaseSpawn, requiredPhase, false);
    for (uint32 prerequisite : route.Prerequisites)
    {
        accept();
        Require(!player.IsActiveQuest(route.Quest), "The original giver offered the quest before all prerequisites");
        player.SetRewardedQuest(prerequisite);
    }
    if (route.Prerequisites.empty())
    {
        accept();
        Require(!player.IsActiveQuest(route.Quest), "The original giver offered the quest below its minimum level");
    }
    player.SetLevel(route.Level);
    if (phased)
    {
        UpdateQuestPhase(player, map, giver);
        Require(player.InSamePhase(&giver), "The original questgiver is outside the player's story phase");
    }
    bool const bledDry = route.Quest == HordeBledDry || route.Quest == AllianceBledDry;
    bool const homeStretch = route.Quest == HordeHomeStretch || route.Quest == AllianceHomeStretch;
    bool const potentialAlly = route.Quest == HordePotentialAlly || route.Quest == AlliancePotentialAlly;
    struct RemoveTestFocus
    {
        DungeonPlayer& Player;
        bool Issued;
        ~RemoveTestFocus()
        {
            if (Issued && Player.HasItemCount(110799, 1))
                Player.DestroyItemCount(110799, Player.GetItemCount(110799), true);
        }
    } const cleanup{player, potentialAlly};
    if (bledDry)
        UseBleedingHollowCage(player, map, definition->GetObjectives().front());
    accept();
    if (baseline && route.Quest == Echoes && route.Race == RACE_HUMAN)
    {
        Require(!player.IsActiveQuest(route.Quest), "The original Alliance admission failure did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 35023 was unavailable after Alliance Spiritual Matters\n";
        return;
    }
    if (baseline && route.Quest == BurningSky)
    {
        Require(!player.IsActiveQuest(route.Quest), "The original breadcrumb lockout did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 33740 race " << uint32(route.Race) << " required a breadcrumb reward\n";
        player.SetRewardedQuest(34685);
        accept();
    }
    QuestStatus const expected = definition->GetObjectives().empty() ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE;
    Require(player.GetQuestStatus(route.Quest) == expected, "The original actor did not offer the quest in its expected state");
    if (route.GossipMenu && definition->SourceItemId)
        Require(player.HasItemCount(definition->SourceItemId, 1), "Quest acceptance did not issue the original quest item");
    if (requiredPhase)
        CheckActorPhase(player, map, phaseSpawn, requiredPhase, true);
    if (patched && route.Quest == BurningSky)
        for (uint32 id : {33577u, 34685u, 36843u})
        {
            Quest const* breadcrumb = sQuestDataStore->GetQuestTemplate(id);
            Require(breadcrumb && breadcrumb->NextQuestIdChain == BurningSky && !breadcrumb->NextQuestID,
                "A breadcrumb no longer points to the original follow-up or still requires its reward");
        }
    if (patched && route.Quest == Echoes)
    {
        DungeonPlayer otherTeamHistory(map, route.Race, 2700000 + route.Race);
        Prepare(otherTeamHistory);
        otherTeamHistory.SetLevel(route.Level);
        otherTeamHistory.SetRewardedQuest(route.Race == RACE_HUMAN ? 35231 : 35393);
        Approach(otherTeamHistory, map, giver);
        WorldPackets::Quest::QuestGiverAcceptQuest wrong{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        wrong.QuestGiverGUID = giver.GetGUID();
        wrong.QuestID = route.Quest;
        otherTeamHistory.GetSession()->HandleQuestGiverAcceptQuest(wrong);
        Require(!otherTeamHistory.IsActiveQuest(route.Quest), "The other faction's Spiritual Matters unlocked the quest");
    }

    Require(definition && definition->GetObjectives().size() == route.Credits.size(), "The authored combat objective set changed");
    uint32 kills = 0;
    std::vector<std::pair<uint32, uint32>> remainingQuestItems;
    for (QuestObjective const& objective : definition->GetObjectives())
    {
        uint32 const credit = objective.ObjectID;
        Require(std::find(route.Credits.begin(), route.Credits.end(), credit) != route.Credits.end(), "The authored objective changed");
        if (route.Quest == CrippledCaravan)
        {
            auto& fiona = FindEnemy(map, route.Receiver);
            UpdateQuestPhase(player, map, fiona);
            Require(player.InSamePhase(&fiona), "Fiona is outside the player's story phase");
            fiona.Update(1200);
            Require(player.GetQuestObjectiveData(route.Quest, credit) == 1, "Fiona did not credit the original arrival");
            ++kills;
            continue;
        }
        if (homeStretch)
        {
            Require(player.HasAura(KhadgarWatch) && player.HasAura(178256) && player.HasSceneStatus(740, SCENE_LAUNCH),
                "The original escape auras were not applied");
            map.PlayerRelocation(&player, 3590.f, -2120.661f, 19.31005f, 0.f);
            player.Unit::Update(2000);
            Require(!player.GetQuestObjectiveData(route.Quest, credit), "The dock credited an early arrival");
            map.PlayerRelocation(&player, 3554.205f, -2120.661f, 19.31005f, 0.f);
            player.Unit::Update(2000);
            Require(player.GetQuestObjectiveData(route.Quest, credit) == 1, "Khadgar's Watch did not credit the original dock");
            ++kills;
            continue;
        }
        if (potentialAlly)
        {
            constexpr uint32 FrostflurryFocus = 110799, Frostflurry = 159904, RingScene = 648;
            bool const baseline = std::getenv("LEGION_DRAENOR_POTENTIAL_ALLY_BASELINE");
            Item* focus = player.GetItemByEntry(FrostflurryFocus);
            Require(focus, "Khadgar did not issue the original Frostflurry Focus");
            WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
            use.itemGUID = focus->GetGUID();
            use.bagIndex = focus->GetBagSlot();
            use.slot = focus->GetSlot();
            use.Cast.SpellID = Frostflurry;
            auto const useFocus = [&]
            {
                player.GetSession()->HandleUseItemOpcode(use);
                for (uint32 t = 0; t < 3000; t += 50)
                    player.Unit::Update(50);
            };
            if (!baseline)
            {
                map.PlayerRelocation(&player, 4066.427f, -2372.571f, 94.68f, 0.f);
                uint32 zone = 0, area = 0;
                player.GetZoneAndAreaId(zone, area);
                player.UpdateZone(zone, area);
                Require(area != 7040, "The outside-ring test position is inside the Proving Grounds");
                useFocus();
                Require(!player.HasAura(Frostflurry) && !player.HasSceneStatus(RingScene, SCENE_LAUNCH),
                    "Frostflurry opened the ring outside the Proving Grounds");
            }
            map.PlayerRelocation(&player, 4298.f, -2716.f, 9.f, 0.f);
            uint32 zone = 0, area = 0;
            player.GetZoneAndAreaId(zone, area);
            player.UpdateZone(zone, area);
            Require(zone == 7025 && area == 7040, "The original Frostflurry position is outside the ring area");
            Require(!player.HasSceneStatus(RingScene, SCENE_LAUNCH) && !player.GetQuestObjectiveData(route.Quest, credit),
                "The ring opened before the player used Frostflurry Focus");
            useFocus();
            Require(player.HasAura(Frostflurry), "The original item packet did not apply Frostflurry");
            if (baseline)
            {
                Require(!player.HasSceneStatus(RingScene, SCENE_LAUNCH) && !player.GetQuestObjectiveData(route.Quest, credit),
                    "The original Frostflurry scene failure did not reproduce");
                std::cout << "EXPECTED COUNTERFACTUAL quest " << route.Quest << " Frostflurry activated at area " << area <<
                    " without its original scene\n";
                return;
            }
            uint32 instance = 0;
            for (auto const& [id, activeScene] : player.*Access(CostOfWarSceneInstancesTag{}))
                if (activeScene == RingScene)
                    instance = std::max(instance, id);
            Require(instance && !player.GetQuestObjectiveData(route.Quest, credit), "Frostflurry did not open only its own scene");
            WorldPackets::Scene::SceneInstance playback{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
            playback.SceneInstanceID = instance;
            if (route.Race == RACE_ORC)
                player.GetSession()->HandleScenePlaybackCanceled(playback);
            else
                player.GetSession()->HandleScenePlaybackComplete(playback);
            player.GetSession()->HandleScenePlaybackComplete(playback);
            Require(player.GetQuestObjectiveData(route.Quest, credit) == 1 && player.HasSceneStatus(RingScene, SCENE_COMPLETE),
                "The completed ring scene did not acknowledge the rescued ally once");
            ++kills;
            continue;
        }
        if (objective.Type == QUEST_OBJECTIVE_ITEM)
        {
            if (route.Quest == GunpowderPlot)
                TakeQuestObjectLoot(player, map, FindOriginalGameObject(map, PowderKeg, 231119), credit);
            else
                CollectQuestItems(player, map, objective);
            remainingQuestItems.emplace_back(credit, player.GetItemCount(credit) - uint32(objective.Amount));
            kills += objective.Amount;
            continue;
        }
        if (objective.Type == QUEST_OBJECTIVE_GAMEOBJECT && route.ObjectSpawn)
        {
            if (route.Quest == CharmingDeceptionQuest)
                CheckIllusionCharm(player, map, objective);
            else
                UseQuestObject(player, map, route.ObjectSpawn, objective);
            kills += objective.Amount;
            continue;
        }
        if (objective.Type == QUEST_OBJECTIVE_MONSTER && route.ObjectSpawn)
        {
            if (bledDry)
                UseBleedingHollowCage(player, map, objective);
            else if (route.ObjectSpawn == AncestorsTotem)
            {
                auto& totem = FindOriginalGameObject(map, AncestorsTotem, 225918);
                UpdateQuestPhase(player, map, totem);
                Require(player.InSamePhase(&totem) && totem.GetGOInfo()->GetLockId() == 93, "The original Ancestor's Totem is unavailable");
                OpenQuestObject(player, totem, 6477);
                Require(player.GetQuestObjectiveData(route.Quest, credit) == 1 && player.HasSceneStatus(424, SCENE_LAUNCH),
                    "The original totem did not publish Rulkan's scene and credit");
            }
            else if (route.Quest == GunpowderPlot)
            {
                auto& plunger = FindOriginalGameObject(map, MakeshiftPlunger, 231066);
                UpdateQuestPhase(player, map, plunger);
                Require(player.InSamePhase(&plunger) && plunger.GetGOInfo()->GetLockId() == 93, "The original plunger is unavailable");
                OpenQuestObject(player, plunger, 6477);
                Require(player.GetQuestObjectiveData(route.Quest, credit) == 1, "The original plunger did not credit Assist the Dwarves");
            }
            else
                UseGazloweTelescope(player, map, route.ObjectSpawn, objective);
            ++kills;
            continue;
        }
        if (objective.Type == QUEST_OBJECTIVE_TALKTO && route.TalkObjectives)
        {
            TalkToObjective(player, map, objective);
            ++kills;
            continue;
        }
        Require(objective.Type == QUEST_OBJECTIVE_MONSTER, "The authored combat credit changed");
        bool const usesClick = route.ClickActor && (!route.ClickCredit || route.ClickCredit == credit);
        auto placements = usesClick ? WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid", route.ClickActor) :
            WorldDatabase.PQuery("SELECT c.guid FROM creature c JOIN creature_template_wdb w ON w.Entry=c.id "
                "WHERE c.id=%u OR w.KillCredit1=%u OR w.KillCredit2=%u "
                "ORDER BY ROW_NUMBER() OVER (PARTITION BY c.id ORDER BY c.guid), c.id", credit, credit, credit);
        Require(bool(placements), "No original creature supplies the combat credit");
        int32 count = 0;
        do
        {
            auto& target = FindEnemy(map, placements->Fetch()[0].GetUInt64());
            if (phased)
            {
                UpdateQuestPhase(player, map, target);
                if (!player.InSamePhase(&target))
                    continue;
            }
            if (requiredPhase)
                Require(player.InSamePhase(&target), "The accepted quest did not expose its original actor");
            uint32 killer = (kills++ + (alternateKiller ? 2 : route.Race - 1)) % 3;
            if (route.Quest == PlantPruning && count + 1 == objective.Amount)
                if (char const* finalKiller = std::getenv("LEGION_DRAENOR_PLANT_PRUNING_KILLER"))
                {
                    killer = std::stoul(finalKiller);
                    Require(killer < 3, "Plant Pruning final killer must be player, pet or guardian");
                }
            if (usesClick)
            {
                if (route.ClickActor == HighmaulPortal)
                {
                    Approach(player, map, target, 35.f);
                    Click(player, target);
                    Require(player.GetQuestObjectiveData(route.Quest, credit) == count, "A distant player used the Highmaul portal");
                }
                Approach(player, map, target);
                if (route.GossipMenu)
                    SelectQuestDialogue(player, target, route.GossipMenu);
                else
                    Click(player, target);
            }
            else if (killer == 2)
                KillWithGuardian(player, map, target);
            else
                Kill(player, map, target, killer == 1);
            int32 const received = player.GetQuestObjectiveData(route.Quest, credit);
            std::string const message = "Action " + std::to_string(killer) + " got " + std::to_string(received) +
                " credits at creature " + std::to_string(target.GetEntry()) + " with alias " +
                std::to_string(target.GetCreatureTemplate()->KillCredit[0]) + ", expected " + std::to_string(++count);
            Require(received == count, message.c_str());
            if (route.Quest == PlantPruning)
            {
                for (uint32 elapsed = 0; elapsed < 1000; elapsed += 50)
                    player.Unit::Update(50);
                if (count + 1 == objective.Amount)
                {
                    player.CastSpell(&player, 152565, true);
                    for (uint32 elapsed = 0; elapsed < 1000; elapsed += 50)
                        player.Unit::Update(50);
                    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
                        "Plant Pruning's native event accepted eleven defenders");
                }
                if (count == objective.Amount)
                {
                    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
                        "The twelfth defender did not acknowledge the native completion event");
                    std::cout << "PASS Plant Pruning twelfth defender " << target.GetEntry() << " killer mode " << killer << '\n';
                }
            }
        } while (count < objective.Amount && placements->NextRow());
        Require(count == objective.Amount, "There are too few original creatures to finish the objective");
    }
    if (route.Quest == PlantPruning)
        Require(definition->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT), "The Plant Pruning event flag changed");
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The native combat objectives did not complete the quest");

    auto& receiver = FindEnemy(map, route.Receiver);
    if (phased)
    {
        UpdateQuestPhase(player, map, receiver);
        Require(player.InSamePhase(&receiver), "The original receiver is outside the player's story phase");
    }
    else
        Approach(player, map, receiver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = receiver.GetGUID();
    reward.ItemChoiceID = ChooseReward(player, *definition);
    std::array<uint32, QUEST_ITEM_COUNT> previousItems{};
    for (size_t i = 0; i < previousItems.size(); ++i)
        if (uint32 item = definition->RewardItemId[i])
            previousItems[i] = player.GetItemCount(item);
    bool const shipmentQuest = route.Quest == HordeSupplyRecovery || route.Quest == AllianceSupplyRecovery;
    uint32 const before = shipmentQuest ? player.GetCurrency(GarrisonResources) : 0;
    uint64 const moneyBefore = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    bool const rewarded = player.GetQuestRewardStatus(route.Quest) && !player.IsActiveQuest(route.Quest);
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    bool const repeated = money != player.GetMoney();
    bool const choiceReceived = !reward.ItemChoiceID || player.HasItemCount(reward.ItemChoiceID, 1);
    if (reward.ItemChoiceID)
        if (uint32 count = player.GetItemCount(reward.ItemChoiceID))
            player.DestroyItemCount(reward.ItemChoiceID, count, true);
    bool fixedItemsReceived = true;
    for (size_t i = 0; i < previousItems.size(); ++i)
        if (uint32 item = definition->RewardItemId[i])
        {
            uint32 const count = player.GetItemCount(item);
            fixedItemsReceived &= count == previousItems[i] + definition->RewardItemCount[i];
            if (count > previousItems[i])
                player.DestroyItemCount(item, count - previousItems[i], true);
        }
    bool questItemsConsumed = true;
    for (auto const& [item, expectedRemainder] : remainingQuestItems)
    {
        uint32 const remaining = player.GetItemCount(item);
        questItemsConsumed &= remaining == expectedRemainder;
        if (remaining)
            player.DestroyItemCount(item, remaining, true);
    }
    Require(rewarded && choiceReceived && !repeated, "The original receiver did not grant the expected reward exactly once");
    if (homeStretch)
    {
        uint32 const scene = route.Quest == HordeHomeStretch ? 817 : 818;
        uint32 instance = 0;
        for (auto const& [id, activeScene] : player.*Access(CostOfWarSceneInstancesTag{}))
            if (activeScene == scene)
                instance = std::max(instance, id);
        Require(instance && player.HasSceneStatus(scene, SCENE_LAUNCH), "The native reward did not publish the faction boat finale");
        WorldPackets::Scene::SceneInstance playback{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
        playback.SceneInstanceID = instance;
        auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
        Require(sessions.emplace(0, WorldSessionPtr(player.GetSession(), [](WorldSession*) {})).second,
            "The Tanaan transfer test session is already in use");
        player.GetSession()->HandleScenePlaybackComplete(playback);
        bool const transfer = player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Draenor;
        if (transfer)
            player.GetSession()->HandleWorldPortAck();
        sessions.erase(0);
        Require(transfer && player.HasSceneStatus(scene, SCENE_COMPLETE) && player.GetMapId() == Draenor && player.IsInWorld(),
            "The original finale did not transfer to Draenor");
    }
    Require(fixedItemsReceived, "The original fixed item reward was missing or duplicated");
    Require(questItemsConsumed, "Quest turn-in did not consume the required quantity of quest items");
    if (route.Quest == FarmerGehaarBreadcrumb)
    {
        Require(money > moneyBefore, "Reenu did not grant the breadcrumb's money reward");
        AcceptAt(player, map, receiver, CrippledCaravan);
        Require(player.IsActiveQuest(CrippledCaravan), "Reenu did not offer the caravan after the breadcrumb reward");
    }
    if (route.GossipMenu && definition->SourceItemId)
        Require(!player.HasItemCount(definition->SourceItemId, 1), "Quest turn-in did not consume the issued quest item");
    if (shipmentQuest)
        Require(player.GetCurrency(GarrisonResources) == before + 50, "Supply Recovery did not grant exactly 50 Garrison Resources");
    if (requiredPhase)
    {
        player.GetPhaseMgr().Recalculate();
        player.GetPhaseMgr().Update();
        Require(!player.HasPhaseId(requiredPhase), "The quest phase survived reward turn-in");
    }
    if (route.Quest == ArrowheadOverlook || route.Quest == ArrowheadGarrison)
    {
        bool const fromOverlook = route.Quest == ArrowheadOverlook;
        auto& alternateGiver = FindEnemy(map, fromOverlook ? 376904 : 376905);
        uint32 const alternate = fromOverlook ? ArrowheadGarrison : ArrowheadOverlook;
        AcceptAt(player, map, alternateGiver, alternate);
        Require(!player.IsActiveQuest(alternate), "A rewarded Arrowhead path still allowed its alternate offer");
    }
    std::cout << "PASS quest " << route.Quest << " race " << uint32(route.Race) << " credited " << kills <<
        (route.Quest == GunpowderPlot ? " original loot and interaction objectives" :
            !remainingQuestItems.empty() ? " original looted items" :
            route.ClickCredit && !route.GossipMenu ? " original kill and interaction objectives" :
            route.ClickActor || route.ObjectSpawn || route.TalkObjectives || route.Quest == CrippledCaravan || homeStretch || potentialAlly ? " original interactions" :
            definition->GetObjectives().empty() ? " required objectives" : " original kills") << " and received the reward\n";
}
}

#ifndef DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        bool const followup = std::getenv("LEGION_DRAENOR_FOLLOWUP_ROUTES");
        bool const campaign = std::getenv("LEGION_DRAENOR_CAMPAIGN_ROUTES");
        bool const explore = std::getenv("LEGION_DRAENOR_EXPLORATION_ROUTES");
        bool const area = std::getenv("LEGION_DRAENOR_AREA_ROUTES");
        bool const delivery = std::getenv("LEGION_DRAENOR_DELIVERY_ROUTES");
        bool const trophy = std::getenv("LEGION_DRAENOR_TROPHY_ROUTES");
        bool const itemStart = std::getenv("LEGION_DRAENOR_ITEM_START_ROUTES");
        bool const naturalItemLoot = itemStart && std::getenv("LEGION_DRAENOR_NATURAL_ITEM_LOOT");
        bool const additionalStory = std::getenv("LEGION_DRAENOR_ADDITIONAL_STORY_ROUTES");
        bool const tanaanStory = std::getenv("LEGION_DRAENOR_TANAAN_STORY_ROUTES");
        bool const tanaanIntro = std::getenv("LEGION_DRAENOR_TANAAN_INTRO_ROUTES");
        bool const homeStretch = std::getenv("LEGION_DRAENOR_HOME_STRETCH_ROUTES");
        bool const potentialAlly = std::getenv("LEGION_DRAENOR_POTENTIAL_ALLY_ROUTES");
        bool const outpostChoice = std::getenv("LEGION_DRAENOR_OUTPOST_CHOICE_ROUTE");
        bool const copter = std::getenv("LEGION_DRAENOR_SURPRISE_PARTY");
        bool const wolf = std::getenv("LEGION_DRAENOR_WOLF");
        bool const finalStep = std::getenv("LEGION_DRAENOR_FINAL_STEP");
        bool const beatface = std::getenv("LEGION_DRAENOR_BEATFACE");
        bool const saberonVines = std::getenv("LEGION_DRAENOR_SABERON");
        bool const terokkFall = std::getenv("LEGION_DRAENOR_TEROKK_FALL");
        bool const resumedStory = std::getenv("LEGION_DRAENOR_RESUMED_STORY_ROUTES");
        bool const charmingDeception = std::getenv("LEGION_DRAENOR_CHARMING_DECEPTION");
        bool const phased = terokkFall || charmingDeception || beatface || saberonVines || finalStep || copter || outpostChoice || explore || area || delivery || itemStart || additionalStory || tanaanStory || tanaanIntro || homeStretch || potentialAlly || resumedStory || std::getenv("LEGION_DRAENOR_PHASED_ROUTES");
        auto const& routes = terokkFall ? TerokkFallRoutes : beatface ? BeatfaceRoutes : saberonVines ? SaberonVinesRoute : charmingDeception ? CharmingDeceptionRoutes : resumedStory ? ResumedStoryRoutes : wolf ? WolfRoute : finalStep ? FinalStepRoute : copter ? CopterRoute : outpostChoice ? OutpostChoiceRoute : potentialAlly ? PotentialAllyRoutes : homeStretch ? HomeStretchRoutes : tanaanIntro ? TanaanIntroRoutes : tanaanStory ? TanaanStoryRoutes : itemStart ? ItemStartRoutes : trophy ? TrophyRoutes : additionalStory ? AdditionalStoryRoutes : delivery ? DeliveryRoutes : area ? AreaRoutes : explore ? ExplorationRoutes : phased ? PhasedRoutes :
            campaign ? CampaignRoutes : followup ? FollowupRoutes : Routes;
        if (wolf)
            LoadWolfFixture();
        else
            LoadCombatFixture(routes, phased, itemStart, naturalItemLoot);
        std::unordered_map<uint32, std::vector<uint32>> mapTiles{{routes.front().MapId, {}}};
        if (homeStretch)
            mapTiles.emplace(Draenor, std::vector<uint32>{});
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(mapTiles);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(mapTiles);
        char const* quest = std::getenv("LEGION_DRAENOR_COMBAT_QUEST");
        uint32 const selected = quest ? uint32(std::stoul(quest)) : 0;
        bool const echoesBaseline = std::getenv("LEGION_DRAENOR_ECHOES_BASELINE");
        bool const burningBaseline = std::getenv("LEGION_DRAENOR_BURNING_SKY_BASELINE");
        bool const arrowheadBaseline = std::getenv("LEGION_DRAENOR_ARROWHEAD_BASELINE");
        bool const portalBaseline = std::getenv("LEGION_DRAENOR_HIGHMAUL_PORTAL_BASELINE");
        bool const peonBaseline = std::getenv("LEGION_DRAENOR_LAZY_PEON_BASELINE");
        bool const shipmentsBaseline = std::getenv("LEGION_DRAENOR_SHIPMENTS_BASELINE");
        bool const turretsBaseline = std::getenv("LEGION_DRAENOR_SPORE_TURRETS_BASELINE");
        bool const leaflingBaseline = std::getenv("LEGION_DRAENOR_LEAFLING_BASELINE");
        if (followup && (!selected || selected == ArrowheadOverlook || selected == ArrowheadGarrison))
            CheckArrowheadAdmission(arrowheadBaseline);
        if (campaign && (!selected || selected == 34877 || selected == 35159))
            CheckPortalAdmission(portalBaseline);
        if (campaign && (!selected || selected == MoreLazyPeons))
            CheckPeonAdmission(peonBaseline);
        for (Route const& route : routes)
        {
            if (arrowheadBaseline && (route.Quest == ArrowheadOverlook || route.Quest == ArrowheadGarrison))
                continue;
            if (portalBaseline && route.ClickActor == HighmaulPortal)
                continue;
            if (peonBaseline && route.Quest == MoreLazyPeons)
                continue;
            if (!selected || selected == route.Quest)
                try
                {
                    if (wolf)
                    {
                        bool const baseline = std::getenv("LEGION_DRAENOR_WOLF_BASELINE");
                        CheckWolf(false, baseline);
                        CheckWolf(true, baseline);
                        continue;
                    }
                    if (finalStep)
                    {
                        CheckFinalStep(route);
                        continue;
                    }
                    if (saberonVines)
                    {
                        CheckSaberonVines(route);
                        continue;
                    }
                    if (beatface)
                    {
                        CheckBeatface(route);
                        continue;
                    }
                    if (terokkFall)
                    {
                        CheckTerokkFall(route);
                        continue;
                    }
                    if (copter)
                    {
                        CheckCopter(route);
                        continue;
                    }
                    if (route.Quest == OutpostChoice)
                    {
                        CheckDraftingTable(route, 123, 34679, 34680);
                        CheckDraftingTable(route, 124, 34680, 34679);
                        continue;
                    }
                    if (route.Quest == CostOfWar)
                    {
                        CheckCostOfWar(route, std::getenv("LEGION_DRAENOR_COST_OF_WAR_BASELINE"));
                        continue;
                    }
                    if (itemStart)
                    {
                        CheckItemStartRoute(route, naturalItemLoot);
                        continue;
                    }
                    if (trophy)
                    {
                        bool const baseline = std::getenv("LEGION_DRAENOR_TROPHIES_BASELINE");
                        CheckTrophyRoute(route, RACE_HUMAN, baseline);
                        CheckTrophyRoute(route, RACE_ORC, baseline);
                        continue;
                    }
                    if (area)
                    {
                        if (route.Quest == IyunWeald && (leaflingBaseline || std::getenv("LEGION_DRAENOR_LEAFLING_SQL")))
                        {
                            CheckLeaflingAdmission(RACE_HUMAN, leaflingBaseline);
                            CheckLeaflingAdmission(RACE_ORC, leaflingBaseline);
                            if (leaflingBaseline)
                                continue;
                        }
                        CheckAreaRoute(route, RACE_HUMAN);
                        CheckAreaRoute(route, RACE_ORC);
                        continue;
                    }
                    if (phased && route.Quest == SporeBeGone && (turretsBaseline || std::getenv("LEGION_DRAENOR_SPORE_TURRETS_SQL")))
                    {
                        CheckTurretAdmission(route, turretsBaseline);
                        if (turretsBaseline)
                            continue;
                    }
                    if (phased && (route.Quest == HordeSupplyRecovery || route.Quest == AllianceSupplyRecovery) &&
                        (shipmentsBaseline || std::getenv("LEGION_DRAENOR_SHIPMENTS_SQL")))
                    {
                        CheckShipmentAdmission(route, shipmentsBaseline);
                        if (shipmentsBaseline)
                            continue;
                    }
                    bool const baseline = (route.Quest == Echoes && echoesBaseline) || (route.Quest == BurningSky && burningBaseline);
                    bool const patched = (route.Quest == Echoes && std::getenv("LEGION_DRAENOR_ECHOES_SQL")) ||
                        (route.Quest == BurningSky && std::getenv("LEGION_DRAENOR_BURNING_SKY_SQL"));
                    CheckRoute(route, baseline, patched, std::getenv("LEGION_DRAENOR_GUARDIAN_FINAL"), phased);
                }
                catch (std::exception const& error)
                {
                    std::cerr << "Quest " << route.Quest << " race " << uint32(route.Race) << ": " << error.what() << '\n';
                    result = EXIT_FAILURE;
                }
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
#endif
