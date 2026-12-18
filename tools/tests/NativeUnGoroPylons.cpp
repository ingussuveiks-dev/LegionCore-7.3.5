#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "GossipData.h"
#include "MovementPackets.h"
#include "UnGoroPylons.h"
#include <fstream>

void AddSC_go_scripts();
void AddSC_ungoro_crater();

namespace
{
struct PylonRoute
{
    uint32 Quest;
    uint32 Pylon;
    uint32 PylonSpawn;
    uint32 Giver;
    uint32 GiverSpawn;
    uint32 Prior;
};

constexpr PylonRoute Routes[] = {
    {24721, 164957, 232125, 38263, 239968, 24855},
    {24722, 164955, 55294, 38275, 176514, 0},
    {24723, 164956, 55295, 9272, 176504, 24709}
};

void LoadPylons(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(24709,24721,24722,24723,24855)");
    WorldDatabase.DirectExecute("ALTER TABLE quest_objectives ADD PRIMARY KEY(ID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(239968,176514,176504,176976)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template WHERE entry IN(38263,38275,9272,9117,6517)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24721,24722,24723)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(24721,24722,24723)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template "
        "WHERE entry IN(164955,164956,164957,194549,206109,232526)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id IN(164955,164956,164957)");
    WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY(guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(3531,3532,3533)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(68,4273,4285,4287)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(72158,72244)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY(id)");
    if (!baseline)
    {
        // Keep the existing registrations needed by both script loaders when running against an older snapshot.
        WorldDatabase.DirectExecute("UPDATE gameobject_template SET ScriptName=CASE entry "
            "WHEN 194549 THEN 'go_single_quest_supply_chest' WHEN 206109 THEN 'go_allied_race_city_board' "
            "WHEN 232526 THEN 'go_nethergarde_claim_flag' END WHERE entry IN(194549,206109,232526)");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_ungoro_tar_source' WHERE entry=6517");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id NOT IN(71349,71969,71978)");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names VALUES (71349,'spell_garls_net'),(71969,'spell_taras_tar_scraper'),(71978,'spell_taras_tar_scraper')");
        auto migration = std::getenv("LEGION_UNGORO_PYLON_MIGRATION");
        Require(migration, "A staged pylon migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the pylon migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24709,24721,24722,24723,24855)");
    LoadBarrensQuests(query.c_str(), 5);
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
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_go_scripts();
        AddSC_ungoro_crater();
        sScriptMgr->SwapScriptContext(true);
    }
}

GameObject* SpawnPylon(Map& map, PylonRoute const& route)
{
    auto const* placement = sObjectMgr->GetGOData(route.PylonSpawn);
    Require(placement && placement->id == route.Pylon, "The original pylon placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* pylon = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, route.Pylon, route.PylonSpawn));
    Require(pylon, "The original pylon did not publish");
    pylon->Update(10000);
    return pylon;
}

void Inspect(LootPlayer& player, GameObject const& pylon)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = pylon.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
}

void VisitWithIthis(LootPlayer& player, Creature const& ithis, bool eligible)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = ithis.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto& gossip = player.PlayerTalkClass->GetGossipMenu();
    Require(bool(gossip.GetItem(0)) == eligible, "Ithis did not follow the eastern quest admission");
    if (!eligible)
        return;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = ithis.GetGUID();
    select.GossipID = gossip.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Require(player.IsBeingTeleportedNear(), "Ithis did not issue her original same-map spell transfer");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.IsBeingTeleported() && player.GetExactDist(-7179.2f, -2312.2f, -237.318f) < 1.f,
        "The Ithis twister did not arrive at the matching historical destination");
}

void CheckRoute(Map& map, PylonRoute const& route, bool baseline, uint64 guid)
{
    auto* giver = Spawn(map, route.Giver, route.GiverSpawn);
    auto* jd = Spawn(map, 9117, 176976);
    LootPlayer player(KeepSession(map, "Un'Goro pylon examination"), map, guid, giver->GetPosition());
    PrepareVisitor(player, route.Quest == 24723 ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(54);
    if (route.Prior)
    {
        Accept(player, *giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "A pylon offer ignored the original prerequisite");
        player.SetRewardedQuest(route.Prior);
    }
    bool const eastern = route.Quest == UnGoroPylons::EasternQuest;
    if (!baseline && eastern)
        VisitWithIthis(player, *giver, false);
    Accept(player, *giver, route.Quest);
    if (baseline)
    {
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The original objective-free completion did not reproduce");
        if (eastern)
            Require(!sObjectMgr->GetGOData(route.PylonSpawn), "The historic eastern placement was already present in the baseline");
        std::cout << "EXPECTED COUNTERFACTUAL " << route.Quest << " completed before its pylon was inspected\n";
    }
    else
    {
        auto* pylon = SpawnPylon(map, route);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The pylon quest completed on acceptance");
        Inspect(player, *pylon);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "An out-of-range pylon use granted the objective");
        if (eastern)
            VisitWithIthis(player, *giver, true);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The twister awarded discovery before clicking the pylon");
        if (route.Quest == 24722)
        {
            player.CompleteQuest(route.Quest);
            Move(player, jd->GetPosition());
            Reward(player, *jd, route.Quest);
            Require(!player.GetQuestRewardStatus(route.Quest), "J.D. Collie rewarded an old complete entry without inspection");
        }
        Move(player, pylon->GetPosition());
        Inspect(player, *pylon);
        Inspect(player, *pylon);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(route.Quest, route.Pylon) == 1,
            "The real pylon did not grant exactly one inspection");
        Move(player, jd->GetPosition());
        Reward(player, *jd, route.Quest);
        Require(player.GetQuestRewardStatus(route.Quest), "J.D. Collie did not reward the original inspection quest");
        std::cout << "PASS original inspection and J.D. Collie reward for " << route.Quest << '\n';
    }
    player.GetSession()->SetPlayer(nullptr);
}

void CheckPylons()
{
    bool const baseline = std::getenv("LEGION_UNGORO_PYLON_BASELINE") != nullptr;
    LoadPylons(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    uint64 guid = 6601900;
    for (auto const& route : Routes)
        CheckRoute(map, route, baseline, guid++);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPylons, false); }
