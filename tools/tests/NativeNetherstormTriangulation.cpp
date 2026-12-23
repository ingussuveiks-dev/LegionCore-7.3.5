#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

#include "AreaTriggerData.h"
#include "MiscPackets.h"
#include "SpellScript.h"

void AddSC_areatrigger_scripts();

struct CuluthasPhaseTag
{
    using Type = uint32 SmartScript::*;
    friend Type Access(CuluthasPhaseTag);
};
template struct FixtureAccess<CuluthasPhaseTag, &SmartScript::mEventPhase>;

namespace
{
constexpr uint32 PointOne = 10269, PointTwo = 10275, FullTriangle = 10276;
constexpr uint32 Marker = 20086, MarkerSpawn = 24220, MarkerAura = 34840, Crystal = 29026;
constexpr uint32 Culuthas = 20138, ChainFelfire = 37089, Shadowfury = 35373, Sleep = 36402;
constexpr char CuluthasHitObserver[] = "zz_fixture_culuthas_hit_observer";
std::vector<std::pair<uint32, ObjectGuid>> CuluthasSpellHits;

class zz_fixture_culuthas_hit_observer : public SpellScript
{
    PrepareSpellScript(zz_fixture_culuthas_hit_observer);

    void Observe()
    {
        if (GetCaster()->GetEntry() == Culuthas && GetHitUnit())
            CuluthasSpellHits.emplace_back(GetSpellInfo()->Id, GetHitUnit()->GetGUID());
    }

    void Register() override { AfterHit += SpellHitFn(zz_fixture_culuthas_hit_observer::Observe); }
};

void LoadTriangulation(char const* markerMigration, char const* lootMigration, char const* arrivalMigration,
    bool checkCombat, char const* combatMigration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10205,10262,10263,10264,10265,10266,10267,10268,10269,10275,10276,10280,10308,10704,30052)";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("creature", "map=530 AND guid IN(20375,24220,25178,25235,25257,25322,25350)");
    ShadowQuestLootTable("creature_template_addon", "entry IN(20086,20138)");
    ShadowQuestLootTable("smart_scripts", "source_type=0 AND (entryorguid IN(20086,20138,20141,-25322) OR (entryorguid=18481 AND id=0))");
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
    if (checkCombat)
    {
        ShadowQuestLootTable("creature_template", "entry=20138");
        ShadowQuestLootTable("spell_script_names", "spell_id IN(35373,36402,37089)");
        if (combatMigration)
            ApplyQuestLootMigration(combatMigration);
        auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=20138 AND source_type=0");
        Require(rows && rows->Fetch()[0].GetUInt32() == (combatMigration ? 13u : 0u), "Culuthas must load the expected combat graph");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names(spell_id,ScriptName) VALUES "
            "(35373,'zz_fixture_culuthas_hit_observer'),(36402,'zz_fixture_culuthas_hit_observer'),(37089,'zz_fixture_culuthas_hit_observer')");
        auto& names = const_cast<ObjectMgr::ScriptNameContainer&>(sObjectMgr->GetAllScriptNames());
        names.insert(std::lower_bound(names.begin(), names.end(), CuluthasHitObserver), CuluthasHitObserver);
    }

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
    if (checkCombat)
        sObjectMgr->LoadCreatureTemplates();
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
    sSpellMgr->LoadSpellBonusess();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_areatrigger_scripts();
    if (checkCombat)
        RegisterSpellScript(zz_fixture_culuthas_hit_observer);
    sScriptMgr->SwapScriptContext(true);
    if (checkCombat)
        sScriptDataStore->LoadSpellScriptNames();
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

void CheckSpecialDelivery(LootPlayer& player, LootPlayer& visitor, Creature& haramad, Creature& adal)
{
    constexpr uint32 Delivery = 10280, Package = 29106, KeyQuest = 10704;
    Accept(visitor, haramad, Delivery);
    Require(visitor.GetQuestStatus(Delivery) == QUEST_STATUS_NONE, "Haramad must require Full Triangle before offering the delivery");
    Accept(player, adal, KeyQuest);
    Require(player.GetQuestStatus(KeyQuest) == QUEST_STATUS_NONE, "A'dal must wait for the delivered crystal");
    Accept(player, haramad, Delivery);
    Require(player.GetItemCount(Package) == 1, "Haramad must provide exactly one delivery crystal");
    Abandon(player, Delivery);
    Require(!player.HasItemCount(Package, 1, true), "The supplied delivery crystal must leave on abandonment");
    Accept(player, haramad, Delivery);
    Require(player.GetItemCount(Package) == 1, "Reaccepting Special Delivery must provide one crystal again");
    Reward(player, adal, Delivery);
    Require(!player.HasItemCount(Package, 1, true), "A'dal must consume the delivery crystal");
    Accept(player, adal, KeyQuest);
    Require(player.GetQuestStatus(KeyQuest) == QUEST_STATUS_INCOMPLETE, "A'dal must offer the original Arcatraz key quest after the delivery");
    std::cout << "PASS real Special Delivery offer, item cleanup, A'dal turn-in and Arcatraz key quest admission\n";
}

void CheckCuluthasCombat(Creature& culuthas, LootPlayer& player, LootPlayer& secondary, bool repaired)
{
    auto* ai = dynamic_cast<SmartAI*>(culuthas.AI());
    Require(bool(ai) == repaired, "Culuthas must load its original or restored creature AI");
    auto phase = [&] { return ai->GetScript()->*Access(CuluthasPhaseTag{}); };
    auto position = [&](LootPlayer& actor, float distance, float offset)
    {
        actor.GetMap()->PlayerRelocation(&actor, culuthas.GetPositionX() + distance,
            culuthas.GetPositionY() + offset, culuthas.GetPositionZ(), 0.0f);
    };
    auto placeAtRange = [&](float distance)
    {
        position(player, culuthas.GetObjectSize() + player.GetObjectSize() + distance, 0.0f);
    };
    auto update = [&](uint32 time)
    {
        for (uint32 elapsed = 0; elapsed < time; elapsed += 100)
        {
            culuthas.Update(100);
            Tick(player, 100);
            Tick(secondary, 100);
        }
    };
    auto engaged = [&](bool distant = false)
    {
        if (distant)
            placeAtRange(48.0f);
        else
            placeAtRange(8.0f);
        position(secondary, distant ? 45.0f : 7.0f, 2.0f);
        for (LootPlayer* actor : {&player, &secondary})
        {
            actor->SetMaxHealth(100000);
            actor->SetHealth(100000);
        }
        culuthas.AI()->AttackStart(&player);
        culuthas.SetInCombatWith(&player);
        player.SetInCombatWith(&culuthas);
        culuthas.AddThreat(&player, 1000.0f);
        culuthas.AddThreat(&secondary, 10.0f);
        Require(culuthas.getVictim() == &player && culuthas.isInCombat(), "Culuthas must engage both fixtures with distinct threat");
    };
    auto hit = [](uint32 spell, WorldObject const& target)
    {
        return std::find(CuluthasSpellHits.begin(), CuluthasSpellHits.end(), std::make_pair(spell, target.GetGUID())) != CuluthasSpellHits.end();
    };

    CuluthasSpellHits.clear();
    int32 const mana = culuthas.GetMaxPower(POWER_MANA);
    Require(mana > 0, "Culuthas must use its native mana pool");
    culuthas.SetPower(POWER_MANA, mana);
    update(1000);
    engaged();
    auto const initialMovement = culuthas.GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_ACTIVE);
    for (unsigned tick = 0; tick < 200; ++tick)
    {
        culuthas.SetPower(POWER_MANA, mana);
        update(100);
    }
    if (!repaired)
    {
        Require(initialMovement == CHASE_MOTION_TYPE && !CuluthasSpellHits.empty(),
            "The original generic AI must chase at the caster distance and use its fallback spell selection");
        culuthas.CombatStop(true);
        player.CombatStop(true);
        secondary.CombatStop(true);
        std::cout << "COUNTERFACTUAL original Culuthas chases inside the intended casting range and uses generic spells\n";
        return;
    }

    Require(hit(ChainFelfire, player) && (hit(Shadowfury, player) || hit(Shadowfury, secondary)) &&
        hit(Sleep, secondary) && !hit(Sleep, player), "Culuthas must complete each native cast on the authored targets");
    culuthas.DeleteFromThreatList(&secondary);
    secondary.CombatStop(true);
    position(secondary, 65.0f, 0.0f);

    // Keep relocation and mana as controlled inputs while polling the native graph.
    // The full creature ticks above already execute the spells and threat selection.
    auto poll = [&](int32 power, float distance)
    {
        placeAtRange(distance);
        for (unsigned tick = 0; tick < 5; ++tick)
        {
            culuthas.SetPower(POWER_MANA, power);
            ai->GetScript()->OnUpdate(100);
        }
        std::cout << "Culuthas range=" << distance << " power=" << power << " phase=" << phase()
                  << " chase=" << ai->CanCombatMove() << " in combat=" << culuthas.isInCombat() << std::endl;
    };
    poll(mana, 8.0f);
    Require(phase() == 1 && !ai->CanCombatMove(),
        "With full mana Culuthas must stop chasing at mid range measured from combat reach");

    poll(mana, 45.0f);
    Require(ai->CanCombatMove(), "The far range must resume chase");
    poll(mana, 8.0f);
    Require(!ai->CanCombatMove(), "Returning to the casting range must stop chase again");
    poll(mana, 3.0f);
    Require(ai->CanCombatMove(), "Close range must resume melee chase");
    for (unsigned cycle = 0; cycle < 2; ++cycle)
    {
        poll(mana / 20, 8.0f);
        Require(phase() == 2 && ai->CanCombatMove(), "Low mana must move the encounter into melee phase");
        poll(mana / 10, 8.0f);
        Require(phase() == 2, "Intermediate mana must preserve the low-mana combat mode");
        poll(mana, 8.0f);
        Require(phase() == 1 && !ai->CanCombatMove(), "Restored mana must return to the caster phase");
    }

    placeAtRange(80.0f);
    ai->EnterEvadeMode();
    player.CombatStop(true);
    secondary.CombatStop(true);
    for (unsigned tick = 0; tick < 100 && (culuthas.IsInEvadeMode() || phase() != 0); ++tick)
        update(100);
    update(100);
    Require(!culuthas.IsInEvadeMode() && !culuthas.isInCombat() && phase() == 0 && !ai->CanCombatMove(),
        "Reset must rearm the stationary initial state");
    CuluthasSpellHits.clear();
    engaged(true);
    update(300);
    Require(phase() == 1 && CuluthasSpellHits.empty(), "An out-of-range opener must still enter caster phase without a spell hit");
    placeAtRange(8.0f);
    update(9000);
    Require(phase() == 1 && hit(ChainFelfire, player), "The next engagement must recover the real Chain Felfire once the victim is in range");
    culuthas.CombatStop(true);
    player.CombatStop(true);
    secondary.CombatStop(true);
    std::cout << "PASS Culuthas native spell hits, threat target, repeated mana transitions, range and reset\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(+[](EXCEPTION_POINTERS* exception) -> LONG
    {
        std::cerr << "Native exception image offset 0x" << std::hex
            << (reinterpret_cast<uintptr_t>(exception->ExceptionRecord->ExceptionAddress) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)))
            << std::dec << '\n';
        return CrashTrace(exception);
    });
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
        bool const checkCombat = std::getenv("LEGION_CULUTHAS_COMBAT_TEST") != nullptr;
        auto combat = std::getenv("LEGION_CULUTHAS_COMBAT_MIGRATION");
        LoadTriangulation(marker, loot, arrival, checkCombat, combat);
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
        if (checkCombat)
            CheckCuluthasCombat(culuthas, player, visitor, combat != nullptr);
        CheckCrystal(player, visitor, tuluman, haramad, culuthas, hound, loot != nullptr);
        if (loot && arrival)
            CheckSpecialDelivery(player, visitor, haramad, PlacedCreature(map, 18481, 20375));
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
