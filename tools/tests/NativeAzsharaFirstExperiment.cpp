#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Giants = 14377, Experiment = 14385, RatExperiment = 14388;
constexpr uint32 Meal = 49211, RegularLoot = 49229, Laxative = 49230;
constexpr uint32 ChestEntry = 196462, ChestSpawn = 19646200;

void LoadFirstExperiment(char const* migration)
{
    std::string const quests = "(14310,14370,14371,14377,14385,14388,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(98680,250495)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=19646200");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=196462");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=196462");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuId BETWEEN 10780 AND 10786 OR MenuId=10797");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuId BETWEEN 10780 AND 10786 OR MenuId=10797");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextId FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(36077,36297)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36077,36297)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(14370,14371,14377,14385,14388)) "
        "OR (SourceTypeOrReferenceId=15 AND (SourceGroup BETWEEN 10780 AND 10786 OR SourceGroup=10797)) "
        "OR (SourceTypeOrReferenceId=4 AND SourceGroup=196462) OR (SourceTypeOrReferenceId=22 AND SourceEntry=36077)");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The experiment requires an isolated quest table");
        std::ifstream input(migration);
        Require(bool(input), "The staged experiment migration is required");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 13);
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sQuestDataStore->LoadGameObjectForQuests();
    HashMapHolder<GameObject>::SetSize(ChestSpawn + 1);
}

bool Talk(LootPlayer& player, Creature& giant, uint32 menu, uint32 option)
{
    auto const& shown = player.PlayerTalkClass->GetGossipMenu();
    if (shown.GetMenuId() != menu || !shown.GetItem(option))
        return false;
    WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    packet.GossipUnit = giant.GetGUID();
    packet.GossipID = menu;
    packet.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(packet);
    return true;
}

void OpenGiantMenu(LootPlayer& player, Creature& giant)
{
    VisitMulgore(player, giant);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = giant.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void LootChest(LootPlayer& player, GameObject& source, bool onQuest)
{
    VisitMulgore(player, source);
    source.Update(10000);
    Require(source.isSpawned(), "The placed laxative chest must be ready before opening");
    player.CastSpell(&source, 6477, false);
    Tick(player, 6000);
    Require(player.GetLootGUID() == source.GetGUID(), "The actual tinkering lock must open");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "Native chest loot is missing");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& row : response.Items)
    {
        if (row.Loot.ItemID == Laxative)
            Require(onQuest, "An inactive visitor must not see the quest loot");
        if (row.Loot.ItemID == Laxative || row.Loot.ItemID == RegularLoot)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.emplace_back(loot->GetGUID(), row.LootListID);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    }
    Require(player.GetItemCount(Laxative) == uint32(onQuest), "Only an active experiment must get one laxative");
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void RespawnChest(GameObject& chest)
{
    chest.Update(10000);
    Require(!chest.isSpawned(), "Closing fully collected loot must start the native chest cooldown");
    chest.Respawn();
    chest.Update(10000);
    Require(chest.isSpawned(), "The native chest cooldown must expire before another opening");
}

void CheckFirstExperiment()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_EXPERIMENT_MIGRATION");
    bool const baseline = std::getenv("LEGION_AZSHARA_EXPERIMENT_BASELINE");
    LoadFirstExperiment(migration);
    Map map(1, 397, 0, DIFFICULTY_NONE);
    auto& greely = *Spawn(map, 36077, 98680);
    auto& giant = *Spawn(map, 36297, 250495);
    // Both earlier choices delegate to SmartAI. The separate rat probe owns the custom riding option.
    Require(dynamic_cast<SmartAI*>(giant.AI()), "The placed giant must run the native SmartAI conversation");
    auto const* spawn = sObjectMgr->GetGOData(ChestSpawn);
    Require(spawn && spawn->id == ChestEntry && spawn->zoneId == 16, "Original Azshara laxative placement is required");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, ChestEntry, ChestSpawn));
    Require(chest && chest->GetGOInfo()->GetLockId() == 93, "Placed chest must retain the original tinkering lock");
    LootPlayer player(KeepSession(map, "Greely experiment"), map, 361447, greely.GetPosition());
    player.SetClass(CLASS_HUNTER);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(22);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();

    VisitMulgore(player, greely);
    Accept(player, greely, Experiment);
    Require(!player.IsActiveQuest(Experiment), "The experiment must require the prior reward");
    for (uint32 prerequisite : {14310, 14370, 14371})
        player.SetRewardedQuest(prerequisite);
    Accept(player, greely, Giants);
    Require(player.GetItemCount(Meal) == 1, "Greely must provide the original meal");
    OpenGiantMenu(player, giant);
    for (uint32 menu = 10780; menu <= 10786; ++menu)
        Require(Talk(player, giant, menu, 0), "The original giant conversation must advance through all seven menus");
    Require(player.GetQuestObjectiveData(Giants, 36333) == 1, "Gormungan's final menu must credit the actual conversation");
    VisitMulgore(player, greely);
    Reward(player, greely, Giants);
    Require(player.GetQuestRewardStatus(Giants), "Greely must reward the genuine conversation");

    Accept(player, greely, Experiment);
    Require(player.GetQuestStatus(Experiment) == QUEST_STATUS_INCOMPLETE, "Greely must offer the first experiment after the original reward");
    OpenGiantMenu(player, giant);
    Require(!Talk(player, giant, 10780, 1), "Gormungan must require the actual laxative");
    LootChest(player, *chest, true);
    Require(player.GetItemCount(RegularLoot) == 1, "The shared chest must still give its ordinary loot");
    Abandon(player, Experiment);
    std::cout << "POINT First experiment item after abandonment=" << player.GetItemCount(Laxative) << std::endl;
    if (baseline)
    {
        Require(player.GetItemCount(Laxative) == 1, "Starting data must reproduce the abandoned laxative");
        std::cout << "EXPECTED COUNTERFACTUAL Original first experiment retains the laxative after abandonment\n";
        return;
    }
    Require(!player.GetItemCount(Laxative) && player.GetItemCount(RegularLoot) == 1,
        "The abandoned quest must clear only its own item");

    RespawnChest(*chest);
    LootChest(player, *chest, false);
    RespawnChest(*chest);
    VisitMulgore(player, greely);
    Accept(player, greely, Experiment);
    LootChest(player, *chest, true);
    OpenGiantMenu(player, giant);
    Require(Talk(player, giant, 10780, 1) && player.GetQuestObjectiveData(Experiment, 36420) == 1,
        "The original gossip must receive the actual reacquired laxative");
    Talk(player, giant, 10780, 1);
    Require(player.GetQuestObjectiveData(Experiment, 36420) == 1 && player.GetItemCount(Laxative) == 1,
        "Repeating the selection must neither duplicate credit nor consume the turn-in item");
    VisitMulgore(player, greely);
    Reward(player, greely, Experiment);
    Require(player.GetQuestRewardStatus(Experiment) && !player.GetItemCount(Laxative), "The native reward must consume the actual laxative");
    Accept(player, greely, RatExperiment);
    Require(player.IsActiveQuest(RatExperiment), "The first experiment reward must admit the original second experiment");
    std::cout << "PASS Greely and Gormungan, original lock and loot, abandonment, retry, original reward and second experiment admission\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFirstExperiment, false); }
