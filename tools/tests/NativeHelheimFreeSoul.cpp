#define main RegionalBonusMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "CreatureTextMgr.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

void AddSC_helheim_free_soul();

struct HelheimWorldQuestsTag
{
    using Type = WorldQuestMap QuestDataStoreMgr::*;
    friend Type Access(HelheimWorldQuestsTag);
};
template struct FixtureAccess<HelheimWorldQuestsTag, &QuestDataStoreMgr::_worldQuest>;

namespace
{
constexpr uint32 Prisoner = 91818, FreeSoul = 182355, UnworthyTask = 39837, HelheimArea = 7588;
constexpr std::array<ObjectGuid::LowType, 3> Prisoners{11546716, 11546717, 11546718};
WorldQuestTemplate const WorldReward{};

void LoadPrisoners(char const* migration)
{
    auto const* spell = sSpellMgr->GetSpellInfo(FreeSoul);
    Require(spell && spell->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_DUMMY, "The original Free Soul spell changed");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1463 "
        "AND ((id=91818 AND guid IN(11546716,11546717,11546718,12743000)) OR (areaId=7630 AND phaseId='' AND id IN(97443,97445)))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=91818");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(97443,97445)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=91818");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_name_structure LIKE legion_world.spell_script_names");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names LIKE spell_script_name_structure");
    if (migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "The Free Soul migration is unavailable");
        std::string const sql{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        WorldDatabase.DirectExecute(sql.c_str());
        WorldDatabase.DirectExecute(sql.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (migration)
    {
        sObjectMgr->LoadScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_helheim_free_soul();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 12743001);
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    (LootTemplates_Creature.*Access(BonusLootTableTag{}))();
}

void ClickSoul(DungeonPlayer& player, ObjectGuid actor)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = actor;
    player.GetSession()->HandleSpellClick(click);
    for (uint32 step = 0; step < 20; ++step)
        player.Unit::Update(100);
}

void StartRazeHel(DungeonPlayer& player)
{
    auto const* task = sQuestV2CliTaskStore.LookupEntry(RazeHel);
    Require(task, "Missing the original Raze Hel task record");
    for (int32 prerequisite : task->FiltCompletedQuest)
        if (prerequisite > 0)
            player.SetRewardedQuest(prerequisite);
    player.AddQuest(sQuestDataStore->GetQuestTemplate(UnworthyTask), nullptr);
    player.UpdateAreaQuestTasks(HelheimArea, 0);
    Require(player.IsActiveQuest(RazeHel), "The original Helheim prerequisites did not start Raze Hel");
}

bool CanStillClick(Creature const& soul)
{
    return !soul.IsDespawn() && soul.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
}

void CheckPrisonerAltPaths(Map& map, DungeonPlayer& player, Creature& soul)
{
    auto guid = soul.GetGUID();
    Approach(player, map, soul, 30.f);
    ClickSoul(player, guid);
    Require(CanStillClick(soul) && !player.GetQuestObjectiveData(RazeHel, SpoilsCredit), "A distant request freed the soul");
    Approach(player, map, soul);
    BonusPet pet(player, map);
    pet.CastSpell(&soul, FreeSoul, true);
    Require(CanStillClick(soul) && !player.GetQuestObjectiveData(RazeHel, SpoilsCredit), "A pet released a captive");
}

void CheckRescue(uint8 race, bool baseline)
{
    Map map(Helheim, 1070 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, race, 2457500 + race);
    Prepare(player);
    auto& first = FindEnemy(map, Prisoners.front());
    auto const guid = first.GetGUID();
    Approach(player, map, first);
    Require(first.GetAreaId() == HelheimArea && first.GetRespawnDelay() == 180, "The original captive area or respawn delay changed");
    ClickSoul(player, guid);
    Require(CanStillClick(first), "A bystander consumed a Helheim captive");
    StartRazeHel(player);
    if (baseline)
    {
        Require(player.CastSpell(&first, FreeSoul, false) == SPELL_CAST_OK, "The original Free Soul cast did not start");
        ClickSoul(player, guid);
        Require(CanStillClick(first) && !player.GetQuestObjectiveData(RazeHel, SpoilsCredit), "The unbound dummy did not reproduce the missing release");
        std::cout << "EXPECTED COUNTERFACTUAL the native Free Soul dummy leaves its original captive and progress unchanged, race "
            << unsigned(race) << '\n';
        return;
    }
    CheckPrisonerAltPaths(map, player, first);

    DungeonPlayer companion(map, race, 2457520 + race);
    DungeonPlayer distant(map, race, 2457540 + race);
    Prepare(companion);
    Prepare(distant);
    StartRazeHel(companion);
    StartRazeHel(distant);
    Approach(companion, map, first);
    Approach(distant, map, first, 250.f);
    {
        BonusParty party(player, companion, distant);
        ClickSoul(player, guid);
        ClickSoul(companion, guid);
        Require(!CanStillClick(first) && player.GetQuestObjectiveData(RazeHel, SpoilsCredit) == 1 &&
            companion.GetQuestObjectiveData(RazeHel, SpoilsCredit) == 1 && !distant.GetQuestObjectiveData(RazeHel, SpoilsCredit),
            "The original Free Soul click did not release and credit the eligible nearby group exactly once");
    }
    for (std::size_t i = 1; i < Prisoners.size(); ++i)
    {
        auto& prisoner = FindEnemy(map, Prisoners[i]);
        Approach(player, map, prisoner);
        auto const guid = prisoner.GetGUID();
        ClickSoul(player, guid);
        ClickSoul(player, guid);
        Require(!CanStillClick(prisoner) && player.GetQuestObjectiveData(RazeHel, SpoilsCredit) == i + 1 &&
            !player.GetCurrency(OrderResources), "An original captive did not release and grant one credit");
    }
    Require(!player.GetQuestObjectiveData(UnworthyTask, 241778), "An ordinary captive completed Colborn's cage objective");

    uint32 currentArea = HelheimArea, kills = 0;
    auto const* quest = sQuestDataStore->GetQuestTemplate(RazeHel);
    auto const areas = sDB2Manager.GetAreasForGroup(quest->AreaGroupID);
    auto const enemies = WorldDatabase.Query("SELECT guid FROM creature WHERE map=1463 AND areaId=7630 AND id IN(97443,97445) ORDER BY guid");
    Require(bool(enemies), "No original two-point Helheim enemies loaded");
    do
    {
        auto& enemy = FindEnemy(map, enemies->Fetch()[0].GetUInt64());
        uint32 const area = enemy.GetAreaId();
        if (std::find(areas.begin(), areas.end(), area) == areas.end())
            continue;
        if (area != currentArea)
        {
            Approach(player, map, enemy);
            player.UpdateAreaQuestTasks(area, currentArea);
            currentArea = area;
        }
        Kill(player, map, enemy, race == RACE_ORC);
        if (++kills < 47)
            Require(player.IsActiveQuest(RazeHel) && !player.GetCurrency(OrderResources), "Raze Hel paid before 100 points");
    } while (kills < 47 && enemies->NextRow());
    Require(kills == 47 && player.GetQuestRewardStatus(RazeHel) && player.GetCurrency(OrderResources) == 200,
        "The original prisoners and enemies did not award Raze Hel at 100 points");
    player.UpdateAreaQuestTasks(currentArea, 0);
    Require(!player.IsActiveQuest(RazeHel) && player.GetCurrency(OrderResources) == 200, "The Raze Hel reward repeated");
    std::cout << "PASS three original Helheim prisoners and 47 kills through 200 Order Resources, race " << unsigned(race) << '\n';
}

void CheckSharedQuest()
{
    Map map(Helheim, 1080, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2457560);
    Prepare(player);
    player.SetLevel(110);
    auto const* quest = sQuestDataStore->GetQuestTemplate(RazingHel);
    Require(quest && quest->IsWorld(), "Missing the original Razing Hel world quest");
    player.AddQuest(quest, nullptr);
    auto& first = FindEnemy(map, Prisoners.front());
    Approach(player, map, first);
    ClickSoul(player, first.GetGUID());
    Require(CanStillClick(first), "An inactive world-quest rotation consumed a prisoner");

    auto& rotations = sQuestDataStore->*Access(HelheimWorldQuestsTag{});
    auto& active = rotations[quest->QuestSortID][RazingHel];
    active.quest = quest;
    active.worldQuest = &WorldReward;
    active.QuestID = RazingHel;
    active.ResetTime = GameTime::GetGameTime() + 3600;
    Require(player.CanRewardWorldQuest(quest) && !player.IsActiveQuest(RazeHel), "Expected only the seeded active world quest");
    ClickSoul(player, first.GetGUID());
    Require(!CanStillClick(first) && player.GetQuestObjectiveData(RazingHel, SpoilsCredit) == 1,
        "The original Free Soul click did not credit the active Razing Hel world quest");
    rotations[quest->QuestSortID].erase(RazingHel);
    std::cout << "PASS Free Soul credits an active Razing Hel rotation and rejects an inactive one\n";
}

void CheckColbornQuest()
{
    Map map(Helheim, 1081, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2457561);
    Prepare(player);
    player.AddQuest(sQuestDataStore->GetQuestTemplate(UnworthyTask), nullptr);
    auto& soul = FindEnemy(map, Prisoners.front());
    Approach(player, map, soul);
    ClickSoul(player, soul.GetGUID());
    Require(!CanStillClick(soul) && player.GetQuestStatus(UnworthyTask) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(UnworthyTask, 241778), "A regular rescue incorrectly credited Colborn");
    Require(soul.GetRespawnTime() >= GameTime::GetGameTime() + 180, "A rescued captive did not retain its stored respawn delay");
    std::cout << "PASS a story-only captive rescue preserves Colborn's actual cage objective\n";
}

void CheckWarriorPhase()
{
    Map map(Helheim, 1082, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, RACE_HUMAN, 2457562);
    Prepare(player);
    StartRazeHel(player);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    player.SetPhaseId({8306}, false);
    auto& soul = FindEnemy(map, 12743000);
    Require(soul.HasPhaseId(8306), "Missing the separate warrior captive phase");
    Approach(player, map, soul);
    Require(player.CastSpell(&soul, FreeSoul, false) == SPELL_CAST_OK, "The original warrior captive cast was intercepted");
    ClickSoul(player, soul.GetGUID());
    Require(CanStillClick(soul) && !player.GetQuestObjectiveData(RazeHel, SpoilsCredit), "The Helheim bonus consumed the warrior captive");
    std::cout << "PASS the original Free Soul cast on the separate warrior captive remains unchanged\n";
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
        auto const* migration = std::getenv("LEGION_HELHEIM_FREE_SOUL_MIGRATION");
        LoadPrisoners(migration);
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Helheim, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Helheim, {}}});
        CheckRescue(RACE_HUMAN, !migration);
        CheckRescue(RACE_ORC, !migration);
        if (migration)
        {
            CheckSharedQuest();
            CheckColbornQuest();
            CheckWarriorPhase();
        }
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
