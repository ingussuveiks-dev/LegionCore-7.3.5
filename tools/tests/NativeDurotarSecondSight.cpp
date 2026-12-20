#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "SmartScriptMgr.h"

void AddSC_durotar();

namespace
{
constexpr uint32 Previous = 40976, SecondSight = 40982, SpectralSight = 188501, Credit = 102563;

void LoadSecondSight()
{
    std::string const quests = "(40522,40607,40976,40982,40983)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(350938,350939,350940)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=14 AND SourceEntry=3) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=40982)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=14 AND entry=3");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=100873 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(17009,70927,73672,73673,74024,188501)");
    // Load the other deployed Durotar registrations into the older disposable snapshot.
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_clattering_scorpid_venom' WHERE entry=3125 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_swiftclaw_quest_ride' WHERE entry=37989 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_wolf_kodo_vehicle' WHERE entry=39364 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_wolf_kodo_actors' WHERE entry=39365 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_fizzle_darkclaw' WHERE entry=3203 AND ScriptName=''");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES "
        "(70927,'spell_swiftclaw_quest_lasso'),(73672,'spell_clattering_scorpid_envenom'),"
        "(73673,'spell_poison_extraction_totem'),(74024,'spell_remove_fizzle_hand')");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 5);
    LoadMulgoreActors();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_durotar();
    sScriptMgr->SwapScriptContext(true);
}

void PrepareDemonHunter(LootPlayer& player)
{
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
    PrepareVisitor(player, RACE_BLOODELF);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
}

void UseSight(LootPlayer& player)
{
    Require(player.CastSpell(&player, SpectralSight, false) == SPELL_CAST_OK, "The original Spectral Sight spell must cast");
    player.Unit::Update(100);
    Require(player.HasAura(SpectralSight), "The original spell must publish its own aura");
}

void CheckSecondSight()
{
    LoadSecondSight();
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& allari = *Spawn(map, 100873, 350938);
    auto& first = *Spawn(map, 100874, 350939);
    auto& second = *Spawn(map, 100874, 350940);
    LootPlayer player(KeepSession(map, "Second Sight quest owner"), map, 361410, allari.GetPosition());
    LootPlayer bystander(KeepSession(map, "Second Sight bystander"), map, 361411, allari.GetPosition());
    PrepareDemonHunter(player);
    PrepareDemonHunter(bystander);
    Require(!allari.InSamePhase(&player), "Allari must remain in the original introduction phase");

    player.SetRewardedQuest(Previous);
    bystander.SetRewardedQuest(Previous);
    VisitMulgore(player, allari);
    VisitMulgore(bystander, allari);
    Require(allari.InSamePhase(&player) && first.InSamePhase(&player) && second.InSamePhase(&player),
        "The original prerequisite must expose Allari and her enforcers");
    Accept(player, allari, SecondSight);
    Require(player.IsActiveQuest(SecondSight), "Allari must offer Second Sight");
    Abandon(player, SecondSight);
    Accept(player, allari, SecondSight);
    Require(player.IsActiveQuest(SecondSight), "Allari must allow a new attempt");

    auto updateEnforcers = [&]
    {
        first.AI()->UpdateAI(2100);
        second.AI()->UpdateAI(2100);
    };
    UseSight(bystander);
    updateEnforcers();
    Require(!bystander.IsActiveQuest(SecondSight) && !player.GetQuestObjectiveData(SecondSight, Credit),
        "A bystander's Sight cannot credit another player's active quest");

    Position outside = first.GetNearPosition(28.0f, 0.0f);
    Move(player, outside);
    Require(!player.IsWithinDistInMap(&first, 20.0f) && !player.IsWithinDistInMap(&second, 20.0f),
        "The first use must start beyond both enforcers");
    UseSight(player);
    updateEnforcers();
    Require(!player.GetQuestObjectiveData(SecondSight, Credit), "Sight beyond both enforcers must leave the quest pending");

    VisitMulgore(player, allari);
    updateEnforcers();
    Require(player.GetQuestStatus(SecondSight) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(SecondSight, Credit) == 1,
        "The owner's active Sight must award exactly one credit");
    updateEnforcers();
    Require(player.GetQuestObjectiveData(SecondSight, Credit) == 1, "The second enforcer and another tick cannot add a second credit");
    Reward(player, allari, SecondSight);
    Require(player.GetQuestRewardStatus(SecondSight), "Allari must reward the original completed objective");
    std::cout << "PASS original Allari offer, owner Spectral Sight, range, single credit and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSecondSight, false); }
