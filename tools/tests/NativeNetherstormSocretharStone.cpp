#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

namespace
{
struct Branch
{
    uint32 Quest, Prerequisite, FollowUp, Giver, Spawn, Reputation;
};
constexpr Branch Aldor{10407, 10381, 10410, 19467, 23401, 932};
constexpr Branch Scryers{10508, 10432, 10509, 19468, 23403, 934};

struct Half
{
    uint32 Item, Creature, Spawn;
    float OriginalChance;
};
constexpr Half First{29624, 20800, 27079, 92.4869f};
constexpr Half Second{29625, 20801, 27080, 74.8796f};

void LoadStone(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10189,10193,10194,10197,10198,10200,10202,10328,10329,10330,10338,"
        "10341,10365,10380,10381,10407,10409,10410,10431,10432,10507,10508,10509,10652,11039,30052)";
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("creature", "guid IN(23401,23403,27079,27080)");
    ShadowQuestLootTable("creature_loot_template", "Entry IN(20800,20801) OR Item IN(29624,29625)");

    if (migration)
        ApplyQuestLootMigration(migration);

    auto loot = WorldDatabase.Query("SELECT Entry,Item,Chance,QuestRequired,LootMode,MinCount,MaxCount FROM creature_loot_template "
        "WHERE Item IN(29624,29625) ORDER BY Entry");
    Require(loot && loot->GetRowCount() == 2, "The original stone halves must have two unique sources");
    for (auto const& half : {First, Second})
    {
        auto* row = loot->Fetch();
        Require(row[0].GetUInt32() == half.Creature && row[1].GetUInt32() == half.Item &&
            std::abs(row[2].GetFloat() - (migration ? 100.0f : half.OriginalChance)) < 0.00005f &&
            row[3].GetBool() == bool(migration) && row[4].GetUInt16() == 0 &&
            row[5].GetUInt32() == 1 && row[6].GetUInt32() == 1, "The source must retain its exact quest-only mode and quantity");
        loot->NextRow();
    }
    if (!migration)
        WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item IN(29624,29625)");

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
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original boss loot must load");
}

void CheckStone(Branch const& route, bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, route.Giver, route.Spawn);
    auto& first = PlacedCreature(map, First.Creature, First.Spawn);
    auto& second = PlacedCreature(map, Second.Creature, Second.Spawn);
    LootPlayer player(Session(), map, route.Quest * 100 + 1, giver.GetPosition());
    LootPlayer visitor(Session(), map, route.Quest * 100 + 2, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    InitializePlayer(visitor, RACE_ORC);
    player.SetLevel(70);
    visitor.SetLevel(70);
    player.SetRewardedQuest(route.Prerequisite);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The correct faction reputation is required");
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(route.Reputation), 9000);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original branch must be available");

    auto loot = [&](Creature& source, Half const& half, LootPlayer& actor, bool pet, bool eligible)
    {
        if (!source.IsAlive())
            Respawn(source);
        MovePlayer(actor, source);
        if (pet)
        {
            ResearchPet finisher(actor, map);
            finisher.setFaction(actor.getFaction());
            Defeat(source, actor, finisher);
        }
        else
            Defeat(source, actor, actor);
        Require(!actor.HasItemCount(half.Item), "Death must leave the item on the corpse");
        Require(LootQuestItem(actor, source, half.Item) == eligible &&
            actor.GetItemCount(half.Item) == uint32(eligible), "The corpse must offer exactly the intended half");
        LootQuestItem(actor, source, half.Item);
        Require(actor.GetItemCount(half.Item) == uint32(eligible), "The same corpse must not duplicate the half");
    };

    loot(first, First, visitor, false, baseline);
    loot(second, Second, visitor, false, baseline);
    loot(first, First, player, true, true);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "One half must be insufficient");
    loot(second, Second, player, false, true);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The genuine second half must complete the quest");
    Abandon(player, route.Quest);
    auto hasHalves = [&](bool expected)
    {
        return player.HasItemCount(First.Item, 1, true) == expected &&
            player.HasItemCount(Second.Item, 1, true) == expected;
    };
    Require(hasHalves(baseline), "Abandonment must have the expected effect on both halves");
    if (baseline)
    {
        std::cout << "COUNTERFACTUAL original Socrethar stone " << route.Quest << " looted without the quest and survived abandonment\n";
        return;
    }
    MovePlayer(player, giver);
    Accept(player, giver, route.Quest);
    loot(second, Second, player, true, true);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Either first pickup must leave one half outstanding");
    loot(first, First, player, false, true);
    MovePlayer(player, giver);
    Reward(player, giver, route.Quest);
    Require(hasHalves(false) && giver.hasQuest(route.FollowUp), "Turn-in must consume both halves and retain the original next offer");
    Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.FollowUp), false), "The next branch quest must be available");
    std::cout << "PASS Socrethar stone " << route.Quest << " native item admission, both kill owners, abandonment, retry, turn-in and follow-up\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Socrethar databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto migration = std::getenv("LEGION_SOCRETHAR_STONE_MIGRATION");
        LoadStone(migration);
        CheckStone(Aldor, migration == nullptr);
        CheckStone(Scryers, migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
