#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include <fstream>

namespace
{
constexpr uint32 QuestId = 10429, Prerequisite = 10427, Markaru = 20775, MarkaruSpawn = 27003, Heart = 29768;

void LoadMarkaruFixture(char const* migration)
{
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        std::string const seed = "markaru_seed_" + table;
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + seed + " LIKE " + table).c_str());
        WorldDatabase.DirectExecute(("INSERT INTO " + seed + " SELECT * FROM " + table + " WHERE " + filter).c_str());
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " LIKE " + seed).c_str());
        auto const definition = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(definition && definition->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The Markaru probe requires temporary world rows");
        WorldDatabase.DirectExecute(("INSERT INTO " + table + " SELECT * FROM " + seed).c_str());
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        shadow(table, "ID IN(10426,10427,10429,30052)");
    shadow("quest_objectives", "QuestID IN(10426,10427,10429,30052)");
    shadow("quest_visual_effect", "ID=251645");
    shadow("creature", "map=530 AND guid IN(27003,27207)");
    shadow("creature_queststarter", "quest IN(10426,10427,10429)");
    shadow("creature_questender", "quest IN(10426,10427,10429)");
    shadow("creature_loot_template", "Entry=20775");
    // Keep conditions attached to the quest, the real loot list and Markaru's native spell.
    shadow("conditions", "(SourceTypeOrReferenceId=1 AND SourceGroup=20775) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(10426,10427,10429,30052)) OR "
        "(SourceTypeOrReferenceId IN(13,17) AND SourceEntry=36627)");
    if (migration)
    {
        for (int repeat = 0; repeat < 2; ++repeat)
        {
            std::ifstream sql(migration);
            Require(bool(sql), "Cannot read the Markaru loot migration");
            for (std::string statement; std::getline(sql, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    auto const loot = WorldDatabase.Query("SELECT Chance,QuestRequired,MinCount,MaxCount FROM creature_loot_template WHERE Entry=20775 AND Item=29768");
    Require(loot && loot->GetRowCount() == 1 && loot->Fetch()[1].GetBool() && loot->Fetch()[2].GetUInt32() == 1 &&
        loot->Fetch()[3].GetUInt32() == 1, "Markaru must have one quest-only heart in the original loot list");
    if (migration)
        Require(loot->Fetch()[0].GetFloat() == 100.0f, "Every eligible Markaru corpse must contain its one heart");
    else
    {
        Require(std::abs(loot->Fetch()[0].GetFloat() - 91.4894f) < 0.00005f, "The original incomplete chance is required for the baseline");
        // Make the original abandonment case deterministic without changing the quest cleanup data.
        WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Entry=20775 AND Item=29768");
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
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Markaru loot list must load");
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

void Defeat(Creature& hydra, LootPlayer& player, Unit& finisher)
{
    Require(finisher.IsValidAttackTarget(&hydra), "The original hydra must be attackable by the quest player or pet");
    auto const damage = uint32(std::ceil(double(hydra.GetHealth(&finisher)) *
        std::max(1.0f, hydra.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&hydra, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!hydra.IsAlive(), "Markaru must die to the real final blow");
}

void Respawn(Creature& hydra)
{
    hydra.RemoveCorpse(false);
    hydra.Respawn();
    hydra.Update(500);
    Require(hydra.IsAlive(), "The original Markaru must respawn for the next eligible kill");
}

bool LootHeart(LootPlayer& player, Creature& hydra)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = hydra.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    bool found = false;
    for (auto* loot : {&hydra.loot, player.GetPersonalLoot(hydra.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [](auto const& item) { return item.Loot.ItemID == Heart; });
            if (slot != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                found = true;
                break;
            }
        }
    player.GetSession()->DoLootRelease(hydra.GetGUID());
    return found;
}

void CheckMarkaru(bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 20871, 27207);
    auto& hydra = PlacedCreature(map, Markaru, MarkaruSpawn);
    LootPlayer player(Session(), map, 10429001, giver.GetPosition());
    LootPlayer visitor(Session(), map, 10429002, giver.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        InitializePlayer(*actor, actor == &player ? RACE_HUMAN : RACE_ORC);
        actor->SetLevel(68);
    }
    Accept(player, giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Aurine must require the real Talbuk predecessor");
    player.SetRewardedQuest(Prerequisite);
    Accept(player, giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Aurine must provide the original Markaru quest after the prerequisite");

    MovePlayer(visitor, hydra);
    Defeat(hydra, visitor, visitor);
    Require(!LootHeart(visitor, hydra) && !visitor.HasItemCount(Heart, 1, true), "Killing without the quest must not generate the heart for that killer");
    Respawn(hydra);

    MovePlayer(player, hydra);
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        Defeat(hydra, player, pet);
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Heart), "Death alone must not grant the quest heart");
    Require(LootHeart(player, hydra) && player.GetItemCount(Heart) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The owner of the actual pet killer must loot exactly one heart from the corpse");
    Require(!LootHeart(player, hydra) && player.GetItemCount(Heart) == 1, "Looting the corpse again must not duplicate the heart");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    Require(abandon.Entry < MAX_QUEST_LOG_SIZE, "The completed Hydra quest must still occupy a log slot");
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The normal abandonment packet must remove the accepted quest");
    if (baseline)
    {
        Require(player.GetItemCount(Heart) == 1, "The original omission must leave the looted heart after abandoning");
        std::cout << "COUNTERFACTUAL the original Markaru heart remained in inventory after abandonment\n";
        return;
    }
    Require(!player.HasItemCount(Heart, 1, true), "Abandonment must remove the quest-only heart");

    Accept(player, giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Heart), "Reacceptance must start without a stale heart");
    Respawn(hydra);
    MovePlayer(player, hydra);
    Defeat(hydra, player, player);
    Require(LootHeart(player, hydra) && player.GetItemCount(Heart) == 1, "The fresh attempt must loot one new heart from the actual corpse");
    Reward(player, giver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && !player.HasItemCount(Heart, 1, true), "Aurine must reward the quest and consume the heart");
    std::cout << "PASS Markaru quest admission, ineligible and pet kills, corpse loot, abandonment, retry and native reward\n";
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
        auto const* migration = std::getenv("LEGION_MARKARU_HEART_MIGRATION");
        LoadMarkaruFixture(migration);
        CheckMarkaru(migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
