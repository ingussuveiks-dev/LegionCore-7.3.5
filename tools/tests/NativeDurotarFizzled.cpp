#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GossipData.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_durotar();

namespace
{
constexpr uint32 Fizzled = 25260, Blockade = 25196, Orb = 52580, RemoveHand = 74024;
constexpr uint32 Corpse = 3203, CorpseSpawn = 79976, FirstMenu = 11240, SecondMenu = 11239;
constexpr uint32 Gor = 39379, GorSpawn = 79163;

void LoadFizzled()
{
    std::string const quests = "(25196,25232,25260,25261,38307,39690,39698,40518,40522,40605,40607,40976,40983,42449,42484,43926,44663,46089,47835,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(79163,79976)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry=3203");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=14) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=25260) OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(11239,11240)) OR (SourceTypeOrReferenceId=22 AND SourceEntry=3203) OR (SourceTypeOrReferenceId=17 AND SourceEntry=74024)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=14");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3203");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(11239,11240)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(11239,11240)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(15661,15662)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(3203,-79976)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(70927,73672,73673,74024)");
    if (char const* migration = std::getenv("LEGION_FIZZLED_MIGRATION"))
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        for (auto const* name : {"creature_template", "gossip_menu_option", "smart_scripts", "conditions", "spell_script_names"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                (std::string("Fizzled needs an isolated ") + name + " table").c_str());
        }
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        // The reused snapshot predates these four deployed Durotar creature bindings.
        // Load their registrations too because the normal loader registers the whole zone.
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_clattering_scorpid_venom' WHERE entry=3125 AND ScriptName=''");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_swiftclaw_quest_ride' WHERE entry=37989 AND ScriptName=''");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_wolf_kodo_vehicle' WHERE entry=39364 AND ScriptName=''");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_wolf_kodo_actors' WHERE entry=39365 AND ScriptName=''");
        WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES "
            "(70927,'spell_swiftclaw_quest_lasso'),(73672,'spell_clattering_scorpid_envenom'),(73673,'spell_poison_extraction_totem')");
        std::ifstream input(migration);
        Require(bool(input), "The staged Fizzled migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 23);
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureTemplateAddons();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (std::getenv("LEGION_FIZZLED_FIXED"))
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_durotar();
        sScriptMgr->SwapScriptContext(true);
        Require(sScriptMgr->GetSpellScriptLoader(sObjectMgr->GetScriptId("spell_remove_fizzle_hand")),
            "The original create-item spell must have the linked Fizzled script");
    }
}

void Open(LootPlayer& player, Creature& fizzle)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = fizzle.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Select(LootPlayer& player, Creature& fizzle, uint32 menu, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = fizzle.GetGUID();
    select.GossipID = menu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckFizzled()
{
    LoadFizzled();
    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* fizzle = Spawn(map, Corpse, CorpseSpawn);
    auto* gor = Spawn(map, Gor, GorSpawn);
    Require(fizzle->HasAura(87259), "The original placed actor must appear drowned");
    LootPlayer player(KeepSession(map, "Durotar Fizzled"), map, 361410, gor->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, *gor);
    Accept(player, *gor, Fizzled);
    Require(!player.IsActiveQuest(Fizzled), "Gor must wait for the real Blockade prerequisite");
    player.SetRewardedQuest(Blockade);

    bool const fixed = std::getenv("LEGION_FIZZLED_FIXED") != nullptr;
    if (!fixed)
    {
        VisitMulgore(player, *fizzle);
        Open(player, *fizzle);
        Advance(player, 10000);
        Require(player.GetItemCount(Orb) == 1 && player.GetQuestStatus(Fizzled) == QUEST_STATUS_NONE,
            "The original unconditional hello must provide the orb before any accepted quest or menu selection");
        Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() != FirstMenu,
            "The original hello must skip the client's first menu");
        std::cout << "EXPECTED COUNTERFACTUAL Fizzle grants an orb on hello without the quest or either choice" << std::endl;
        return;
    }

    VisitMulgore(player, *fizzle);
    Open(player, *fizzle);
    Select(player, *fizzle, SecondMenu, 0);
    Advance(player, 10000);
    Require(!player.GetItemCount(Orb), "Reading or sending a selection with no quest must leave the orb on the corpse");

    VisitMulgore(player, *gor);
    Accept(player, *gor, Fizzled);
    Require(player.GetQuestStatus(Fizzled) == QUEST_STATUS_INCOMPLETE, "Gor must offer Fizzled after the Blockade");
    VisitMulgore(player, *fizzle);
    Require(player.CastSpell(&player, RemoveHand, false) != SPELL_CAST_OK, "The native spell must require the actual selected corpse as its source");
    GossipMenu& menu = player.PlayerTalkClass->GetGossipMenu();
    Open(player, *fizzle);
    Require(menu.GetMenuId() == FirstMenu && menu.GetItem(0), "The matching first menu must describe the drowned goblin");
    Select(player, *fizzle, SecondMenu, 0);
    Require(!player.GetCurrentSpell(CURRENT_GENERIC_SPELL) && !player.GetItemCount(Orb), "An unshown second choice must not begin the cast");

    auto revealHand = [&]
    {
        Open(player, *fizzle);
        Select(player, *fizzle, FirstMenu, 0);
        Require(menu.GetMenuId() == SecondMenu && menu.GetItem(0) && menu.GetItem(1) && !player.GetItemCount(Orb),
            "The first choice must reveal the native follow-up with both options");
    };
    revealHand();
    Select(player, *fizzle, SecondMenu, 1);
    Select(player, *fizzle, SecondMenu, 0);
    Advance(player, 10000);
    Require(!player.GetItemCount(Orb) && !player.GetCurrentSpell(CURRENT_GENERIC_SPELL), "Giving up must close the dialogue and invalidate its selection");

    revealHand();
    Select(player, *fizzle, SecondMenu, 0);
    Require(player.GetCurrentSpell(CURRENT_GENERIC_SPELL) && !player.GetItemCount(Orb), "The selected hand must start the native timed cast");
    player.InterruptNonMeleeSpells(false);
    Advance(player, 10000);
    Require(!player.GetItemCount(Orb), "An interrupted hand removal must leave the orb on the corpse");

    revealHand();
    Select(player, *fizzle, SecondMenu, 0);
    Require(player.GetCurrentSpell(CURRENT_GENERIC_SPELL), "Fizzle must allow another cast after interruption");
    Abandon(player, Fizzled);
    VisitMulgore(player, *gor);
    Accept(player, *gor, Fizzled);
    VisitMulgore(player, *fizzle);
    Advance(player, 10000);
    Require(!player.GetItemCount(Orb), "A cast from an abandoned attempt must not fill a newly accepted quest");

    FillCoinBags(player);
    revealHand();
    Select(player, *fizzle, SecondMenu, 0);
    Advance(player, 10000);
    Require(!player.GetItemCount(Orb) && player.GetQuestStatus(Fizzled) == QUEST_STATUS_INCOMPLETE,
        "A full backpack must allow another attempt without granting the orb");
    player.DestroyItemCount(25, player.GetItemCount(25), true);

    LootPlayer nearby(KeepSession(map, "Another Fizzled player"), map, 361411, gor->GetPosition());
    PrepareVisitor(nearby, RACE_ORC);
    nearby.SetLevel(10);
    nearby.SetRewardedQuest(Blockade);
    VisitMulgore(nearby, *gor);
    Accept(nearby, *gor, Fizzled);
    Require(nearby.GetQuestStatus(Fizzled) == QUEST_STATUS_INCOMPLETE, "The nearby player must have their own active quest");
    VisitMulgore(nearby, *fizzle);
    Open(nearby, *fizzle);

    revealHand();
    Select(player, *fizzle, SecondMenu, 0);
    Select(player, *fizzle, SecondMenu, 0);
    Select(nearby, *fizzle, SecondMenu, 0);
    Advance(player, 10000);
    Advance(nearby, 10000);
    Require(player.GetItemCount(Orb) == 1 && player.GetQuestStatus(Fizzled) == QUEST_STATUS_COMPLETE,
        "Only the completed native hand cast must provide one actual orb");
    Require(!nearby.GetItemCount(Orb) && nearby.GetQuestStatus(Fizzled) == QUEST_STATUS_INCOMPLETE,
        "The other player's first menu must not share the selected cast");
    VisitMulgore(player, *gor);
    Reward(player, *gor, Fizzled);
    Require(player.GetQuestRewardStatus(Fizzled) && !player.GetItemCount(Orb), "The actual orb must be delivered to Gor");
    std::cout << "PASS Fizzled native dialogue, abandonment, retry, cast and Gor reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFizzled, false); }
