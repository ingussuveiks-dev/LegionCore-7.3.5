#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "GossipDef.h"
#include "NPCPackets.h"

void AddSC_shadowmoon_valley();

namespace
{
struct PackRoute
{
    uint32 Quest, Previous, Next, Item, Giver, GiverSpawn, Scout, ScoutSpawn;
    Races Race;
};

constexpr PackRoute Flanis{10583, 10582, 10586, 30658, 21471, 28952, 21727, 37121, RACE_HUMAN};
constexpr PackRoute Kagrosh{10601, 10600, 10603, 30659, 21475, 28954, 21725, 37122, RACE_ORC};

void LoadPacks()
{
    char const* questIds = "(10562,10563,10564,10572,10573,10582,10583,10586,10595,10596,10597,10598,10599,10600,10601,10603,11044,11048,30052)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN%s", table, table, questIds).c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat(
        "CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN%s", questIds).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(28952,28954,37121,37122)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(10583,10586,10601,10603)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(10583,10601)");
    // Both follow-ups are the endpoints of this isolated route.
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(10586,10603)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID IN(10586,10603)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_shadowmoon_valley();
    sScriptMgr->SwapScriptContext(true);
}

void CheckPack(PackRoute const& route, bool original)
{
    Map map(530, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, route.Giver, route.GiverSpawn);
    auto& scout = PlacedCreature(map, route.Scout, route.ScoutSpawn);
    auto& foreign = route.Quest == Flanis.Quest
        ? PlacedCreature(map, Kagrosh.Scout, Kagrosh.ScoutSpawn)
        : PlacedCreature(map, Flanis.Scout, Flanis.ScoutSpawn);
    LootPlayer player(Session(), map, route.Quest + 50000, giver.GetPosition());
    InitializePlayer(player, route.Race);
    player.SetLevel(68);
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    auto hello = [&](Creature& actor)
    {
        MovePlayer(player, actor);
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = actor.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(hello);
    };
    auto select = [&]
    {
        WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        select.GossipUnit = scout.GetGUID();
        select.GossipID = menu.GetMenuId();
        select.GossipIndex = 0;
        player.GetSession()->HandleGossipSelectOption(select);
    };

    hello(scout);
    Require(menu.Empty() && !player.HasItemCount(route.Item), "The scout must withhold the pack before acceptance");
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The preceding Deathforge quest must gate acceptance");
    player.SetRewardedQuest(route.Previous);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original Deathforge offer must be accepted");
    hello(foreign);
    if (!original)
        Require(menu.Empty(), "The other faction's scout must not offer this pack");
    hello(scout);
    Require(bool(menu.GetItem(0)), "The original scout must offer its pack");
    Abandon(player, route.Quest);
    select();
    if (original)
    {
        Require(player.HasItemCount(route.Item), "The originally opened gossip must reproduce a pack grant after abandonment");
        std::cout << "EXPECTED_BROKEN " << route.Quest << " a stale Deathforge conversation granted a pack after abandonment\n";
        return;
    }

    Require(!player.HasItemCount(route.Item), "A stale selection must not give a pack to an abandoned attempt");
    Accept(player, giver, route.Quest);
    hello(scout);
    uint8 freeSlot = NULL_SLOT;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
        if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec position;
            Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, 2589, 1) == EQUIP_ERR_OK &&
                player.StoreNewItem(position, 2589, true), "The fixture could not fill a backpack slot");
            freeSlot = slot;
        }
    Require(freeSlot != NULL_SLOT, "The fixture needs an item to remove after the full-bag check");
    select();
    Require(menu.GetItem(0) && !player.HasItemCount(route.Item), "A full backpack must allow another selection");
    player.DestroyItem(INVENTORY_SLOT_BAG_0, freeSlot, true);
    select();
    Require(player.GetItemCount(route.Item) == 1 && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "One native pack selection must complete the original objective");
    hello(scout);
    Require(menu.Empty() && player.GetItemCount(route.Item) == 1, "Repeated gossip must not give a duplicate pack");
    Abandon(player, route.Quest);
    Require(!player.HasItemCount(route.Item), "The acquired pack must be removed on abandonment");
    player.DestroyItemCount(2589, player.GetItemCount(2589), true);
    Accept(player, giver, route.Quest);
    hello(scout);
    select();
    auto next = sQuestDataStore->GetQuestTemplate(route.Next);
    Require(!player.CanTakeQuest(next, false), "The follow-up must wait for the reward");
    Reward(player, giver, route.Quest);
    Require(!player.HasItemCount(route.Item) && player.CanTakeQuest(next, false),
        "The original turn-in must consume the pack and unlock the next quest");
    std::cout << "PASS " << route.Quest << " native scout dialogue, retry, pack cleanup, reward and follow-up\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool closeLogin = false, closeCharacters = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Deathforge fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        closeLogin = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        closeCharacters = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{530,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{530,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadPacks();
        bool const original = sConfigMgr->GetBoolDefault("NativeDeathforgePacks.Original", false);
        CheckPack(Flanis, original);
        CheckPack(Kagrosh, original);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (closeCharacters)
        CharacterDatabase.Close();
    if (closeLogin)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
