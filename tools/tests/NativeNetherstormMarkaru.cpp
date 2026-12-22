#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include <fstream>

namespace
{
struct LootRoute
{
    uint32 Quest, Prerequisite, Giver, GiverSpawn, Creature, CreatureSpawn, Item;
    float OriginalChance;
    bool OriginalSpawnPhased;
    char const* FamilyQuests;
    char const* NativeSpell;
};

constexpr LootRoute Markaru{10429,10427,20871,27207,20775,27003,29768,91.4894f,false,"10426,10427,10429,30052","36627"};
constexpr LootRoute Doomclaw{10235,10234,19728,24081,19738,24264,28563,77.0825f,true,
    "10206,10234,10235,10237,10247,10248,10249,10262,10264,10265,10333,30052","0"};

void LoadQuestLootFixture(LootRoute const& route, char const* migration)
{
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        std::string const seed = "quest_loot_seed_" + table;
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + seed + " LIKE " + table).c_str());
        WorldDatabase.DirectExecute(("INSERT INTO " + seed + " SELECT * FROM " + table + " WHERE " + filter).c_str());
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " LIKE " + seed).c_str());
        auto const definition = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(definition && definition->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The quest loot probe requires temporary world rows");
        WorldDatabase.DirectExecute(("INSERT INTO " + table + " SELECT * FROM " + seed).c_str());
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(" + std::string(route.FamilyQuests) + ")";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        shadow(table, "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("quest_visual_effect", "ID=251645");
    shadow("creature", Trinity::StringFormat("map=530 AND guid IN(%u,%u)", route.CreatureSpawn, route.GiverSpawn));
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    auto const creatureEntry = std::to_string(route.Creature);
    shadow("creature_loot_template", "Entry=" + creatureEntry);
    shadow("conditions", "(SourceTypeOrReferenceId=1 AND SourceGroup=" + creatureEntry + ") OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR "
        "(SourceTypeOrReferenceId IN(13,17) AND SourceEntry=" + route.NativeSpell + ")");
    if (migration)
    {
        for (int repeat = 0; repeat < 2; ++repeat)
        {
            std::ifstream sql(migration);
            Require(bool(sql), "Cannot read the quest loot migration");
            for (std::string statement; std::getline(sql, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    auto const lootFilter = Trinity::StringFormat(" WHERE Entry=%u AND Item=%u", route.Creature, route.Item);
    auto const loot = WorldDatabase.Query(("SELECT Chance,QuestRequired,MinCount,MaxCount FROM creature_loot_template" + lootFilter).c_str());
    Require(loot && loot->GetRowCount() == 1 && loot->Fetch()[1].GetBool() && loot->Fetch()[2].GetUInt32() == 1 &&
        loot->Fetch()[3].GetUInt32() == 1, "The original creature must have one quest-only item in its loot list");
    if (migration)
        Require(loot->Fetch()[0].GetFloat() == 100.0f, "Every eligible corpse must contain its quest item");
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
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original creature loot list must load");
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

void Defeat(Creature& creature, LootPlayer& player, Unit& finisher)
{
    if (!finisher.IsValidAttackTarget(&creature))
        std::cerr << "Attack admission: creature faction " << creature.getFaction()
                  << ", finisher faction " << finisher.getFaction()
                  << ", creature flags " << creature.GetUInt32Value(UNIT_FIELD_FLAGS)
                  << ", reactions " << int(creature.GetReactionTo(&finisher)) << "/" << int(finisher.GetReactionTo(&creature))
                  << ", phase masks " << creature.GetPhaseMask() << "/" << finisher.GetPhaseMask()
                  << ", visible " << finisher.canSeeOrDetect(&creature) << ", alive " << creature.IsAlive() << '\n';
    Require(finisher.IsValidAttackTarget(&creature), "The original creature must be attackable by the quest player or pet");
    auto const damage = uint32(std::ceil(double(creature.GetHealth(&finisher)) *
        std::max(1.0f, creature.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&creature, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!creature.IsAlive(), "The real final blow must kill the creature");
}

void Respawn(Creature& creature)
{
    creature.RemoveCorpse(false);
    creature.Respawn();
    creature.Update(500);
    Require(creature.IsAlive(), "The original creature must respawn for the next eligible kill");
}

bool LootQuestItem(LootPlayer& player, Creature& creature, uint32 itemId)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = creature.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    bool found = false;
    for (auto* loot : {&creature.loot, player.GetPersonalLoot(creature.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [itemId](auto const& item) { return item.Loot.ItemID == itemId; });
            if (slot != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                found = true;
                break;
            }
        }
    player.GetSession()->DoLootRelease(creature.GetGUID());
    return found;
}

void CheckQuestLoot(LootRoute const& route, bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, route.Giver, route.GiverSpawn);
    auto& creature = PlacedCreature(map, route.Creature, route.CreatureSpawn);
    LootPlayer player(Session(), map, route.Quest * 1000 + 1, giver.GetPosition());
    LootPlayer visitor(Session(), map, route.Quest * 1000 + 2, giver.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        InitializePlayer(*actor, actor == &player ? RACE_HUMAN : RACE_ORC);
        actor->SetLevel(68);
    }
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The original offer must require its predecessor");
    player.SetRewardedQuest(route.Prerequisite);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original quest must be available after its prerequisite");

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

    MovePlayer(player, creature);
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        Defeat(creature, player, pet);
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(route.Item),
        "Death alone must not grant the quest item");
    Require(LootQuestItem(player, creature, route.Item) && player.GetItemCount(route.Item) == 1 &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The owner of the pet killer must loot exactly one quest item");
    Require(!LootQuestItem(player, creature, route.Item) && player.GetItemCount(route.Item) == 1,
        "Looting the corpse again must not duplicate the quest item");

    Abandon(player, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The normal abandonment packet must remove the accepted quest");
    if (baseline)
    {
        Require(player.GetItemCount(route.Item) == 1, "The original omission must leave the looted item after abandoning");
        std::cout << "COUNTERFACTUAL the original " << creature.GetName() << " quest item remained in inventory after abandonment\n";
        return;
    }
    Require(!player.HasItemCount(route.Item, 1, true), "Abandonment must remove the quest-only item");

    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(route.Item),
        "Reacceptance must start without a stale item");
    Respawn(creature);
    MovePlayer(player, creature);
    Defeat(creature, player, player);
    Require(LootQuestItem(player, creature, route.Item) && player.GetItemCount(route.Item) == 1,
        "The fresh attempt must loot one new item from the actual corpse");
    Reward(player, giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(route.Item, 1, true),
        "The original giver must reward the quest and consume the item");
    std::cout << "PASS " << creature.GetName() << " quest admission, visibility, ineligible and pet kills, corpse loot, abandonment, retry and native reward\n";
}
}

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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const doomclaw = std::getenv("LEGION_DOOMCLAW_QUEST_LOOT") != nullptr;
        auto const* migration = std::getenv(doomclaw ? "LEGION_DOOMCLAW_QUEST_LOOT_MIGRATION" : "LEGION_MARKARU_HEART_MIGRATION");
        LootRoute const& route = doomclaw ? Doomclaw : Markaru;
        LoadQuestLootFixture(route, migration);
        CheckQuestLoot(route, migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
