#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "CreatureTextMgr.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "ScriptSystem.h"
#include "TemporarySummon.h"
#include "../../src/server/scripts/Kalimdor/CavernsOfTime/CullingOfStratholme/culling_of_stratholme.h"
#undef DataHeader
#include "../../src/server/scripts/Kalimdor/CavernsOfTime/BattleForMountHyjal/hyjalAI.h"

#include "GossipDef.h"
#include "NPCPackets.h"

void AddSC_boss_exarch_maladaar();
void AddSC_instance_auchenai_crypts();
void AddSC_culling_of_stratholme();
void AddSC_instance_culling_of_stratholme();
void AddSC_instance_forge_of_souls();
void AddSC_forge_of_souls();
void AddSC_boss_bronjahm();
void AddSC_boss_devourer_of_souls();
void AddSC_instance_mount_hyjal();
void AddSC_hyjal();
void AddSC_hyjal_trash();
void AddSC_boss_rage_winterchill();

namespace
{
Position SpawnPosition(uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement, "The original dynamic-quest placement must exist");
    return {placement->posX, placement->posY, placement->posZ, placement->orientation};
}

Creature& FindInstanceActor(LootPlayer& player, uint32 entry, uint32 spawn)
{
    auto const pos = SpawnPosition(spawn);
    player.GetMap()->PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
    std::list<Creature*> targets;
    player.GetCreatureListWithEntryInGrid(targets, entry, 6.0f);
    for (Creature* actor : targets)
        if (actor->GetDBTableGUIDLow() == spawn)
            return *actor;
    throw std::runtime_error("Missing placed native instance actor " + std::to_string(entry));
}

void LoadDynamicReceivers()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10102,10167,10168,10946,10947,10948,11420,11426,11427,13149,13151,24499,24506,24510,24511,24682,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(10102,10168,10946,10948,11420,11427,13151,24499,24506,24682)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(10102,10168,10946,10948,11420,11427,13151,24499,24506,24682)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10102,10167,10168,10946,10947,10948,11420,11426,11427,13149,13151,24499,24506,24510,24511,24682,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map IN(534,558,595,632)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE creditEntry IN(17767,18373,36497,36502)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(6620,20375,29330,34794,56970,50844,46696,74298,74299,74300,74301,74302,74303,46544,132414,132443,132472)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon "
        "WHERE entry IN(17767,17772,17895,17897,17898,17899,18373,19412,18481,21700,23728,23660,24635,26527,27827,27915,36497,36502,37596,37597,38161,37776)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=25607 OR map=595 AND id IN(190094,190117)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(10167,10168,10947,10948,11426,11427,13149,13151,24499,24510,24511,24682)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(10167,10168,10947,10948,11426,11427,13149,13151,24499,24510,24511,24682)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(17767,17772,18373,19412,26527,27827,27915)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=49590");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(23660,24635) AND Item=34032 OR Entry IN(17767,17895,17897,17898,17899,18373,36497,36502)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE reference_loot_template AS SELECT * FROM legion_world.reference_loot_template WHERE Entry=29257");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=186830");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_texts AS SELECT * FROM legion_world.script_texts WHERE entry BETWEEN -1632030 AND -1632001");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=34032");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadInstanceEncounters();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sCreatureTextMgr->LoadCreatureTexts();
    sScriptSystemMgr->LoadScriptTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sConditionMgr->LoadConditions();
    Require((LootTemplates_Reference.*Access(LoadLootTableTag{}))() && (LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 391,
        "Expected the original boss tables and the two genuine vrykul Mechanism sources");
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "Expected the original Saga chest loot only");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_exarch_maladaar();
    AddSC_instance_auchenai_crypts();
    AddSC_culling_of_stratholme();
    AddSC_instance_culling_of_stratholme();
    AddSC_instance_forge_of_souls();
    AddSC_forge_of_souls();
    AddSC_boss_bronjahm();
    AddSC_boss_devourer_of_souls();
    AddSC_instance_mount_hyjal();
    AddSC_hyjal();
    AddSC_hyjal_trash();
    AddSC_boss_rage_winterchill();
    sScriptMgr->SwapScriptContext(true);
}

void CheckAuchindoun(Difficulty difficulty)
{
    constexpr uint32 Quest = 10167, Maladaar = 18373;
    Map shattrath(530, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(558, 300);
    InstanceMap crypts(558, 300, 1016700 + difficulty, difficulty, &parent);
    crypts.CreateInstanceData(nullptr);
    Require(crypts.GetInstanceScript(), "The original Auchenai Crypts instance must load");
    Require(sInstanceSaveMgr->AddInstanceSave(558, 1016700 + difficulty, difficulty, 0, {}, 0, true, true), "The fixture needs an actual instance save");
    auto& adal = PlacedCreature(shattrath, 18481, 20375);
    LootPlayer player(Session(), shattrath, 130 + difficulty, adal.GetPosition());
    struct UnbindAtExit
    {
        Player& Owner;
        Difficulty Mode;
        ~UnbindAtExit() { Owner.GetMapRef().unlink(); Owner.UnbindInstance(558, Mode, true); }
    } unbind{player, difficulty};
    InitializePlayer(player, difficulty == DIFFICULTY_HEROIC ? RACE_TROLL : RACE_ORC);
    player.SetLevel(70);
    Accept(player, adal, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "A'dal must retain the original preceding quest");
    player.SetRewardedQuest(10102);
    Accept(player, adal, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "A'dal must offer the active Crypts quest");
    PlacePlayer(player, crypts, SpawnPosition(34794));
    auto& boss = FindInstanceActor(player, Maladaar, 34794);
    Require(!player.FindNearestCreature(19412, 30.0f), "D'ore must not exist before Maladaar actually dies");
    if (difficulty == DIFFICULTY_HEROIC)
    {
        ResearchPet pet(player, crypts);
        pet.setFaction(player.getFaction());
        pet.DealDamage(&boss, std::max(boss.GetHealth(), boss.GetHealth(&pet)));
    }
    else
        player.DealDamage(&boss, std::max(boss.GetHealth(), boss.GetHealth(&player)));
    Tick(player, 200);
    Creature* dore = player.FindNearestCreature(19412, 30.0f);
    Require(!boss.IsAlive() && dore && dore->ToTempSummon() && dore->ToTempSummon()->GetSummonerGUID() == boss.GetGUID() &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "Maladaar's native death must credit the quest and publish D'ore in the same instance");
    Reward(player, *dore, Quest);
    Require(dore->hasQuest(10168), "The genuine summoned D'ore must retain the next offer");
    std::cout << "PASS 10167 " << unsigned(difficulty) << " original acceptance, Maladaar death, dynamic D'ore and reward\n";
}

void CheckLocatingTheMechanism()
{
    constexpr uint32 Quest = 11426, Mechanism = 34032;
    Map fjord(571, 300, 0, DIFFICULTY_NONE);
    auto& contact = PlacedCreature(fjord, 23728, 56970);
    auto& vrykul = PlacedCreature(fjord, 24635, 46696);
    auto& saga = PlacedObject(fjord, 25607);
    LootPlayer player(Session(), fjord, 140, contact.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.SetRewardedQuest(11420);
    Accept(player, contact, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "The real fjord questgiver must offer Locating the Mechanism");
    MovePlayer(player, saga);
    saga.Update(10000);
    Require(player.CastSpell(&saga, 3365, false) == SPELL_CAST_OK, "The separate Saga chest must accept native Opening");
    Tick(player, 6000);
    auto& chestLoot = saga.IsPersonal() ? player.personalLoot[saga.GetGUID()] : saga.loot;
    TakeLoot(*player.GetSession(), player, chestLoot, Mechanism, false);
    Require(!player.HasItemCount(Mechanism), "The separate Saga chest must not substitute for the mechanism source");
    if (player.GetLootGUID() == saga.GetGUID())
        player.GetSession()->DoLootRelease(saga.GetGUID());
    MovePlayer(player, vrykul);
    {
        ResearchPet pet(player, fjord);
        pet.setFaction(player.getFaction());
        pet.DealDamage(&vrykul, std::max(vrykul.GetHealth(), vrykul.GetHealth(&pet)));
    }
    Require(!vrykul.IsAlive(), "The mechanism must come from the real Iron Rune vrykul corpse");
    player.SendLoot(vrykul.GetGUID(), LOOT_CORPSE);
    Loot& body = vrykul.IsPersonal() ? player.personalLoot[vrykul.GetGUID()] : vrykul.loot;
    TakeLoot(*player.GetSession(), player, body, Mechanism);
    player.GetSession()->DoLootRelease(vrykul.GetGUID());
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "Genuine vrykul loot must complete the original item objective");
    Reward(player, contact, Quest);
    Require(!player.HasItemCount(Mechanism) && contact.hasQuest(11427), "The native reward must consume the actual mechanism and retain the next offer");
    std::cout << "PASS 11426 separate Saga chest, genuine vrykul pet death, corpse loot and reward\n";
}

void CheckDispellingIllusions()
{
    constexpr uint32 Quest = 13149, Disruptor = 37888, Disruption = 49590;
    MapInstanced parent(595, 300);
    InstanceMap culling(595, 300, 1314900, DIFFICULTY_NORMAL, &parent);
    culling.CreateInstanceData(nullptr);
    Require(culling.GetInstanceScript(), "The original Culling instance must load");
    LootPlayer player(Session(), culling, 143, SpawnPosition(74298));
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    auto& chromie = FindInstanceActor(player, 26527, 74298);
    Accept(player, chromie, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Disruptor),
        "Chromie must give the original Arcane Disruptor on native acceptance");
    auto nextUse = std::chrono::steady_clock::now();

    auto use = [&](Creature& helper)
    {
        std::this_thread::sleep_until(nextUse);
        GameTime::UpdateGameTimers();
        MovePlayer(player, helper);
        Item* item = player.GetItemByEntry(Disruptor);
        WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
        packet.itemGUID = item->GetGUID();
        packet.bagIndex = item->GetBagSlot();
        packet.slot = item->GetSlot();
        packet.Cast.SpellID = Disruption;
        packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Disruption, 1, SPELL_CAST_TYPE_NORMAL);
        player.GetSession()->HandleUseItemOpcode(packet);
        Tick(player, 500);
        nextUse = std::chrono::steady_clock::now() + std::chrono::milliseconds(10100);
        culling.RemoveAllObjectsInRemoveList();
        std::cout << "CASE 13149 helper=" << helper.GetDBTableGUIDLow() << " distance=" << player.GetExactDist(&helper)
            << " crates=" << culling.GetInstanceScript()->GetData(DATA_CRATE_COUNT) << " quest=" << player.GetQuestStatus(Quest) << std::endl;
    };

    for (uint32 count = 0; count < 5; ++count)
    {
        auto& helper = FindInstanceActor(player, 27827, 74299 + count);
        use(helper);
        if (count == 0)
            use(helper);
        Require((player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE) == (count == 4),
            "Only five distinct original crates must complete Dispelling Illusions");
    }
    culling.PlayerRelocation(&player, ChromieEntranceSummonPos.GetPositionX(), ChromieEntranceSummonPos.GetPositionY(),
        ChromieEntranceSummonPos.GetPositionZ(), ChromieEntranceSummonPos.GetOrientation());
    auto* receiver = player.FindNearestCreature(27915, 15.0f);
    Require(receiver && receiver->ToTempSummon(), "The actual fifth-crate callback must summon the receiver Chromie");
    Reward(player, *receiver, Quest);
    Require(receiver->hasQuest(13151), "The revealed Chromie must retain the original next offer");
    std::cout << "PASS 13149 genuine item, five distinct crates, no repeat credit, dynamic Chromie and reward\n";
}

void CheckForgeOfSouls()
{
    constexpr uint32 AllianceQuest = 24510, HordeQuest = 24511, EntranceSpawn = 132472;
    Map dalaran(571, 300, 0, DIFFICULTY_NONE);
    auto& nelphi = PlacedCreature(dalaran, 37776, 46544);
    for (Races race : {RACE_HUMAN, RACE_ORC})
    {
        Difficulty const difficulty = race == RACE_HUMAN ? DIFFICULTY_NORMAL : DIFFICULTY_HEROIC;
        uint32 const instanceId = 2451100 + race;
        MapInstanced parent(632, 300);
        InstanceMap forge(632, 300, instanceId, difficulty, &parent);
        forge.CreateInstanceData(nullptr);
        Require(forge.GetInstanceScript() && sInstanceSaveMgr->AddInstanceSave(632, instanceId, difficulty, 0, {}, 0, true, true),
            "The original faction Forge of Souls attempt must have a real instance save");
        LootPlayer player(Session(), dalaran, 150 + race, nelphi.GetPosition());
        struct UnbindAtExit
        {
            Player& Owner;
            Difficulty Mode;
            ~UnbindAtExit() { Owner.GetMapRef().unlink(); Owner.UnbindInstance(632, Mode, true); }
        } unbind{player, difficulty};
        InitializePlayer(player, race);
        player.SetLevel(80);
        if (race == RACE_HUMAN)
        {
            Accept(player, nelphi, AllianceQuest);
            Require(player.GetQuestStatus(AllianceQuest) == QUEST_STATUS_COMPLETE, "Nelphi's original quest must send the Alliance player to meet Jaina");
        }
        PlacePlayer(player, forge, SpawnPosition(EntranceSpawn));
        auto& contact = FindInstanceActor(player, race == RACE_HUMAN ? 37597 : 37596, EntranceSpawn);
        if (race == RACE_HUMAN)
        {
            Reward(player, contact, AllianceQuest);
            Accept(player, contact, 24499);
            Require(player.GetQuestStatus(24499) == QUEST_STATUS_INCOMPLETE, "The same transformed Jaina must offer Alliance Echoes");
            std::cout << "PASS 24510 actual Alliance spawn transforms into Jaina and gives the next quest\n";
            continue;
        }

        Accept(player, contact, HordeQuest);
        Require(player.GetQuestStatus(HordeQuest) == QUEST_STATUS_NONE, "Sylvanas must retain the original faction introduction");
        player.SetRewardedQuest(24506);
        Accept(player, contact, HordeQuest);
        Require(player.GetQuestStatus(HordeQuest) == QUEST_STATUS_INCOMPLETE, "The original Sylvanas must offer Horde Echoes");
        auto& bronjahm = FindInstanceActor(player, 36497, 132414);
        player.DealDamage(&bronjahm, std::max(bronjahm.GetHealth(), bronjahm.GetHealth(&player)));
        Require(!bronjahm.IsAlive() && player.GetQuestStatus(HordeQuest) == QUEST_STATUS_INCOMPLETE && !player.FindNearestCreature(38161, 80.0f),
            "The first boss cannot finish Echoes or spawn its receiver");
        auto& devourer = FindInstanceActor(player, 36502, 132443);
        {
            ResearchPet pet(player, forge);
            pet.setFaction(player.getFaction());
            pet.DealDamage(&devourer, std::max(devourer.GetHealth(), devourer.GetHealth(&pet)));
        }
        Tick(player, 200);
        Creature* receiver = player.FindNearestCreature(38161, 110.0f);
        Require(!devourer.IsAlive() && receiver && receiver->ToTempSummon() && receiver->ToTempSummon()->GetSummonerGUID() == devourer.GetGUID() &&
            player.GetQuestStatus(HordeQuest) == QUEST_STATUS_COMPLETE, "The Devourer's actual death must publish the correct faction finale");
        Reward(player, *receiver, HordeQuest);
        Require(receiver->hasQuest(24682), "The summoned Sylvanas must offer the next dungeon");
        std::cout << "PASS 24511 Horde entrance, two genuine boss deaths including pet credit, final Sylvanas and reward\n";
    }
}

void CheckWinterchillPhylactery()
{
    constexpr uint32 Quest = 10947, Phylactery = 32459, InstanceId = 1094700;
    Map shadowmoon(530, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(534, 300);
    InstanceMap hyjal(534, 300, InstanceId, DIFFICULTY_25_N, &parent);
    hyjal.CreateInstanceData(nullptr);
    Require(hyjal.GetInstanceScript() && sInstanceSaveMgr->AddInstanceSave(534, InstanceId, DIFFICULTY_25_N, 0, {}, 0, true, true),
        "The original Battle for Mount Hyjal raid must have a real instance save");
    auto& akama = PlacedCreature(shadowmoon, 21700, 29330);
    LootPlayer player(Session(), shadowmoon, 159, akama.GetPosition());
    struct UnbindAtExit
    {
        Player& Owner;
        ~UnbindAtExit() { Owner.GetMapRef().unlink(); Owner.UnbindInstance(534, DIFFICULTY_25_N, true); }
    } unbind{player};
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    Accept(player, akama, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Akama must retain Ruse of the Ashtongue");
    player.SetRewardedQuest(10946);
    Accept(player, akama, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Phylactery), "The genuine raid quest must require the actual Phylactery");

    PlacePlayer(player, hyjal, SpawnPosition(6620));
    auto& jaina = FindInstanceActor(player, 17772, 6620);
    auto* ai = dynamic_cast<hyjalAI*>(jaina.AI());
    Require(ai && !ai->EventBegun && ai->WaveCount == 0, "The original Jaina, rather than a pre-spawned boss, must begin the raid");
    MovePlayer(player, jaina);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = jaina.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const menu = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    Require(!player.PlayerTalkClass->GetGossipMenu().Empty(), "Jaina must offer her original first wave conversation");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = jaina.GetGUID();
    select.GossipID = menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Require(ai->EventBegun, "Jaina's native dialogue must start the original waves");

    Creature* winterchill = nullptr;
    uint32 killed = 0;
    for (unsigned elapsed = 0; elapsed < 1250000 && !winterchill; elapsed += 1000)
    {
        jaina.Update(1000);
        std::vector<ObjectGuid> const enemies(ai->Summons.begin(), ai->Summons.end());
        for (ObjectGuid const& guid : enemies)
        {
            Creature* foe = hyjal.GetCreature(guid);
            if (!foe || !foe->IsAlive())
                continue;
            if (foe->GetEntry() == 17767)
            {
                winterchill = foe;
                break;
            }
            MovePlayer(player, *foe);
            player.DealDamage(foe, std::max(foe->GetHealth(), foe->GetHealth(&player)));
            Require(!foe->IsAlive(), "Every early wave mob must really die");
            ++killed;
        }
        Tick(player, 1000);
        hyjal.RemoveAllObjectsInRemoveList();
    }
    Require(winterchill && ai->WaveCount == 9 && killed == 96 && winterchill->ToTempSummon() &&
        winterchill->ToTempSummon()->GetSummonerGUID() == jaina.GetGUID() && !player.HasItemCount(Phylactery),
        "Jaina must summon the real Rage Winterchill after every original trash wave");
    MovePlayer(player, *winterchill);
    {
        ResearchPet pet(player, hyjal);
        pet.setFaction(player.getFaction());
        pet.DealDamage(winterchill, std::max(winterchill->GetHealth(), winterchill->GetHealth(&pet)));
    }
    Require(!winterchill->IsAlive(), "Rage Winterchill must actually die before there is Phylactery loot");
    Tick(player, 200);
    player.SendLoot(winterchill->GetGUID(), LOOT_CORPSE);
    Loot& body = winterchill->IsPersonal() ? player.personalLoot[winterchill->GetGUID()] : winterchill->loot;
    TakeLoot(*player.GetSession(), player, body, Phylactery);
    player.GetSession()->DoLootRelease(winterchill->GetGUID());
    PlacePlayer(player, shadowmoon, akama.GetPosition());
    Reward(player, akama, Quest);
    Require(!player.HasItemCount(Phylactery) && akama.hasQuest(10948), "Akama must take the actual Phylactery and retain the next offer");
    std::cout << "PASS 10947 Jaina, eight actual waves, real pet kill of Rage Winterchill, Phylactery loot and Akama reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" && chars.substr(chars.find_last_of(';') + 1) == "fixture_char",
            "Use private dynamic quest receiver databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login database failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character database failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{530,{}},{534,{}},{558,{}},{571,{}},{595,{}},{632,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{530,{}},{534,{}},{558,{}},{571,{}},{595,{}},{632,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadDynamicReceivers();
        CheckAuchindoun(DIFFICULTY_NORMAL);
        CheckAuchindoun(DIFFICULTY_HEROIC);
        CheckLocatingTheMechanism();
        CheckDispellingIllusions();
        CheckForgeOfSouls();
        CheckWinterchillPhylactery();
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
