#define GARRISON_RESOURCE_QUEST_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonResourceQuest.cpp"
#include "AchievementMgr.h"
#include "GarrisonMgr.h"
#include "GarrisonPackets.h"

namespace
{
constexpr uint32 TutorialFollower = 34, AdditionalFollower = 153;
struct TutorialRoute
{
    uint32 MapId, Site, Quest, Recruitment, RecruitmentSpell, Giver, Table, Starter, Other;
    uint64 GiverSpawn, TableSpawn;
    uint8 Race;
};

constexpr std::array<TutorialRoute, 2> Tutorials{{
    {1152, SITE_ID_GARRISON_HORDE, 34775, 34462, 160951, 79740, 80432, 2, 66, 344876, 344902, RACE_ORC},
    {1158, SITE_ID_GARRISON_ALLIANCE, 34692, 34646, 160947, 79953, 81546, 66, 2, 351755, 351730, RACE_HUMAN}
}};

void LoadTutorialMissions()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34775,34462,34692,34646)");
    LoadBarrensQuests(query.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344876,344902,351755,351730)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34775,34692)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34775,34692)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(34775,34462,34692,34646)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sGarrisonMgr.Initialize();
    std::unordered_map<uint32, std::vector<uint32>> const maps{{1116, {}}, {1152, {}}, {1158, {}}};
    std::unordered_map<uint32, uint32> const parents{{1152, 1116}, {1158, 1116}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps, parents);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

uint64 FollowerId(Garrison& estate, uint32 record)
{
    for (auto const& follower : estate.GetFollowers(GARRISON_TYPE_GARRISON))
        if (follower.second.PacketInfo.GarrFollowerID == record)
            return follower.first;
    throw std::runtime_error("The expected native follower was not recruited");
}

void StartMission(LootPlayer& player, Creature const& table, uint32 mission, uint64 follower)
{
    WorldPackets::Garrison::GarrisonStartMission start{WorldPacket(CMSG_GARRISON_START_MISSION)};
    start.NpcGUID = table.GetGUID();
    start.MissionRecID = mission;
    start.FollowerDBIDs.push_back(follower);
    player.GetSession()->HandleGarrisonStartMission(start);
    Tick(player, 1500);
}

void CheckFollowerBias(Garrison& estate, uint64 followerId)
{
    auto* follower = estate.GetFollower(followerId);
    auto const* native = sGarrMissionStore.LookupEntry(247);
    Require(follower && native && native->TargetLevel == 100 && native->TargetItemLevel == 615,
        "Expected the original level-100 land mission and its item level");
    Mission mission;
    mission.PacketInfo.RecID = native->ID;
    mission.CurrentFollowerDBIDs.push_back(followerId);
    auto const saved = follower->PacketInfo;
    follower->PacketInfo.AbilityID.clear();
    follower->PacketInfo.ItemLevelArmor = native->TargetItemLevel;
    follower->PacketInfo.ItemLevelWeapon = native->TargetItemLevel;
    follower->PacketInfo.FollowerLevel = 96;
    uint32 const underlevel = estate.GetMissionSuccessChance(&mission, native);
    follower->PacketInfo.FollowerLevel = native->TargetLevel;
    uint32 const matched = estate.GetMissionSuccessChance(&mission, native);
    follower->PacketInfo.ItemLevelArmor = 604;
    follower->PacketInfo.ItemLevelWeapon = 606;
    uint32 const undergeared = estate.GetMissionSuccessChance(&mission, native);
    follower->PacketInfo = saved;

    if (std::getenv("GARRISON_MISSION_BIAS_BASELINE"))
    {
        Require(underlevel > matched && undergeared > matched, "The original unsigned arithmetic should reward both deficits");
        std::cout << "EXPECTED COUNTERFACTUAL native mission 247 treats low level " << underlevel
            << " and low gear " << undergeared << " as bonuses over " << matched << std::endl;
        return;
    }

    Require(underlevel == 0 && undergeared < matched && undergeared > underlevel,
        "Native mission 247 must reduce the chance for an underleveled or undergeared follower");
    std::cout << "PASS native mission 247 penalizes level and item level deficits "
        << underlevel << ' ' << undergeared << ' ' << matched << std::endl;
}

void CheckTutorial(TutorialRoute const& route, bool baseline, bool recover, bool started = false)
{
    uint32 const playerId = 347750 + route.MapId + (recover ? 10 : 0) + (started ? 20 : 0);
    MapInstanced parent(route.MapId, 0);
    GarrisonMap home(route.MapId, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Garrison tutorial owner"), home, playerId, SpawnPoint(route.GiverSpawn));
    PrepareVisitor(player, route.Race);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};

    Require(estate.Create(route.Site, true), "The player's native garrison could not be established");
    auto& giver = FindActor(player, route.Giver, route.GiverSpawn);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The mission tutorial preceded recruitment");
    player.SetRewardedQuest(route.Recruitment);
    player.CastSpell(&player, route.RecruitmentSpell, true);
    Tick(player, 500);
    uint64 const tutorialFollower = FollowerId(estate, TutorialFollower);
    if (!baseline && !recover && !started)
        CheckFollowerBias(estate, tutorialFollower);
    if (baseline && route.Site == SITE_ID_GARRISON_HORDE)
    {
        Require(estate.GetMissionByRecID(route.Other) && !estate.GetMissionByRecID(route.Starter),
            "The original Horde recruit assignment was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL Olin receives the Alliance mission and lacks Gronnlings Abound\n";
        return;
    }

    Require(estate.GetMissionByRecID(route.Starter), "Recruiting the first follower did not offer the faction tutorial mission");
    if (!baseline)
        Require(!estate.GetMissionByRecID(route.Other), "The initial recruit also received the other faction's mission");
    if (recover)
        estate.RemoveMissionByGuid(estate.GetMissionByRecID(route.Starter)->PacketInfo.DbID);
    if (started)
    {
        Move(player, SpawnPoint(route.TableSpawn));
        StartMission(player, FindActor(player, route.Table, route.TableSpawn), route.Starter, tutorialFollower);
        Require(estate.GetMissionByRecID(route.Starter)->PacketInfo.State == MISSION_STATE_IN_PROGRESS, "The original mission did not start before acceptance");
        Move(player, SpawnPoint(route.GiverSpawn));
    }
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The native tutorial quest did not open after recruitment");
    Move(player, SpawnPoint(route.TableSpawn));
    auto& table = FindActor(player, route.Table, route.TableSpawn);
    WorldPackets::Garrison::GarrisonOpenMissionNpcRequest open{WorldPacket(CMSG_OPEN_MISSION_NPC)};
    open.NpcGUID = table.GetGUID();
    open.GarrFollowerTypeID = GarrisonConst::FollowerType::Garrison;
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    auto* tutorial = estate.GetMissionByRecID(route.Starter);
    Require(tutorial && tutorial->PacketInfo.State == (started ? MISSION_STATE_IN_PROGRESS : MISSION_STATE_AVAILABLE),
        "The actual command table did not show the tutorial mission");

    uint64 selectedFollower = tutorialFollower;
    if (recover)
    {
        estate.AddMission(route.Other);
        StartMission(player, table, route.Other, tutorialFollower);
        Require(estate.GetMissionByRecID(route.Other)->PacketInfo.State == MISSION_STATE_IN_PROGRESS &&
            player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
            "The other faction's mission should not complete the tutorial");
        estate.AddFollower(AdditionalFollower);
        selectedFollower = FollowerId(estate, AdditionalFollower);
        uint32 const factionOffer = route.Site == SITE_ID_GARRISON_HORDE ? 87 : 86;
        uint32 const otherOffer = route.Site == SITE_ID_GARRISON_HORDE ? 86 : 87;
        Require(estate.GetMissionByRecID(factionOffer) && !estate.GetMissionByRecID(otherOffer),
            "The other shared follower record lost its faction-specific assignment");
    }
    if (started)
        Tick(player, 1500);
    else
        StartMission(player, table, route.Starter, selectedFollower);
    Require(tutorial->PacketInfo.State == MISSION_STATE_IN_PROGRESS && tutorial->PacketInfo.StartTime &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The native mission start did not make the tutorial quest returnable");
    StartMission(player, table, route.Starter, selectedFollower);
    Require(tutorial->CurrentFollowerDBIDs.size() == 1, "The tutorial mission started twice");
    Move(player, SpawnPoint(route.GiverSpawn));
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The native tutorial quest reward was not issued");
    std::cout << "PASS faction tutorial mission and return on map " << route.MapId
        << " recovered=" << recover << " alreadyStarted=" << started << '\n';
}

void CheckTutorials()
{
    LoadTutorialMissions();
    bool const baseline = std::getenv("GARRISON_MISSIONS_BASELINE") != nullptr;
    for (auto const& route : Tutorials)
    {
        CheckTutorial(route, baseline, false);
        if (!baseline)
        {
            CheckTutorial(route, false, true);
            CheckTutorial(route, false, false, true);
        }
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTutorials, false); }
