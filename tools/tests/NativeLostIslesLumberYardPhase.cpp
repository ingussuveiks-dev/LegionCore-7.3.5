#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 LostIsles = 648, MineCartRide = 25184, ShredderShutdown = 25200, FootbombUniform = 25201, Victory = 25265;
constexpr uint32 MinePhase = 73065, LumberYardPhase = 73756, VictoryPhase = 74025;

void LoadLumberYardPhase(char const* migration)
{
    std::string const quests = "(14245,24958,25125,25184,25200,25201,25204,25213,25251,25265,25266)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(242666,242693,242692,242690,242898,243122)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=101796");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=202607");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,39354)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(73065,73756,74025)");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Lumber Yard probe requires an isolated phase table");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=73065 AND quest_start=24958 AND quest_end=25184 AND quest_end_status=66");
    if (migration && *migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "The staged Lumber Yard phase migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 11);
    LoadMulgoreActors();
    sSpellMgr->LoadSpellAreas();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void CheckLumberYardPhase()
{
    LoadLumberYardPhase(std::getenv("LEGION_LOST_ISLES_LUMBER_MIGRATION"));
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& start = *Spawn(map, 39341, 242666);
    auto& greely = *Spawn(map, 38124, 242693);
    auto& coach = *Spawn(map, 38738, 242692);
    auto& shredder = *Spawn(map, 39354, 242690);
    LootPlayer player(KeepSession(map, "Lost Isles Lumber Yard phase"), map, 361410, start.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(24958);
    player.SetRewardedQuest(25125);
    VisitMulgore(player, start);
    Require(player.HasAura(MinePhase) && !player.HasAura(LumberYardPhase) && start.InSamePhase(&player),
        "The existing mine phase must expose the original cart before its objective completes");
    Accept(player, start, MineCartRide);
    Require(player.GetQuestStatus(MineCartRide) == QUEST_STATUS_INCOMPLETE && !player.HasAura(LumberYardPhase),
        "Accepting the ride must leave the character in the mine phase before completion");
    // Exercise the phase transition at the native objective boundary. The cart ride itself has a separate route audit.
    player.KilledMonsterCredit(39335);
    VisitMulgore(player, greely);
    Require(player.GetQuestStatus(MineCartRide) == QUEST_STATUS_COMPLETE && !player.HasAura(MinePhase),
        "The completed ride objective must leave the mine phase");
    auto const* baseline = std::getenv("LEGION_LOST_ISLES_LUMBER_BASELINE");
    if (baseline && std::string_view(baseline) == "1")
    {
        Require(!player.HasAura(LumberYardPhase) && !greely.InSamePhase(&player),
            "The old phase must reproduce the real receiver missing after the ride objective");
        std::cout << "EXPECTED COUNTERFACTUAL Lumber Yard Greely hidden before Victory is first offered" << std::endl;
        return;
    }

    Require(player.HasAura(LumberYardPhase) && greely.InSamePhase(&player) && coach.InSamePhase(&player) && shredder.InSamePhase(&player),
        "The completed ride must expose the original receiver and associated Lumber Yard actors");
    Abandon(player, MineCartRide);
    VisitMulgore(player, start);
    Require(player.HasAura(MinePhase) && !player.HasAura(LumberYardPhase) && start.InSamePhase(&player),
        "Abandoning before reward must restore the original mine offer");
    Accept(player, start, MineCartRide);
    player.KilledMonsterCredit(39335);
    VisitMulgore(player, greely);
    Reward(player, greely, MineCartRide);
    Require(player.GetQuestRewardStatus(MineCartRide) && player.HasAura(LumberYardPhase),
        "Assistant Greely must reward the ride and retain the working Lumber Yard");
    Accept(player, greely, ShredderShutdown);
    Require(player.IsActiveQuest(ShredderShutdown), "Greely must offer Shredder Shutdown in the Lumber Yard");
    VisitMulgore(player, coach);
    Accept(player, coach, FootbombUniform);
    Require(player.IsActiveQuest(FootbombUniform), "Crosscheck must offer the parallel uniform quest");
    auto const* pileData = sObjectMgr->GetGOData(101796);
    Require(pileData, "The original shredder parts pile placement must load");
    map.LoadGrid(pileData->posX, pileData->posY);
    auto* pile = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LostIsles, 202607, 101796));
    Require(pile && pile->InSamePhase(&player), "The uniform quest's original shredder parts must share the restored phase");

    auto& sassy = *Spawn(map, 38387, 242898);
    auto& thrall = *Spawn(map, 38935, 243122);
    player.SetRewardedQuest(25213);
    player.SetRewardedQuest(25251);
    VisitMulgore(player, sassy);
    Require(sassy.InSamePhase(&player) && !player.HasAura(VictoryPhase), "Sassy must retain the pre-Victory offer at the pits");
    Accept(player, sassy, Victory);
    VisitMulgore(player, thrall);
    Require(player.GetQuestStatus(Victory) == QUEST_STATUS_COMPLETE && player.HasAura(LumberYardPhase) &&
        player.HasAura(VictoryPhase) && thrall.InSamePhase(&player), "Victory must add the original Thrall phase before reward");
    Reward(player, thrall, Victory);
    VisitMulgore(player, thrall);
    Require(player.GetQuestRewardStatus(Victory) && !player.HasAura(LumberYardPhase) && player.HasAura(VictoryPhase),
        "The original Victory reward must finish the Lumber Yard aura and keep Thrall's phase");
    std::cout << "PASS mine objective, abandonment, Greely and Crosscheck handoff, and original Victory reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLumberYardPhase, false); }
