#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

#include "AreaTriggerData.h"
#include "MiscPackets.h"

void AddSC_areatrigger_scripts();

namespace
{
constexpr uint32 PointOne = 10269, PointTwo = 10275, FullTriangle = 10276;
constexpr uint32 Marker = 20086, MarkerSpawn = 24220, MarkerAura = 34840, Crystal = 29026;

void LoadTriangulation(char const* markerMigration, char const* lootMigration, char const* arrivalMigration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10205,10262,10263,10264,10265,10266,10267,10268,10269,10275,10276,10308,30052)";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("creature", "map=530 AND guid IN(24220,25178,25235,25257,25322,25350)");
    ShadowQuestLootTable("creature_template_addon", "entry=20086");
    ShadowQuestLootTable("smart_scripts", "source_type=0 AND entryorguid IN(20086,20141)");
    ShadowQuestLootTable("areatrigger_questender", "id IN(4473,4475)");
    ShadowQuestLootTable("areatrigger_scripts", "entry IN(4473,4475)");
    ShadowQuestLootTable("spell_target_position", "id IN(34830,34857)");
    ShadowQuestLootTable("creature_loot_template", "Entry IN(20138,20141) OR Item=29026");
    if (markerMigration)
        ApplyQuestLootMigration(markerMigration);
    if (lootMigration)
        ApplyQuestLootMigration(lootMigration);
    if (arrivalMigration)
        ApplyQuestLootMigration(arrivalMigration);

    auto drop = WorldDatabase.Query("SELECT ItemDrop1,ItemDropQuantity1 FROM quest_template WHERE ID=10276");
    auto sources = WorldDatabase.Query("SELECT Entry,Chance,QuestRequired,LootMode,MinCount,MaxCount FROM creature_loot_template WHERE Item=29026 ORDER BY Entry");
    Require(drop && sources && sources->GetRowCount() == (lootMigration ? 1 : 2), "The original crystal sources must match the test case");
    auto* row = sources->Fetch();
    Require(row[0].GetUInt32() == 20138 && row[1].GetFloat() == (lootMigration ? 100.0f : 50.5761f) &&
        row[2].GetBool() && row[3].GetUInt16() == 0 && row[4].GetUInt32() == 1 && row[5].GetUInt32() == 1,
        "Culuthas must retain the original one-crystal quest loot definition");
    Require(drop->Fetch()[0].GetUInt32() == (lootMigration ? Crystal : 0u) &&
        drop->Fetch()[1].GetUInt32() == (lootMigration ? 1u : 0u), "The crystal must have exact abandonment metadata");
    if (!lootMigration)
    {
        Require(sources->NextRow() && sources->Fetch()[0].GetUInt32() == 20141 && sources->Fetch()[1].GetFloat() == 0.0272f,
            "The original stray hound drop must exist in the baseline data");
        // Isolate both incorrect loot paths after checking the actual rolled chances.
        WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=29026");
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sAreaTriggerDataStore->LoadQuestAreaTriggers();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_areatrigger_scripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (arrivalMigration)
    {
        sAreaTriggerDataStore->LoadAreaTriggerScripts();
        uint32 const script = sObjectMgr->GetScriptId("at_quest_arrival");
        Require(script && sAreaTriggerDataStore->GetAreaTriggerScriptId(4473) == script &&
            sAreaTriggerDataStore->GetAreaTriggerScriptId(4475) == script, "Both original triggers must load the arrival script");
    }
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original crystal loot must load");
}

void EnterPoint(LootPlayer& player, uint32 trigger)
{
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = trigger;
    packet.Entered = true;
    player.GetSession()->HandleAreaTrigger(packet);
}

void UseTriangulationDevice(LootPlayer& player, uint32 device, uint32 spell)
{
    auto* item = player.GetItemByEntry(device);
    auto const* info = sSpellMgr->GetSpellInfo(spell);
    Require(item && item->IsInWorld() && info, "The quest must provide its original device and item spell");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spell;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 100);
    Require(player.HasAura(spell, player.GetGUID()), "The original device cast must apply its detection aura");
}

void CheckPoint(LootPlayer& player, LootPlayer& visitor, Creature& giver, Creature& receiver,
    uint32 quest, uint32 device, uint32 spell, uint32 triggerId, Creature* marker, bool repairedMarker)
{
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(device) == 1,
        "The original offer must provide precisely one device and wait for exploration");
    auto const* trigger = sAreaTriggerStore.LookupEntry(triggerId);
    auto const* dest = sSpellMgr->GetSpellTargetPosition(spell);
    Require(trigger && dest && trigger->ContinentID == MapId && dest->target_mapId == MapId &&
        std::abs(dest->target_X - trigger->Pos.X) < 0.05f && std::abs(dest->target_Y - trigger->Pos.Y) < 0.05f &&
        std::abs(dest->target_Z - trigger->Pos.Z) < 0.05f, "The original directional spell must point at the native exploration area");
    MovePlayer(player, receiver);
    EnterPoint(player, triggerId);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Visiting the receiver cannot complete exploration");
    float const x = trigger->Pos.X - 15.0f, y = trigger->Pos.Y, z = trigger->Pos.Z;
    auto* map = player.GetMap();
    map->PlayerRelocation(&player, x, y, z, 0.0f);
    map->PlayerRelocation(&visitor, x, y, z, 0.0f);
    if (marker)
        Require(!player.canSeeOrDetect(marker), "The marker must require the original detection aura");
    UseTriangulationDevice(player, device, spell);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Device use must wait for actual discovery");
    if (marker)
    {
        Require(player.InSamePhase(marker) == repairedMarker && player.canSeeOrDetect(marker) == repairedMarker &&
            !visitor.canSeeOrDetect(marker), "The correct phase must allow only actual native detection of the marker");
        if (repairedMarker)
        {
            Require(marker->HasAura(MarkerAura), "The original marker must remain invisible without detection");
            player.RemoveAurasDueToSpell(spell);
            Require(!player.canSeeOrDetect(marker), "The shared marker must hide again when the native detection aura ends");
        }
        else
            std::cout << "COUNTERFACTUAL original phase hides the first marker even with its real detection spell\n";
    }
    map->PlayerRelocation(&player, trigger->Pos.X, y, z, 0.0f);
    map->PlayerRelocation(&visitor, trigger->Pos.X, y, z, 0.0f);
    Require(player.IsInAreaTriggerRadius(trigger), "The player must reach the native discovery volume");
    EnterPoint(visitor, triggerId);
    Require(visitor.GetQuestStatus(quest) == QUEST_STATUS_NONE, "An unrelated visitor cannot gain quest progress");
    EnterPoint(player, triggerId);
    EnterPoint(player, triggerId);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(sQuestDataStore->GetQuestTemplate(quest), 1) == 1,
        "Native arrival must complete the original exploration exactly once");
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(device, 1, true), "The original receiver must collect the used device");
}

void CheckLegacyArrival(LootPlayer& player, Creature& giver, Creature& receiver, uint32 quest, uint32 triggerId)
{
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original device must not grant arrival credit");
    player.CompleteQuest(quest);
    ChooseReward(player, receiver, quest);
    Require(!player.GetQuestRewardStatus(quest), "A legacy complete log without the stored arrival must not reward");
    auto const* trigger = sAreaTriggerStore.LookupEntry(triggerId);
    player.GetMap()->PlayerRelocation(&player, trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z, 0.0f);
    EnterPoint(player, triggerId);
    EnterPoint(player, triggerId);
    Require(player.GetQuestObjectiveData(sQuestDataStore->GetQuestTemplate(quest), 1) == 1,
        "Real attendance must restore the missing legacy arrival exactly once");
    Reward(player, receiver, quest);
}

void CheckCrystal(LootPlayer& player, LootPlayer& visitor, Creature& giver, Creature& receiver, Creature& culuthas, Creature& hound, bool repaired)
{
    auto kill = [](LootPlayer& actor, Creature& creature, bool petFinisher)
    {
        MovePlayer(actor, creature);
        if (petFinisher)
        {
            ResearchPet pet(actor, *actor.GetMap());
            pet.setFaction(actor.getFaction());
            Defeat(creature, actor, pet);
        }
        else
            Defeat(creature, actor, actor);
    };

    Accept(player, giver, FullTriangle);
    Require(player.GetQuestStatus(FullTriangle) == QUEST_STATUS_INCOMPLETE, "Tuluman must offer Full Triangle after point two");
    kill(visitor, culuthas, false);
    Require(!LootQuestItem(visitor, culuthas, Crystal), "Culuthas must give quest loot only to an eligible player");
    Respawn(culuthas);

    kill(player, hound, false);
    Require(LootQuestItem(player, hound, Crystal) != repaired, "Only the original data contains the wrong hound source");
    Abandon(player, FullTriangle);
    if (!repaired)
    {
        Require(player.GetItemCount(Crystal) == 1, "The original hound loot must reproduce persistence on abandonment");
        std::cout << "COUNTERFACTUAL original hound crystal remained in the player's bags after abandonment\n";
        return;
    }

    auto gather = [&](bool petFinisher)
    {
        kill(player, culuthas, petFinisher);
        Require(player.GetQuestStatus(FullTriangle) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Crystal),
            "Culuthas' death must wait for real corpse loot");
        Require(LootQuestItem(player, culuthas, Crystal) && player.GetItemCount(Crystal) == 1 &&
            !LootQuestItem(player, culuthas, Crystal) && player.GetQuestStatus(FullTriangle) == QUEST_STATUS_COMPLETE,
            "The original corpse must yield exactly one crystal");
    };
    Accept(player, giver, FullTriangle);
    gather(true);
    Abandon(player, FullTriangle);
    Require(!player.HasItemCount(Crystal, 1, true), "Abandonment must remove the legitimate crystal");
    Respawn(culuthas);
    Accept(player, giver, FullTriangle);
    gather(false);
    Reward(player, receiver, FullTriangle);
    Require(player.GetQuestRewardStatus(FullTriangle) && !player.HasItemCount(Crystal, 1, true),
        "Haramad must reward the quest and consume the crystal");
    std::cout << "PASS Full Triangle native corpse, pet and player final blows, abandonment, retry and turn-in\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = EXIT_SUCCESS;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Netherstorm fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        sWorld->setRate(RATE_DROP_ITEM_POOR, 1.0f);
        sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.0f);
        sWorld->setRate(RATE_DROP_ZONE_LOOT, 1.0f);

        auto marker = std::getenv("LEGION_TRIANGULATION_MARKER_MIGRATION");
        auto loot = std::getenv("LEGION_FULL_TRIANGLE_MIGRATION");
        auto arrival = std::getenv("LEGION_TRIANGULATION_ARRIVAL_MIGRATION");
        LoadTriangulation(marker, loot, arrival);
        Map map(MapId, 300, 0, DIFFICULTY_NONE);
        auto& haramad = PlacedCreature(map, 20084, 25178);
        auto& hazzin = PlacedCreature(map, 20092, 25235);
        auto& tuluman = PlacedCreature(map, 20112, 25257);
        auto& pointOne = PlacedCreature(map, Marker, MarkerSpawn);
        LootPlayer player(Session(), map, 10269001, haramad.GetPosition());
        LootPlayer visitor(Session(), map, 10269002, haramad.GetPosition());
        InitializePlayer(player, RACE_HUMAN);
        InitializePlayer(visitor, RACE_ORC);
        player.SetLevel(68);
        visitor.SetLevel(68);
        Accept(player, haramad, PointOne);
        Require(player.GetQuestStatus(PointOne) == QUEST_STATUS_NONE, "Haramad must require the original delivery");
        player.SetRewardedQuest(10268);
        CheckPoint(player, visitor, haramad, hazzin, PointOne, 28962, 34830, 4473, &pointOne, marker != nullptr);
        CheckPoint(player, visitor, hazzin, tuluman, PointTwo, 29018, 34857, 4475, nullptr, false);
        std::cout << "PASS both native Triangulation Device casts, separate arrival volumes and original turn-ins\n";
        auto& culuthas = PlacedCreature(map, 20138, 25322);
        auto& hound = PlacedCreature(map, 20141, 25350);
        CheckCrystal(player, visitor, tuluman, haramad, culuthas, hound, loot != nullptr);
        if (arrival)
        {
            visitor.SetRewardedQuest(10268);
            CheckLegacyArrival(visitor, haramad, hazzin, PointOne, 4473);
            CheckLegacyArrival(visitor, hazzin, tuluman, PointTwo, 4475);
            std::cout << "PASS both legacy complete logs require a genuine new arrival before reward\n";
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
