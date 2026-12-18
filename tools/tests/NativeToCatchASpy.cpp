#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include <fstream>

void AddSC_to_catch_a_spy();

namespace
{
constexpr uint32 Tram = 369;
constexpr uint32 QuestId = 32381;
constexpr uint32 Townsley = 68526;
constexpr uint32 FirstOption = QuestId * 10;
constexpr std::array<uint32, 3> Items{92975, 92976, 92977};
constexpr std::array<uint32, 3> Credits{68527, 68528, 68529};

void LoadSpyInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    constexpr char const* shadows[] = {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(146776382,146776390,146776397,146776363)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32380,32381,32426)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(32380,32381,32426)",
        "CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(32380,32381,32426)",
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(32380,32381,32426)",
        "CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID BETWEEN 15314 AND 15319",
        "CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID BETWEEN 15314 AND 15319 OR MenuID=32381",
        "CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(21974,21979,21982,21983)"
    };
    for (auto statement : shadows)
        WorldDatabase.DirectExecute(statement);

    char const* migration = std::getenv("LEGION_CATCH_SPY_UPDATE");
    Require(migration, "Set the staged To Catch A Spy migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged To Catch A Spy migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32380,32381,32426)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_to_catch_a_spy();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146776400);
    sObjectMgr->LoadCreatures();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{Tram, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Tram, {}}});
}

void Open(LootPlayer& player, Creature const& actor)
{
    Move(player, actor.GetPosition());
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

bool HasOption(Player const& player, uint32 action)
{
    auto const& items = player.PlayerTalkClass->GetGossipMenu().GetMenuItems();
    return std::any_of(items.begin(), items.end(), [&](auto const& item) { return item.second.Action == action; });
}

void Choose(LootPlayer& player, Creature const& actor, uint32 action, bool wrongMenu = false)
{
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    auto const& items = menu.GetMenuItems();
    auto found = std::find_if(items.begin(), items.end(), [&](auto const& item) { return item.second.Action == action; });
    Require(found != items.end(), "The real gossip packet omitted the pending drink option");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = menu.GetMenuId() + wrongMenu;
    select.GossipIndex = found->first;
    player.GetSession()->HandleGossipSelectOption(select);
}

void PrepareSpy(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    // The earlier quest's map traversal is independent. Start with its earned campaign prerequisite.
    auto* prerequisite = sQuestDataStore->GetQuestTemplate(32380);
    player.AddQuest(prerequisite, nullptr);
    player.CompleteQuest(32380);
    player.RewardQuest(prerequisite, 0, nullptr, false);
}

void Retreat(LootPlayer& player)
{
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
}

void CheckSpy()
{
    LoadSpyInputs();
    Map map(Tram, 900, 0, DIFFICULTY_NONE);
    auto* barkeep = Spawn(map, Townsley, 146776382);
    std::array<Creature*, 3> const patrons{Spawn(map, 68537, 146776390), Spawn(map, 68540, 146776397), Spawn(map, 68539, 146776363)};
    Require(barkeep && std::all_of(patrons.begin(), patrons.end(), [](Creature* patron) { return patron; }), "A real Brawlpub actor is missing");
    LootPlayer player(KeepSession(map, "Brawlpub delivery"), map, 3238101, barkeep->GetPosition());
    LootPlayer bystander(KeepSession(map, "Brawlpub visitor"), map, 3238102, barkeep->GetPosition());
    LootPlayer horde(KeepSession(map, "Brawlpub opposite faction"), map, 3238103, barkeep->GetPosition());
    auto* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto* next = sQuestDataStore->GetQuestTemplate(32426);
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    Require(!player.CanTakeQuest(quest, false), "The quest admitted an Alliance player before The Best Around");
    PrepareSpy(player, RACE_HUMAN);
    PrepareSpy(bystander, RACE_DWARF);
    PrepareSpy(horde, RACE_ORC);
    Require(!horde.CanTakeQuest(quest, false), "The Alliance campaign admitted Horde");
    Require(!player.CanTakeQuest(next, false), "The next quest opened before this delivery");
    int32 const reputation = player.GetReputationMgr().GetReputation(1376);
    Accept(player, *barkeep, QuestId);
    Accept(bystander, *barkeep, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Items[0]), "Quest acceptance skipped the first clue");

    Open(player, *patrons[0]);
    Require(!HasOption(player, FirstOption + 3), "A patron accepted offers before the item was obtained");
    Open(player, *barkeep);
    Choose(player, *barkeep, FirstOption, true);
    Require(!player.HasItemCount(Items[0]), "An unrelated menu ID produced the drink");

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
        Require(player.AddItem(25, 1), "Could not fill an inventory slot");
    Choose(player, *barkeep, FirstOption);
    Require(!player.HasItemCount(Items[0]) && !player.GetQuestObjectiveData(QuestId, Credits[0]), "Full bags produced progress or an item");
    player.DestroyItemCount(25, 200, true);

    for (unsigned attempt = 0; attempt < 2; ++attempt)
    {
        for (size_t step = 0; step < Items.size(); ++step)
        {
            Open(player, *barkeep);
            Choose(player, *barkeep, FirstOption + uint32(step));
            Require(player.HasItemCount(Items[step]) && !player.GetQuestObjectiveData(QuestId, Credits[step]), "The clue did not grant the one actual pending drink");
            if (attempt == 0 && step == 2)
            {
                Retreat(player);
                Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !player.HasItemCount(Items[step]), "Abandoning left the temporary Melon Twist behind");
                Accept(player, *barkeep, QuestId);
                break;
            }
            Open(player, *barkeep);
            Choose(player, *barkeep, FirstOption + uint32(step));
            Require(player.GetItemCount(Items[step]) == 1, "Replaying the clue duplicated the temporary drink");

            auto* wrong = patrons[(step + 1) % patrons.size()];
            Open(player, *wrong);
            Choose(player, *wrong, FirstOption + 3 + uint32(step));
            Require(player.HasItemCount(Items[step]) && !player.GetQuestObjectiveData(QuestId, Credits[step]), "A wrong patron consumed the drink or granted credit");
            Open(player, *patrons[step]);
            Choose(player, *patrons[step], FirstOption + 3 + uint32(step));
            std::cout << "SITE delivery " << step << " item=" << player.HasItemCount(Items[step]) << " credit=" <<
                player.GetQuestObjectiveData(QuestId, Credits[step]) << " bystander=" << bystander.GetQuestObjectiveData(QuestId, Credits[step]) << '\n';
            Require(!player.HasItemCount(Items[step]) && player.GetQuestObjectiveData(QuestId, Credits[step]) == 1 &&
                !bystander.GetQuestObjectiveData(QuestId, Credits[step]), "A delivery did not consume, did not count once, or credited a bystander");
        }
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The three correct deliveries did not complete the quest");
    Open(player, *barkeep);
    Reward(player, *barkeep, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.GetReputationMgr().GetReputation(1376) == reputation + 400 &&
        player.CanTakeQuest(next, false), "The normal Townsley reward did not grant reputation and open Stirred, Not Shaken");
    Reward(player, *barkeep, QuestId);
    Require(player.GetReputationMgr().GetReputation(1376) == reputation + 400, "A duplicate turn-in paid out twice");
    for (auto* visitor : {&player, &bystander, &horde})
        visitor->GetSession()->SetPlayer(nullptr);
    std::cout << "PASS To Catch A Spy real gossip, unique drinks, wrong patrons, bag retry, abandonment, Alliance reward and next offer\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSpy, false); }
