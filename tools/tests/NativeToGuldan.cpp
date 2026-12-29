#define main RetainedKhadgarTaskMain
#include "NativeKhadgarTask.cpp"
#undef main
#include "BladefuryInfiltration.h"

namespace BladefuryInfiltration
{
void AddSC_bladefury_infiltration();
void AddSC_bladefury_garona_recruitment();
}
void AddSC_talador_garrison_condition();

namespace
{
constexpr uint32 BreakingBadness = 37836, ToGuldan = 37964, InsideJob = 37837;
constexpr uint32 Scout = 90233, ScoutSpawn = 25394103;
Position const TowerPoint{3168.f, 754.f, 81.32f};
Position const CampApproach{4162.f, 1814.f, 121.90f};

void ArriveAtScout(Map& map, LootPlayer& player)
{
    map.PlayerRelocation(&player, CampApproach.GetPositionX(), CampApproach.GetPositionY(), CampApproach.GetPositionZ(), CampApproach.GetOrientation());
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    // The cover spell checks the server's cached area, which a raw relocation does not refresh.
    player.UpdateZone(zone, area);
}

void LoadBladefury(char const* update, char const* infiltration = nullptr, char const* recruitment = nullptr, bool loadRecruitment = false)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=14620011 OR id IN(90233,90237) "
        "OR (map=1116 AND areaId=7389 AND guid BETWEEN 326566 AND 326638)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37837,37838,37964,40501)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37837,37838,37964)");
    for (char const* table : {"creature", "creature_queststarter", "creature_questender"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Bladefury test requires isolated spawn data");
    }
    WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY (guid)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY (id, quest)");
    ApplyMigration(update);
    if (infiltration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id IN (239978,240010)");
        WorldDatabase.DirectExecute(loadRecruitment ?
            "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template" :
            "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN (239978,240010)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon SELECT * FROM legion_world.creature_addon WHERE guid IN (326569,326604,326605)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN (179738,179792,179822)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=179868");
        for (char const* table : {"gameobject", "gameobject_template", "creature_template", "creature_addon", "spell_script_names", "spell_target_position"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Infiltration requires isolated temporary tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY (guid)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD UNIQUE KEY (spell_id, ScriptName)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY (id)");
        ApplyMigration(infiltration);
    }
    if (loadRecruitment)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(37837,37838,37964)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=37838");
        for (char const* table : {"quest_template_addon", "conditions"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Recruitment requires isolated temporary tables");
        }
        ApplyMigration(recruitment);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37836,37837,37838,37964)");
    if (loadRecruitment)
    {
        std::string const garrisonQuests = " OR ID IN (SELECT QuestID FROM mission_quest_link)";
        sql += garrisonQuests;
        auto counts = WorldDatabase.Query(("SELECT COUNT(*),MAX(ID) FROM quest_template WHERE ID IN(37836,37837,37838,37964)" +
            garrisonQuests).c_str());
        Require(bool(counts), "The garrison's mission quest dependencies must be available");
        LoadBarrensQuests(sql.c_str(), counts->Fetch()[0].GetUInt32(), counts->Fetch()[1].GetUInt32());
    }
    else
        LoadBarrensQuests(sql.c_str(), 4);
    auto links = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(37837,37838,37964) AND PrevQuestID<>0 ORDER BY ID");
    Require(links && links->GetRowCount() == (recruitment ? 3 : 2), "The Bladefury quest relationships are missing");
    do
    {
        auto* fields = links->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->prevQuests.push_back(fields[1].GetInt32());
    } while (links->NextRow());

    sObjectMgr->LoadScriptNames();
    if (infiltration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        if (recruitment)
        {
            AddSC_talador_garrison_condition();
            BladefuryInfiltration::AddSC_bladefury_garona_recruitment();
        }
        BladefuryInfiltration::AddSC_bladefury_infiltration();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
        sSpellMgr->LoadSpellTargetPositions();
        if (loadRecruitment)
            sObjectMgr->LoadPageTexts();
        sObjectMgr->LoadGameObjectTemplate();
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, ScoutSpawn + 64);
        sObjectMgr->LoadGameobjects();
    }
    if (recruitment)
        sConditionMgr->LoadConditions();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360480);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ScoutSpawn + 64);
    sObjectMgr->LoadCreatures();
    if (infiltration)
        sObjectMgr->LoadCreatureAddons();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{MapId, {}}});
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

void CheckBladefury()
{
    auto const* update = std::getenv("LEGION_BLADEFURY_SCOUT_UPDATE");
    auto const* infiltration = std::getenv("LEGION_BLADEFURY_INFILTRATION_UPDATE");
    LoadBladefury(update, infiltration);
    auto const* travel = sQuestDataStore->GetQuestTemplate(ToGuldan);
    auto const* nextQuest = sQuestDataStore->GetQuestTemplate(InsideJob);
    Require(travel && nextQuest, "The original travel and infiltration quests must be loaded");
    if (infiltration)
    {
        sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(ScoutSpawn + 64);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, ScoutSpawn + 512);
    }
    constexpr auto offer = QuestGiverStatus::Quest | QuestGiverStatus::LegendaryQuest;
    constexpr auto turnIn = QuestGiverStatus::RewardCompleteNoPOI | QuestGiverStatus::RewardCompletePOI |
        QuestGiverStatus::LegendaryRewardCompleteNoPOI | QuestGiverStatus::LegendaryRewardCompletePOI;
    Map talador(MapId, 336, 0, DIFFICULTY_NONE);
    talador.LoadGrid(TowerPoint.GetPositionX(), TowerPoint.GetPositionY());
    auto* towerKhadgar = talador.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    Require(towerKhadgar && towerKhadgar->hasQuest(ToGuldan) && !towerKhadgar->hasInvolvedQuest(ToGuldan),
        "The existing tower Khadgar offers the travel quest but does not receive it");
    LootPlayer alliance(KeepSession(talador, "Alliance scout at Bladefury"), talador, 360400, TowerPoint);
    LootPlayer horde(KeepSession(talador, "Horde scout at Bladefury"), talador, 360401, TowerPoint);
    LootPlayer visitor(KeepSession(talador, "Visitor without the Garona chain"), talador, 360402, TowerPoint);
    for (auto* player : {&alliance, &horde, &visitor})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        Require((player->GetQuestDialogStatus(towerKhadgar) & offer) == QuestGiverStatus::None,
            "The tower advertised a travel quest before Breaking Badness was rewarded");
        Accept(*player, *towerKhadgar, ToGuldan);
        Require(!player->IsActiveQuest(ToGuldan), "The tower offered To Gul'dan before actual Breaking Badness reward");
    }
    for (auto* player : {&alliance, &horde})
    {
        player->SetRewardedQuest(BreakingBadness);
        Require((player->GetQuestDialogStatus(towerKhadgar) & offer) != QuestGiverStatus::None,
            "The tower had no travel quest offer after Breaking Badness was rewarded");
        Accept(*player, *towerKhadgar, ToGuldan);
        Require(player->IsActiveQuest(ToGuldan), "The original tower travel offer did not open after Breaking Badness");
    }

    talador.LoadGrid(CampApproach.GetPositionX(), CampApproach.GetPositionY());
    auto* scout = talador.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Scout, ScoutSpawn));
    if (!update)
    {
        auto present = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE id=90233");
        Require(!scout && present && present->Fetch()[0].GetUInt64() == 0, "The original missing Bladefury receiver did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL both factions can accept To Gul'dan but its actual northern receiver has no spawn\n";
        return;
    }

    Require(scout && scout->GetEntry() == Scout && scout->hasInvolvedQuest(ToGuldan) && scout->hasQuest(InsideJob) && scout->GetAreaId() == 7391,
        "The original Khadgar actor was not restored outside the compound");
    Require(!alliance.GetNPCIfCanInteractWith(scout->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER), "The northern receiver was reachable from the tower");
    ArriveAtScout(talador, visitor);
    Accept(visitor, *scout, InsideJob);
    Require(!visitor.IsActiveQuest(InsideJob) && !BladefuryInfiltration::FindGuide(visitor),
        "A visitor skipped To Gul'dan by starting the infiltration directly");
    for (auto* player : {&alliance, &horde})
    {
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestID = ToGuldan;
        reward.QuestGiverGUID = towerKhadgar->GetGUID();
        player->GetSession()->HandleQuestGiverChooseReward(reward);
        reward.QuestGiverGUID = scout->GetGUID();
        player->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(!player->GetQuestRewardStatus(ToGuldan), "The tower or the remote northern Khadgar accepted the travel turn-in");

        ArriveAtScout(talador, *player);
        Require(player->GetCurrentAreaID() == scout->GetAreaId() &&
            player->GetNPCIfCanInteractWith(scout->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == scout,
            "The northern Khadgar actor was not reachable from the grounded approach");
        Require((player->GetQuestDialogStatus(scout) & turnIn) != QuestGiverStatus::None &&
            (player->GetQuestDialogStatus(scout) & offer) == QuestGiverStatus::None,
            "The northern Khadgar must show the travel turn-in before the infiltration offer");
        Accept(*player, *scout, InsideJob);
        Require(!player->IsActiveQuest(InsideJob) && !BladefuryInfiltration::FindGuide(*player), "The infiltration opened before turning in To Gul'dan");
        player->GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player->GetQuestRewardStatus(ToGuldan), "The real northern Khadgar did not accept the travel quest");
        Require(player->GetNextQuest(scout->GetGUID(), travel) == nextQuest && (player->GetQuestDialogStatus(scout) & offer) != QuestGiverStatus::None,
            "The actual travel reward did not make An Inside Job the Khadgar follow-up");
        Accept(*player, *scout, InsideJob);
        Require(player->IsActiveQuest(InsideJob) && !player->GetQuestObjectiveData(InsideJob, BladefuryInfiltration::Infiltrated),
            "The northern receiver did not open the ordinary infiltration with its original uncompleted objective");
    }
    if (infiltration)
    {
        auto* allianceGuide = BladefuryInfiltration::FindGuide(alliance);
        auto* hordeGuide = BladefuryInfiltration::FindGuide(horde);
        Require(allianceGuide && hordeGuide && allianceGuide != hordeGuide &&
            alliance.HasAura(BladefuryInfiltration::Cover) && horde.HasAura(BladefuryInfiltration::Cover) &&
            !BladefuryInfiltration::FindGuide(visitor) && !visitor.HasAura(BladefuryInfiltration::Cover),
            "An Inside Job did not open with a separate native Garona and cover for each eligible player");
        sScriptMgr->OnPlayerBeforeLogout(&alliance);
        sScriptMgr->OnPlayerBeforeLogout(&horde);
    }
    std::cout << "PASS To Gul'dan tower offer, northern Khadgar turn-in and An Inside Job handoff for both factions\n";
}
}

#ifndef BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBladefury, false); }
#endif
