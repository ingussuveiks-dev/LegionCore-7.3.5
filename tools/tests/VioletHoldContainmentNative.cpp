#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "CreatureTextMgr.h"
#include "GossipDef.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "NPCPackets.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "../../src/server/scripts/Northrend/VioletHold/violet_hold.h"

void AddSC_instance_violet_hold();
void AddSC_violet_hold();
void AddSC_boss_cyanigosa();
void AddSC_boss_erekem();
void AddSC_boss_ichoron();
void AddSC_boss_lavanthor();
void AddSC_boss_moragg();
void AddSC_boss_xevozz();
void AddSC_boss_zuramat();

#ifdef NATIVE_VIOLET_HOLD_BASELINE
#include "OriginalVioletHold.cpp"
#endif

struct VioletHoldMoveQueueTag { using Type = void (Map::*)(); friend Type Access(VioletHoldMoveQueueTag); };
template struct FixtureAccess<VioletHoldMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;

namespace
{
constexpr uint32 MapId = 608, KeyQuest = 29829, Containment = 29830;
constexpr uint32 WaveEnemies[] = {30660,30695,30661,30961,30662,30962,30663,30918,30664,30963,30666,30667,30668,32191};
constexpr uint32 CellBosses[] = {0, DATA_MORAGG, DATA_EREKEM, DATA_ICHORON, DATA_LAVANTHOR, DATA_XEVOZZ, DATA_ZURAMAT};

void LoadVioletHold()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(29829,29830,29861,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_request_items AS SELECT * FROM legion_world.quest_request_items WHERE ID IN(29829,29830,29861)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(29829,29830,29861,30052)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=29861");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=608 AND id IN(29266,29312,29313,29314,29315,29316,29395,30658,30659)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=608");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(29266,29312,29313,29314,29315,29316,30658,31134)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=29830");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(29829,29830)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=608");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE creditEntry IN(29266,29312,29313,29314,29315,29316,31134,36494)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(29266,29312,29313,29314,29315,29316,30660,30695,30661,30961,30662,30962,30663,30918,30664,30963,30666,30667,30668,31134,32191)");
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
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original cell and guardian loot did not load");
    Require((LootTemplates_Reference.*Access(LoadLootTableTag{}))() > 0, "Original loot references did not load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_violet_hold();
    AddSC_instance_violet_hold();
    AddSC_boss_cyanigosa();
    AddSC_boss_erekem();
    AddSC_boss_ichoron();
    AddSC_boss_lavanthor();
    AddSC_boss_moragg();
    AddSC_boss_xevozz();
    AddSC_boss_zuramat();
    sScriptMgr->SwapScriptContext(true);
}

void OpenSinclari(LootPlayer& player, Creature& sinclari)
{
    MovePlayer(player, sinclari);
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = sinclari.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckContainment(bool original)
{
    MapInstanced parent(MapId, 300);
    InstanceMap dungeon(MapId, 300, 2983001, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    auto* instance = dungeon.GetInstanceScript();
    Require(instance != nullptr, "The original Violet Hold instance must load");
    auto const* placement = sObjectMgr->GetCreatureData(48163);
    Require(placement && placement->id == CREATURE_SINCLARI, "Missing original Sinclari placement");
    LootPlayer player(Session(), dungeon, 41, Position(placement->posX, placement->posY, placement->posZ, placement->orientation));
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    auto* sinclari = dungeon.GetCreature(instance->GetGuidData(DATA_SINCLARI));
    Require(sinclari && sinclari->GetDBTableGUIDLow() == 48163 && sinclari->isQuestGiver(), "The actual Sinclari must have the original quest flag");
    auto& questMenu = player.PlayerTalkClass->GetQuestMenu();
    auto& gossip = player.PlayerTalkClass->GetGossipMenu();
    OpenSinclari(player, *sinclari);
    Require(!questMenu.HasItem(Containment) && gossip.GetMenuItemCount() == 2, "Containment must require Discretion is Key and retain instance gossip");
    player.SetRewardedQuest(KeyQuest);
    OpenSinclari(player, *sinclari);
    if (original)
    {
        Require(sinclari->hasQuest(Containment) && !questMenu.HasItem(Containment), "The old custom Sinclari menu must hide the legitimate quest offer");
        std::cout << "EXPECTED_BROKEN 29830 original Sinclari menu hides the quest despite genuine eligibility\n";
    }
    else
        Require(questMenu.HasItem(Containment) && gossip.GetMenuItemCount() == 2, "The ordinary quest must appear alongside both original gossip options");
    Accept(player, *sinclari, Containment);
    Require(player.GetQuestStatus(Containment) == QUEST_STATUS_INCOMPLETE, "Sinclari's real offer must be accepted");

    OpenSinclari(player, *sinclari);
    WorldPackets::NPC::GossipSelectOption start{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    start.GossipUnit = sinclari->GetGUID();
    start.GossipID = gossip.GetMenuId();
    start.GossipIndex = 1;
    player.GetSession()->HandleGossipSelectOption(start);
    Require(instance->GetData(DATA_MAIN_EVENT_PHASE) == SPECIAL, "The original gossip must start the native Violet Hold intro");
    auto updates = [&](Creature* actor)
    {
        if (actor && actor->IsInWorld() && !actor->IsDespawn())
            actor->Update(100);
        (dungeon.*Access(VioletHoldMoveQueueTag{}))();
        Tick(player, 100);
        instance->Update(100);
    };
    for (uint32 elapsed = 0; elapsed < 30000 && instance->GetData(DATA_MAIN_EVENT_PHASE) != IN_PROGRESS; elapsed += 100)
        updates(sinclari);
    Require(instance->GetData(DATA_MAIN_EVENT_PHASE) == IN_PROGRESS, "The real guard departure must start the first native wave");

    uint32 guardianWaves = 0;
    ObjectGuid previousSaboteur;
    for (uint32 wave = 1; wave < 18; ++wave)
    {
        Require(instance->GetData(DATA_WAVE_COUNT) == wave, "Violet Hold wave changed without its actual completion");
        bool const cell = wave == 6 || wave == 12;
        Creature* actor = nullptr;
        auto findActor = [&]() -> Creature*
        {
            if (cell)
            {
                if (!instance->GetData(wave == 6 ? DATA_FIRST_BOSS : DATA_SECOND_BOSS))
                    return nullptr;
                std::list<Creature*> saboteurs;
                sinclari->GetCreatureListWithEntryInGrid(saboteurs, CREATURE_SABOTEOUR, 180.0f);
                for (Creature* saboteur : saboteurs)
                    if (saboteur->IsAlive() && !saboteur->IsDespawn() && saboteur->GetGUID() != previousSaboteur)
                        return saboteur;
                return nullptr;
            }
            Creature* portal = dungeon.GetCreature(instance->GetGuidData(DATA_TELEPORTATION_PORTAL));
            return portal && portal->IsAlive() ? portal : nullptr;
        };
        for (uint32 elapsed = 0; elapsed < 65000 && !(actor = findActor()); elapsed += 100)
            updates(sinclari);
        Require(actor != nullptr, "The actual wave must summon its portal or saboteur");
        if (cell)
        {
            previousSaboteur = actor->GetGUID();
            uint32 const choice = instance->GetData(wave == 6 ? DATA_FIRST_BOSS : DATA_SECOND_BOSS);
            Require(choice > 0 && choice < std::size(CellBosses), "Missing original random cell boss");
            Creature* boss = dungeon.GetCreature(instance->GetGuidData(CellBosses[choice]));
            Require(boss && boss->IsAlive(), "The authentic placed cell boss must exist");
            for (uint32 elapsed = 0; elapsed < 45000 && boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE); elapsed += 100)
                updates(actor);
            Require(!boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE), "The own saboteur must release the correct cell boss");
            MovePlayer(player, *boss);
            player.DealDamage(boss, std::max(boss->GetHealth(), boss->GetHealth(&player)));
            Tick(player, 150);
            Require(!boss->IsAlive() && instance->GetData(DATA_WAVE_COUNT) == wave + 1, "The native cell boss's death must advance exactly one wave");
        }
        else
        {
            uint32 kills = 0;
            bool guardianDied = false;
            for (uint32 elapsed = 0; elapsed < 45000 && instance->GetData(DATA_WAVE_COUNT) == wave; elapsed += 100)
            {
                updates(actor);
                for (uint32 entry : WaveEnemies)
                {
                    std::list<Creature*> targets;
                    actor->GetCreatureListWithEntryInGrid(targets, entry, 20.0f);
                    for (Creature* target : targets)
                        if (auto* summon = target->ToTempSummon(); target->IsAlive() && summon && summon->GetSummonerGUID() == actor->GetGUID())
                        {
                            MovePlayer(player, *target);
                            player.DealDamage(target, std::max(target->GetHealth(), target->GetHealth(&player)));
                            kills += !target->IsAlive();
                            guardianDied |= !target->IsAlive() && (entry == CREATURE_PORTAL_GUARDIAN || entry == CREATURE_PORTAL_KEEPER);
                        }
                }
            }
            std::cout << "CASE Violet Hold portal=" << actor->GetGUIDLow() << " wave=" << wave << " killed=" << kills
                      << " next=" << instance->GetData(DATA_WAVE_COUNT) << " phase=" << instance->GetData(DATA_MAIN_EVENT_PHASE)
                      << " channel=" << actor->IsNonMeleeSpellCast(false) << " alive=" << actor->IsAlive() << '\n';
            if (original && guardianDied && instance->GetData(DATA_WAVE_COUNT) == wave)
            {
                Require(actor->IsAlive() && actor->IsNonMeleeSpellCast(false), "The old Guardian portal must remain open with its channel after the actual death");
                std::cout << "EXPECTED_BROKEN 29830 original Guardian or Keeper death fails to close its native portal\n";
                return;
            }
            Require(kills && instance->GetData(DATA_WAVE_COUNT) == wave + 1, "Each original wave must close after the actual summoned opponents die");
            guardianWaves += guardianDied;
        }
        Require(!player.GetQuestObjectiveData(Containment, CREATURE_CYANIGOSA), "No earlier native wave may credit Cyanigosa");
        std::cout << "CASE Violet Hold wave=" << wave << " advanced by its actual opponents\n";
    }
    Require(!original && guardianWaves, "The run must verify at least one actual Guardian or Keeper portal");
    Creature* cyanigosa = nullptr;
    for (uint32 elapsed = 0; elapsed < 35000; elapsed += 100)
    {
        cyanigosa = dungeon.GetCreature(instance->GetGuidData(DATA_CYANIGOSA));
        if (cyanigosa && !cyanigosa->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && cyanigosa->HasAura(58668))
            break;
        updates(cyanigosa);
    }
    Require(cyanigosa && cyanigosa->IsAlive() && !cyanigosa->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && cyanigosa->HasAura(58668),
        "Native wave 18 must summon and transform the actual Cyanigosa before combat");
    MovePlayer(player, *cyanigosa);
    {
        ResearchPet pet(player, dungeon);
        pet.setFaction(player.getFaction());
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The final blow must resolve its legitimate owner");
        pet.DealDamage(cyanigosa, std::max(cyanigosa->GetHealth(), cyanigosa->GetHealth(&pet)));
    }
    Tick(player, 150);
    Require(!cyanigosa->IsAlive() && instance->GetData(DATA_MAIN_EVENT_PHASE) == DONE &&
        player.GetQuestObjectiveData(Containment, CREATURE_CYANIGOSA) == 1, "Only Cyanigosa's actual death must complete Containment");
    OpenSinclari(player, *sinclari);
    Require(questMenu.HasItem(Containment), "Sinclari must advertise the completed quest after the main event");
    Reward(player, *sinclari, Containment);
    std::cout << "PASS 29830 original Sinclari quest offer, all 18 waves, pet kill and original reward\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Violet Hold fixture databases");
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
        LoadVioletHold();
        CheckContainment(sConfigMgr->GetBoolDefault("NativeVioletHoldContainment.Original", false));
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
