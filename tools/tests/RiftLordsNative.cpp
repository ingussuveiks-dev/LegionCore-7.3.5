#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "InstanceScript.h"
#include "MapInstanced.h"
#include "TemporarySummon.h"
#include "CreatureTextMgr.h"
#include "PoolMgr.h"
#include "../../src/server/scripts/Kalimdor/CavernsOfTime/DarkPortal/dark_portal.h"

void AddSC_dark_portal();
void AddSC_instance_dark_portal();
void AddSC_boss_chrono_lord_deja();
void AddSC_boss_temporus();
void AddSC_boss_aeonus();

namespace
{
constexpr uint32 Outland = 530, BlackMorass = 269, Wanted = 11383;
constexpr uint32 Medivh = 15608, MedivhSpawn = 5438, Rift = 17838;

void LoadRiftLords()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(11383,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(11383,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(2543,5438)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(15608,17879,17880,17881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=11383");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=11383");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=269");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(17839,21104,17879,17880,17881)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Rift boss loot must load");
    Require((LootTemplates_Reference.*Access(LoadLootTableTag{}))() > 0, "Native loot references must load");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto const inactive = sQuestDataStore->GetCreatureQuestRelationBounds(24370);
    Require(inactive.first == inactive.second, "The bounty must be hidden until its daily pool selects it");
    auto row = WorldDatabase.Query("SELECT q.pool_entry,p.max_limit FROM pool_quest q JOIN pool_template p ON p.entry=q.pool_entry WHERE q.entry=11383");
    Require(row && row->Fetch()[0].GetUInt32() == 357 && row->Fetch()[1].GetUInt32() == 1,
        "Missing original Rift Lords pool and daily rotation limit");
    PoolGroup<Quest> rotation;
    rotation.SetPoolId(357);
    PoolObject selection(Wanted, 0.0f);
    rotation.AddEntry(selection, 1);
    ActivePoolData active;
    rotation.SpawnObject(active, 1, 1);
    Require(active.IsActiveObject<Quest>(Wanted), "The native pool must publish its selected bounty");
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_dark_portal();
    AddSC_instance_dark_portal();
    AddSC_boss_chrono_lord_deja();
    AddSC_boss_temporus();
    AddSC_boss_aeonus();
    sScriptMgr->SwapScriptContext(true);
}

void TransferPlayer(Player& player, Map& destination, Position const& position)
{
    player.CombatStopWithPets(true);
    player.CastStop();
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.Relocate(position);
    player.SetMap(&destination);
    destination.LoadGrid(position.GetPositionX(), position.GetPositionY());
    destination.AddToGrid(&player, Cell(Trinity::ComputeCellCoord(position.GetPositionX(), position.GetPositionY())));
    player.Unit::AddToWorld();
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
}

Creature* FindPortal(Creature& medivh)
{
    std::list<Creature*> portals;
    medivh.GetCreatureListWithEntryInGrid(portals, Rift, 250.0f);
    for (Creature* portal : portals)
        if (portal->IsAlive() && portal->ToTempSummon() && portal->ToTempSummon()->GetSummonerGUID() == medivh.GetGUID())
            return portal;
    return nullptr;
}

void CheckRiftLords()
{
    Map outland(Outland, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(BlackMorass, 300);
    InstanceMap dungeon(BlackMorass, 300, 1138301, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    auto* instance = dungeon.GetInstanceScript();
    Require(instance != nullptr, "The original Black Morass instance script must load");
    auto const* placement = sObjectMgr->GetCreatureData(MedivhSpawn);
    Require(placement && placement->id == Medivh && placement->mapid == BlackMorass, "Missing original Medivh placement");
    dungeon.LoadGrid(placement->posX, placement->posY);
    auto* medivh = dungeon.GetCreature(instance->GetGuidData(DATA_MEDIVH));
    Require(medivh && medivh->GetDBTableGUIDLow() == MedivhSpawn, "Instance must register the actual placed Medivh");

    auto& giver = PlacedCreature(outland, 24370, 2543);
    LootPlayer player(Session(), outland, 11383001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(67);
    Accept(player, giver, Wanted);
    Require(player.GetQuestStatus(Wanted) == QUEST_STATUS_NONE, "The native bounty must reject a below-level player");
    player.SetLevel(68);
    Accept(player, giver, Wanted);
    Require(player.GetQuestStatus(Wanted) == QUEST_STATUS_INCOMPLETE, "The original bounty contact must accept an eligible player");
    TransferPlayer(player, dungeon, medivh->GetNearPosition(1.0f, 0.0f));
    medivh->AI()->MoveInLineOfSight_Safe(&player);
    Require(instance->GetData(TYPE_MEDIVH) == IN_PROGRESS && instance->GetData(DATA_PORTAL_COUNT) == 0,
        "Proximity to the actual Medivh must start the original delayed portal encounter");

    std::srand(4);
    uint32 killedLords = 0, killedKeepers = 0;
    for (uint32 wave = 1; killedLords < 4 && wave <= 11; ++wave)
    {
        instance->Update(wave == 1 || wave == 7 ? 15000 : 5000);
        Require(instance->GetData(DATA_PORTAL_COUNT) == wave, "The next portal must open after the actual fight and native delay");
        auto* portal = FindPortal(*medivh);
        Require(portal != nullptr, "The native instance must summon a living Rift");
        Creature* boss = nullptr;
        for (uint32 elapsed = 0; elapsed < 4000 && !boss; elapsed += 100)
        {
            portal->Update(100);
            for (auto const& guid : portal->GetChannelObjects())
                if (auto* creature = dungeon.GetCreature(guid))
                    if (auto* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == portal->GetGUID())
                        boss = creature;
        }
        Require(boss && boss->IsAlive() && portal->IsAlive(), "The actual Rift must channel on the original living boss");
        uint32 const entry = boss->GetEntry();
        Require(entry == C_RLORD || entry == C_RKEEP || (wave == 6 && entry == C_DEJA), "Unexpected Rift boss");
        MovePlayer(player, *boss);
        if (entry == C_RLORD && !killedLords)
        {
            ResearchPet pet(player, dungeon);
            pet.setFaction(player.getFaction());
            pet.DealDamage(boss, std::max(boss->GetHealth(), boss->GetHealth(&pet)));
        }
        else
            player.DealDamage(boss, std::max(boss->GetHealth(), boss->GetHealth(&player)));
        Tick(player, 150);
        Require(!boss->IsAlive(), "The actual Rift boss must die before its portal closes");
        killedLords += entry == C_RLORD;
        killedKeepers += entry == C_RKEEP;
        Require(player.GetQuestObjectiveData(Wanted, C_RLORD) == killedLords,
            "Only a genuine Rift Lord death may increment the daily objective");
        for (uint32 elapsed = 0; elapsed < 4000 && portal->IsAlive(); elapsed += 100)
            portal->Update(100);
        Require(!portal->IsAlive(), "The native Rift channel must close after the actual boss death");
        std::cout << "CASE Black Morass wave=" << wave << " boss=" << entry << " lords=" << killedLords << '\n';
    }
    Require(killedLords == 4 && killedKeepers > 0 && player.GetQuestStatus(Wanted) == QUEST_STATUS_COMPLETE,
        "The daily must require four real Rift Lords and ignore Rift Keepers");
    TransferPlayer(player, outland, giver.GetNearPosition(1.0f, 0.0f));
    ChooseReward(player, giver, Wanted);
    Require(player.IsQuestDailyRewarded(Wanted), "The original contact must take the completed Rift bounty");
    Accept(player, giver, Wanted);
    Require(player.GetQuestStatus(Wanted) != QUEST_STATUS_INCOMPLETE, "The same daily cannot be taken again that day");
    std::cout << "PASS 11383 real Medivh portal waves, Rift Lord pet and player credit, Rift Keeper exclusion and daily reward\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Black Morass databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool did not open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements did not prepare");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool did not open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements did not prepare");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Outland,{}},{BlackMorass,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Outland,{}},{BlackMorass,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        LoadRiftLords();
        CheckRiftLords();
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
