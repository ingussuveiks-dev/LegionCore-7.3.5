#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 LostIsles = 648, TownInABox = 14245, PoolPony = 24864, Surrender = 24868, GetBackToTown = 24897;
constexpr uint32 TheSlavePits = 24924, SendAMessage = 24929;
constexpr uint32 CoastPhase = 68750, CaptivePhase = 72157, VolcanoPhase = 72676;

void LoadLostIslesPhases(char const* migration)
{
    std::string const quests = "(14245,24864,24868,24897,24924,24929,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(240915,241569)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(68750,72157,72676)");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The phase probe requires an isolated spell_area table");
    // The disposable snapshot predates the deployed Volcanoth update.
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=72676 "
        "AND quest_start=24929 AND quest_end=24958 AND quest_end_status=66");
    if (migration && *migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "The staged Lost Isles phase migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 8);
    LoadMulgoreActors();
    sSpellMgr->LoadSpellAreas();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void CheckLostIslesPhases()
{
    LoadLostIslesPhases(std::getenv("LEGION_LOST_ISLES_PHASE_MIGRATION"));
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& megs = *Spawn(map, 38432, 240915);
    auto& izzy = *Spawn(map, 38647, 241569);
    LootPlayer player(KeepSession(map, "Lost Isles phase chain"), map, 361410, megs.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    Require(!player.HasAura(CoastPhase), "The coastal phase requires the original town prerequisite");
    player.SetRewardedQuest(TownInABox);
    player.SetRewardedQuest(PoolPony);
    VisitMulgore(player, megs);

    char const* baseline = std::getenv("LEGION_LOST_ISLES_PHASE_BASELINE");
    if (baseline && std::string_view(baseline) == "1")
    {
        Require(!player.HasAura(CoastPhase) && !megs.InSamePhase(&player),
            "The old phase unlock must reproduce the missing coastal quest giver");
        player.SetRewardedQuest(Surrender);
        VisitMulgore(player, izzy);
        Require(player.HasAura(CoastPhase) && !player.HasAura(CaptivePhase) && !izzy.InSamePhase(&player),
            "The old end masks must reproduce the reversed coastal and captive phase transitions");
        std::cout << "EXPECTED COUNTERFACTUAL Lost Isles quest givers hidden by the reversed end masks" << std::endl;
        return;
    }

    Require(player.HasAura(CoastPhase) && megs.InSamePhase(&player), "Megs must be visible after the town prerequisite");
    Accept(player, megs, Surrender);
    VisitMulgore(player, megs);
    Require(player.IsActiveQuest(Surrender) && player.HasAura(CoastPhase), "An incomplete Surrender must keep the original coast");
    player.KilledMonsterCredit(38448);
    VisitMulgore(player, megs);
    Require(player.GetQuestStatus(Surrender) == QUEST_STATUS_COMPLETE && player.HasAura(CoastPhase) && megs.InSamePhase(&player),
        "A completed Surrender must keep the original receiver until reward");
    Reward(player, megs, Surrender);
    VisitMulgore(player, megs);
    Require(player.GetQuestRewardStatus(Surrender) && !player.HasAura(CoastPhase) && player.HasAura(CaptivePhase),
        "The actual Surrender reward must clear the coast and open the next phase");
    Accept(player, megs, GetBackToTown);
    Require(player.IsActiveQuest(GetBackToTown), "Megs must still offer the next journey through her combined phase mask");

    player.SetRewardedQuest(TheSlavePits);
    VisitMulgore(player, izzy);
    Require(izzy.InSamePhase(&player) && !player.HasAura(VolcanoPhase), "The captive phase must expose Izzy before the message reward");
    Accept(player, izzy, SendAMessage);
    VisitMulgore(player, izzy);
    Require(player.IsActiveQuest(SendAMessage) && player.HasAura(CaptivePhase), "An incomplete message quest must keep Izzy visible");
    player.KilledMonsterCredit(38696);
    VisitMulgore(player, izzy);
    Require(player.GetQuestStatus(SendAMessage) == QUEST_STATUS_COMPLETE && player.HasAura(CaptivePhase) && izzy.InSamePhase(&player),
        "The completed message must retain the actual receiver");
    Reward(player, izzy, SendAMessage);
    VisitMulgore(player, izzy);
    Require(player.GetQuestRewardStatus(SendAMessage) && !player.HasAura(CaptivePhase) && player.HasAura(VolcanoPhase),
        "The actual message reward must clear the captive phase and enable the Volcano phase");
    std::cout << "PASS Lost Isles original quest givers through both native phase transitions" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLostIslesPhases, false); }
