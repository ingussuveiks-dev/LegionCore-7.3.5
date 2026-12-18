#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "MovementPackets.h"
#include "SmartScriptMgr.h"
#include <fstream>

void AddSC_go_scripts();
void AddSC_ungoro_crater();

namespace
{
constexpr uint32 Terrace = 24694;
constexpr uint32 Watching = 24695;
constexpr uint32 Northern = 24722;
constexpr uint32 Prerequisites[] = {24720, 24721, Northern, 24723};

void ApplyFixtureMigration(char const* name)
{
    const char* migration = std::getenv(name);
    Require(migration, "The fixture migration path is missing");
    for (int pass = 0; pass < 2; ++pass)
    {
        std::ifstream contents(migration);
        Require(bool(contents), "Could not read the intended world migration");
        for (std::string statement; std::getline(contents, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
}

void LoadTerrace(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(24694,24695,24720,24721,24722,24723)");
    WorldDatabase.DirectExecute("ALTER TABLE quest_objectives ADD PRIMARY KEY(ID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(108573,176514,176976,178058)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template "
        "WHERE entry IN(38502,38504,38263,38275,9272,9117,6517)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24694,24695,24722)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(24694,24695,24722)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template "
        "WHERE entry IN(164955,164956,164957,194549,206109,232526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND id IN(164955,164956,164957)");
    WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY(guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(3531,3532,3533,38504)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option "
        "WHERE MenuID=38504 OR (MenuID=3533 AND OptionID=0)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text "
        "WHERE ID IN(68,4273,4285,4287) OR ID IN(SELECT TextID FROM gossip_menu WHERE MenuID=38504)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(72158,72160,72244)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY(id)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE 1=0");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=38504 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=24694");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
        "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    for (char const* table : {"quest_objectives", "gameobject", "spell_target_position", "spell_script_names", "creature_template",
        "gameobject_template", "conditions", "smart_scripts", "gossip_menu_option"})
    {
        auto definition = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
        Require(definition && definition->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The Terrace scratch tables must be connection-local before applying the fixture migration");
    }
    WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName=CASE entry "
        "WHEN 194549 THEN 'go_single_quest_supply_chest' WHEN 206109 THEN 'go_allied_race_city_board' "
        "WHEN 232526 THEN 'go_nethergarde_claim_flag' END WHERE entry IN(194549,206109,232526)");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_ungoro_tar_source' WHERE entry=6517");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names VALUES (71349,'spell_garls_net'),(71969,'spell_taras_tar_scraper'),"
        "(71978,'spell_taras_tar_scraper'),(15118,'spell_ungoro_larkorwi_bait'),(15119,'spell_ungoro_larkorwi_bait')");
    ApplyFixtureMigration("LEGION_UNGORO_PYLON_MIGRATION");
    if (!baseline)
        ApplyFixtureMigration("LEGION_UNGORO_SHAPER_MIGRATION");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24694,24695,24720,24721,24722,24723)");
    LoadBarrensQuests(query.c_str(), 6);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTargetPositions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 240000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 240000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_go_scripts();
    AddSC_ungoro_crater();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    if (baseline)
        sSmartScriptMgr->LoadSmartAIFromDB();
    else
        sConditionMgr->LoadConditions();
}

void CheckDenied(Map& map, Creature& examinant, uint32 missing, uint64 guid)
{
    LootPlayer visitor(KeepSession(map, "Un'Goro Terrace gate"), map, guid, examinant.GetPosition());
    PrepareVisitor(visitor, RACE_ORC);
    visitor.SetLevel(54);
    for (uint32 prerequisite : Prerequisites)
        if (prerequisite != missing)
            visitor.SetRewardedQuest(prerequisite);

    Require(!examinant.AI()->CanBeVisibleFor(&visitor) && !visitor.canSeeOrDetect(&examinant),
        "The original orb was visible without one of the four rewards");
    Accept(visitor, examinant, Terrace);
    Require(!visitor.IsActiveQuest(Terrace) && !visitor.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Terrace), false),
        "The original Terrace offer accepted without one of the four rewards");
    visitor.GetSession()->SetPlayer(nullptr);
}

void UsePortal(LootPlayer& player, Creature& guide, Position const& destination, bool offered)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto& gossip = player.PlayerTalkClass->GetGossipMenu();
    Require(bool(gossip.GetItem(0)) == offered, "The guide did not follow native portal admission");
    if (!offered)
        return;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guide.GetGUID();
    select.GossipID = gossip.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Require(player.IsBeingTeleportedNear(), "The guide did not issue the original same-map portal");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.IsBeingTeleported() && player.GetExactDist(&destination) < 1.f, "The native portal did not land at the verified destination");
}

void EarnNorthernInspection(Map& map, LootPlayer& player)
{
    auto* giver = Spawn(map, 38275, 176514);
    auto* collie = Spawn(map, 9117, 176976);
    auto const* placement = sObjectMgr->GetGOData(55294);
    Require(placement, "The published northern pylon is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* pylon = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 164955, 55294));
    Require(pylon, "The northern pylon did not publish");
    pylon->Update(10000);
    Move(player, giver->GetPosition());
    Accept(player, *giver, Northern);
    Require(player.GetQuestStatus(Northern) == QUEST_STATUS_INCOMPLETE, "The original northern inspection did not start");
    Move(player, pylon->GetPosition());
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = pylon->GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Require(player.GetQuestStatus(Northern) == QUEST_STATUS_COMPLETE, "The actual northern pylon did not grant the inspection");
    Move(player, collie->GetPosition());
    Reward(player, *collie, Northern);
    Require(player.GetQuestRewardStatus(Northern), "Collie did not reward the last original prerequisite");
}

void CheckTerrace()
{
    bool const baseline = std::getenv("LEGION_UNGORO_SHAPER_BASELINE") != nullptr;
    LoadTerrace(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* examinant = Spawn(map, 38504, 178058);
    auto* nablya = Spawn(map, 38502, 108573);
    LootPlayer player(KeepSession(map, "Un'Goro Shaper's Terrace"), map, 6601930, examinant->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(54);
    if (baseline)
    {
        Require(player.canSeeOrDetect(examinant), "The original early orb visibility did not reproduce");
        Accept(player, *examinant, Terrace);
        Require(player.GetQuestStatus(Terrace) == QUEST_STATUS_COMPLETE && !player.GetQuestRewardStatus(24720),
            "The original Terrace offer did not reproduce its early access");
        Require(!sSpellMgr->GetSpellTargetPosition(72160), "The old snapshot already contained the return destination");
        std::cout << "EXPECTED COUNTERFACTUAL the visible orb accepted without the prerequisites and the Nablya return was absent\n";
    }
    else
    {
        uint64 guid = 6601931;
        for (uint32 prerequisite : Prerequisites)
            CheckDenied(map, *examinant, prerequisite, guid++);
        for (uint32 prerequisite : Prerequisites)
            if (prerequisite != Northern)
                player.SetRewardedQuest(prerequisite);
        Require(!examinant->AI()->CanBeVisibleFor(&player), "The orb appeared before the last actual prerequisite");
        player.SetClientControl(&player, true);
        EarnNorthernInspection(map, player);
        Move(player, examinant->GetPosition());
        Require(examinant->AI()->CanBeVisibleFor(&player) && player.canSeeOrDetect(examinant), "The last actual reward did not make the orb visible");
        Position const terraceEntrance(-7100.19f, -2469.94f, -148.51f);
        Position const marshalsStand(-7492.65f, -1513.29f, -265.952f);
        UsePortal(player, *examinant, terraceEntrance, false);
        Accept(player, *examinant, Terrace);
        Require(player.GetQuestStatus(Terrace) == QUEST_STATUS_COMPLETE, "The original Nablya handoff did not accept after all four rewards");
        UsePortal(player, *examinant, terraceEntrance, true);
        Require(!player.GetQuestRewardStatus(Terrace), "The portal automatically rewarded the Nablya handoff");
        Move(player, nablya->GetPosition());
        Reward(player, *nablya, Terrace);
        Require(player.GetQuestRewardStatus(Terrace), "Nablya did not reward the original handoff");
        Accept(player, *nablya, Watching);
        Require(player.GetQuestStatus(Watching) == QUEST_STATUS_INCOMPLETE, "Nablya did not offer the original observation quest");
        UsePortal(player, *nablya, marshalsStand, true);
        Move(player, examinant->GetPosition());
        UsePortal(player, *examinant, terraceEntrance, true);
        std::cout << "PASS four gates, real final pylon reward, original orb transfer, Nablya reward, next offer and both return paths\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTerrace, false); }
