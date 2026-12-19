#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY

namespace
{
constexpr uint32 Guardian = 41586;
constexpr uint32 Gertrude = 41670;
constexpr uint64 GertrudeSpawn = 240165;

void LoadSirakess(char const* migration)
{
    std::string const quests = "(25950,25974,25977,25980,26080,26092)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE "
        "guid IN(159237,159238,159239,240165) OR (map=0 AND areaId=5107 AND id IN(41586,41588,41589,41590))");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests).c_str());
    if (migration && *migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature");
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The Gertrude probe requires a connection-local creature table");
        WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY(guid)");
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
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

void CheckSirakessSlaying()
{
    char const* migration = std::getenv("LEGION_SIRAKESS_GERTRUDE_MIGRATION");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    LoadSirakess(migration);
    if (horde && (!migration || !*migration))
    {
        auto const spawn = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND id=41670");
        Require(!spawn && !sObjectMgr->GetCreatureData(GertrudeSpawn), "The missing Tenebrous Cavern questgiver did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL Sergeant Gertrude has no creature placement for either Horde quest\n";
        return;
    }

    uint32 const quest = horde ? 25974 : 25950, standardQuest = horde ? 25980 : 25977;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& giver = horde ? Actor(map, Gertrude, GertrudeSpawn) : Actor(map, 41667, 159237);
    if (horde)
    {
        Creature& fiasco = Actor(map, 41669, 159239);
        auto const position = giver.GetPosition();
        float const x = position.GetPositionX(), y = position.GetPositionY(), z = position.GetPositionZ();
        float const floor = map.GetHeight(x, y, z + 4.f, true, 12.f);
        std::cout << "POINT Gertrude native area=" << map.GetAreaId(x, y, z) << " depth=" << z << " floor=" << floor << '\n';
        Require(map.GetAreaId(x, y, z) == 4975 && floor > INVALID_HEIGHT && std::abs(z - floor) < 3.f &&
            giver.IsWithinDist3d(&fiasco, 6.f) && giver.IsWithinLOSInMap(&fiasco), "Gertrude is not on the original Tenebrous Cavern floor beside Fiasco");
    }
    LootPlayer player(KeepSession(map, "Vashj'ir Sira'kess Front"), map, 6601996, giver.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    player.SetRewardedQuest(horde ? 26092 : 26080);
    Accept(player, giver, horde ? 25950 : 25974);
    Require(!player.IsActiveQuest(horde ? 25950 : 25974), "The real giver admitted the opposite faction's quest");
    Accept(player, giver, quest);
    Accept(player, giver, standardQuest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(standardQuest) == QUEST_STATUS_INCOMPLETE &&
        player.GetItemCount(horde ? 56255 : 56250) == 1, "The native actor did not start both quests and provide the faction's standard");

    auto targets = WorldDatabase.Query("SELECT c.guid,c.id FROM creature c WHERE c.areaId=5107 AND c.guid IN "
        "(SELECT MIN(d.guid) FROM creature d WHERE d.areaId=5107 GROUP BY d.id) ORDER BY c.id");
    Require(targets && targets->GetRowCount() == 4, "Each of the four original Sira'kess credit entries must have a spawn");
    uint32 count = 0;
    auto defeat = [&](Creature& target)
    {
        Move(player, target.GetPosition());
        ++count;
        auto kill = [&target, &player](Unit& killer)
        {
            double const damage = std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer)) + 1.0;
            Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A Sira'kess actor has invalid health scaling");
            killer.DealDamage(&target, uint32(damage));
            player.Unit::Update(200);
            Require(!target.IsAlive(), "The controlled final blow did not kill a native Sira'kess");
        };
        if (count % 2 == 0)
        {
            CollectionPet pet(player, map);
            pet.Relocate(target.GetPosition());
            kill(pet);
        }
        else
            kill(player);
        Require(player.GetQuestObjectiveData(quest, Guardian) == count, "A real Sira'kess death did not grant one native owner credit");
    };
    do
    {
        auto row = targets->Fetch();
        defeat(Actor(map, row[1].GetUInt32(), row[0].GetUInt64()));
    } while (targets->NextRow());
    targets = WorldDatabase.Query("SELECT guid FROM creature WHERE areaId=5107 AND id=41586 ORDER BY guid LIMIT 6 OFFSET 1");
    Require(targets && targets->GetRowCount() == 6, "The original battlefront lacks six further distinct guardians");
    do
        defeat(Actor(map, Guardian, targets->Fetch()[0].GetUInt64()));
    while (targets->NextRow());
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !player.GetQuestObjectiveData(standardQuest, 41782),
        "The battlefront did not complete its kill objective or granted the separate banner objective prematurely");
    Move(player, giver.GetPosition());
    Reward(player, giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The real cavern questgiver did not reward Sira'kess Slaying");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS real cavern giver, four Sira'kess credit entries, player and pet kills, reward and separate banner provision\n";
}
}

#ifndef LEGION_VASHJIR_SIRAKESS_FIXTURE_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSirakessSlaying, false); }
#endif
