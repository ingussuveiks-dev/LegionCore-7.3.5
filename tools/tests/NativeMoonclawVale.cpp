#define main RegionalBonusMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include <fstream>

namespace
{
constexpr uint32 Moonclaw = 39393, DarkCorruption = 41995, Vale = 7617;
constexpr uint32 DruidCredit = 95747, TotemCredit = 97799, ZealotCredit = 98089;
constexpr uint32 Druid = 95617, Totem = 97800;
constexpr std::array<ObjectGuid::LowType, 8> Druids{371491, 371492, 371493, 371494, 371495, 371496, 371497, 371498};
constexpr std::array<ObjectGuid::LowType, 8> Totems{371504, 371505, 371506, 371507, 371508, 371509, 371510, 371511};

void LoadMoonclaw(char const* migrationPath)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1220 "
        "AND areaId=7617 AND id IN(95617,97800,95599)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT a.* FROM legion_world.creature_addon a "
        "JOIN creature c ON c.guid=a.guid");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon "
        "WHERE entry IN(95617,97800,95599)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry=95599");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE entryorguid IN(95617,97800,9561700)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=95617");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells "
        "WHERE npc_entry IN(95617,97800)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=7558");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE moonclaw_conditions_seed AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=7558) OR (SourceTypeOrReferenceId=18 AND SourceGroup IN(95617,97800))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE moonclaw_conditions_structure LIKE legion_world.conditions");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions LIKE moonclaw_conditions_structure");
    WorldDatabase.DirectExecute("INSERT INTO conditions SELECT * FROM moonclaw_conditions_seed");
    if (migrationPath)
    {
        std::ifstream input(migrationPath);
        Require(bool(input), "The Moonclaw migration was not readable");
        std::string const sql{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        WorldDatabase.DirectExecute(sql.c_str());
        WorldDatabase.DirectExecute(sql.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto const clickConditions = WorldDatabase.Query("SELECT COUNT(*) FROM conditions "
        "WHERE SourceTypeOrReferenceId=18 AND SourceGroup IN(95617,97800)");
    Require(clickConditions && clickConditions->Fetch()[0].GetUInt32() == (migrationPath ? 4u : 2u),
        "The original Dark Corruption or additional Moonclaw conditions changed");

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    (LootTemplates_Creature.*Access(BonusLootTableTag{}))();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void MoveToActor(DungeonPlayer& player, Map& map, Creature& actor, uint32 priorArea = Vale)
{
    Approach(player, map, actor);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    Require(area == Vale, "An original actor was outside Moonclaw Vale");
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    player.UpdateAreaQuestTasks(area, priorArea);
}

void Click(DungeonPlayer& player, Creature& actor)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = actor.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    player.GetSession()->HandleSpellClick(packet);
    for (uint32 step = 0; step < 20; ++step)
    {
        player.Unit::Update(100);
        actor.Update(100);
    }
}

void CheckMoonclaw(uint8 race, bool baseline)
{
    Map map(Legion, 1010 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2457210 + race);
    Prepare(player);
    auto& first = FindEnemy(map, Druids.front());
    MoveToActor(player, map, first, 0);
    Require(!player.IsActiveQuest(Moonclaw), "The Moonclaw task started before Archdruid of the Vale was rewarded");
    Click(player, first);
    Require(first.HasAura(193449), "The imprisoned druid released without an eligible quest");
    player.SetRewardedQuest(38382);
    MoveToActor(player, map, first, 0);
    Require(player.IsActiveQuest(Moonclaw), "Archdruid of the Vale did not unlock the original bonus objective");
    Approach(player, map, first, 60.f);
    Click(player, first);
    Require(first.HasAura(193449) && !player.GetQuestObjectiveData(Moonclaw, DruidCredit), "A distant request freed the druid");
    MoveToActor(player, map, first);
    Click(player, first);
    if (baseline)
    {
        auto& totem = FindEnemy(map, Totems.front());
        MoveToActor(player, map, totem);
        Click(player, totem);
        Require(first.HasAura(193449) && totem.IsAlive() && !player.GetQuestObjectiveData(Moonclaw, DruidCredit) &&
            !player.GetQuestObjectiveData(Moonclaw, TotemCredit), "The original database did not reproduce both blocked interactions");
        std::cout << "EXPECTED COUNTERFACTUAL both Moonclaw interactions require Dark Corruption, race " << unsigned(race) << '\n';
        return;
    }
    Require(!first.HasAura(193449) && player.GetQuestObjectiveData(Moonclaw, DruidCredit) == 1,
        "The native druid rescue did not grant one credit");
    for (std::size_t i = 1; i < Druids.size(); ++i)
    {
        auto& druid = FindEnemy(map, Druids[i]);
        MoveToActor(player, map, druid);
        Click(player, druid);
        Require(!druid.HasAura(193449) && player.GetQuestObjectiveData(Moonclaw, DruidCredit) == i + 1,
            "An original druid did not free and grant one credit");
    }
    for (std::size_t i = 0; i < Totems.size(); ++i)
    {
        auto& totem = FindEnemy(map, Totems[i]);
        MoveToActor(player, map, totem);
        Click(player, totem);
        Require(!totem.IsAlive() && player.GetQuestObjectiveData(Moonclaw, TotemCredit) == i + 1,
            "An original totem did not break and grant one credit");
    }
    Require(!player.GetCurrency(OrderResources) && player.IsActiveQuest(Moonclaw), "The Moonclaw bonus paid after 80 points");
    uint32 kills = 0;
    auto const spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE map=1220 AND areaId=7617 AND id=95599 ORDER BY guid");
    Require(bool(spawns), "No original Darkfiend Zealots");
    do
    {
        auto& victim = FindEnemy(map, spawns->Fetch()[0].GetUInt64());
        if (victim.GetAreaId() != Vale)
            continue;
        MoveToActor(player, map, victim);
        if (!player.InSamePhase(&victim))
            continue;
        Kill(player, map, victim, race == RACE_ORC);
        if (++kills < 20)
            Require(player.GetQuestObjectiveData(Moonclaw, ZealotCredit) == kills && !player.GetCurrency(OrderResources),
                "A one-point native kill did not count, or the Moonclaw bonus paid early");
    } while (kills < 20 && spawns->NextRow());
    Require(kills == 20 && player.GetQuestRewardStatus(Moonclaw) && player.GetCurrency(OrderResources) == 200,
        "The Moonclaw bonus did not grant its reward at 100 points");
    player.UpdateAreaQuestTasks(Vale, 0);
    Require(!player.IsActiveQuest(Moonclaw) && player.GetCurrency(OrderResources) == 200, "The Moonclaw reward repeated on re-entry");
    std::cout << "PASS Moonclaw Vale: eight original druids, eight totems and 20 kills through 200 Order Resources, race "
        << unsigned(race) << '\n';
}

void CheckDarkCorruption()
{
    Map map(Legion, 1040, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2457260);
    Prepare(player);
    player.SetLevel(110);
    auto const* quest = sQuestDataStore->GetQuestTemplate(DarkCorruption);
    Require(quest && quest->IsWorld(), "Dark Corruption is missing");
    player.AddQuest(quest, nullptr);
    for (auto spawn : {Druids.front(), Totems.front()})
    {
        auto& actor = FindEnemy(map, spawn);
        Approach(player, map, actor);
        Click(player, actor);
    }
    Require(player.GetQuestObjectiveData(DarkCorruption, DruidCredit) == 1 &&
        player.GetQuestObjectiveData(DarkCorruption, TotemCredit) == 1 && !player.IsActiveQuest(Moonclaw),
        "Dark Corruption lost its original druid or totem credit");
    std::cout << "PASS both original Dark Corruption interactions with only that quest active\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto const fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        auto const* migration = std::getenv("LEGION_MOONCLAW_MIGRATION");
        LoadMoonclaw(migration);
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion, {}}});
        CheckMoonclaw(RACE_HUMAN, !migration);
        CheckMoonclaw(RACE_ORC, !migration);
        CheckDarkCorruption();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
