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
    uint32 Amount = 1, OriginalPhaseId = 0;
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
constexpr LootRoute ArklonCrystal{10265,10264,19880,24647,20215,25540,28829,79.6006f,false,
    "10262,10264,10265,10308,30052","0",0,0,530,68,0,10262};
constexpr LootRoute ArchonWrapping{10405,10385,20482,26133,20458,26102,29591,6.2751f,false,
    "10339,10384,10385,10405,10406,10408,30052","35679",0,0,530,68,0,10406};
constexpr LootRoute OverlordWrapping{10405,10385,20482,26133,20459,26103,29591,7.0614f,false,
    "10339,10384,10385,10405,10406,10408,30052","35679",0,0,530,68,0,10406};
constexpr LootRoute RawFarahliteGiant{10290,0,20067,25161,18885,21572,29163,66.7486f,false,
    "10290,10293,30052","0",0,0,530,68,0,10293,0,80.0f,530,0,4};
constexpr LootRoute RawFarahliteBreaker{10290,0,20067,25161,18886,21577,29163,84.8993f,false,
    "10290,10293,30052","0",0,0,530,68,0,10293,0,80.0f,530,0,4};
constexpr LootRoute RawFarahliteCragskaar{10290,0,20067,25161,20202,25448,29163,5.939f,false,
    "10290,10293,30052","0",0,0,530,68,0,10293,0,80.0f,530,0,4};
constexpr LootRoute ManaWraithEssence{10224,10225,19709,24020,18864,21164,28527,32.8936f,false,
    "10186,10224,10225,10226,30052","0",0,0,530,68,0,10226,0,80.0f,530,0,7,5001};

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
    if (route.NextQuest == 10406)
    {
        shadow("smart_scripts", "(source_type=0 AND entryorguid IN(20482,20802)) OR (source_type=9 AND entryorguid=2080200)");
        shadow("creature_text", "CreatureID IN(20482,20802)");
        shadow("waypoints", "entry=20802");
    }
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
    if ((route.ExtraSpawn && migration) || route.NextQuest == 10406)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
        if (route.NextQuest == 10406)
        {
            sSmartWaypointMgr->LoadFromDB();
            sCreatureTextMgr->LoadCreatureTexts();
        }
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

void CheckAmeerHandoff(LootPlayer& player, Creature& giver)
{
    constexpr uint32 EscortQuest = 10406, Demolitionist = 20802, FollowUp = 10408;
    Require(player.GetSummonList(Demolitionist)->empty(), "Lifting the wrapping must not summon the next quest actor");
    Accept(player, giver, EscortQuest);
    auto& map = *player.GetMap();
    Creature* demolitionist = nullptr;
    for (uint32 elapsed = 0; elapsed < 4000 && !demolitionist; elapsed += 100)
    {
        Tick(player, 100);
        for (auto const& guid : *player.GetSummonList(Demolitionist))
            if ((demolitionist = map.GetCreature(guid)))
                break;
    }
    Require(player.GetQuestStatus(EscortQuest) == QUEST_STATUS_INCOMPLETE && demolitionist && demolitionist->ToTempSummon() &&
        demolitionist->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "Accepting 10406 must summon the player's actual demolitionist");
    std::cout << "PASS Ameer accepted 10406 and summoned the player's own demolitionist\n";
    if (!std::getenv("LEGION_AMEER_FULL_ESCORT"))
        return;
    for (uint32 elapsed = 0; elapsed < 150000 && player.GetQuestStatus(EscortQuest) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        Require(demolitionist->IsAlive() && !demolitionist->IsDespawn(), "The real demolitionist must remain present while escorted");
        if (elapsed % 1000 == 0)
            MovePlayer(player, *demolitionist);
        demolitionist->Update(100);
        (map.*Access(ManaforgeMoveQueueTag{}))();
        Tick(player, 100);
    }
    Require(player.GetQuestStatus(EscortQuest) == QUEST_STATUS_COMPLETE, "The original escort route and timed sabotage must complete 10406");
    Reward(player, giver, EscortQuest);
    Require(giver.hasQuest(FollowUp) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(FollowUp), false),
        "Ameer must offer Nexus-King Salhadaar after actual demolitionist turn-in");
    std::cout << "PASS Ameer summoned the demolitionist, completed its native escort and offered 10408\n";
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
        if (route.Quest == ManaWraithEssence.Quest)
        {
            constexpr uint32 Fuselage = 19570, FuselageSpawn = 23679, TrepReport = 10225, MatrixCrystals = 28526;
            auto& rocketChief = PlacedCreature(map, Fuselage, FuselageSpawn);
            player.SetRewardedQuest(10186);
            MovePlayer(player, rocketChief);
            Accept(player, rocketChief, TrepReport);
            Require(player.GetItemCount(MatrixCrystals) == 1, "The original report must issue one set of matrix crystals");
            MovePlayer(player, giver);
            Reward(player, giver, TrepReport);
            Require(!player.HasItemCount(MatrixCrystals, 1, true), "Trep must receive the report's supplied crystals");
        }
        else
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
    if (route.OriginalPhaseId)
    {
        Require(creature.HasPhaseId(route.OriginalPhaseId) == baseline,
            "The Mana Wraith must load its original or restored phase from the placement");
        if (baseline)
        {
            Require(!player.InSamePhase(&creature) && !player.canSeeOrDetect(&creature),
                "The unrelated phase must hide the original Mana Wraith from its quest player");
            std::cout << "COUNTERFACTUAL the unrelated phase hid the original Mana Wraith\n";
            // After reproducing the visibility defect, isolate the old corpse and cleanup behavior.
            creature.SetPhaseId({}, false);
        }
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
    if (baseline && route.OriginalPhaseId)
        creature.SetPhaseId({}, false);

    auto lootFromEligibleCorpse = [&](bool petFinisher)
    {
        uint32 const before = player.GetItemCount(route.Item);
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
            Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(route.Item) == before,
                "Death alone must not grant the quest item");
            if (LootQuestItem(player, creature, route.Item))
            {
                QuestStatus const expected = before + 1 == route.Amount ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE;
                Require(player.GetQuestStatus(route.Quest) == expected && player.GetItemCount(route.Item) == before + 1,
                    "Each eligible corpse must yield one item and the full required stack must complete the objective");
                Require(!LootQuestItem(player, creature, route.Item) && player.GetItemCount(route.Item) == before + 1,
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
    auto gather = [&]
    {
        for (uint32 count = 0; count < route.Amount; ++count)
        {
            Respawn(creature);
            lootFromEligibleCorpse(route.Amount > 1 && count % 2 == 0);
        }
    };
    gather();
    if (route.Amount > 1)
    {
        Respawn(creature);
        MovePlayer(player, creature);
        Defeat(creature, player, player);
        Require(!LootQuestItem(player, creature, route.Item) && player.GetItemCount(route.Item) == route.Amount,
            "A fresh corpse must not produce quest loot after the full required stack");
        Abandon(player, route.Quest);
        Require(!player.HasItemCount(route.Item, 1, true), "Abandonment must also clear the whole completed stack");
        accept();
        gather();
    }
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(route.Item, 1, true),
        "The original giver must reward the quest and consume the item");
    if (route.NextQuest)
        Require(giver.hasQuest(route.NextQuest) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.NextQuest), false),
            "The original questgiver must offer the actual successor after turn-in");
    if (route.NextQuest == 10406)
        CheckAmeerHandoff(player, giver);
    if (route.Quest == ManaWraithEssence.Quest)
    {
        constexpr uint32 Extractor = 28547;
        Accept(player, giver, route.NextQuest);
        Require(player.GetQuestStatus(route.NextQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Extractor) == 1,
            "Trep must issue a single original extractor on acceptance of Elemental Power Extraction");
        Abandon(player, route.NextQuest);
        Require(!player.HasItemCount(Extractor, 1, true), "The normal abandonment packet must remove the unused extractor");
        std::cout << "PASS Trep received the matrix crystals and issued the extractor on the original follow-up\n";
    }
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
        bool const arklon = std::getenv("LEGION_ARKLON_CRYSTAL") != nullptr;
        bool const mana = std::getenv("LEGION_MANA_WRAITH_ESSENCE") != nullptr;
        std::string_view const raw = std::getenv("LEGION_RAW_FARAHLITE") ? std::getenv("LEGION_RAW_FARAHLITE") : "";
        auto const* wrapping = std::getenv("LEGION_ETHEREUM_WRAPPING");
        Require(int(doomclaw) + int(annihilator) + int(tiara) + int(roster) + int(hammer) + int(farahlite) + int(arklon) +
            int(mana) + int(!raw.empty()) + int(bool(wrapping)) <= 1,
            "Select a single quest loot route");
        Require(!wrapping || std::string_view(wrapping) == "archon" || std::string_view(wrapping) == "overlord",
            "Select the original Archon or Overlord wrapping source");
        Require(raw.empty() || raw == "giant" || raw == "breaker" || raw == "cragskaar", "Select an original Raw Farahlite source");
        auto const* migration = std::getenv(wrapping ? "LEGION_ETHEREUM_WRAPPING_MIGRATION" : farahlite ? "LEGION_FARAHLITE_CORE_MIGRATION" :
            mana ? "LEGION_MANA_WRAITH_ESSENCE_MIGRATION" : !raw.empty() ? "LEGION_RAW_FARAHLITE_MIGRATION" :
            arklon ? "LEGION_ARKLON_CRYSTAL_MIGRATION" : hammer ? "LEGION_KIRINVAR_HAMMER_MIGRATION" :
            tiara ? "LEGION_PERENOLDE_TIARA_MIGRATION" : roster ? "LEGION_BNAAR_ROSTER_MIGRATION" :
            annihilator ? "LEGION_ANNIHILATOR_SERVO_MIGRATION" :
            doomclaw ? "LEGION_DOOMCLAW_QUEST_LOOT_MIGRATION" : "LEGION_MARKARU_HEART_MIGRATION");
        LootRoute const& route = wrapping ? (std::string_view(wrapping) == "archon" ? ArchonWrapping : OverlordWrapping) :
            !raw.empty() ? (raw == "giant" ? RawFarahliteGiant : raw == "breaker" ? RawFarahliteBreaker : RawFarahliteCragskaar) :
            mana ? ManaWraithEssence :
            arklon ? ArklonCrystal : farahlite ? Farahlite : hammer ? SmithingHammer : tiara ? Tiara : roster ? Roster :
            annihilator ? Annihilator : doomclaw ? Doomclaw : Markaru;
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
        LoadQuestLootFixture(route, migration, {}, mana ? ",23679" : "");
        CheckQuestLoot(route, migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
#endif
