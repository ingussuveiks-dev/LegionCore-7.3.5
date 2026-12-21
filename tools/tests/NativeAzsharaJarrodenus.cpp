#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();
void AddSC_azshara_jarrodenus_combat();

struct CommanderTextReceiptTag
{
    using Type = CreatureTextRepeatIds (CreatureTextMgr::*)(Creature*, uint8);
    friend Type Access(CommanderTextReceiptTag);
};
template struct FixtureAccess<CommanderTextReceiptTag, &CreatureTextMgr::GetRepeatGroup>;

namespace
{
constexpr uint32 Commander = 36884, CommanderSpawn = 97961, Hadouken = 81005;

void LoadCommander(char const* migration)
{
    std::string const quests = "(24439,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* table : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + table + " SELECT * FROM legion_world." + table + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(97961,98549)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=36884");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=36884");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36884)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=81005");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry=36884) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(81005,81014))");
    if (migration)
    {
        for (auto const* name : {"creature_template", "smart_scripts", "creature_text", "spell_script_names"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Only isolated combat rows may be migrated");
        }
        WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY (entryorguid,source_type,id,link)");
        WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY (CreatureID,GroupID,ID)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
        std::ifstream input(migration);
        Require(bool(input), "The staged Jarrodenus migration is required");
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
    LoadMulgoreQuestTemplates(quests, 8);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (migration)
        sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration)
        AddSC_azshara_jarrodenus_combat();
    sScriptMgr->SwapScriptContext(true);
}

bool ChargingHadouken(Creature const& commander)
{
    for (auto kind : {CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL})
        if (auto const* spell = commander.GetCurrentSpell(kind); spell && spell->GetSpellInfo()->Id == Hadouken)
            return true;
    return false;
}

void CheckCommander()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_JARRODENUS_MIGRATION");
    LoadCommander(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& commander = *Spawn(map, Commander, CommanderSpawn);
    LootPlayer player(KeepSession(map, "Jarrodenus combat probe"), map, 361444, commander.GetPosition());
    player.SetClass(CLASS_HUNTER);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(22);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, commander);
    player.SetMaxHealth(100000);
    player.SetFullHealth();
    Require(commander.IsWithinLOSInMap(&player) && commander.IsValidAttackTarget(&player), "The original commander must engage the nearby Horde challenger");
    player.DealDamage(&commander, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    commander.AI()->AttackStart(&player);
    auto tick = [&]()
    {
        commander.Update(100);
        player.Unit::Update(100);
        map.MoveAllCreaturesInMoveList();
    };

    std::vector<uint32> starts;
    bool wasCharging = false;
    auto spoke = [&](uint8 group)
    {
        return !(sCreatureTextMgr->*Access(CommanderTextReceiptTag{}))(&commander, group).empty();
    };
    for (uint32 step = 0; step < 600 && player.IsAlive(); ++step)
    {
        tick();
        bool const charging = ChargingHadouken(commander);
        if (charging && !wasCharging)
        {
            starts.push_back(step);
            std::cout << "POINT Hadouken start " << starts.size() << " tick=" << step << std::endl;
            if (starts.size() == 1)
            {
                if (migration)
                    Require(spoke(0) && spoke(2) && !spoke(3), "The aggro and charge lines must precede the Hadouken release");
                commander.InterruptNonMeleeSpells(false, Hadouken);
                Require(!ChargingHadouken(commander), "The first native charge must be interruptible");
            }
            if (migration && starts.size() == 2)
                Require(!spoke(3), "Interrupting the first charge must not play the release line");
        }
        wasCharging = ChargingHadouken(commander);
    }
    Require(player.IsAlive() && commander.IsAlive() && starts.size() >= 2, "Both combatants must survive enough time to exercise two real casts");
    uint32 const retry = starts[1] - starts[0];
    if (!migration)
    {
        Require(retry < 240 && !dynamic_cast<SmartAI*>(commander.AI()) && !spoke(0) && !spoke(2) && !spoke(3),
            "The original generic AI must cast sooner than the SmartAI range timer and have no native dialogue");
        std::cout << "EXPECTED COUNTERFACTUAL the generic commander rotation retries too early and omits the original dialogue" << std::endl;
        return;
    }
    Require(retry >= 240 && retry <= 270 && dynamic_cast<SmartAI*>(commander.AI()) && spoke(3),
        "The original Hadouken must repeat on its SmartAI timer and play the release line on a completed cast");
    auto const& lines = sCreatureTextMgr->GetTextMap();
    auto const row = lines.find(Commander);
    Require(row != lines.end() && row->second.size() == 4, "The original aggro, death and two-part spell texts must load");
    auto const damage = uint32(std::ceil(double(commander.GetHealth(&player)) *
        std::max(1.0f, commander.GetHealthMultiplierForTarget(&player)))) + 1;
    player.DealDamage(&commander, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!commander.IsAlive() && spoke(1), "The original death line must come from the genuine death callback");
    std::cout << "PASS Jarrodenus native combat, charge interruption, release and death dialogue" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCommander, false); }
