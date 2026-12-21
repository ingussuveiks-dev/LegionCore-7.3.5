#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

struct LorekeeperPhaseTag
{
    using Type = bool (SmartScript::*)(uint32) const;
    friend Type Access(LorekeeperPhaseTag);
};
template struct FixtureAccess<LorekeeperPhaseTag, &SmartScript::IsInPhase>;

namespace
{
constexpr uint32 Lorekeeper = 36849, CommandoDrop = 24434;
constexpr uint32 Wrath = 9739, Moonfire = 15798;
constexpr uint32 CasterPhase = 1, MeleePhase = 2, RetreatPhase = 4;

class LorekeeperPet : public LootPet
{
public:
    LorekeeperPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

void LoadLorekeepers(char const* migration)
{
    std::string const quests = "(24434,24497,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(97967,97969,97974,98551)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=36849 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=36849");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=24434) OR (SourceTypeOrReferenceId=22 AND SourceEntry=36849)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36849)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    if (migration)
    {
        for (auto const* name : {"creature_template", "smart_scripts", "creature_text"})
        {
            auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Lorekeeper changes require shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The Lorekeeper migration must be readable");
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
    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sWorld->setFloatConfig(CONFIG_CREATURE_FAMILY_FLEE_ASSISTANCE_RADIUS, sConfigMgr->GetFloatDefault("CreatureFamilyFleeAssistanceRadius", 30.0f));
    sWorld->setIntConfig(CONFIG_CREATURE_FAMILY_FLEE_DELAY, sConfigMgr->GetIntDefault("CreatureFamilyFleeDelay", 7000));
}

bool Casting(Creature const& creature, uint32 spellId)
{
    auto const* spell = creature.GetCurrentSpell(CURRENT_GENERIC_SPELL);
    return spell && spell->GetSpellInfo()->Id == spellId;
}

bool Retreating(Creature& actor)
{
    auto const movement = actor.GetMotionMaster()->GetCurrentMovementGeneratorType();
    return actor.HasUnitState(UNIT_STATE_FLEEING) || movement == ASSISTANCE_MOTION_TYPE || movement == ASSISTANCE_DISTRACT_MOTION_TYPE;
}

void CheckLorekeepers()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_LOREKEEPER_MIGRATION");
    LoadLorekeepers(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& andorel = *Spawn(map, 36919, 98551);
    auto& lorekeeper = *Spawn(map, Lorekeeper, 97967);
    LootPlayer player(KeepSession(map, "Lorekeeper combat probe"), map, 361447, andorel.GetPosition());
    player.SetClass(CLASS_HUNTER);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(20);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    // The Valormok arrival probe exercises this hand-in at Chawg.
    player.SetRewardedQuest(24497);
    VisitMulgore(player, andorel);
    Accept(player, andorel, CommandoDrop);
    Require(player.GetQuestStatus(CommandoDrop) == QUEST_STATUS_INCOMPLETE, "Andorel must issue the native quest");
    VisitMulgore(player, lorekeeper);
    for (float angle : {0.0f, 1.57f, 3.14f, 4.71f})
    {
        Move(player, lorekeeper.GetNearPosition(13.0f, angle));
        if (lorekeeper.IsWithinLOSInMap(&player))
            break;
    }
    Require(lorekeeper.IsWithinLOSInMap(&player) && lorekeeper.IsValidAttackTarget(&player), "The Lorekeeper must be attackable within its native spell range");
    player.SetMaxHealth(100000);
    player.SetFullHealth();
    auto tick = [&](Creature& actor, uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
        {
            actor.Update(100);
            player.Unit::Update(100);
            map.MoveAllCreaturesInMoveList();
        }
    };
    auto pull = [&]
    {
        player.DealDamage(&lorekeeper, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        lorekeeper.AI()->AttackStart(&player);
        tick(lorekeeper, 200);
    };
    pull();
    auto* ai = dynamic_cast<SmartAI*>(lorekeeper.AI());
    if (!migration)
    {
        bool castWrath = false;
        for (uint8 step = 0; step < 100; ++step)
        {
            tick(lorekeeper, 100);
            castWrath |= Casting(lorekeeper, Wrath);
        }
        lorekeeper.SetHealth(lorekeeper.GetMaxHealth() / 10);
        tick(lorekeeper, 1500);
        Require(!ai && (castWrath || player.HasAura(Moonfire, lorekeeper.GetGUID())) && !Retreating(lorekeeper),
            "The baseline should cast its template spells but omit the Lorekeeper retreat");
        std::cout << "EXPECTED COUNTERFACTUAL Generic combat casts the template spells but omits the Lorekeeper retreat\n";
        return;
    }

    auto inPhase = [&](uint32 mask) { return (ai->GetScript()->*Access(LorekeeperPhaseTag{}))(mask); };
    Require(ai && inPhase(CasterPhase) && !ai->CanCombatMove(), "The Lorekeeper must open in the ranged phase");
    bool castWrath = false;
    for (uint8 step = 0; step < 100; ++step)
    {
        tick(lorekeeper, 100);
        castWrath |= Casting(lorekeeper, Wrath);
    }
    Require(castWrath && player.HasAura(Moonfire, lorekeeper.GetGUID()), "Wrath and Moonfire must reach the native combat dispatcher");

    int32 const mana = lorekeeper.GetMaxPower(POWER_MANA);
    Require(mana > 0, "The original class-2 Lorekeeper must use mana");
    // Hold each threshold long enough for the native AI update independently of the mana regeneration tick.
    lorekeeper.RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_REGENERATE_POWER);
    lorekeeper.SetPower(POWER_MANA, mana / 10);
    tick(lorekeeper, 500);
    std::cout << "POINT low mana " << lorekeeper.GetPower(POWER_MANA) << '/' << mana
        << " displayPower=" << int32(lorekeeper.GetPowerType()) << " combat=" << lorekeeper.isInCombat()
        << " caster=" << inPhase(CasterPhase) << " melee=" << inPhase(MeleePhase) << " move=" << ai->CanCombatMove() << std::endl;
    Require(inPhase(MeleePhase) && ai->CanCombatMove(), "Low mana must allow the Lorekeeper to close into melee");
    lorekeeper.SetFullPower(POWER_MANA);
    tick(lorekeeper, 700);
    Require(inPhase(CasterPhase) && !ai->CanCombatMove(), "Mana recovery must resume the ranged phase");

    lorekeeper.SetHealth(lorekeeper.GetMaxHealth() / 10);
    tick(lorekeeper, 200);
    Require(inPhase(RetreatPhase) && Retreating(lorekeeper), "A low-health Lorekeeper must flee even with mana remaining");
    Require(!player.GetQuestObjectiveData(CommandoDrop, Lorekeeper), "Fleeing cannot count as a Lorekeeper death");
    VisitMulgore(player, andorel);
    lorekeeper.AI()->EnterEvadeMode();
    Require(!inPhase(CasterPhase | MeleePhase | RetreatPhase), "Evade must clear the retreat phase");
    player.CombatStop(true);
    for (uint16 step = 0; step < 250 && (lorekeeper.IsInEvadeMode() || player.HasAura(Moonfire, lorekeeper.GetGUID())); ++step)
        tick(lorekeeper, 100);
    Require(!lorekeeper.IsInEvadeMode() && !Retreating(lorekeeper) && !player.HasAura(Moonfire, lorekeeper.GetGUID()),
        "The Lorekeeper must return home and the original Moonfire must expire before the next pull");
    player.CombatStop(true);
    VisitMulgore(player, lorekeeper);
    pull();
    Require(inPhase(CasterPhase), "A fresh pull after evade must return to the caster phase");
    lorekeeper.RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_REGENERATE_POWER);
    lorekeeper.SetPower(POWER_MANA, 0);
    tick(lorekeeper, 500);
    Require(inPhase(MeleePhase), "The new pull must retain the low-mana phase");
    lorekeeper.SetHealth(lorekeeper.GetMaxHealth() / 10);
    tick(lorekeeper, 200);
    std::cout << "POINT repeat retreat health=" << lorekeeper.GetHealthPct() << " combat=" << lorekeeper.isInCombat()
        << " caster=" << inPhase(CasterPhase) << " melee=" << inPhase(MeleePhase) << " retreat=" << inPhase(RetreatPhase)
        << " fleeing=" << Retreating(lorekeeper) << " askedAssistance=" << lorekeeper.HasSearchedAssistance()
        << " movement=" << uint32(lorekeeper.GetMotionMaster()->GetCurrentMovementGeneratorType()) << std::endl;
    Require(inPhase(RetreatPhase) && lorekeeper.HasSearchedAssistance() && Retreating(lorekeeper),
        "Retreat must also work in the low-mana phase after reset");

    auto kill = [&](Creature& target, Unit& finisher)
    {
        auto const damage = uint32(std::ceil(double(target.GetHealth(&finisher)) *
            std::max(1.0f, target.GetHealthMultiplierForTarget(&finisher)))) + 1;
        finisher.DealDamage(&target, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Tick(player, 500);
    };
    {
        LorekeeperPet pet(player, map);
        kill(lorekeeper, pet);
    }
    Require(!lorekeeper.IsAlive() && player.GetQuestObjectiveData(CommandoDrop, Lorekeeper) == 1, "A pet must receive one native credit on its owner's behalf");
    auto& nextLorekeeper = *Spawn(map, Lorekeeper, 97969);
    VisitMulgore(player, nextLorekeeper);
    kill(nextLorekeeper, player);
    Require(!nextLorekeeper.IsAlive() && player.GetQuestObjectiveData(CommandoDrop, Lorekeeper) == 2, "A one-hit kill must receive native credit without running the retreat");
    std::cout << "PASS Lorekeeper Wrath, Moonfire, both retreat paths, evade and native player and pet credits\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLorekeepers, false); }
