#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "TemporarySummon.h"
#include <fstream>

void AddSC_kun_lai_burlap_waystation();

namespace
{
constexpr uint32 MapId = 870, QuestId = 30592, Lintpocket = 59701, Guide = 59556, Packer = 59527, Receiver = 59703;
constexpr uint64 LintpocketSpawn = 213840, GuideSpawn = 213848, ReceiverSpawn = 202612187;

void LoadConvoy()
{
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(213840,213848)",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30592,30602,30692)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30592,30602,30692)",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=114516",
        "ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)"})
        WorldDatabase.DirectExecute(statement);

    auto* path = std::getenv("LEGION_BURLAP_WAYSTATION_UPDATE");
    Require(path, "Missing staged Burlap Waystation migration");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Burlap Waystation migration");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30592,30602,30692)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_kun_lai_burlap_waystation();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadCreatureDifficultyStat();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    LoadLootTemplates_Creature();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ReceiverSpawn + 1);
    sObjectMgr->LoadCreatures();
}

Creature* MovingGuide(Creature& station)
{
    std::list<Creature*> guides;
    station.GetCreatureListWithEntryInGrid(guides, Guide, 30.f);
    for (auto* guide : guides)
        if (auto* summon = guide->ToTempSummon(); summon && summon->GetSummonerGUID() == station.GetGUID() && !guide->IsDespawn())
            return guide;
    return nullptr;
}

void Protect(LootPlayer& supporter, Creature& guide, bool& sawAmbush)
{
    for (uint32 entry : {59414u, 59416u})
    {
        std::list<Creature*> enemies;
        guide.GetCreatureListWithEntryInGrid(enemies, entry, 65.f);
        for (auto* enemy : enemies)
            if (enemy->IsAlive() && enemy->ToTempSummon() && enemy->ToTempSummon()->GetSummonerGUID() == guide.GetGUID())
            {
                sawAmbush = true;
                enemy->LowerPlayerDamageReq(uint32(enemy->GetMaxHealth()));
                enemy->SetLootRecipient(&supporter);
                supporter.Kill(enemy, false);
            }
    }
}

void Route(uint8 race, bool loseConvoy)
{
    Map map(MapId, 0, 0, DIFFICULTY_NONE);
    auto* lintpocket = Spawn(map, Lintpocket, LintpocketSpawn);
    auto* station = Spawn(map, Guide, GuideSpawn);
    auto* receiver = Spawn(map, Receiver, ReceiverSpawn);
    Require(lintpocket && station && receiver, "Missing original Burlap Waystation quest actors");
    uint32 zone, area;
    receiver->GetZoneAndAreaId(zone, area);
    auto const* placement = sObjectMgr->GetCreatureData(ReceiverSpawn);
    Require(placement && zone == 5841 && area == 6111 && placement->zoneId == zone && placement->areaId == area,
        "The restored Trailscenter spawn did not match the Legion Waystation terrain");
    LootPlayer traveler(KeepSession(map, "Burlap escort"), map, 3059200 + race, lintpocket->GetPosition());
    LootPlayer bystander(KeepSession(map, "Burlap visitor"), map, 3059210 + race, lintpocket->GetPosition());
    for (auto* player : {&traveler, &bystander})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(89);
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player->getLevel()));
    }
    station->AI()->MoveInLineOfSight_Safe(&bystander);
    Require(!MovingGuide(*station), "An unaccepted bystander called a convoy");
    Accept(traveler, *lintpocket, QuestId);
    Require(traveler.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Brother Lintpocket did not offer the original quest");
    station->AI()->MoveInLineOfSight_Safe(&traveler);
    auto* guide = MovingGuide(*station);
    Require(guide && bystander.canSeeOrDetect(guide), "The shared guide did not depart as a world actor");
    auto guideGuid = guide->GetGUID();
    guide->CastSpell(guide, 114516, true);
    Require(!traveler.GetQuestObjectiveData(QuestId, Packer), "The blessing awarded credit before the convoy traveled");

    if (loseConvoy)
    {
        std::list<Creature*> packers;
        guide->GetCreatureListWithEntryInGrid(packers, Packer, 30.f);
        Require(packers.size() == 3, "The convoy did not depart with three original packers");
        for (auto* packer : packers)
            packer->setDeathState(JUST_DIED);
        guide->Update(100);
        guide->Update(2700);
        map.RemoveAllObjectsInRemoveList();
        Require(!traveler.GetQuestObjectiveData(QuestId, Packer), "A lost convoy falsely awarded completion");
        station->AI()->UpdateAI(100);
        station->AI()->UpdateAI(30000);
        station->AI()->MoveInLineOfSight_Safe(&traveler);
        guide = MovingGuide(*station);
        Require(guide && guide->GetGUID() != guideGuid, "One Keg did not dispatch a retry convoy");
        guideGuid = guide->GetGUID();
    }

    bool sawAmbush = false;
    for (uint32 elapsed = 0; elapsed < 210000 && traveler.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        guide = map.GetCreature(guideGuid);
        Require(guide && !guide->IsDespawn(), "The convoy stopped before reaching the Waystation");
        Move(traveler, guide->GetPosition());
        traveler.UpdateZone(traveler.GetZoneId(), traveler.GetAreaId());
        traveler.Unit::Update(100);
        Protect(traveler, *guide, sawAmbush);
        std::list<Creature*> packers;
        guide->GetCreatureListWithEntryInGrid(packers, Packer, 30.f);
        for (auto* packer : packers)
            packer->Update(100);
        guide->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
    Require(sawAmbush && traveler.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && traveler.HasAura(114516) &&
        traveler.GetQuestObjectiveData(QuestId, Packer) == 1 && !bystander.HasAura(114516),
        "Real packers did not survive the ambushes and bless only eligible players at the Waystation");
    Move(traveler, receiver->GetPosition());
    auto const money = traveler.GetMoney();
    Reward(traveler, *receiver, QuestId);
    Require(traveler.GetQuestRewardStatus(QuestId) && traveler.GetMoney() > money, "Brother Trailscenter did not award the convoy quest");
    auto const paid = traveler.GetMoney();
    Reward(traveler, *receiver, QuestId);
    Require(traveler.GetMoney() == paid, "Brother Trailscenter paid the convoy twice");
    Accept(traveler, *receiver, 30602);
    Require(traveler.IsActiveQuest(30602), "Brother Trailscenter did not offer the Rabbitsfoot follow-up");
    traveler.GetSession()->SetPlayer(nullptr);
    bystander.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE race=" << unsigned(race) << " shared convoy, ambushes, living packers, native blessing and Trailscenter reward\n";
}

void TestConvoy()
{
    LoadConvoy();
    Route(RACE_HUMAN, false);
    Route(RACE_ORC, true);
    std::cout << "PASS shared Burlap Waystation convoy and reward for both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestConvoy, false); }
