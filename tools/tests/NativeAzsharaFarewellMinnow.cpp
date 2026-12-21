#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"

void AddSC_azshara_fade();

namespace
{
constexpr uint32 Farewell = 14392, Fade = 24467, IceCold = 14261, Liberation = 14297, Hat = 53057;
constexpr uint32 AirborneAzuregos = 36676, LandedAzuregos = 366760;
constexpr uint32 AirborneSpawn = 388321, LandedSpawn = 146769857, HarborSorataSpawn = 146770052;

enum class FarewellData { Original, PhaseOnly, Repaired };

void LoadFarewell(char const* migration)
{
    std::string const quests = "(14261,14297,14392,24467,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(388321,146769857,146770052,99277,250502,99556,99550)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36638,36649)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35867,36638,36649,36689)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(35867,36638,36649,36689,-99556,-99550)) OR (source_type=9 AND entryorguid=3664900)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14392,24467)) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(36638,36649,36689,3664900)) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry=69841)");
    if (migration)
    {
        for (auto const* name : {"phase_definitions", "conditions", "creature", "creature_queststarter"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Farewell migration requires shadow tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE phase_definitions ADD PRIMARY KEY (zoneId,entry)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
            "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        std::ifstream input(migration);
        Require(bool(input), "The staged Farewell migration must load");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 11);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require(sObjectMgr->GetScriptId("npc_azshara_fade_katrana") && sObjectMgr->GetScriptId("npc_azshara_fade_malicion"),
        "The deployed Fade to Black bindings are required for an actual prerequisite reward");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_azshara_fade();
    sScriptMgr->SwapScriptContext(true);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, HarborSorataSpawn + 1);
}

void KillSableRidgeActor(LootPlayer& player, Creature& enemy)
{
    VisitMulgore(player, enemy);
    Require(enemy.IsAlive() && player.IsValidAttackTarget(&enemy), "The actual Sable Ridge target must be attackable");
    auto const damage = uint32(std::ceil(double(enemy.GetHealth(&player)) * std::max(1.0f, enemy.GetHealthMultiplierForTarget(&player)))) + 1;
    player.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!enemy.IsAlive(), "The actual Sable Ridge target must die from native damage");
    Tick(player, 500);
}

void CheckFarewell()
{
    FarewellData const state = std::getenv("LEGION_AZSHARA_FAREWELL_BASELINE") ? FarewellData::Original :
        std::getenv("LEGION_AZSHARA_FAREWELL_PHASE_ONLY") ? FarewellData::PhaseOnly : FarewellData::Repaired;
    LoadFarewell(std::getenv("LEGION_AZSHARA_FAREWELL_MIGRATION"));

    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& airborne = *Spawn(map, AirborneAzuregos, AirborneSpawn);
    auto& landed = *Spawn(map, LandedAzuregos, LandedSpawn);
    auto& sorata = *Spawn(map, 36210, HarborSorataSpawn);
    auto& kalec = *Spawn(map, 35867, 250502);
    LootPlayer player(KeepSession(map, "Farewell, Minnow participant"), map, 361447, landed.GetPosition());
    LootPlayer visitor(KeepSession(map, "Farewell, Minnow visitor"), map, 361448, landed.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(19);
        actor->SetMaxHealth(100000);
        actor->SetFullHealth();
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
        VisitMulgore(*actor, landed);
    }

    Require(player.GetAreaId() == 2497 && sorata.GetAreaId() == 4821, "The original actors must remain in Bitter Reaches and Bilgewater Harbor");
    Require(player.InSamePhase(&airborne) && airborne.GetPositionZ() > landed.GetPositionZ() + 70.0f,
        "The original airborne Azuregos must be present before the Fade reward");
    if (state == FarewellData::Original)
    {
        Require(player.InSamePhase(&landed), "The starting data must show both Azuregos actors together");
        Accept(player, landed, Farewell);
        Require(player.GetQuestStatus(Farewell) == QUEST_STATUS_COMPLETE, "The starting data must admit Farewell without any previous reward");
        PrepareVisitor(visitor, RACE_HUMAN);
        Accept(visitor, landed, Farewell);
        Require(visitor.GetQuestStatus(Farewell) == QUEST_STATUS_COMPLETE, "The starting data must admit the Alliance quest request");
        std::cout << "EXPECTED COUNTERFACTUAL Both Azuregos actors coexist and Farewell is available to both factions without prerequisites\n";
        return;
    }

    Require(!player.InSamePhase(&landed), "Landed Azuregos must wait for the real arrival at the end of Fade to Black");
    Accept(player, landed, Farewell);
    Require(!player.IsActiveQuest(Farewell), "A phased-out Azuregos must not accept a quest packet");
    VisitMulgore(player, kalec);
    Accept(player, kalec, Fade);
    Require(player.GetQuestStatus(Fade) == QUEST_STATUS_INCOMPLETE, "Kalec must issue the existing prerequisite quest");
    KillSableRidgeActor(player, *Spawn(map, 36638, 99556));
    KillSableRidgeActor(player, *Spawn(map, 36649, 99550));
    VisitMulgore(player, kalec);
    Require(player.GetQuestStatus(Fade) == QUEST_STATUS_COMPLETE && !player.InSamePhase(&landed),
        "Completing the fight alone must keep the landed actor hidden");
    Reward(player, kalec, Fade);
    Tick(player, 200);
    Require(player.GetQuestRewardStatus(Fade) && player.NeedPhaseRecalculate,
        "Kalec's actual reward must request the Azuregos phase update");
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.InSamePhase(&landed) && !player.InSamePhase(&airborne) && player.InSamePhase(&kalec),
        "The reward must switch the two Azuregos actors while preserving unrelated actors in the same camp");
    Require(visitor.InSamePhase(&airborne) && !visitor.InSamePhase(&landed), "Another player in the same camp must retain their own prior phase");
    VisitMulgore(player, landed);
    Accept(player, landed, Farewell);
    if (state == FarewellData::PhaseOnly)
    {
        Require(player.GetQuestStatus(Farewell) == QUEST_STATUS_COMPLETE, "The phase repair alone must allow the landed offer without the two side rewards");
        std::cout << "PASS Azuregos phases on Kalec's actual reward, with independent nearby player phases\n";
        return;
    }
    Require(!player.IsActiveQuest(Farewell), "Fade to Black alone must not admit Farewell");
    player.SetRewardedQuest(IceCold);
    Accept(player, landed, Farewell);
    Require(!player.IsActiveQuest(Farewell), "Fade to Black and Ice Cold alone must not admit Farewell");
    player.RemoveRewardedQuest(IceCold);
    player.SetRewardedQuest(Liberation);
    Accept(player, landed, Farewell);
    Require(!player.IsActiveQuest(Farewell), "Fade to Black and Pro-liberation alone must not admit Farewell");
    visitor.SetRewardedQuest(IceCold);
    visitor.SetRewardedQuest(Liberation);
    Require(!visitor.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Farewell), false),
        "The world quest rules must require Fade to Black even with both side rewards");
    visitor.SetRewardedQuest(Fade);
    PrepareVisitor(visitor, RACE_HUMAN);
    VisitMulgore(visitor, landed);
    Require(visitor.InSamePhase(&landed), "The Alliance check must reach the same landed actor rather than fail on phasing");
    Accept(visitor, landed, Farewell);
    Require(!visitor.IsActiveQuest(Farewell), "The Alliance must not receive the Horde's Farewell offer even with the three prior rewards");
    player.SetRewardedQuest(IceCold);
    Accept(player, landed, Farewell);
    Require(player.GetQuestStatus(Farewell) == QUEST_STATUS_COMPLETE, "All three Horde rewards must enable the original delivery");
    VisitMulgore(player, sorata);
    Require(player.InSamePhase(&sorata) && !player.InSamePhase(&landed) && !player.InSamePhase(&airborne),
        "Leaving Bitter Reaches must remove the local Azuregos phases without hiding Sorata");
    auto const before = player.GetItemCount(Hat, true);
    Reward(player, sorata, Farewell);
    Require(player.GetQuestRewardStatus(Farewell) && player.GetItemCount(Hat, true) == before + 1,
        "Bilgewater Harbor Sorata must award the original hat through the normal delivery reward");
    Reward(player, sorata, Farewell);
    Require(player.GetItemCount(Hat, true) == before + 1, "A duplicate turn-in must not award another hat");

    PrepareVisitor(visitor, RACE_GOBLIN);
    visitor.RemoveRewardedQuest(IceCold);
    visitor.RemoveRewardedQuest(Fade);
    visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(Farewell), nullptr);
    VisitMulgore(visitor, sorata);
    Require(visitor.CanRewardQuest(sQuestDataStore->GetQuestTemplate(Farewell), false),
        "An existing accepted delivery must remain turn-in eligible even without the new start conditions");
    Reward(visitor, sorata, Farewell);
    Require(visitor.GetQuestRewardStatus(Farewell), "The existing delivery must remain redeemable at Sorata");
    std::cout << "PASS Azuregos phases, all three prerequisites, Horde admission, original Sorata reward and existing delivery" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFarewell, false); }
