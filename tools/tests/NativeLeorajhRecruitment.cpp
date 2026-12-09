#define GARRISON_RESOURCE_QUEST_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonResourceQuest.cpp"
#include "DisableMgr.h"
#include "GarrisonMgr.h"

namespace
{
constexpr uint32 Recruitment = 37168, Leorajh = 87561, Follower = 219, Valarik = 84962;
constexpr uint64 LeorajhSpawn = 25990371, ValarikSpawn = 325088;

void LoadRecruitment()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    DisableMgr::LoadDisables();
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=37168");
    LoadBarrensQuests(query.c_str(), 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(25990371,325088)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=37168");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=37168");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID=37168");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 26000000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGarrisonMgr.Initialize();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CheckClan(Map& map, uint8 race)
{
    LootPlayer player(KeepSession(map, "Leorajh recruitment"), map, 371680 + race, SpawnPoint(LeorajhSpawn));
    PrepareVisitor(player, race);
    player.SetLevel(95);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    Require(estate.Create(race == RACE_ORC ? SITE_ID_GARRISON_HORDE : SITE_ID_GARRISON_ALLIANCE, true),
        "The player's Draenor garrison could not be established");
    auto& leorajh = FindActor(player, Leorajh, LeorajhSpawn);
    auto const* valarik = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, Valarik, ValarikSpawn));
    float const floor = map.GetHeight(leorajh.GetPositionX(), leorajh.GetPositionY(), leorajh.GetPositionZ() + 1.f, true, 4.f);
    Require(valarik && valarik->IsAlive() && leorajh.GetAreaId() == 7207 &&
        std::abs(floor - leorajh.GetPositionZ()) < 0.3f && leorajh.IsWithinLOSInMap(valarik),
        "The follower is outside Valarik's room or off the chamber floor");
    Accept(player, leorajh, Recruitment);
    Require(player.GetQuestStatus(Recruitment) == QUEST_STATUS_NONE, "Leorajh recruited below level 96");
    player.SetLevel(96);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    Accept(player, leorajh, Recruitment);
    Require(player.GetQuestStatus(Recruitment) == QUEST_STATUS_COMPLETE, "The original objective-free recruitment did not open its turn-in");
    Reward(player, leorajh, Recruitment);
    Tick(player, 1000);
    Reward(player, leorajh, Recruitment);
    auto const& followers = estate.GetFollowers(GARRISON_TYPE_GARRISON);
    Require(player.GetQuestRewardStatus(Recruitment) && valarik->IsAlive() && followers.size() == 1 &&
        followers.begin()->second.PacketInfo.GarrFollowerID == Follower,
        "The original reward did not recruit exactly one Leorajh while Valarik was alive");
}

void CheckRecruitment()
{
    LoadRecruitment();
    Map map(1116, 0, 0, DIFFICULTY_NONE);
    if (std::getenv("LEORAJH_PLACEMENT_BASELINE"))
    {
        Require(!sObjectMgr->GetCreatureData(LeorajhSpawn) &&
            sQuestDataStore->GetQuestTemplate(Recruitment), "The original recruitment unexpectedly had its cave actor");
        std::cout << "EXPECTED COUNTERFACTUAL the historical quest has no placed recruiter\n";
        return;
    }
    CheckClan(map, RACE_HUMAN);
    CheckClan(map, RACE_ORC);
    std::cout << "PASS both factions recruited the original Leorajh follower once at level 96 without killing Valarik\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRecruitment, false); }
