#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"

namespace
{
struct LootRoute
{
    uint32 Quest, Prerequisite, Giver, GiverSpawn, Creature, CreatureSpawn, Item;
    float OriginalChance;
    bool OriginalSpawnPhased;
    char const* FamilyQuests;
    char const* NativeSpell;
    uint32 QuestObject = 0, QuestObjectSpawn = 0;
    uint32 Map = MapId, Level = 68, Reputation = 0, NextQuest = 0, ExtraSpawn = 0;
    float RepairedChance = 100.0f;
    uint32 CreatureMap = Map, LootMode = 0;
};

constexpr LootRoute Markaru{10429,10427,20871,27207,20775,27003,29768,91.4894f,false,"10426,10427,10429,30052","36627"};
constexpr LootRoute Doomclaw{10235,10234,19728,24081,19738,24264,28563,77.0825f,true,
    "10206,10234,10235,10237,10247,10248,10249,10262,10264,10265,10333,30052","0"};
constexpr LootRoute Annihilator{10261,0,19645,23743,18856,21115,28787,55.9175f,false,"10261,10701,30052","0",183811,10013};
constexpr LootRoute Tiara{543,0,2285,265851,2417,131648,3684,71.5398f,false,"543,30052","0",0,0,0,35,0,0,344217};
constexpr LootRoute Roster{10189,11039,19468,23403,19635,23729,28376,40.6489f,false,
    "10189,10193,10194,10197,10198,10200,10329,10330,10338,10365,10652,11039,30052","0",0,0,530,68,934,10193};
constexpr LootRoute SmithingHammer{10331,0,20463,26114,20409,25999,29365,54.9613f,false,
    "10331,10332,30052","0",0,0,530,68,0,10332,0,80.0f};
constexpr LootRoute Farahlite{10293,10290,20067,25161,20202,25448,29164,76.9629f,false,"10290,10293,30052","0"};

void ShadowQuestLootTable(std::string const& table, std::string const& filter)
{
    std::string const seed = "quest_loot_seed_" + table;
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + seed + " LIKE " + table).c_str());
    WorldDatabase.DirectExecute(("INSERT INTO " + seed + " SELECT * FROM " + table + " WHERE " + filter).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " LIKE " + seed).c_str());
    auto const definition = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
    Require(definition && definition->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "The quest loot probe requires temporary world rows");
    WorldDatabase.DirectExecute(("INSERT INTO " + table + " SELECT * FROM " + seed).c_str());
}

void LoadQuestLootFixture(LootRoute const& route, char const* migration, std::string const& extraConditions = {},
    std::string const& extraCreatures = {}, uint32 extraLoot = 0)
{
    auto const& shadow = ShadowQuestLootTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(" + std::string(route.FamilyQuests) + ")";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        shadow(table, "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("quest_visual_effect", "ID=251645");
    shadow("creature", Trinity::StringFormat("map IN(%u,%u) AND guid IN(%u,%u,%u%s)", route.Map, route.CreatureMap,
        route.CreatureSpawn, route.GiverSpawn, route.ExtraSpawn, extraCreatures.c_str()));
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    if (route.QuestObject)
    {
        shadow("gameobject", Trinity::StringFormat("map=%u AND guid=%u", route.Map, route.QuestObjectSpawn));
        shadow("gameobject_queststarter", "id=" + std::to_string(route.QuestObject));
    }
    auto const creatureEntry = std::to_string(route.Creature);
    shadow("creature_loot_template", Trinity::StringFormat("Entry IN(%u,%u) OR Item=%u", route.Creature, extraLoot, route.Item));
    if (route.ExtraSpawn)
        shadow("smart_scripts", "source_type=0 AND entryorguid IN(" + creatureEntry + ",-" + std::to_string(route.ExtraSpawn) + ")");
    shadow("conditions", "(SourceTypeOrReferenceId=1 AND SourceEntry=" + std::to_string(route.Item) + ") OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId IN(13,17) AND SourceEntry=" + route.NativeSpell + ")" + extraConditions);
    if (migration)
        ApplyQuestLootMigration(migration);
    if (route.ExtraSpawn)
    {
        auto const scripts = WorldDatabase.Query(("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=" + creatureEntry).c_str());
        Require(scripts && scripts->Fetch()[0].GetUInt32() == (migration ? 3 : 0),
            "The original and repaired Grel'borg must load their own combat rows");
    }
    auto const lootFilter = Trinity::StringFormat(" WHERE Entry=%u AND Item=%u", route.Creature, route.Item);
    auto const loot = WorldDatabase.Query(("SELECT Chance,QuestRequired,MinCount,MaxCount,LootMode FROM creature_loot_template" + lootFilter).c_str());
    Require(loot && loot->GetRowCount() == 1 && loot->Fetch()[1].GetBool() && loot->Fetch()[2].GetUInt32() == 1 &&
        loot->Fetch()[3].GetUInt32() == 1 && loot->Fetch()[4].GetUInt32() == route.LootMode,
        "The original creature must have one quest-only item in the appropriate loot mode");
    if (migration)
        Require(loot->Fetch()[0].GetFloat() == route.RepairedChance, "The repaired loot row must match the archival drop chance");
    else
    {
        Require(std::abs(loot->Fetch()[0].GetFloat() - route.OriginalChance) < 0.00005f, "The original chance is required for the baseline");
        // Make the original abandonment case deterministic without changing the quest cleanup data.
        WorldDatabase.DirectExecute(("UPDATE creature_loot_template SET Chance=100" + lootFilter).c_str());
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
    if (route.QuestObject)
    {
        sObjectMgr->LoadPageTexts();
        sObjectMgr->LoadGameObjectTemplate();
        sObjectMgr->LoadGameobjects();
        sQuestDataStore->LoadGameobjectQuestRelations();
    }
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    if (route.ExtraSpawn && migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
        sSmartScriptMgr->LoadSmartAIFromDB();
    }
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original creature loot list must load");
    if (extraConditions.empty() && WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

void CheckTiaraCombat(Creature& creature, LootPlayer& player)
{
    constexpr uint32 RainOfFire = 11990, FlameWard = 4979, Bloodlust = 6742;
    Require(creature.AI(), "Grel'borg must use its restored AI");
    MovePlayer(player, creature);
    player.SetMaxHealth(100000);
    player.SetHealth(100000);
    creature.SetHealth(creature.GetMaxHealth() * 3 / 5);
    creature.AI()->AttackStart(&player);
    creature.SetInCombatWith(&player);
    player.SetInCombatWith(&creature);
    Require(creature.getVictim() == &player, "Grel'borg must engage an eligible player");
    bool ward = false;
    bool rain = false;
    bool bloodlust = false;
    for (uint32 elapsed = 0; elapsed < 10000 && !(ward && rain && bloodlust); elapsed += 100)
    {
        creature.Update(100);
        Tick(player, 100);
        ward = ward || creature.HasAura(FlameWard);
        bloodlust = bloodlust || creature.HasAura(Bloodlust);
        for (auto slot : {CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL})
            if (auto* spell = creature.GetCurrentSpell(slot))
                rain = rain || spell->GetSpellInfo()->Id == RainOfFire;
    }
    Require(ward && rain && bloodlust, "Grel'borg must use Flame Ward, Rain of Fire and Bloodlust during combat");
    std::cout << "PASS Grel'borg uses native Quick Flame Ward, Rain of Fire and Bloodlust\n";
}

void CheckQuestLoot(LootRoute const& route, bool baseline)
{
    Map map(route.Map, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, route.Giver, route.GiverSpawn);
    auto& creature = PlacedCreature(map, route.Creature, route.CreatureSpawn);
    if (route.ExtraSpawn)
        Require(bool(sObjectMgr->GetCreatureData(route.ExtraSpawn)) == baseline,
            "Only the original data must contain the duplicate Grel'borg");
    GameObject* poster = route.QuestObject ? &PlacedObject(map, route.QuestObjectSpawn) : nullptr;
    LootPlayer player(Session(), map, route.Quest * 1000 + 1, giver.GetPosition());
    LootPlayer visitor(Session(), map, route.Quest * 1000 + 2, giver.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        InitializePlayer(*actor, actor == &player ? RACE_HUMAN : RACE_ORC);
        actor->SetLevel(route.Level);
    }
    auto accept = [&]
    {
        if (!poster)
            Accept(player, giver, route.Quest);
        else
        {
            Require(poster->GetEntry() == route.QuestObject && poster->hasQuest(route.Quest), "The original poster must offer the quest");
            MovePlayer(player, *poster);
            WorldPackets::GameObject::GameObjectUse open{WorldPacket(CMSG_GAME_OBJ_USE)};
            open.Guid = poster->GetGUID();
            player.GetSession()->HandleGameObjectUse(open);
            WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
            packet.QuestGiverGUID = poster->GetGUID();
            packet.QuestID = route.Quest;
            player.GetSession()->HandleQuestGiverAcceptQuest(packet);
        }
    };
    if (route.Prerequisite)
    {
        accept();
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The original offer must require its predecessor");
        player.SetRewardedQuest(route.Prerequisite);
    }
    if (route.Reputation)
    {
        accept();
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The original offer must check Scryers reputation");
        player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(route.Reputation), 9000);
    }
    accept();
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original quest must be available from its offer");

    MovePlayer(player, creature);
    if (baseline && route.OriginalSpawnPhased)
    {
        Require(!player.InSamePhase(&creature) && !player.canSeeOrDetect(&creature), "The original phase must hide Doomclaw from the quest player");
        std::cout << "COUNTERFACTUAL the original Doomclaw was hidden from the accepted quest player\n";
        // Isolate the original abandonment issue after reproducing the phase defect.
        creature.SetPhaseMask(1, true);
    }
    Require(player.InSamePhase(&creature) && player.canSeeOrDetect(&creature), "The placed target must be visible to the quest player");
    MovePlayer(visitor, creature);
    Defeat(creature, visitor, visitor);
    Require(!LootQuestItem(visitor, creature, route.Item) && !visitor.HasItemCount(route.Item, 1, true),
        "Killing without the quest must not generate the item for that killer");
    Respawn(creature);
    if (baseline && route.OriginalSpawnPhased)
    {
        Require(!player.InSamePhase(&creature), "The respawn must retain the original incompatible phase from its spawn row");
        creature.SetPhaseMask(1, true);
    }

    auto lootFromEligibleCorpse = [&](bool petFinisher)
    {
        unsigned const maxAttempts = !baseline && route.RepairedChance < 100.0f ? 24 : 1;
        for (unsigned attempt = 0; attempt < maxAttempts; ++attempt)
        {
            if (attempt)
                Respawn(creature);
            MovePlayer(player, creature);
            if (petFinisher)
            {
                ResearchPet pet(player, map);
                pet.setFaction(player.getFaction());
                Defeat(creature, player, pet);
            }
            else
                Defeat(creature, player, player);
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(route.Item),
                "Death alone must not grant the quest item");
            if (LootQuestItem(player, creature, route.Item))
            {
                Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(route.Item) == 1,
                    "The eligible player must loot exactly one item and complete the objective");
                Require(!LootQuestItem(player, creature, route.Item) && player.GetItemCount(route.Item) == 1,
                    "Looting the corpse again must not duplicate the quest item");
                return;
            }
        }
        Require(false, "The eligible player must receive the quest item from the original corpse");
    };
    if (route.ExtraSpawn && !baseline)
        CheckTiaraCombat(creature, player);
    lootFromEligibleCorpse(true);

    Abandon(player, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The normal abandonment packet must remove the accepted quest");
    if (baseline)
    {
        Require(player.GetItemCount(route.Item) == 1, "The original omission must leave the looted item after abandoning");
        std::cout << "COUNTERFACTUAL the original " << creature.GetName() << " quest item remained in inventory after abandonment\n";
        return;
    }
    Require(!player.HasItemCount(route.Item, 1, true), "Abandonment must remove the quest-only item");

    accept();
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(route.Item),
        "Reacceptance must start without a stale item");
    Respawn(creature);
    lootFromEligibleCorpse(false);
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(route.Item, 1, true),
        "The original giver must reward the quest and consume the item");
    if (route.NextQuest)
        Require(giver.hasQuest(route.NextQuest) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.NextQuest), false),
            "The original questgiver must offer the actual successor after turn-in");
    std::cout << "PASS " << creature.GetName() << " quest admission, visibility, ineligible and pet kills, corpse loot, abandonment, retry and native reward\n";
}
}

#ifndef NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
int main(int argc, char** argv)
{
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
        bool const doomclaw = std::getenv("LEGION_DOOMCLAW_QUEST_LOOT") != nullptr;
        bool const annihilator = std::getenv("LEGION_ANNIHILATOR_SERVO") != nullptr;
        bool const tiara = std::getenv("LEGION_PERENOLDE_TIARA") != nullptr;
        bool const roster = std::getenv("LEGION_BNAAR_ROSTER") != nullptr;
        bool const hammer = std::getenv("LEGION_KIRINVAR_HAMMER") != nullptr;
        bool const farahlite = std::getenv("LEGION_FARAHLITE_CORE") != nullptr;
        Require(int(doomclaw) + int(annihilator) + int(tiara) + int(roster) + int(hammer) + int(farahlite) <= 1, "Select a single quest loot route");
        auto const* migration = std::getenv(farahlite ? "LEGION_FARAHLITE_CORE_MIGRATION" : hammer ? "LEGION_KIRINVAR_HAMMER_MIGRATION" :
            tiara ? "LEGION_PERENOLDE_TIARA_MIGRATION" : roster ? "LEGION_BNAAR_ROSTER_MIGRATION" :
            annihilator ? "LEGION_ANNIHILATOR_SERVO_MIGRATION" :
            doomclaw ? "LEGION_DOOMCLAW_QUEST_LOOT_MIGRATION" : "LEGION_MARKARU_HEART_MIGRATION");
        LootRoute const& route = farahlite ? Farahlite : hammer ? SmithingHammer : tiara ? Tiara : roster ? Roster : annihilator ? Annihilator : doomclaw ? Doomclaw : Markaru;
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{route.Map,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{route.Map,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        sWorld->setRate(RATE_DROP_ITEM_POOR, 1.0f);
        sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.0f);
        sWorld->setRate(RATE_DROP_ZONE_LOOT, 1.0f);
        if (route.QuestObject)
        {
            LoadGameObjectModelList(argv[2]);
            HashMapHolder<GameObject>::SetSize(1024);
        }
        LoadQuestLootFixture(route, migration);
        CheckQuestLoot(route, migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
#endif
