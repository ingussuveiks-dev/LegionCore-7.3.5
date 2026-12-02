#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "CreatureTextMgr.h"
#include "GossipDef.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "NPCPackets.h"
#include "ScriptSystem.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "../../src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep/old_hillsbrad.h"

void AddSC_instance_old_hillsbrad();
void AddSC_old_hillsbrad();
void AddSC_boss_lieutenant_drake();
void AddSC_boss_captain_skarloc();
void AddSC_boss_epoch_hunter();

#ifdef NATIVE_OLD_HILLSBRAD_BASELINE
#include "Original_boss_leutenant_drake.cpp"
#include "Original_instance_old_hillsbrad.cpp"
#include "Original_old_hillsbrad.cpp"
#endif

#ifdef NATIVE_THRALL_ESCAPE_BASELINE
#include "Original_old_hillsbrad.cpp"
#include "Original_instance_old_hillsbrad.cpp"
namespace OriginalSkarloc
{
#include "Original_boss_captain_skarloc.cpp"
}
namespace OriginalEpoch
{
#include "Original_boss_epoch_hunter.cpp"
}
void AddSC_boss_captain_skarloc() { OriginalSkarloc::AddSC_boss_captain_skarloc(); }
void AddSC_boss_epoch_hunter() { OriginalEpoch::AddSC_boss_epoch_hunter(); }
#endif

struct DurnholdeMoveQueueTag { using Type = void (Map::*)(); friend Type Access(DurnholdeMoveQueueTag); };
template struct FixtureAccess<DurnholdeMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;

namespace
{
constexpr uint32 MapId = 560, Diversion = 29598, Escape = 29599, Bomb = 25853, Barrel = 182589;

void LoadDiversion()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10282,29598,29599,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(10282,29598,29599,30052)");
    // The test represents characters who have already reached Old Hillsbrad.
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=10282");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=560 AND id IN(17862,17876,18096,18723,18887)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=560 AND id=182589");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(17848,17876,18723,18887)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(29598,29599)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(29598,29599)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=560");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_waypoint AS SELECT * FROM legion_world.script_waypoint WHERE entry IN(17876,18887)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_texts AS SELECT * FROM legion_world.script_texts WHERE entry BETWEEN -1560099 AND -1560000");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(17848,17862,18096,18764,17820,17833,17860,17814,17815,18092,18093,18094,23175,23179,23177,23176,23180,23178)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sCreatureTextMgr->LoadCreatureTexts();
    sScriptSystemMgr->LoadScriptWaypoints();
    sScriptSystemMgr->LoadScriptTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original escort combat loot did not load");
    Require((LootTemplates_Reference.*Access(LoadLootTableTag{}))() > 0, "Original loot references did not load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_old_hillsbrad();
    AddSC_old_hillsbrad();
    AddSC_boss_lieutenant_drake();
    AddSC_boss_captain_skarloc();
    AddSC_boss_epoch_hunter();
    sScriptMgr->SwapScriptContext(true);
}

void UseBarrel(LootPlayer& player, GameObject& barrel)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = barrel.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    Tick(player, 200);
}

void SelectEscortMenu(LootPlayer& player, Creature& actor, bool open)
{
    MovePlayer(player, actor);
    if (open)
    {
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = actor.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(hello);
    }
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetItem(0) != nullptr, "Missing original escort gossip option");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckEscape(LootPlayer& player, Creature& thrall, InstanceScript& instance, bool original)
{
    Map& dungeon = *thrall.GetMap();
    auto* escort = dynamic_cast<npc_escortAI*>(thrall.AI());
    Require(escort != nullptr, "Thrall must use his original escort movement controller");
    Require(sScriptSystemMgr->GetPointMoveList(thrall.GetEntry()).size() == 109, "Missing original Thrall escort waypoints");
    if (!original)
        Require(!sObjectMgr->GetCreatureData(146738608) && !sObjectMgr->GetCreatureData(146738943),
            "The two former duplicate static bosses must not load before the escort summons its authentic opponents");
    SelectEscortMenu(player, thrall, true);
    Require(escort->HasEscortState(STATE_ESCORT_ESCORTING) && instance.GetData(TYPE_THRALL_PART1) == IN_PROGRESS,
        "Original Thrall gossip must start the actual escort");

    constexpr uint32 Guards[] = {18764,17820,17833,17860,17814,17815,18092,18093,18094,23175,23179,23177,23176,23180,23178};
    auto advance = [&](uint32 duration, auto finished)
    {
        for (uint32 elapsed = 0; elapsed < duration && !finished(); elapsed += 100)
        {
            thrall.Update(100);
            (dungeon.*Access(DurnholdeMoveQueueTag{}))();
            if (elapsed % 500 == 0)
            {
                MovePlayer(player, thrall);
                for (uint32 entry : Guards)
                {
                    std::list<Creature*> guards;
                    thrall.GetCreatureListWithEntryInGrid(guards, entry, 40.0f);
                    for (Creature* guard : guards)
                        if (auto* summon = guard->ToTempSummon(); guard->IsAlive() && summon && summon->GetSummonerGUID() == thrall.GetGUID())
                            player.DealDamage(guard, std::max(guard->GetHealth(), guard->GetHealth(&player)));
                }
            }
            Tick(player, 100);
        }
        if (!finished())
            std::cout << "CASE Thrall pos=" << thrall.GetPositionX() << ',' << thrall.GetPositionY() << ',' << thrall.GetPositionZ()
                      << " victim=" << (thrall.getVictim() ? thrall.getVictim()->GetEntry() : 0)
                      << " paused=" << escort->HasEscortState(STATE_ESCORT_PAUSED) << '\n';
        return finished();
    };
    Require(advance(220000, [&] { return escort->HasEscortState(STATE_ESCORT_PAUSED); }), "Thrall must reach the native Skarloc checkpoint");
    auto* skarloc = thrall.FindNearestCreature(17862, 70.0f, true);
    Require(skarloc && skarloc->ToTempSummon() && skarloc->ToTempSummon()->GetSummonerGUID() == thrall.GetGUID(),
        "The escort must summon its own Skarloc at the first checkpoint");
    Require(instance.GetData(TYPE_THRALL_PART1) == IN_PROGRESS && !player.GetQuestObjectiveData(Escape, 20156),
        "A living Skarloc must not complete the first stage");
    MovePlayer(player, *skarloc);
    player.DealDamage(skarloc, std::max(skarloc->GetHealth(), skarloc->GetHealth(&player)));
    Require(!skarloc->IsAlive() && instance.GetData(TYPE_THRALL_PART1) == DONE, "The genuine Skarloc death must enable the next escort leg");
    SelectEscortMenu(player, thrall, true);
    SelectEscortMenu(player, thrall, false);
    Require(advance(250000, [&] { return instance.GetData(TYPE_THRALL_PART2) == DONE; }), "Thrall must finish the actual mounted movement leg");
    SelectEscortMenu(player, thrall, true);
    Require(advance(330000, [&] { return instance.GetData(TYPE_THRALL_PART3) == DONE; }), "Thrall must reach Taretha through the native village route");
    auto* taretha = dungeon.GetCreature(instance.GetGuidData(DATA_TARETHA));
    Require(taretha && taretha->GetDBTableGUIDLow() == 35340, "The native village route must reach the original Taretha");
    SelectEscortMenu(player, *taretha, true);
    SelectEscortMenu(player, *taretha, false);
    auto* epoch = dungeon.GetCreature(instance.GetGuidData(DATA_EPOCH));
    Require(epoch && epoch->IsAlive() && epoch->GetEntry() == 18096, "Taretha's native conversation must expose the living Epoch Hunter");
    auto reachedCredit = [&] { return player.GetQuestObjectiveData(Escape, 20156) > 0; };
    if (original)
    {
        Require(advance(120000, reachedCredit) && epoch->IsAlive(), "The original route must reproduce quest credit with Epoch alive");
        std::cout << "EXPECTED_BROKEN 29599 native escort credits Escape from Durnholde before the actual Epoch death\n";
        return;
    }
    Require(advance(90000, [&] { return escort->HasEscortState(STATE_ESCORT_PAUSED); }), "Thrall must pause for the living Epoch Hunter");
    Require(!reachedCredit() && epoch->IsAlive() && instance.GetData(TYPE_THRALL_PART4) == IN_PROGRESS,
        "The living Epoch Hunter may not award any escape credit");
    MovePlayer(player, *epoch);
    {
        ResearchPet pet(player, dungeon);
        pet.setFaction(player.getFaction());
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The final blow must resolve its legitimate owner");
        pet.DealDamage(epoch, std::max(epoch->GetHealth(), epoch->GetHealth(&pet)));
    }
    Require(!epoch->IsAlive() && instance.GetData(TYPE_THRALL_PART4) == DONE, "The actual pet kill must mark Epoch dead");
    Require(advance(120000, reachedCredit), "Thrall must actually reach the native escape endpoint after Epoch dies");
    auto* receiver = thrall.FindNearestCreature(18723, 80.0f, true);
    Require(receiver && receiver->ToTempSummon() && receiver->ToTempSummon()->GetSummonerGUID() == thrall.GetGUID(),
        "The completed escape must summon the original Erozion turn-in actor");
    Reward(player, *receiver, Escape);
    std::cout << "PASS 29599 original Thrall route, Skarloc and Epoch deaths, Taretha interaction and summoned Erozion reward\n";
}

void CheckDiversion(bool original, bool escort, bool originalEscort)
{
    MapInstanced parent(MapId, 300);
    InstanceMap dungeon(MapId, 300, 2959801, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    auto* instance = dungeon.GetInstanceScript();
    Require(instance != nullptr, "The original Old Hillsbrad instance script must load");
    auto const* placement = sObjectMgr->GetCreatureData(34815);
    Require(placement && placement->id == 18723, "The original Erozion must be placed at the entrance");
    LootPlayer player(Session(), dungeon, 35, Position(placement->posX, placement->posY, placement->posZ, placement->orientation));
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(65);
    std::list<Creature*> contacts;
    player.GetCreatureListWithEntryInGrid(contacts, 18723, 10.0f);
    Require(contacts.size() == 1 && contacts.front()->GetDBTableGUIDLow() == 34815, "The original Erozion must enter the native map");
    auto& erozion = *contacts.front();
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    auto openErozion = [&]
    {
        MovePlayer(player, erozion);
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = erozion.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(hello);
    };

    auto const* barrelTemplate = sObjectMgr->GetGameObjectTemplate(Barrel);
    auto const* lock = barrelTemplate ? sLockStore.LookupEntry(barrelTemplate->GetLockId()) : nullptr;
    Require(lock && lock->ID == 1682, "Missing original Barrel lock");
    for (uint8 i = 0; i < 8; ++i)
        if (lock->Type[i])
            std::cout << "CASE barrel lock type=" << unsigned(lock->Type[i]) << " index=" << lock->Index[i]
                      << " action=" << unsigned(lock->Action[i]) << '\n';

    auto const originalZone = player.GetPosition();
    std::vector<GameObject*> barrels;
    for (uint32 spawn : {13245, 13246, 13247, 13266, 13288, 14499, 14500, 15275})
    {
        auto const* barrelData = sObjectMgr->GetGOData(spawn);
        Require(barrelData && barrelData->id == Barrel, "Missing original Barrel position");
        dungeon.LoadGrid(barrelData->posX, barrelData->posY);
        dungeon.PlayerRelocation(&player, barrelData->posX, barrelData->posY, barrelData->posZ, barrelData->orientation);
        std::list<GameObject*> nearby;
        player.GetGameObjectListWithEntryInGrid(nearby, Barrel, 8.0f);
        auto const found = std::find_if(nearby.begin(), nearby.end(), [spawn](GameObject* object) { return object->GetDBTableGUIDLow() == spawn; });
        Require(found != nearby.end(), "The native map must load each original Barrel by its database GUID");
        barrels.push_back(*found);
        for (uint32 elapsed = 0; elapsed < 5000 && (*found)->getLootState() == GO_NOT_READY; elapsed += 100)
            (*found)->Update(100);
        Require((*found)->getLootState() == GO_READY, "The native update must prepare each placed Barrel");
    }
    auto& barrel = *barrels.front();
    MovePlayer(player, barrel);
    Require(!player.HasItemCount(Bomb), "The unaccepted quest must not provide Incendiary Bombs");
    for (uint8 repeated = 0; repeated < 5; ++repeated)
        UseBarrel(player, barrel);
    if (original)
    {
        Require(instance->GetData(TYPE_BARREL_DIVERSION) == DONE && !player.GetQuestObjectiveData(Diversion, 20155),
            "The old handler must let one unowned Barrel incorrectly finish the shared diversion");
        std::cout << "EXPECTED_BROKEN 29598 identical unowned Barrel advanced all five fires before quest acceptance\n";
        return;
    }
    Require(instance->GetData(TYPE_BARREL_DIVERSION) == NOT_STARTED, "Without the quest and Bombs the native shared diversion must stay idle");
    auto* thrall = dungeon.GetCreature(instance->GetGuidData(DATA_THRALL));
    Require(thrall && thrall->GetDBTableGUIDLow() == 35329, "The original Thrall must be present");
    dungeon.PlayerRelocation(&player, originalZone.GetPositionX(), originalZone.GetPositionY(), originalZone.GetPositionZ(), originalZone.GetOrientation());
    openErozion();
    Require(menu.Empty(), "Erozion must not offer a pack to a player before quest acceptance");
    Accept(player, erozion, Diversion);
    Require(player.GetQuestStatus(Diversion) == QUEST_STATUS_NONE, "Diversion must require the genuine Old Hillsbrad predecessor");
    player.SetRewardedQuest(10282);
    Accept(player, erozion, Diversion);
    Require(player.GetQuestStatus(Diversion) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Bomb), "Erozion must provide the real Incendiary Bombs");
    player.DestroyItemCount(Bomb, 1, true);
    MovePlayer(player, barrel);
    UseBarrel(player, barrel);
    Require(instance->GetData(TYPE_BARREL_DIVERSION) == NOT_STARTED, "The active quest still requires its physical lock key");
    openErozion();
    Require(menu.GetItem(0) != nullptr, "Erozion must offer the lost pack again to an eligible player");
    WorldPackets::NPC::GossipSelectOption resupply{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    resupply.GossipUnit = erozion.GetGUID();
    resupply.GossipID = menu.GetMenuId();
    resupply.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(resupply);
    Require(player.GetItemCount(Bomb) == 1, "Selecting genuine resupply must restore exactly one Bomb pack");
    UseBarrel(player, barrel);
    Require(instance->GetData(TYPE_BARREL_DIVERSION) == NOT_STARTED, "A distant use must leave the barrels untouched");
    MovePlayer(player, barrel);
    std::cout << "CASE barrel native readiness=" << barrel.getLootState() << " flags=" << barrel.GetUInt32Value(GAMEOBJECT_FIELD_FLAGS)
              << " distance=" << barrel.GetDistance(&player) << " allowed=" << barrel.GetInteractionDistance()
              << " phase=" << barrel.InSamePhase(&player) << " spawned=" << barrel.isSpawned() << '\n';
    for (uint8 repeated = 0; repeated < 5; ++repeated)
        UseBarrel(player, barrel);
    std::cout << "CASE barrel state=" << instance->GetData(TYPE_BARREL_DIVERSION) << " mask=" << instance->GetData(DATA_BURNED_LODGES)
              << " quest=" << player.GetQuestStatus(Diversion) << " bombs=" << player.GetItemCount(Bomb) << '\n';
    Require(instance->GetData(TYPE_BARREL_DIVERSION) == IN_PROGRESS && !player.GetQuestObjectiveData(Diversion, 20155),
        "The same genuine Barrel may ignite only once");
    MovePlayer(player, *barrels.back());
    UseBarrel(player, *barrels.back());
    MovePlayer(player, *barrels[1]);
    UseBarrel(player, *barrels[1]);
    Require(instance->GetData(DATA_BURNED_LODGES) == 3 && !player.GetQuestObjectiveData(Diversion, 20155),
        "Two barrels placed beside the same lodge must count as one fire");
    for (uint8 index = 2; index < 5; ++index)
    {
        MovePlayer(player, *barrels[index]);
        UseBarrel(player, *barrels[index]);
        Require(player.GetQuestObjectiveData(Diversion, 20155) == (index == 4 ? 1 : 0), "The credit requires five distinct native fires");
    }
    Require(instance->GetData(TYPE_BARREL_DIVERSION) == DONE && player.HasItemCount(Bomb), "The native pack must remain through the five placements");
    Reward(player, *thrall, Diversion);
    Accept(player, *thrall, Escape);
    Require(player.GetQuestStatus(Escape) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Escape, 20156),
        "Rewarding the real fire quest must unlock, but not complete, the separate escort");
    std::cout << "PASS 29598 actual Barrel interaction and Thrall reward, 29599 prerequisite and initial state\n";
    if (escort)
        CheckEscape(player, *thrall, *instance, originalEscort);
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Old Hillsbrad databases");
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
        LoadDiversion();
        CheckDiversion(sConfigMgr->GetBoolDefault("NativeDurnholdeDiversion.Original", false),
            sConfigMgr->GetBoolDefault("NativeDurnholdeDiversion.Escort", false),
            sConfigMgr->GetBoolDefault("NativeDurnholdeDiversion.OriginalEscort", false));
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
