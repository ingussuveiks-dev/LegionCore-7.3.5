#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY

namespace
{
constexpr uint32 Credit = 41646;

void LoadPromontory()
{
    std::string const quests = "(25536,25983,25984,25987,25988,26056,26057,26070,26071,26132,26133)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 11);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE "
        "guid IN(158945,158946,158990,159236,159239) OR (map=0 AND zoneId=5145 AND areaId=5103 AND id IN(41645,41646,41647))");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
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
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void CheckPromontory()
{
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    bool const fixed = std::getenv("LEGION_VASHJIR_PROMONTORY_FIXED") != nullptr;
    auto const travelQuest = horde ? 25984 : 25983;
    auto const clearingQuest = horde ? 26071 : 26070;
    auto const disguiseQuest = horde ? 25988 : 25987;
    LoadPromontory();
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& giver = horde ? Actor(map, 41669, 159239) : Actor(map, 41666, 159236);
    Creature& officer = horde ? Actor(map, 41636, 158990) : Actor(map, 41598, 158946);
    LootPlayer player(KeepSession(map, "Vashj'ir Promontory visitor"), map, 6601996, giver.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    Accept(player, giver, travelQuest);
    Require(!player.IsActiveQuest(travelQuest), "The engineer offered Promontory Point before the disguise reward");
    player.SetRewardedQuest(disguiseQuest);
    Accept(player, giver, travelQuest);
    Require(player.GetQuestStatus(travelQuest) == QUEST_STATUS_COMPLETE, "The original engineer did not start the travel quest");

    uint32 zone, area;
    officer.GetZoneAndAreaId(zone, area);
    std::cout << "POINT original officer " << officer.GetDBTableGUIDLow() << " native area=" << area << " zone=" << zone << '\n';
    Require(area == 5100 && zone == 5145, "The real officer does not occupy Promontory Point");
    if (!horde)
    {
        Creature& caveTaylor = Actor(map, 41598, 158945);
        LootPlayer visitor(KeepSession(map, "Darkbreak Captain Taylor visit"), map, 6601997, giver.GetPosition());
        PrepareVisitor(visitor, RACE_HUMAN);
        visitor.SetLevel(82);
        visitor.SetRewardedQuest(disguiseQuest);
        Accept(visitor, giver, travelQuest);
        Move(visitor, caveTaylor.GetPosition());
        Require(caveTaylor.GetExactDist(&officer) > 500.f, "The other Taylor is on the same Promontory path");
        Require(caveTaylor.hasInvolvedQuest(25536) && officer.hasInvolvedQuest(25536),
            "The original unrelated Cold Welcome receiver was lost");
        Require(officer.hasQuest(26056) && officer.hasQuest(26132), "Promontory lost its adjacent authored offers");
        Reward(visitor, caveTaylor, travelQuest);
        Accept(visitor, caveTaylor, clearingQuest);
        Require(visitor.GetQuestRewardStatus(travelQuest) == !fixed && visitor.IsActiveQuest(clearingQuest) == !fixed &&
            caveTaylor.hasQuest(26056) == !fixed && caveTaylor.hasQuest(26132) == !fixed,
            "The early Taylor's reward or nearby offers were admitted at the wrong location");
        visitor.GetSession()->SetPlayer(nullptr);
        if (!fixed)
            std::cout << "EXPECTED COUNTERFACTUAL the other Taylor gives this Promontory reward and cave quest before Promontory arrival\n";
    }

    Move(player, officer.GetPosition());
    if (horde)
    {
        Accept(player, officer, clearingQuest);
        Require(!player.IsActiveQuest(clearingQuest), "Nazgrim offered Clearing the Defiled before the Horde travel reward");
    }
    Reward(player, officer, travelQuest);
    Require(player.GetQuestRewardStatus(travelQuest), "The original Promontory officer did not accept the true arrival");
    Accept(player, officer, clearingQuest);
    Require(player.IsActiveQuest(clearingQuest), "The real officer did not offer Clearing the Defiled");

    uint32 kills = 0;
    for (auto entry : {41645u, 41646u, 41647u})
    {
        auto rows = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND areaId=5103 AND id=%u ORDER BY guid LIMIT 3", entry);
        Require(rows && rows->GetRowCount() == 3, "The Scalding Chasm lacks the authored wildlife spawns");
        do
        {
            Creature& target = Actor(map, entry, rows->Fetch()[0].GetUInt64());
            Move(player, target.GetPosition());
            auto strike = [&target, &player](Unit& killer)
            {
                double const damage = std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer)) + 1.0;
                Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A Scalding Chasm spawn had invalid scaling");
                killer.DealDamage(&target, uint32(damage));
                player.Unit::Update(200);
                Require(target.getDeathState() == CORPSE, "A genuine Scalding Chasm kill did not leave a corpse");
            };
            if (kills % 2)
            {
                CollectionPet pet(player, map);
                pet.Relocate(target.GetPosition());
                strike(pet);
            }
            else
                strike(player);
            Require(player.GetQuestObjectiveData(clearingQuest, Credit) == ++kills, "The native wildlife alias did not grant one eligible kill credit");
        } while (kills < 8 && rows->NextRow());
    }
    Require(kills == 8 && player.GetQuestStatus(clearingQuest) == QUEST_STATUS_COMPLETE,
        "Eight genuine native wildlife deaths did not complete Clearing the Defiled");
    Move(player, officer.GetPosition());
    Reward(player, officer, clearingQuest);
    Require(player.GetQuestRewardStatus(clearingQuest), "The original officer did not accept the native wildlife reward");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS normal Promontory Point arrival, all three Scalding Chasm entries, player and pet kills, faction reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPromontory, false); }
