#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include <fstream>

namespace
{
constexpr uint32 Priestess = 28723;
constexpr uint32 FelMoss = 28714;
constexpr uint32 LegacyPriestTraining = 26949;
constexpr uint32 Antidote = 28724;
constexpr uint64 IlthalaineSpawn = 258088;
constexpr uint64 DentariaSpawn = 77157;

void LoadHandoff(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* sql : {
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(28714,28723,28724,26949)",
        "CREATE TEMPORARY TABLE disables SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry IN(3116,3117,3118,3119,3120,26945,26946,26947,26948,26949)",
        "ALTER TABLE disables ADD PRIMARY KEY(sourceType,entry)",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(258088,77157)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28714,28723,28724,3116,3117,3118,3119,3120,26945,26946,26947,26948,26949)",
        "ALTER TABLE creature_queststarter ADD PRIMARY KEY(id,quest)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(28714,28723,28724,26949)"})
        WorldDatabase.DirectExecute(sql);

    if (!baseline)
    {
        char const* migration = std::getenv("LEGION_SHADOWGLEN_MIGRATION");
        Require(migration, "A staged Shadowglen migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the Shadowglen migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
        auto starters = WorldDatabase.Query("SELECT id FROM creature_queststarter WHERE quest=28723");
        Require(starters && starters->GetRowCount() == 1 && starters->Fetch()[0].GetUInt32() == 2079,
            "Priestess of the Moon must have one released questgiver");
        auto obsolete = WorldDatabase.Query("SELECT COUNT(*) FROM disables WHERE sourceType=1 AND entry IN(3116,3117,3118,3119,3120,26945,26946,26947,26948,26949)");
        Require(obsolete && obsolete->Fetch()[0].GetUInt64() == 10, "The retired class training records stayed enabled");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos,
        " WHERE ID IN(28714,28723,28724,3116,3117,3118,3119,3120,26945,26946,26947,26948,26949)");
    LoadBarrensQuests(query.c_str(), 13);
    auto predecessors = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE NextQuestID=28723");
    Require(bool(predecessors), "Missing reverse quest links");
    auto* handoff = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Priestess));
    do
    {
        auto id = predecessors->Fetch()[0].GetUInt32();
        if (sQuestDataStore->GetQuestTemplate(id))
            handoff->prevQuests.push_back(id);
    } while (predecessors->NextRow());

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, IlthalaineSpawn + 1);
    sObjectMgr->LoadCreatures();
}

void CheckHandoff(Map& map, bool baseline, uint8 playerClass, uint8 race, uint64 guid)
{
    auto* ilthalaine = Spawn(map, 2079, IlthalaineSpawn);
    auto* dentaria = Spawn(map, 49479, DentariaSpawn);
    LootPlayer player(KeepSession(map, "Shadowglen arrival"), map, guid, ilthalaine->GetPosition());
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, playerClass);
    PrepareVisitor(player, race);
    player.SetLevel(4);
    Accept(player, *ilthalaine, Priestess);
    Require(!player.IsActiveQuest(Priestess), "The released handoff skipped the Fel Moss prerequisite");
    player.SetRewardedQuest(FelMoss);
    Accept(player, *ilthalaine, Priestess);
    if (baseline)
    {
        Require(!player.IsActiveQuest(Priestess), "The original missing Ilthalaine offer did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL original Ilthalaine does not offer Priestess of the Moon after Fel Moss Corruption\n";
    }
    else
    {
        Require(player.GetQuestStatus(Priestess) == QUEST_STATUS_COMPLETE && !player.GetQuestRewardStatus(LegacyPriestTraining),
            "Ilthalaine did not accept the released handoff without the retired training");
        Move(player, dentaria->GetPosition());
        Reward(player, *dentaria, Priestess);
        Require(player.GetQuestRewardStatus(Priestess), "Dentaria did not grant the handoff reward");
        auto const money = player.GetMoney();
        Reward(player, *dentaria, Priestess);
        Require(player.GetMoney() == money, "The original handoff reward was issued twice");
        Accept(player, *dentaria, Antidote);
        Require(player.GetQuestStatus(Antidote) == QUEST_STATUS_INCOMPLETE, "Iverron's Antidote was unavailable after the reward");
        std::cout << "PASS Shadowglen handoff race=" << unsigned(race) << " class=" << unsigned(playerClass) << '\n';
    }
    player.GetSession()->SetPlayer(nullptr);
}

void CheckShadowglen()
{
    bool const baseline = std::getenv("LEGION_SHADOWGLEN_BASELINE") != nullptr;
    LoadHandoff(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    CheckHandoff(map, baseline, CLASS_PRIEST, RACE_NIGHTELF, 42);
    if (!baseline)
    {
        CheckHandoff(map, false, CLASS_HUNTER, RACE_NIGHTELF, 43);
        CheckHandoff(map, false, CLASS_WARRIOR, RACE_HUMAN, 44);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShadowglen, false); }
