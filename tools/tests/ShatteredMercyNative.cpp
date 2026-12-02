#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "MiscPackets.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"

void AddSC_instance_shattered_halls();
void AddSC_boss_warchief_kargath_bladefist();

namespace
{
constexpr uint32 MapId = 540, Shattrath = 530, Exit = 4524, Kargath = 16808, Executioner = 17301;
constexpr uint32 Mercy = 10884, Previous = 10883, Axe = 31716;
Position const Axeman{152.8524f, -83.63912f, 2.021005f, 0.06981317f};

void LoadMercy(bool baseline)
{
    constexpr char ids[] = "9524,9525,10883,10884,10885,10886,10888,30052";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(%s)", table, table, ids).c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(%s)", ids).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(9524,9525,10883,10885,10886,10888)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(9524,9525,10883,10885,10886,10888)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=11721 OR guid=20375");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(9524,9525,10884)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(9524,9525,10884)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=540");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE creditEntry=16808");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry=4524");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=17301 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=16808");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(16808,17301)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=1 AND SourceGroup=17301");
    if (baseline)
        WorldDatabase.DirectExecute("DELETE FROM areatrigger_scripts");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadInstanceEncounters();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0 &&
        LootTemplates_Creature.GetLootFor(Kargath) && LootTemplates_Creature.GetLootFor(Executioner),
        "Native Kargath and Executioner loot must load");
    if (!baseline)
        sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_shattered_halls();
    AddSC_boss_warchief_kargath_bladefist();
    sScriptMgr->SwapScriptContext(true);
    if (!baseline)
        sConditionMgr->LoadConditions();
}

void TransferPlayer(LootPlayer& player, Map& destination, Position const& location)
{
    player.CombatStopWithPets(true);
    player.CastStop();
    player.GetMapRef().unlink();
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.Relocate(location);
    player.SetMap(&destination);
    destination.LoadGrid(location.GetPositionX(), location.GetPositionY());
    destination.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(location.GetPositionX(), location.GetPositionY())));
    player.Unit::AddToWorld();
}

void CheckMercy(bool baseline, Races race, Difficulty difficulty, uint32 instanceId, uint32 firstPhaseWait)
{
    Map city(Shattrath, 300, 0, DIFFICULTY_NONE);
    auto& adal = PlacedCreature(city, 18481, 20375);
    MapInstanced parent(MapId, 300);
    InstanceMap dungeon(MapId, 300, instanceId, difficulty, &parent);
    dungeon.CreateInstanceData(nullptr);
    auto* instance = dungeon.GetInstanceScript();
    Require(instance, "Original Shattered Halls instance must load");
    Require(sInstanceSaveMgr->AddInstanceSave(MapId, instanceId, difficulty, 0, {}, 0, true, true),
        "Heroic fixture requires the real instance save");
    auto const* trigger = sAreaTriggerStore.LookupEntry(Exit);
    Require(trigger && trigger->ContinentID == MapId, "Legion Nethekurse exit AreaTrigger 4524 must exist");
    Position const exit{trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z};
    LootPlayer player(Session(), city, 150 + instanceId % 20, adal.GetPosition());
    struct UnbindAtExit
    {
        Player& Owner;
        Difficulty Mode;
        ~UnbindAtExit()
        {
            Owner.GetMapRef().unlink();
            Owner.UnbindInstance(MapId, Mode, true);
        }
    } unbind{player, difficulty};
    InitializePlayer(player, race);
    player.SetLevel(70);
    Accept(player, adal, Mercy);
    Require(player.GetQuestStatus(Mercy) == QUEST_STATUS_NONE, "A'dal must retain the native prerequisite");
    player.SetRewardedQuest(Previous);
    Accept(player, adal, Mercy);
    Require(player.GetQuestStatus(Mercy) == QUEST_STATUS_INCOMPLETE, "A'dal must offer the native Trial after its prerequisite");
    TransferPlayer(player, dungeon, exit);
    player.GetMapRef().link(&dungeon, &player);
    instance->OnPlayerEnter(&player);
    auto visitExit = [&]
    {
        dungeon.PlayerRelocation(&player, exit.GetPositionX(), exit.GetPositionY(), exit.GetPositionZ(), 0.0f);
        WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
        packet.Entered = true;
        packet.AreaTriggerID = Exit;
        player.GetSession()->HandleAreaTrigger(packet);
    };
    auto const* spawn = sObjectMgr->GetCreatureData(11721);
    Require(spawn && spawn->mapid == MapId, "Native Kargath placement must be present");
    dungeon.LoadGrid(spawn->posX, spawn->posY);
    visitExit();
    dungeon.LoadGrid(Axeman.GetPositionX(), Axeman.GetPositionY());
    dungeon.PlayerRelocation(&player, spawn->posX, spawn->posY, spawn->posZ, 0.0f);
    auto* kargath = player.FindNearestCreature(Kargath, 10.0f);
    Require(kargath && kargath->IsAlive(), "The real Kargath must still be alive when the event begins");
    auto* executioner = player.FindNearestCreature(Executioner, 150.0f);
    if (baseline || difficulty == DIFFICULTY_NORMAL)
    {
        Require(!executioner && !player.HasAura(39288) && player.GetQuestStatus(Mercy) == QUEST_STATUS_INCOMPLETE,
            "The original Heroic case or ordinary Normal route must have no timed event");
        std::cout << (baseline ? "PASS counterfactual: native Heroic trigger has no executioner or axe source\n" :
            "PASS Normal entrance does not start the Heroic execution\n");
        return;
    }

    Require(executioner && executioner->ToTempSummon() && executioner->ToTempSummon()->GetSummonerGUID() == kargath->GetGUID() &&
        player.HasAura(39288), "The native Heroic trigger must create Kargath's own executioner and start 55 minutes");
    ObjectGuid const executionerGuid = executioner->GetGUID();
    visitExit();
    Require(dungeon.GetCreature(executionerGuid) == executioner, "Re-entering the trigger must preserve this instance's event");
    uint32 const captainEntry = race == RACE_ORC ? 17296 : 17290;
    auto* captain = executioner->FindNearestCreature(captainEntry, 30.0f);
    Require(captain && captain->IsAlive() && !captain->hasQuest(9524) && !captain->hasQuest(9525),
        "The event must create the original faction captain without reviving retired quests");
    MovePlayer(player, *executioner);
    player.DealDamage(executioner, executioner->GetHealth());
    Require(executioner->IsAlive(), "The actual executioner must remain protected until Kargath dies");
    if (firstPhaseWait)
    {
        instance->Update(firstPhaseWait);
        Require(!captain->IsAlive() && !player.HasAura(39288), "The real timer must execute the first prisoner");
    }
    MovePlayer(player, *kargath);
    kargath->AI()->AttackStart(&player);
    player.DealDamage(kargath, std::max(kargath->GetHealth(), kargath->GetHealth(&player)));
    Tick(player, 150);
    Require(!kargath->IsAlive() && !executioner->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC),
        "Only Kargath's real death must expose the same Executioner");
    MovePlayer(player, *executioner);
    if (race == RACE_ORC)
    {
        ResearchPet pet(player, dungeon);
        pet.setFaction(player.getFaction());
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The killing pet must retain its eligible owner");
        pet.DealDamage(executioner, std::max(executioner->GetHealth(), executioner->GetHealth(&pet)));
        Tick(player, 150);
    }
    else
    {
        player.DealDamage(executioner, std::max(executioner->GetHealth(), executioner->GetHealth(&player)));
        Tick(player, 150);
    }
    Require(!executioner->IsAlive() && !player.HasItemCount(Axe) && !player.HasAura(39288) &&
        !player.HasAura(39289) && !player.HasAura(39290), "The real executioner death stops the countdown and leaves a manually looted corpse");
    player.SendLoot(executionerGuid, LOOT_CORPSE);
    Loot& loot = executioner->IsPersonal() ? player.personalLoot[executionerGuid] : executioner->loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto axe = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == Axe; });
    if (firstPhaseWait >= 80 * MINUTE * IN_MILLISECONDS)
    {
        Require(axe == response.Items.end() && player.GetQuestStatus(Mercy) == QUEST_STATUS_INCOMPLETE,
            "Once all prisoners have been executed there must be no Unused Axe");
    }
    else
    {
        Require(axe != response.Items.end(), "Native Heroic loot must expose the Unused Axe before the last execution");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot.GetGUID(), axe->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.HasItemCount(Axe) && player.GetQuestStatus(Mercy) == QUEST_STATUS_COMPLETE,
            "Real axe looting must complete Trial of the Naaru: Mercy");
    }
    player.GetSession()->DoLootRelease(executionerGuid);
    if (!firstPhaseWait)
        Require(captain->IsAlive(), "Stopping an on-time execution must preserve the faction's captain");
    if (player.HasItemCount(Axe))
    {
        instance->OnPlayerLeave(&player);
        TransferPlayer(player, city, adal.GetPosition());
        Reward(player, adal, Mercy);
        Require(!player.HasItemCount(Axe), "A'dal's real reward must consume the quest axe");
    }
    std::cout << "PASS 10884 native Heroic execution, Kargath unlock, faction prisoners, combat, and timed axe eligibility\n";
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
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" && chars.substr(chars.find_last_of(';') + 1) == "fixture_char",
            "Use the private Shattered Halls test databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool did not open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements did not prepare");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool did not open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements did not prepare");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}},{Shattrath,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}},{Shattrath,{}}});
        HashMapHolder<Player>::SetSize(256);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        bool const baseline = sConfigMgr->GetBoolDefault("NativeShatteredMercy.Baseline", false);
        LoadMercy(baseline);
        if (baseline)
            CheckMercy(true, RACE_HUMAN, DIFFICULTY_HEROIC, 1088401, 0);
        else
        {
            CheckMercy(false, RACE_HUMAN, DIFFICULTY_NORMAL, 1088402, 0);
            CheckMercy(false, RACE_HUMAN, DIFFICULTY_HEROIC, 1088403, 0);
            CheckMercy(false, RACE_ORC, DIFFICULTY_HEROIC, 1088404, 55 * MINUTE * IN_MILLISECONDS);
            CheckMercy(false, RACE_ORC, DIFFICULTY_HEROIC, 1088405, 80 * MINUTE * IN_MILLISECONDS);
        }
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
