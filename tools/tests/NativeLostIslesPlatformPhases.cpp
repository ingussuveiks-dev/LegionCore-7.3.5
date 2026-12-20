#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

void AddSC_lost_isle();

namespace
{
constexpr uint32 LostIsles = 648, GetOurStuffBack = 14014, BackToAggra = 14303, ForwardMovement = 14237;
constexpr uint32 GetToTheGyrochoppa = 14241, PreciousCargo = 14242, MeetMeUpTop = 14326;
constexpr uint32 WarchiefsRevenge = 14243, UpUpAndAway = 14244, TownInABox = 14245;
constexpr uint32 ShorePhase = 67851, OverlookPhase = 67852, GyrochoppaPhase = 67853, UpperDeckPhase = 68421, CoastPhase = 68750;

void LoadPlatformPhases(char const* migration)
{
    std::string const quests = "(14014,14237,14241,14242,14243,14244,14245,14303,14326,24864,24868,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(190057,190068,190106,190664,190107,240739,240801)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(67851,67852,67853,68421,68750)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE spell_id=71917");
    // Load the other deployed Lost Isles bindings into the older disposable snapshot.
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_ace' WHERE entry=38455 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_hatchling' WHERE entry=38457 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES"
        "(18,38412,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44578,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44579,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44580,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner')");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The platform probe requires an isolated spell_area table");
    // Apply the already deployed coastal handoff to the older disposable fixture.
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=43 WHERE spell=68750 AND area=4720 "
        "AND quest_start=14245 AND quest_end=24868 AND quest_end_status=64");
    if (migration && *migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "The staged platform phase migration must be readable");
        WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,quest_end,aura_spell,racemask,gender)");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 13);
    sObjectMgr->LoadNPCSpellClickSpells();
    LoadMulgoreActors();
    sSpellMgr->LoadSpellAreas();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    Require(sScriptMgr->GetSpellScriptLoader(sObjectMgr->GetScriptId("spell_mmut_phase_controller")),
        "The original upper deck phase controller must be linked");
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void CheckPlatformPhases()
{
    LoadPlatformPhases(std::getenv("LEGION_LOST_ISLES_PLATFORM_MIGRATION"));
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& aggra = *Spawn(map, 35875, 190057);
    auto& kilag = *Spawn(map, 35917, 190068);
    auto& lowerThrall = *Spawn(map, 36145, 190106);
    auto& alternateThrall = *Spawn(map, 36145, 190664);
    auto& upperThrall = *Spawn(map, 36161, 190107);
    auto& foreman = *Spawn(map, 36470, 240739);
    auto& buildSiteForeman = *Spawn(map, 36471, 240801);
    LootPlayer player(KeepSession(map, "Lost Isles platform phases"), map, 361410, aggra.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(GetOurStuffBack);
    player.SetRewardedQuest(BackToAggra);
    VisitMulgore(player, aggra);

    char const* baseline = std::getenv("LEGION_LOST_ISLES_PLATFORM_BASELINE");
    if (baseline && std::string_view(baseline) == "1")
    {
        Require(!player.HasAura(ShorePhase) && !aggra.InSamePhase(&player),
            "The old phase must reproduce Aggra hidden before Forward Movement");
        player.SetRewardedQuest(ForwardMovement);
        player.SetRewardedQuest(GetToTheGyrochoppa);
        player.SetRewardedQuest(PreciousCargo);
        VisitMulgore(player, lowerThrall);
        Accept(player, lowerThrall, MeetMeUpTop);
        VisitMulgore(player, upperThrall);
        Require(player.GetQuestStatus(MeetMeUpTop) == QUEST_STATUS_COMPLETE &&
            !player.HasAura(UpperDeckPhase) && !upperThrall.InSamePhase(&player),
            "The old controller must reproduce the hidden real upper-deck Thrall");
        std::cout << "EXPECTED COUNTERFACTUAL vanished Aggra and inaccessible upper-deck Thrall" << std::endl;
        return;
    }

    Require(player.HasAura(ShorePhase) && aggra.InSamePhase(&player), "Aggra must be visible before Forward Movement");
    Accept(player, aggra, ForwardMovement);
    VisitMulgore(player, kilag);
    Require(player.GetQuestStatus(ForwardMovement) == QUEST_STATUS_COMPLETE &&
        !player.HasAura(ShorePhase) && player.HasAura(OverlookPhase) && kilag.InSamePhase(&player),
        "Forward Movement must advance the phase when the journey starts");
    Reward(player, kilag, ForwardMovement);
    Require(player.GetQuestRewardStatus(ForwardMovement), "Kilag must reward the real Forward Movement handoff");
    player.SetRewardedQuest(GetToTheGyrochoppa);
    player.SetRewardedQuest(PreciousCargo);
    VisitMulgore(player, lowerThrall);
    Require(player.HasAura(OverlookPhase) && player.HasAura(GyrochoppaPhase) &&
        lowerThrall.InSamePhase(&player) && alternateThrall.InSamePhase(&player) && !upperThrall.InSamePhase(&player),
        "Both original lower-deck offer placements must be available after Precious Cargo");

    Accept(player, lowerThrall, MeetMeUpTop);
    VisitMulgore(player, upperThrall);
    Require(player.GetQuestStatus(MeetMeUpTop) == QUEST_STATUS_COMPLETE && player.HasAura(UpperDeckPhase) &&
        upperThrall.InSamePhase(&player) && !lowerThrall.InSamePhase(&player) && !alternateThrall.InSamePhase(&player),
        "Accepting Meet Me Up Top must expose the upper-deck receiver and clear the old phase");
    Abandon(player, MeetMeUpTop);
    VisitMulgore(player, alternateThrall);
    Require(!player.HasAura(UpperDeckPhase) && alternateThrall.InSamePhase(&player) && lowerThrall.InSamePhase(&player),
        "Abandonment must restore both original offer placements");
    Accept(player, alternateThrall, MeetMeUpTop);
    VisitMulgore(player, upperThrall);
    Reward(player, upperThrall, MeetMeUpTop);
    Require(player.GetQuestRewardStatus(MeetMeUpTop), "The actual upper-deck receiver must reward Meet Me Up Top");
    Accept(player, upperThrall, WarchiefsRevenge);
    Require(player.IsActiveQuest(WarchiefsRevenge), "Upper-deck Thrall must open Warchief's Revenge");
    Abandon(player, WarchiefsRevenge);

    player.SetRewardedQuest(WarchiefsRevenge);
    player.SetRewardedQuest(UpUpAndAway);
    VisitMulgore(player, foreman);
    Require(player.HasAura(GyrochoppaPhase) && foreman.InSamePhase(&player), "The later phase 8 route must expose Foreman Dampwick");
    Accept(player, foreman, TownInABox);
    Require(player.IsActiveQuest(TownInABox), "Foreman Dampwick must offer the town setup");
    player.KilledMonsterCredit(38024);
    VisitMulgore(player, buildSiteForeman);
    Require(player.GetQuestStatus(TownInABox) == QUEST_STATUS_COMPLETE && !player.HasAura(UpperDeckPhase) &&
        !player.HasAura(GyrochoppaPhase) && player.HasAura(CoastPhase) && buildSiteForeman.InSamePhase(&player),
        "Finishing the town setup must expose the build-site Foreman in the existing coastal phase");
    Reward(player, buildSiteForeman, TownInABox);
    Require(player.GetQuestRewardStatus(TownInABox), "The build-site Foreman must accept the completed town");
    std::cout << "PASS Lost Isles original Aggra, Thrall's platform phases and the coastal handoff" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPlatformPhases, false); }
