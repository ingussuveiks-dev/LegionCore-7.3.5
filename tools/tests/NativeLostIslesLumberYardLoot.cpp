#define LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY
#include "NativeLostIslesToolCrates.cpp"
#undef LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY

#include "SmartScriptMgr.h"
#include "CreatureTextMgr.h"
#include "ScriptsData.h"
#include "ScriptSystem.h"

void AddSC_lost_isle();

namespace
{
constexpr uint32 FootbombUniform = 25201, SparePart = 52530, LumberYardPhase = 73756;

struct SparePartCrate
{
    uint32 Entry;
    uint32 Spawn;
};

constexpr SparePartCrate Crates[] = {
    {202607, 101796}, {202607, 101798}, {202608, 101800},
    {202607, 101799}, {202608, 101802}, {202607, 101809},
    {202608, 101804}, {202607, 101881}, {202608, 101805},
};

struct HeartRoute
{
    uint32 Quest;
    uint32 Previous;
    uint32 Giver;
    uint32 Spawn;
    uint8 Gender;
    Material Source;
};

constexpr HeartRoute Hearts[] = {
    {25202, 25200, 38647, 242696, GENDER_FEMALE, {39363, 343713, 52531, 1}},
    {25243, 25213, 38387, 242898, GENDER_MALE, {39426, 242941, 52559, 1}},
};

class LumberYardPet : public LootPet
{
public:
    LumberYardPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void LoadLumberYardLoot(bool platform = false)
{
    std::string quests = "(14245,24958,25184,25200,25201,25202,25203,25204,25213,25214,25243,25244,25251,25265";
    if (platform)
        quests += ",24864,25207";
    quests += ')';
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(platform
        ? "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(242692,242693,242696,242898,343713,242941,242892) OR (map=648 AND id IN(39354,39456))"
        : "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(242692,242693,242696,242898,343713,242941)");
    WorldDatabase.DirectExecute(platform
        ? "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND (id BETWEEN 202607 AND 202614 OR id IN(205061,205065))"
        : "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=648 AND id IN(202607,202608)");
    WorldDatabase.DirectExecute(platform
        ? "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry BETWEEN 202607 AND 202614 OR entry IN(201938,202472,205061,205065)"
        : "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(202607,202608)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(202607,202608)");
    WorldDatabase.DirectExecute(platform
        ? "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(39354,39363,39426)"
        : "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(39363,39426)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId IN(1,4) AND SourceEntry IN(52530,52531,52559))").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=73756");
    for (auto const* name : {"spell_area", "quest_template_addon", "conditions", "gameobject_template"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Lumber Yard probe requires isolated data before mutations");
    }
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=43 WHERE area=4720 AND spell=73756 AND quest_start=25184 AND quest_end=25265 AND quest_end_status=74");
    if (auto const* path = std::getenv("LEGION_LOST_ISLES_BRANCH_MIGRATION"))
    {
        std::ifstream input(path);
        Require(bool(input), "The Lost Isles story branch migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    if (platform)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter SELECT * FROM legion_world.gameobject_queststarter WHERE quest=25207");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender SELECT * FROM legion_world.gameobject_questender WHERE quest=25204");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=39354 AND source_type=0");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts SELECT * FROM legion_world.quest_start_scripts WHERE id=25213");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_waypoint SELECT * FROM legion_world.script_waypoint WHERE entry=47956");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(47956,39456)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=39456");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
        for (auto const* name : {"creature_template", "spell_script_names"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Script bindings must be loaded into temporary tables");
        }
        if (auto const* path = std::getenv("LEGION_LOST_ISLES_VALVES_MIGRATION"))
        {
            std::ifstream input(path);
            Require(bool(input), "The staged valve data must be readable");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, platform ? 16 : 14);
    for (uint32 id : {25200u, FootbombUniform, 25202u, 25203u, 25214u, 25243u, 25244u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    if (platform)
    {
        sQuestDataStore->LoadGameobjectQuestRelations();
        sQuestDataStore->LoadGameobjectInvolvedRelations();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sObjectMgr->LoadNPCSpellClickSpells();
        sScriptDataStore->LoadQuestStartScripts();
        sScriptSystemMgr->LoadScriptWaypoints();
        sCreatureTextMgr->LoadCreatureTexts();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_lost_isle();
        sScriptMgr->SwapScriptContext(true);
    }
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sSpellMgr->LoadSpellAreas();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void PrepareGoblin(LootPlayer& player)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void CheckSpareParts(Map& map, bool baseline)
{
    auto& coach = *Spawn(map, 38738, 242692);
    LootPlayer player(KeepSession(map, "Lost Isles shredder spares"), map, 361410, coach.GetPosition());
    PrepareGoblin(player);
    VisitMulgore(player, coach);
    Accept(player, coach, FootbombUniform);
    Require(!player.IsActiveQuest(FootbombUniform) && !player.HasQuestForItem(SparePart), "The cart prerequisite must gate the offer and the spare parts");
    player.SetRewardedQuest(25184);
    VisitMulgore(player, coach);
    Require(player.HasAura(LumberYardPhase) && coach.InSamePhase(&player), "The rewarded ride must expose the original Coach in the Lumber Yard");
    Accept(player, coach, FootbombUniform);
    Require(player.IsActiveQuest(FootbombUniform), "The original Coach must offer the collection quest");
    auto collect = [&](SparePartCrate const& crate)
    {
        LootQuestChestItem(player, FindLostIslesObject(map, crate.Entry, crate.Spawn), SparePart, true);
    };
    collect(Crates[0]);
    Abandon(player, FootbombUniform);
    Require(player.GetItemCount(SparePart) == (baseline ? 1u : 0u), "Abandonment must yield the expected spare parts count");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL Quest 25201 retains a looted spare part on abandonment" << std::endl;
        return;
    }
    Require(!FindLostIslesObject(map, Crates[1].Entry, Crates[1].Spawn).ActivateToQuest(&player), "An inactive quest must not enable an unused spare parts chest");
    VisitMulgore(player, coach);
    Accept(player, coach, FootbombUniform);
    for (auto const& crate : std::span(Crates).subspan(1, 8))
        collect(crate);
    Require(player.GetQuestStatus(FootbombUniform) == QUEST_STATUS_COMPLETE && player.GetItemCount(SparePart) == 8,
        "Eight spare parts from both original chest types must complete the quest");
    Require(!player.HasQuestForItem(SparePart), "A completed objective must not activate additional spare parts");
    VisitMulgore(player, coach);
    Reward(player, coach, FootbombUniform);
    Require(player.GetQuestRewardStatus(FootbombUniform) && !player.GetItemCount(SparePart), "Coach must consume all eight parts on reward");

    auto& greely = *Spawn(map, 38124, 242693);
    VisitMulgore(player, greely);
    Accept(player, greely, 25204);
    Require(!player.IsActiveQuest(25204), "The uniform alone must not open Release the Valves");
    player.SetRewardedQuest(25200);
    Accept(player, greely, 25204);
    Require(player.IsActiveQuest(25204), "Release the Valves must open once both prerequisites have been rewarded");
    std::cout << "PASS Quest 25201 native crates, partial abandonment, reacceptance, reward and next offer" << std::endl;
}

void CheckHeart(Map& map, HeartRoute const& route, uint32 guid, bool baseline)
{
    auto& giver = *Spawn(map, route.Giver, route.Spawn);
    LootPlayer player(KeepSession(map, "Lost Isles heart loot"), map, guid, giver.GetPosition());
    PrepareGoblin(player);
    player.SetGender(route.Gender);
    player.SetRewardedQuest(25184);
    VisitMulgore(player, giver);
    Require(giver.InSamePhase(&player), "The original giver must load in the quest phase");
    Accept(player, giver, route.Quest);
    Require(!player.IsActiveQuest(route.Quest) && !player.HasQuestForItem(route.Source.Item), "The prerequisite must gate the heart quest and its loot");
    player.SetRewardedQuest(route.Previous);
    if (route.Previous == 25200)
    {
        Accept(player, giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "Chip's quest must require the rest of the Lumber Yard prerequisite group");
        player.SetRewardedQuest(FootbombUniform);
    }
    VisitMulgore(player, giver);
    Accept(player, giver, route.Quest);
    Require(player.IsActiveQuest(route.Quest), "The original giver must offer the heart quest");
    LootMaterial(player, map, route.Source, 1);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && !player.HasQuestForItem(route.Source.Item),
        "The genuine heart must complete its loot objective once");
    Abandon(player, route.Quest);
    Require(player.GetItemCount(route.Source.Item) == (baseline ? 1u : 0u), "Abandonment must yield the expected heart count");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL Quest " << route.Quest << " retains a looted heart on abandonment" << std::endl;
        return;
    }
    Require(!player.HasQuestForItem(route.Source.Item), "The abandoned quest must stop admitting its heart to loot");
    VisitMulgore(player, giver);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Reaccepted quest must require a newly looted heart");
    {
        LumberYardPet pet(player, map);
        LootMaterial(player, map, route.Source, 1, &pet);
    }
    VisitMulgore(player, giver);
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(route.Source.Item), "The original reward must consume the heart obtained on a pet kill");
    std::cout << "PASS Quest " << route.Quest << " player and pet kills, completed abandonment, reacceptance and reward" << std::endl;
}

void CheckLumberYardLoot()
{
    LoadLumberYardLoot();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto const* mode = std::getenv("LEGION_LOST_ISLES_LUMBER_LOOT_BASELINE");
    bool const baseline = mode && std::string_view(mode) == "1";
    CheckSpareParts(map, baseline);
    for (std::size_t index = 0; index < std::size(Hearts); ++index)
        CheckHeart(map, Hearts[index], 361411 + uint32(index), baseline);
}
}

#ifndef LOST_ISLES_LUMBER_YARD_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLumberYardLoot, false); }
#endif
