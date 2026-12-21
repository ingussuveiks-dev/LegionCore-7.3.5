#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

void AddSC_azshara_pinnacle();

namespace
{
constexpr uint32 Pinnacle = 14413;
constexpr uint32 WatchYourStep = 14296;
constexpr uint32 Launcher = 35171;
constexpr uint32 Orb = 36295;
constexpr uint32 Periodic = 68603;
constexpr uint32 Blast = 68602;

void LoadDetonation(char const* migration)
{
    std::string const quests = "(14296,14299,14300,14413,24467,24478,24479,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(99832,99836,99848,254633)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry=35171");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=35122 AND id=195365");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195365");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(68601,68602,68606,68612)");
    if (migration)
    {
        for (auto const* name : {"creature_template", "spell_script_names"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Detonation migration requires shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged Detonation migration must load");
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
    LoadMulgoreQuestTemplates(quests, 14);
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureTemplateAddons();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 377100);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_azshara_pinnacle();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
}

void CheckDetonation()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_DETONATION_BASELINE");
    LoadDetonation(std::getenv("LEGION_AZSHARA_DETONATION_MIGRATION"));
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto* guide = Spawn(map, 36334, 254633);
    auto* launcher = Spawn(map, Launcher, 99836);
    Require(guide && launcher && launcher->HasAura(Periodic), "The real launcher must use its DB-loaded periodic aura");
    LootPlayer visitor(KeepSession(map, "Watch Your Step participant"), map, 361447, guide->GetPosition());
    PrepareVisitor(visitor, RACE_GOBLIN);
    visitor.SetLevel(22);
    visitor.GetSession()->SetServerControlledPlayer();
    visitor.SetRewardedQuest(Pinnacle);
    VisitMulgore(visitor, *guide);
    Accept(visitor, *guide, WatchYourStep);
    Require(visitor.GetQuestStatus(WatchYourStep) == QUEST_STATUS_INCOMPLETE, "The guide must offer the real ascent quest");
    LootPlayer bystander(KeepSession(map, "Independent bystander"), map, 361448, guide->GetPosition());
    PrepareVisitor(bystander, RACE_GOBLIN);
    bystander.SetLevel(22);
    bystander.GetSession()->SetServerControlledPlayer();
    bystander.SetRewardedQuest(Pinnacle);
    Position const platform{4949.756f, -6546.106f, 37.776f, 5.498f};
    auto placeOnPlatform = [&platform](LootPlayer& player)
    {
        Move(player, platform);
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        player.UpdateZone(zone, area);
        player.GetPhaseMgr().Recalculate();
        player.GetPhaseMgr().Update();
    };
    placeOnPlatform(visitor);
    placeOnPlatform(bystander);
    Require(visitor.GetAreaId() == 4801 && launcher->IsWithinDistInMap(&visitor, 30.0f) && launcher->IsWithinLOSInMap(&visitor),
        "The participant must be in range and line of sight on the placed platform");

    uint64 const health = visitor.GetHealth();
    uint64 const bystanderHealth = bystander.GetHealth();
    bool orbObserved = false;
    bool knockback = false;
    auto currentOrbs = [&]
    {
        std::list<Creature*> orbs;
        launcher->GetCreatureListWithEntryInGrid(orbs, Orb, 40.0f);
        orbs.remove_if([](Creature* orb) { return orb->IsDespawn() || !orb->IsInWorld(); });
        return orbs;
    };
    auto advance = [&](uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 50)
        {
            launcher->Unit::Update(50);
            Tick(visitor, 50);
            Tick(bystander, 50);
            for (auto* orb : currentOrbs())
            {
                orbObserved = true;
                orb->Update(50);
            }
            knockback = knockback || visitor.GetKnockBackTime();
        }
    };
    advance(10000);
    if (baseline)
    {
        Require(!orbObserved && !visitor.HasAura(Blast) && visitor.GetHealth() == health,
            "Expected broken baseline: the live aura does not publish an orb or a native blast");
        std::cout << "EXPECTED COUNTERFACTUAL: the placed launcher has 68603 but never publishes a detonation" << std::endl;
        return;
    }
    Require(orbObserved && visitor.HasAura(Blast) && visitor.GetHealth() < health && knockback,
        "The stationary participant must receive the native damage, knockback and safe-fall effect");
    Require(bystander.GetHealth() == bystanderHealth && !bystander.HasAura(Blast) && !bystander.GetKnockBackTime(),
        "The neighboring player without the quest must remain unaffected");
    Require(visitor.GetQuestStatus(WatchYourStep) == QUEST_STATUS_INCOMPLETE, "The orb cannot grant ascent progress");

    // Let an existing pulse arrive before moving, so only the native blast radius decides the dodge.
    auto waitForOrb = [&](Player& owner)
    {
        for (uint32 elapsed = 0; elapsed < 8500; elapsed += 50)
        {
            advance(50);
            for (auto* orb : currentOrbs())
            {
                auto const scope = orb->GetQuestObjectScope().lock();
                if (scope && scope->Owner == owner.GetGUID() && !orb->IsQuestObjectExpired())
                    return orb;
            }
        }
        return static_cast<Creature*>(nullptr);
    };
    visitor.RemoveAurasDueToSpell(Blast);
    placeOnPlatform(visitor);
    visitor.RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
    auto* orb = waitForOrb(visitor);
    if (!orb || orb->GetExactDist(&platform) >= 0.1f)
        std::cerr << "Dodge setup: orb distance " << (orb ? orb->GetExactDist(&platform) : -1.0f)
            << " player distance " << visitor.GetExactDist(&platform) << " falling " << visitor.IsFalling()
            << " remaining orb count " << currentOrbs().size() << std::endl;
    Require(orb && orb->GetExactDist(&platform) < 0.1f, "The next orb must publish at the stationary target's original position");
    uint64 const beforeDodge = visitor.GetHealth();
    Position const escaped{4959.756f, -6546.106f, 37.776f, 5.498f};
    Move(visitor, escaped);
    advance(2300);
    Require(visitor.GetHealth() == beforeDodge && !visitor.HasAura(Blast),
        "Leaving the native radius during the warning must avoid this blast");

    placeOnPlatform(visitor);
    orb = waitForOrb(visitor);
    Require(orb, "A new pulse must be able to publish after a dodge");
    VisitMulgore(bystander, *guide);
    Accept(bystander, *guide, WatchYourStep);
    Require(bystander.GetQuestStatus(WatchYourStep) == QUEST_STATUS_INCOMPLETE, "The bystander must now be a second participant");
    placeOnPlatform(bystander);
    auto const oldAttempt = visitor.GetQuestCancellationReceipt(WatchYourStep);
    Abandon(visitor, WatchYourStep);
    Require(orb->IsQuestObjectExpired(), "Abandoning must immediately cancel the pending owned orb");
    VisitMulgore(visitor, *guide);
    Accept(visitor, *guide, WatchYourStep);
    Require(visitor.GetQuestCancellationReceipt(WatchYourStep) != oldAttempt, "Reaccepting must create a different attempt");
    placeOnPlatform(visitor);
    advance(2300);
    Require(visitor.GetHealth() == beforeDodge && !visitor.HasAura(Blast) && bystander.GetHealth() == bystanderHealth && !bystander.HasAura(Blast),
        "The canceled orb must hit neither the new attempt nor the other participant");

    advance(5600);
    Require(visitor.HasAura(Blast) && bystander.HasAura(Blast) && visitor.GetHealth() < beforeDodge && bystander.GetHealth() < bystanderHealth,
        "A later pulse must deliver one player's own blast to each eligible attempt");
    std::cout << "PASS Arcane Detonation native launcher, missile summon and blast" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDetonation, false); }
