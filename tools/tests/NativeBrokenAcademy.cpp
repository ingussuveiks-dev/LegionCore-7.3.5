#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "Group.h"
#include "LootMgr.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();

struct AcademyKillQueue
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(AcademyKillQueue);
};
template struct FixtureAccess<AcademyKillQueue, &Unit::m_Functions>;

struct AcademyPetControl
{
    using Type = bool Unit::*;
    friend Type Access(AcademyPetControl);
};
template struct FixtureAccess<AcademyPetControl, &Unit::m_ControlledByPlayer>;

struct AcademyLootTable
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(AcademyLootTable);
};
template struct FixtureAccess<AcademyLootTable, &LootStore::LoadLootTable>;

namespace
{
constexpr uint32 Legion = 1220, NarThalas = 7366, Academy = 37466;
constexpr uint32 BoundCitizen = 91449, FreedCitizen = 91455, Binding = 181454;
constexpr uint32 OrderResources = 1220;
constexpr ObjectGuid::LowType RescueSpawn = 270360;

void MoveTo(DungeonPlayer& player, CreatureData const& data)
{
    player.GetMap()->PlayerRelocation(&player, data.posX, data.posY, data.posZ, data.orientation);
}

Creature& PlacedCreature(Map& map, ObjectGuid::LowType spawn)
{
    auto const* data = sObjectMgr->GetCreatureData(spawn);
    Require(data && data->mapid == Legion, "Missing Nar'thalas spawn");
    auto const guid = ObjectGuid::Create<HighGuid::Creature>(Legion, data->id, spawn);
    if (auto* creature = map.GetCreature(guid))
        return *creature;
    auto creature = std::make_unique<Creature>();
    Require(creature->LoadCreatureFromDB(spawn, &map), "Could not publish the real Nar'thalas spawn");
    return *creature.release();
}

void Click(DungeonPlayer& player, Creature const& citizen)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = citizen.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    for (unsigned step = 0; step < 60; ++step)
        player.Unit::Update(50);
}

void Enter(DungeonPlayer& player)
{
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.UpdateAreaQuestTasks(NarThalas, 0);
    Require(player.GetQuestStatus(Academy) == QUEST_STATUS_INCOMPLETE, "The native bonus objective did not start");
}

void Finish(DungeonPlayer& player, std::vector<ObjectGuid::LowType> const& enemies, bool petKill, uint32 expectedResources)
{
    auto const before = player.GetCurrency(OrderResources);
    std::unique_ptr<DungeonPet> pet;
    for (auto spawn : enemies)
    {
        auto const* data = sObjectMgr->GetCreatureData(spawn);
        Require(data, "Missing placed Naga from the test selection");
        MoveTo(player, *data);
        auto& naga = PlacedCreature(*player.GetMap(), spawn);
        if (petKill && !pet)
        {
            pet = std::make_unique<DungeonPet>(player, *player.GetMap());
            pet.get()->*Access(AcademyPetControl{}) = true;
            pet->DealDamage(&naga, uint32(naga.GetHealth()));
        }
        else
            player.DealDamage(&naga, uint32(naga.GetHealth()));
        Require(!naga.IsAlive(), "A real Naga survived the lethal hit");
        (player.*Access(AcademyKillQueue{})).Update(100);
        if (petKill && !player.GetQuestRewardStatus(Academy))
            Require(player.GetQuestObjectiveData(Academy, 91284) > 0, "The real pet kill did not credit its owner");
        if (player.GetQuestRewardStatus(Academy))
            break;
    }
    Require(player.GetQuestRewardStatus(Academy) && player.FindQuestSlot(Academy) == MAX_QUEST_LOG_SIZE,
        "The rescue and placed Naga kills did not reach native automatic reward");
    Require(player.GetCurrency(OrderResources) == before + expectedResources, "Unexpected Order Resources from the bonus reward");
    player.UpdateAreaQuestTasks(NarThalas, 0);
    Require(player.FindQuestSlot(Academy) == MAX_QUEST_LOG_SIZE && player.GetCurrency(OrderResources) == before + expectedResources,
        "A rewarded bonus objective restarted or paid twice");
}

void CheckRoute(uint8 race, bool baseline, std::vector<ObjectGuid::LowType> const& enemies)
{
    Map map(Legion, 331 + race, 0, DIFFICULTY_NONE);
    DungeonPlayer rescuer(map, race, 100 + race);
    auto const* data = sObjectMgr->GetCreatureData(RescueSpawn);
    Require(data, "Missing the original Bound Citizen placement");
    MoveTo(rescuer, *data);
    auto& citizen = PlacedCreature(map, RescueSpawn);
    Require(citizen.HasAura(Binding), "The placed Bound Citizen lost its native binding aura");
    if (!baseline)
    {
        Click(rescuer, citizen);
        Require(rescuer.GetSummonList(FreedCitizen)->empty() && citizen.HasAura(Binding), "Released a citizen without the quest");
    }
    Enter(rescuer);
    if (!baseline)
    {
        map.PlayerRelocation(&rescuer, data->posX + 16.f, data->posY, data->posZ, data->orientation);
        Click(rescuer, citizen);
        Require(rescuer.GetSummonList(FreedCitizen)->empty() && citizen.HasAura(Binding), "Released a citizen from outside interaction range");
        MoveTo(rescuer, *data);
    }
    if (baseline)
        Click(rescuer, citizen);
    else
    {
        DungeonPlayer companion(map, race, 200 + race);
        MoveTo(companion, *data);
        Enter(companion);
        Group party;
        rescuer.SetGroup(&party, 0);
        companion.SetGroup(&party, 0);
        Click(rescuer, citizen);
        auto const companionCredit = companion.GetQuestObjectiveData(Academy, BoundCitizen);
        companion.SetGroup(nullptr);
        rescuer.SetGroup(nullptr);
        Require(companionCredit == 1, "A nearby eligible party member did not share the rescue");
    }
    Require(rescuer.GetSummonList(FreedCitizen)->size() == 1, "The native click did not publish its freed citizen");
    if (baseline)
    {
        Require(rescuer.GetQuestObjectiveData(Academy, BoundCitizen) == 0 && citizen.HasAura(Binding),
            "The expected old missing rescue credit did not reproduce");
        Finish(rescuer, enemies, false, 0);
        std::cout << "EXPECTED COUNTERFACTUAL original release and reward gave no rescue credit or resources, race " << unsigned(race) << '\n';
        return;
    }
    Require(rescuer.GetQuestObjectiveData(Academy, BoundCitizen) == 1 && !citizen.HasAura(Binding) &&
        !citizen.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "The genuine release did not consume and credit the rescue");
    Click(rescuer, citizen);
    Require(rescuer.GetQuestObjectiveData(Academy, BoundCitizen) == 1 && rescuer.GetSummonList(FreedCitizen)->size() == 1,
        "The same Bound Citizen awarded a second rescue or summon");
    rescuer.UpdateAreaQuestTasks(0, NarThalas);
    rescuer.UpdateAreaQuestTasks(NarThalas, 0);
    Require(rescuer.GetQuestObjectiveData(Academy, BoundCitizen) == 1, "Leaving and reentering lost the rescue");
    Finish(rescuer, enemies, race == RACE_ORC, 200);
    std::cout << "PASS area admission, native release, duplicate denial, reentry and automatic reward, race " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
        Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        auto spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE map=1220 AND areaId=7366 AND id IN(88086,88087,91459) ORDER BY id,guid");
        Require(bool(spawns), "No genuine Naga placements to check");
        std::vector<ObjectGuid::LowType> enemies;
        do { enemies.push_back(spawns->Fetch()[0].GetUInt64()); } while (spawns->NextRow());
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE "
            "(map=1220 AND areaId=7366 AND id IN(88086,88087,91459)) OR guid=270360");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry=91449");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=91449");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=91449 AND source_type=0");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
            "(SourceTypeOrReferenceId=18 AND SourceGroup=91449) OR (SourceTypeOrReferenceId=22 AND SourceEntry=91449) "
            "OR (SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry=171)");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadPlayerInfo();
        sQuestDataStore->LoadQuests();
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatures();
        sObjectMgr->LoadCreatureTemplateAddons();
        sObjectMgr->LoadNPCSpellClickSpells();
        (LootTemplates_Reference.*Access(AcademyLootTable{}))();
        (LootTemplates_Creature.*Access(AcademyLootTable{}))();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
        sSmartScriptMgr->LoadSmartAIFromDB();
        sConditionMgr->LoadConditions();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{Legion, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("BROKEN_ACADEMY_BASELINE") != nullptr;
        CheckRoute(RACE_HUMAN, baseline, enemies);
        CheckRoute(RACE_ORC, baseline, enemies);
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
