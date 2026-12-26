#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"
#include "GossipData.h"

void AddSC_netherstorm_dabiri();
void AddSC_netherstorm_dimensius();

struct UltrisTextRepeatTag { using Type = CreatureTextRepeatMap CreatureTextMgr::*; friend Type Access(UltrisTextRepeatTag); };
template struct FixtureAccess<UltrisTextRepeatTag, &CreatureTextMgr::mTextRepeatMap>;

namespace
{
constexpr uint32 Wings = 10438, Conduit = 20899, Camera = 20933;
constexpr uint32 FirstExplosion = 35761, Pulse = 35763;

void LoadUltris(char const* wings, char const* dimensius, char const* consume, char const* effects)
{
    Require(wings && dimensius && consume, "The three released Netherstorm migrations are required");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN(10437,10438,10439,30052)");
    ShadowQuestLootTable("quest_objectives", "QuestID IN(10437,10438,10439,30052)");
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN(10437,10438,10439,30052)");
    ShadowQuestLootTable("creature_questender", "quest IN(10437,10438,10439,30052)");
    ShadowQuestLootTable("creature_template", "entry IN(299,19554,19565,20899,20907,20933,20985,21780)");
    ShadowQuestLootTable("creature", "guid IN(23634,23640,27266,27268,27312,27356,27362,27379)");
    ShadowQuestLootTable("creature_text", "CreatureID IN(19554,20907,20985)");
    ShadowQuestLootTable("gameobject_template", "entry=184643");
    ShadowQuestLootTable("gameobject", "id=184643 OR guid BETWEEN 420638 AND 420641");
    ShadowQuestLootTable("gossip_menu", "MenuID IN(8228,8230)");
    ShadowQuestLootTable("gossip_menu_option", "MenuID IN(8228,8230)");
    ShadowQuestLootTable("smart_scripts", "entryorguid IN(19554,19565,20899,20933,20985,2093300,-23634,-23640,-27266,-27379)");
    ShadowQuestLootTable("conditions", "SourceEntry IN(35734,37422) AND SourceTypeOrReferenceId IN(13,17)");
    ShadowQuestLootTable("spell_script_names", "spell_id=37422");
    ApplyQuestLootMigration(wings);
    ApplyQuestLootMigration(dimensius);
    ApplyQuestLootMigration(consume);
    if (effects)
        ApplyQuestLootMigration(effects);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sCreatureTextMgr->LoadCreatureTexts();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_netherstorm_dabiri();
    AddSC_netherstorm_dimensius();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

struct ShakeObserver final : SmartAI
{
    explicit ShakeObserver(Creature* creature) : SmartAI(creature) { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (caster == me)
        {
            if (spell->Id == FirstExplosion)
                ++First;
            else if (spell->Id == Pulse)
                ++Pulses;
        }
        SmartAI::SpellHit(caster, spell);
    }

    unsigned First = 0, Pulses = 0;
};

bool HeardConduitLine(Creature const& boss)
{
    auto const& history = sCreatureTextMgr->*Access(UltrisTextRepeatTag{});
    auto const it = history.find(boss.GetGUIDLow());
    return it != history.end() && it->second.contains(1);
}

void CheckUltris(bool repaired)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& dabiri = PlacedCreature(map, 20907, 27268);
    auto& conduit = PlacedCreature(map, Conduit, 27266);
    auto& boss = PlacedCreature(map, 19554, 23634);
    auto& storm = PlacedCreature(map, 19565, 23640);
    auto& first = PlacedCreature(map, Camera, 27356);
    auto& second = PlacedCreature(map, Camera, 27362);
    auto& outside = PlacedCreature(map, Camera, 27312);
    std::array<Creature*, 3> const emitters{&first, &second, &outside};
    for (Creature* emitter : emitters)
        Require(emitter->AIM_Initialize(new ShakeObserver(emitter)), "Install the native explosion observer");

    LootPlayer player(Session(), map, 10438021, dabiri.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.SetRewardedQuest(10437);
    Accept(player, dabiri, Wings);
    MovePlayer(player, conduit);
    Require(player.GetQuestStatus(Wings) == QUEST_STATUS_INCOMPLETE && storm.IsInWorld() && !HeardConduitLine(boss),
        "The storm must start present and Dimensius must await the conduit death");
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    Defeat(conduit, player, pet);
    Require(player.GetQuestObjectiveData(Wings, Conduit) == 1 && player.GetQuestStatus(Wings) == QUEST_STATUS_COMPLETE,
        "The actual pet killing blow must retain the original one-credit objective");

    Require(!conduit.IsInRange(&outside, 0.0f, 100.0f), "The distant control must lie beyond the native radius and model sizes");
    bool stormRemoved = false;
    for (uint32 elapsed = 0; elapsed < 7000; elapsed += 100)
    {
        for (Creature* emitter : emitters)
            emitter->Update(100);
        if (!stormRemoved)
        {
            storm.Update(100);
            stormRemoved = storm.IsDespawn() || !storm.IsVisible() || !storm.IsInWorld();
        }
        Tick(player, 100);
    }
    auto& nearCasts = *static_cast<ShakeObserver*>(first.AI());
    auto& otherCasts = *static_cast<ShakeObserver*>(second.AI());
    auto& outsideCasts = *static_cast<ShakeObserver*>(outside.AI());
    std::cout << "Ultris native spell visuals=" << sSpellMgr->GetSpellInfo(FirstExplosion)->GetSpellVisual(&first)
        << '/' << sSpellMgr->GetSpellInfo(Pulse)->GetSpellVisual(&first) << '\n';
    std::cout << "Ultris near=" << nearCasts.First << '/' << nearCasts.Pulses << " second=" << otherCasts.First << '/'
        << otherCasts.Pulses << " outside=" << outsideCasts.First << '/' << outsideCasts.Pulses
        << " storm removed=" << stormRemoved << " Dimensius line=" << HeardConduitLine(boss) << '\n';
    Require(outsideCasts.First == 0 && outsideCasts.Pulses == 0 && boss.IsAlive() && boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE),
        "A distant shaker and the independent dormant boss must remain unchanged");
    Require(nearCasts.First == uint32(repaired) && otherCasts.First == uint32(repaired) && nearCasts.Pulses == 5u * repaired &&
        otherCasts.Pulses == 5u * repaired && stormRemoved == repaired && HeardConduitLine(boss) == repaired,
        "The original conduit death must dispatch one blast, five timed pulses, the storm collapse and the dormant boss line only with the repair");
    MovePlayer(player, dabiri);
    Reward(player, dabiri, Wings);
    Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(10439), false), "Dabiri must still offer Dimensius after the real turn-in");
    std::cout << (repaired ? "PASS Ultris effects on the original pet kill, fallback and native turn-in\n" :
        "COUNTERFACTUAL original Ultris death has no explosion, storm collapse or boss line\n");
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native strings did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Ultris databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        sWorld->setFloatConfig(CONFIG_LISTEN_RANGE_YELL, 300.0f);
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto const* effects = std::getenv("LEGION_ULTRIS_EFFECTS_MIGRATION");
        LoadUltris(std::getenv("LEGION_NETHERY_WINGS_MIGRATION"), std::getenv("LEGION_DIMENSIUS_MIGRATION"),
            std::getenv("LEGION_DIMENSIUS_CONSUME_MIGRATION"), effects);
        CheckUltris(effects != nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
