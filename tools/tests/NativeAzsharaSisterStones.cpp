#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();
void AddSC_azshara_ravencrest_stones();

namespace
{
constexpr uint32 SistersQuest = 14295;
constexpr uint32 Report = 14271;

struct Sister
{
    uint32 Entry;
    uint32 Spawn;
    uint32 Stone;
    uint32 StoneSpawn;
    uint32 Spell;
    uint32 Empowerment;
    uint32 Shield;
};

constexpr Sister Silisthra{35880, 98786, 35892, 98785, 68259, 68255, 46933};
constexpr Sister Vesthra{35881, 98782, 35968, 98798, 68262, 68266, 68268};

class RavencrestPet : public LootPet
{
public:
    RavencrestPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

void ApplySistersMigration(char const* migration)
{
    for (auto const* table : {"creature_template", "creature_template_addon", "spell_script_names", "conditions", "creature_text"})
    {
        auto shadow = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + table).c_str());
        Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Candidate SQL requires isolated tables");
    }
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY (CreatureID,GroupID,ID)");
    std::ifstream input(migration);
    Require(bool(input), "The staged Sisters migration must be readable");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        input.clear();
        input.seekg(0);
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
}

void LoadSisters(char const* migration)
{
    std::string const quests = "(14271,14295,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(98691,98782,98785,98786,98798)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(35880,35881,35892,35968)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(35892,35968)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35880,35881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35880,35881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=34910");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195642");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,35880,35881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(68259,68262)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(68259,68262)) OR (SourceTypeOrReferenceId=18 AND SourceGroup IN(35892,35968)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=14295) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(35880,35881))");
    if (migration)
        ApplySistersMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (migration)
        sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration)
        AddSC_azshara_ravencrest_stones();
    sScriptMgr->SwapScriptContext(true);
}

void ClickStone(LootPlayer& player, Creature& stone)
{
    VisitMulgore(player, stone);
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = stone.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Tick(player, 4000);
}

void CheckSistersStones()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_RAVENCREST_MIGRATION");
    LoadSisters(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& torg = *Spawn(map, 35657, 98691);
    LootPlayer player(KeepSession(map, "Sisters stone test"), map, 361437, torg.GetPosition());
    LootPlayer visitor(KeepSession(map, "Ravencrest visitor"), map, 361438, torg.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(18);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    player.SetRewardedQuest(Report);
    VisitMulgore(player, torg);
    Accept(player, torg, SistersQuest);
    Require(player.GetQuestStatus(SistersQuest) == QUEST_STATUS_INCOMPLETE, "Torg must offer the original Ravencrest quest");

    for (auto const& route : {Silisthra, Vesthra})
    {
        auto& sister = *Spawn(map, route.Entry, route.Spawn);
        auto& stone = *Spawn(map, route.Stone, route.StoneSpawn);
        for (uint32 step = 0; step < 20; ++step)
        {
            sister.Update(100);
            stone.Update(100);
        }
        Require(stone.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "The original Ravencrest stone must be clickable");
        Require(sister.HasAura(route.Shield), "The native NPC addon must provide the original sister's shield");
        auto const* aura = sister.GetAura(route.Empowerment);
        std::cout << "POINT initial empowerment=" << bool(aura) << " real stone is caster="
            << (aura && aura->GetCasterGUID() == stone.GetGUID()) << std::endl;
        if (migration)
            Require(aura && aura->GetCasterGUID() == stone.GetGUID(), "The real stone must supply the original Empowered channel");
        uint64 const empoweredHealth = sister.GetMaxHealth(&player);
        ClickStone(visitor, stone);
        bool const afterVisitor = sister.HasAura(route.Shield);
        if (migration && route.Entry == Vesthra.Entry)
        {
            VisitMulgore(player, stone);
            sister.AI()->AttackStart(&player);
            Require(player.isInCombat(), "The second native stone must be used while its empowered sister is attacking");
        }
        ClickStone(player, stone);
        bool const afterOwner = sister.HasAura(route.Shield);
        std::cout << "POINT stone=" << route.Stone << " enemy=" << route.Entry << " shield after outsider=" << afterVisitor
            << " shield after quest click=" << afterOwner << " clicked enemy engaged=" << sister.isInCombat() << std::endl;
        Require(!player.GetQuestObjectiveData(SistersQuest, route.Entry), "Clicking the stone never awards a death objective");
        if (!migration)
        {
            Require(afterVisitor && afterOwner && !sister.isInCombat() && stone.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
                "The baseline must retain both buffs and an unused stone even after the actual owner's click");
            continue;
        }

        Require(afterVisitor && !afterOwner && !sister.HasAura(route.Empowerment) && sister.getVictim() == &player &&
            !stone.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && player.canSeeOrDetect(&stone),
            "The proper click must cut the original beam, weaken its sister and make her attack while the stone remains visible");
        uint64 const weakenedHealth = sister.GetMaxHealth(&player);
        Require(weakenedHealth < empoweredHealth, "The weakened sister must require less real scaled health to defeat");
        ClickStone(player, stone);
        Require(sister.GetMaxHealth(&player) == weakenedHealth, "A second click must not multiply the reduction");

        if (route.Entry == Silisthra.Entry)
        {
            sister.AI()->EnterEvadeMode();
            for (uint32 step = 0; step < 60 && !stone.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK); ++step)
            {
                sister.Update(100);
                stone.Update(100);
                map.MoveAllCreaturesInMoveList();
            }
            Require(sister.GetMaxHealth(&player) == empoweredHealth && sister.HasAura(route.Shield) &&
                stone.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "Returning home must restore the shield, health and original stone");
            ClickStone(player, stone);
            Require(!sister.HasAura(route.Shield) && sister.GetMaxHealth(&player) == weakenedHealth,
                "The engaged sister must weaken again after a legitimate new click");
        }

        VisitMulgore(player, sister);
        if (route.Entry == Vesthra.Entry)
        {
            RavencrestPet pet(player, map);
            Require(pet.IsValidAttackTarget(&sister), "The owner pet must be allowed to attack the same real sister");
            pet.DealDamage(&sister, uint32(sister.GetHealth(&pet) * std::max(1.0f, sister.GetHealthMultiplierForTarget(&pet))) + 1,
                nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }
        else
            player.DealDamage(&sister, uint32(sister.GetHealth(&player) * std::max(1.0f, sister.GetHealthMultiplierForTarget(&player))) + 1,
                nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Tick(player, 1000);
        Require(!sister.IsAlive() && player.GetQuestObjectiveData(SistersQuest, route.Entry) == 1,
            "The actual defeated sister must give one native death credit to the player or pet owner");
    }
    if (!migration)
    {
        std::cout << "EXPECTED COUNTERFACTUAL both Ravencrest stones fail to weaken or aggro the matching sister" << std::endl;
        return;
    }
    Require(player.GetQuestStatus(SistersQuest) == QUEST_STATUS_COMPLETE, "The two real deaths must complete the original quest");
    std::cout << "PASS Ravencrest stone channels, eligibility and clicks, evade restoration, and player/pet credit" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSistersStones, false); }
