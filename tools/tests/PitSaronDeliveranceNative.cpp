#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "MiscPackets.h"
#include "ScriptSystem.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "../../src/server/scripts/Northrend/FrozenHalls/PitOfSaron/pit_of_saron.h"

void AddSC_instance_pit_of_saron();
void AddSC_boss_garfrost();
void AddSC_boss_ick();
void AddSC_boss_tyrannus();

#ifdef NATIVE_PIT_SARON_DELIVERANCE_BASELINE
#include "OriginalPitTyrannus.cpp"
#endif

struct PitMoveQueueTag { using Type = void (Map::*)(); friend Type Access(PitMoveQueueTag); };
template struct FixtureAccess<PitMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;
struct PitRemoveQueueTag { using Type = void (Map::*)(); friend Type Access(PitRemoveQueueTag); };
template struct FixtureAccess<PitRemoveQueueTag, &Map::RemoveAllObjectsInRemoveList>;

namespace
{
constexpr uint32 MapId = 658, Arena = 5633;

void LoadPit()
{
    constexpr char ids[] = "24498,24507,24682,24683,24710,24711,24712,24713,30052";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(%s)", table, table, ids).c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(%s)", ids).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID IN(24682,24683)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=658 AND id IN(36494,36476,36477,36661,36990,37591,37592)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=658");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36494,36476,36477,36658,36661,37580,37581,38188,38189)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24710,24711,24712,24713)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(24710,24711,24712,24713)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=658");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE creditEntry IN(36494,36476,36658)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(36494,36476,36658,36661)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(36476,36661,36794)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura IN(36476,36661,36794)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_texts AS SELECT * FROM legion_world.script_texts WHERE entry BETWEEN -1658199 AND -1658000");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry IN(5578,5633)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadInstanceEncounters();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sCreatureTextMgr->LoadCreatureTexts();
    sScriptSystemMgr->LoadScriptTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Pit of Saron boss loot did not load");
    Require((LootTemplates_Reference.*Access(LoadLootTableTag{}))() > 0, "Original loot references did not load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_pit_of_saron();
    AddSC_boss_garfrost();
    AddSC_boss_ick();
    AddSC_boss_tyrannus();
    sScriptMgr->SwapScriptContext(true);
}

Creature& LoadPitBoss(InstanceMap& dungeon, InstanceScript& instance, uint32 spawn, uint32 data)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == MapId, "Missing original Pit of Saron creature spawn");
    dungeon.LoadGrid(placement->posX, placement->posY);
    auto* creature = dungeon.GetCreature(instance.GetGuidData(data));
    Require(creature && creature->GetDBTableGUIDLow() == spawn, "The native instance must register the actual placed boss");
    return *creature;
}

void CheckDeliverance(Races race, Difficulty difficulty, bool original)
{
    bool const horde = race == RACE_ORC;
    uint32 const quest = horde ? 24712 : 24710;
    uint32 const prerequisite = horde ? 24507 : 24498;
    uint32 const giver = horde ? NPC_GORKUN_IRONSKULL_1 : NPC_MARTIN_VICTUS_1;
    uint32 const receiver = horde ? NPC_SYLVANAS_PART2 : NPC_JAINA_PART2;
    MapInstanced parent(MapId, 300);
    InstanceMap dungeon(MapId, 300, 2471000 + unsigned(race), difficulty, &parent);
    dungeon.CreateInstanceData(nullptr);
    auto* instance = dungeon.GetInstanceScript();
    Require(instance != nullptr, "The original Pit of Saron instance must load");
    Require(sInstanceSaveMgr->AddInstanceSave(MapId, dungeon.GetInstanceId(), difficulty, 0, {}, 0, true, true) != nullptr,
        "The native map must have a private save for normal heroic binding");
    LootPlayer player(Session(), dungeon, 49 + unsigned(race), Position(440.0f, 213.0f, 528.7f));
    struct UnbindAtExit
    {
        Player& PlayerToUnbind;
        Difficulty Mode;
        ~UnbindAtExit() { PlayerToUnbind.UnbindInstance(MapId, Mode, true); }
    } unbind{player, difficulty};
    InitializePlayer(player, race);
    player.SetLevel(difficulty == DIFFICULTY_HEROIC ? 80 : 78);
    instance->OnPlayerEnter(&player);
    Require(instance->GetData(DATA_TEAM_IN_INSTANCE) == player.GetTeam(), "The real instance must retain the first player's faction");
    auto finishBoss = [&](Creature& boss)
    {
        MovePlayer(player, boss);
        boss.AI()->AttackStart(&player);
        player.DealDamage(&boss, std::max(boss.GetHealth(), boss.GetHealth(&player)));
        Tick(player, 150);
        Require(!boss.IsAlive(), "The living prerequisite boss must actually die");
    };

    auto& garfrost = LoadPitBoss(dungeon, *instance, 132660, DATA_GARFROST);
    finishBoss(garfrost);
    Require(instance->GetBossState(DATA_GARFROST) == DONE, "The real Garfrost death must advance the instance");
    auto* contact = garfrost.FindNearestCreature(giver, 140.0f, true);
    Require(contact && contact->ToTempSummon() && contact->ToTempSummon()->GetSummonerGUID() == garfrost.GetGUID(),
        "The correct faction's quest contact must be created by the original Garfrost death");
    Accept(player, *contact, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "The original Path to the Citadel prerequisite must be enforced");
    player.SetRewardedQuest(prerequisite);
    Accept(player, *contact, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The correct faction contact must accept Deliverance");
    auto& ick = LoadPitBoss(dungeon, *instance, 132693, DATA_ICK);
    std::list<Creature*> riders;
    ick.GetCreatureListWithEntryInGrid(riders, 36477, 12.0f);
    for (Creature* rider : riders)
        rider->Update(500);
    finishBoss(ick);
    Require(instance->GetBossState(DATA_ICK) == DONE && !player.GetQuestObjectiveData(quest, NPC_TYRANNUS),
        "Ick's death must open the route without granting Tyrannus credit");

    auto& rimefang = LoadPitBoss(dungeon, *instance, 132759, DATA_RIMEFANG);
    auto* tyrannus = dungeon.GetCreature(instance->GetGuidData(DATA_TYRANNUS));
    Require(tyrannus && tyrannus->ToTempSummon() && tyrannus->ToTempSummon()->GetSummonerGUID() == rimefang.GetGUID(),
        "Tyrannus must be summoned by the real placed Rimefang");
    auto* vehicle = rimefang.GetVehicleKit();
    Require(vehicle != nullptr, "The original Rimefang vehicle must exist");
    tyrannus->Update(500);
    Require(vehicle->GetPassenger(0) == tyrannus && tyrannus->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "The native Tyrannus must be protected while riding in seat zero");
    auto const* trigger = sAreaTriggerStore.LookupEntry(Arena);
    Require(trigger && trigger->ContinentID == MapId, "Missing original Tyrannus arena trigger");
    auto start = [&]
    {
        dungeon.PlayerRelocation(&player, trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z, 0.0f);
        WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
        packet.Entered = true;
        packet.AreaTriggerID = Arena;
        player.GetSession()->HandleAreaTrigger(packet);
        Require(instance->GetBossState(DATA_TYRANNUS) == IN_PROGRESS, "The native arena trigger must start Tyrannus's intro");
        for (uint32 elapsed = 0; elapsed < 40000 && (vehicle->GetPassenger(0) || tyrannus->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE)); elapsed += 100)
        {
            tyrannus->Update(100);
            rimefang.Update(100);
            (dungeon.*Access(PitMoveQueueTag{}))();
            Tick(player, 100);
        }
        Require(!vehicle->GetPassenger(0) && !tyrannus->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && tyrannus->IsAlive(),
            "The actual intro must dismount and expose the same Tyrannus for combat");
    };
    start();
    if (horde)
    {
        player.CombatStopWithPets(true);
        MovePlayer(player, garfrost);
        ObjectGuid const abandoned = tyrannus->GetGUID();
        tyrannus->AI()->EnterEvadeMode();
        for (uint32 elapsed = 0; elapsed < 15000 && !vehicle->GetPassenger(0); elapsed += 100)
        {
            rimefang.Update(100);
            (dungeon.*Access(PitMoveQueueTag{}))();
            if (auto* candidate = dungeon.GetCreature(instance->GetGuidData(DATA_TYRANNUS)); candidate && !candidate->IsDespawn())
                candidate->Update(100);
            (dungeon.*Access(PitRemoveQueueTag{}))();
        }
        tyrannus = dungeon.GetCreature(instance->GetGuidData(DATA_TYRANNUS));
        std::cout << "CASE Tyrannus reset state=" << instance->GetBossState(DATA_TYRANNUS) << " mounted=" << bool(vehicle->GetPassenger(0))
                  << " live replacement=" << bool(tyrannus) << '\n';
        if (original)
        {
            Require(!vehicle->GetPassenger(0) && !tyrannus && !player.GetQuestObjectiveData(quest, NPC_TYRANNUS),
                "The older native reset must reproduce the loss of Tyrannus after evade");
            std::cout << "EXPECTED_BROKEN 24712 native Tyrannus evade despawns the boss and leaves Rimefang without its rider\n";
            return;
        }
        Require(tyrannus && tyrannus->GetGUID() != abandoned && vehicle->GetPassenger(0) == tyrannus &&
            instance->GetBossState(DATA_TYRANNUS) == NOT_STARTED && !player.GetQuestObjectiveData(quest, NPC_TYRANNUS),
            "The real reset must restore a fresh protected Tyrannus without credit");
        start();
        MovePlayer(player, *tyrannus);
        ResearchPet pet(player, dungeon);
        pet.setFaction(player.getFaction());
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The final blow must resolve its legitimate owner");
        pet.DealDamage(tyrannus, std::max(tyrannus->GetHealth(), tyrannus->GetHealth(&pet)));
        Tick(player, 150);
    }
    else
        finishBoss(*tyrannus);
    Require(!tyrannus->IsAlive() && instance->GetBossState(DATA_TYRANNUS) == DONE && player.GetQuestObjectiveData(quest, NPC_TYRANNUS) == 1,
        "Only Tyrannus's actual death may finish Deliverance and the encounter");
    auto* leader = tyrannus->FindNearestCreature(receiver, 130.0f, true);
    Require(leader && leader->ToTempSummon() && leader->ToTempSummon()->GetSummonerGUID() == tyrannus->GetGUID(),
        "The authentic final death must summon the matching faction leader");
    Reward(player, *leader, quest);
    Accept(player, *leader, horde ? 24713 : 24711);
    Require(player.GetQuestStatus(horde ? 24713 : 24711) != QUEST_STATUS_NONE, "The real reward must unlock the faction's Frostmourne quest");
    std::cout << "PASS " << quest << " real faction contact, Rimefang intro, Tyrannus death and faction reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    bool loginOpen = false, charOpen = false;
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Pit of Saron databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool did not open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements did not prepare");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool did not open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements did not prepare");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        LoadPit();
        bool const original = sConfigMgr->GetBoolDefault("NativePitSaronDeliverance.Original", false);
        CheckDeliverance(RACE_HUMAN, DIFFICULTY_NORMAL, original);
        CheckDeliverance(RACE_ORC, DIFFICULTY_HEROIC, original);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
