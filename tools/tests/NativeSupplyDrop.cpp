#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "PhaseMgr.h"

struct SupplyGarrisonTierTag
{
    using Type = GarrSiteLevelEntry const* (Garrison::*)[GARRISON_TYPE_MAX];
    friend Type Access(SupplyGarrisonTierTag);
};
template struct FixtureAccess<SupplyGarrisonTierTag, &Garrison::_siteLevel>;

namespace
{
constexpr uint32 Zone = 6719;
constexpr uint32 Friend = 34788, Supply = 35905, Traitor = 34792, Baros = 77209, LegacyBaros = 79243;
constexpr uint64 NaielleSpawn = 353349;
struct SupplyRoute { uint32 MapId, Tier; uint64 Spawn; };
constexpr SupplyRoute SupplyRoutes[] = {
    {1158, 1, 351727}, {1331, 2, 261139}, {1159, 3, 261342}
};
void LoadSupplyDrop()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34788,34792,35905)");
    LoadBarrensQuests(query.c_str(), 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(353349,351727,261342,261139,351649)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34788,35905)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34788,35905)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry=60");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry=60) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(34788,35905))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(34788,35905)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1100000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sGarrisonMgr.Initialize();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}, {1158, {}}, {1159, {}}, {1331, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CheckSupplyRoute(SupplyRoute const& route, bool legacy)
{
    uint32 const playerId = 359050 + route.Tier + (legacy ? 10 : 0);
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(route.MapId, 0);
    GarrisonMap home(route.MapId, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Lunarfall supply recipient"), home, playerId, SpawnPoint(route.Spawn));
    PrepareVisitor(player, RACE_HUMAN);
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

    if (route.Tier == 1)
        Require(estate.Create(SITE_ID_GARRISON_ALLIANCE, true), "The player's native Lunarfall garrison could not be established");
    else
    {
        auto const* site = sGarrisonMgr.GetGarrSiteLevelEntry(SITE_ID_GARRISON_ALLIANCE, route.Tier);
        Require(site && site->MapID == route.MapId, "The original Lunarfall tier map did not match");
        (estate.*Access(SupplyGarrisonTierTag{}))[GARRISON_TYPE_GARRISON] = site;
    }

    player.SetRewardedQuest(Traitor);
    EnterQuestMap(player, field, SpawnPoint(NaielleSpawn));
    player.UpdateZone(Zone, 7120);
    Advance(player, 300);
    auto* naielle = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, 80079, NaielleSpawn));
    Require(player.HasPhaseId(2554) && naielle && player.canSeeOrDetect(naielle), "The original Naielle phase did not load");
    Accept(player, *naielle, Supply);
    Require(player.GetQuestStatus(Supply) == QUEST_STATUS_NONE, "Naielle admitted the supply quest before recruiting a follower");
    player.SetRewardedQuest(Friend);
    Accept(player, *naielle, Supply);
    Advance(player, 700);
    Require(player.GetQuestStatus(Supply) == QUEST_STATUS_COMPLETE, "Naielle did not offer the native delivery quest");

    Creature* baros = nullptr;
    if (legacy)
    {
        Move(player, SpawnPoint(351649));
        // Exercise the historical outdoor receiver while keeping the fixture in
        // the field. Its normal area transition transfers garrison owners home.
        player.SetPhaseId({4352}, false);
        baros = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, LegacyBaros, 351649));
    }
    else
    {
        EnterQuestMap(player, home, SpawnPoint(route.Spawn));
        Advance(player, 300);
        baros = &FindActor(player, Baros, route.Spawn);
    }
    Require(baros && player.canSeeOrDetect(baros), "The actual Baros receiver did not appear");
    auto const initial = player.GetCurrency(824);
    Reward(player, *baros, Supply);
    Advance(player, 500);
    Require(player.GetQuestRewardStatus(Supply) && player.GetCurrency(824) == initial + 50,
        "The original Baros receiver did not award exactly 50 resources");
    Reward(player, *baros, Supply);
    Require(player.GetCurrency(824) == initial + 50, "Repeating the reward packet paid again");
    std::cout << "PASS original Supply Drop delivery and reward at "
        << (legacy ? "legacy phased Baros" : "Lunarfall tier " + std::to_string(route.Tier)) << '\n';
}

void CheckSupplyDrop()
{
    LoadSupplyDrop();
    for (auto const& route : SupplyRoutes)
        CheckSupplyRoute(route, false);
    CheckSupplyRoute(SupplyRoutes[0], true);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSupplyDrop, false); }
