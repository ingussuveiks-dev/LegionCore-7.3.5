#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY

namespace
{
constexpr uint32 Hexascrub = 41666;
constexpr uint32 Fiasco = 41669;
constexpr uint64 Stray = 159235;
constexpr uint64 AllianceSpawn = 159236;
constexpr uint64 HordeSpawn = 159239;

void LoadCavernEngineers(char const* migration)
{
    std::string const quests = "(25981,25982,25987,25988)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(159235,159236,159239)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    if (migration && *migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature");
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The cavern engineer probe must use a connection-local creature table");
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void CheckCavernEngineers()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_CAVERN_MIGRATION");
    LoadCavernEngineers(migration);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& fiasco = Actor(map, Fiasco, HordeSpawn);
    Creature& hexascrub = Actor(map, Hexascrub, AllianceSpawn);
    LootPlayer horde(KeepSession(map, "Tenebrous engineer visit"), map, 6601996, fiasco.GetPosition());
    LootPlayer alliance(KeepSession(map, "Darkbreak engineer visit"), map, 6601997, hexascrub.GetPosition());
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(alliance, RACE_HUMAN);
    horde.SetLevel(82);
    alliance.SetLevel(82);
    auto const* site = sObjectMgr->GetCreatureData(Stray);
    if (!migration || !*migration)
    {
        Creature& stray = Actor(map, Hexascrub, Stray);
        Require(site && site->areaId == 4975 && stray.IsWithinLOSInMap(&fiasco), "The original stray Alliance engineer did not load");
        Move(horde, {-6559.29f, 6134.96f, -671.05f});
        stray.AI()->MoveInLineOfSight_Safe(&horde);
        Require(horde.isInCombat() && horde.getAttackers()->count(&stray),
            "The original Alliance engineer did not attack a Horde visitor near Fiasco");
        std::cout << "EXPECTED COUNTERFACTUAL the duplicate Alliance engineer attacks a Horde visitor in Tenebrous Cavern\n";
        horde.CombatStop(true);
        stray.CombatStop(true);
        Move(horde, fiasco.GetPosition());
    }
    else
    {
        Require(!site && !map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Hexascrub, Stray)),
            "The stray Alliance engineer is still present in Tenebrous Cavern");
        Move(horde, {-6559.29f, 6134.96f, -671.05f});
        fiasco.AI()->MoveInLineOfSight_Safe(&horde);
        Require(!horde.isInCombat() && horde.getAttackers()->empty(), "Fiasco's Tenebrous Cavern visit started combat");
        Move(horde, fiasco.GetPosition());
    }
    Accept(horde, fiasco, 25982);
    Accept(alliance, hexascrub, 25981);
    Require(horde.IsActiveQuest(25982) && alliance.IsActiveQuest(25981) && !alliance.isInCombat(),
        "The original engineers lost their faction visit or quest offer");
    horde.GetSession()->SetPlayer(nullptr);
    alliance.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original Alliance and Horde cavern engineers and faction quest offers\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCavernEngineers, false); }
