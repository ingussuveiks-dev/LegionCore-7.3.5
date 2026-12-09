#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Lunarfall = 1158, Shadowmoon = 1116;
constexpr uint32 Workers = 34778, Wagon = 34779, Zipfizzle = 81912, Maraad = 79457;
constexpr uint32 DepartureMenu = 16609, DepartureCredit = 81660;
constexpr uint64 MaraadSpawn = 351768, CourtyardSpawn = 351769, ElodorSpawn = 352621;

void LoadMigrantWorkers(bool baseline)
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34778,34779)");
    LoadBarrensQuests(query.c_str(), 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(351768,351769,352621)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34778,34779)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34778,34779)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(79446,81912)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=16609");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16609");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=24131");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=15 AND SourceGroup=16609) OR (SourceTypeOrReferenceId=22 AND SourceEntry=81912)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=81912");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=81912");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(34778,34779)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCText();
    sCreatureTextMgr->LoadCreatureTexts();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCSpellClickSpells();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1100000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sGarrisonMgr.Initialize();

    std::unordered_map<uint32, std::vector<uint32>> maps{{Shadowmoon, {}}, {Lunarfall, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

bool OpenDepartureMenu(LootPlayer& player, Creature& actor)
{
    Move(player, actor.GetPosition());
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == DepartureMenu && menu.GetItem(0);
}

void SelectDeparture(LootPlayer& player, Creature& actor)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = DepartureMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Advance(player, 1500);
}

void CheckMigrantWorkers()
{
    bool const baseline = std::getenv("MIGRANT_WORKERS_BASELINE") != nullptr;
    LoadMigrantWorkers(baseline);
    constexpr uint32 playerId = 347780;
    Map field(Shadowmoon, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(Lunarfall, 0);
    GarrisonMap home(Lunarfall, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Migrant Workers commander"), home, playerId, SpawnPoint(MaraadSpawn));
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    Require(estate.Create(SITE_ID_GARRISON_ALLIANCE, true), "The player's Lunarfall could not be established");
    auto& maraad = FindActor(player, Maraad, MaraadSpawn);
    auto& courtyard = FindActor(player, Zipfizzle, CourtyardSpawn);
    Require(OpenDepartureMenu(player, courtyard) == baseline, "The courtyard offered a departure order without an accepted quest");
    Move(player, SpawnPoint(MaraadSpawn));
    Accept(player, maraad, Workers);
    Require(player.GetQuestStatus(Workers) == QUEST_STATUS_INCOMPLETE, "Maraad did not give Migrant Workers");

    if (baseline)
    {
        OpenDepartureMenu(player, courtyard);
        Advance(player, 1500);
        Require(player.GetQuestObjectiveData(Workers, DepartureCredit) == 1 && player.CanInteractWithQuestGiver(&courtyard),
            "The old gossip did not reproduce premature credit and a Lunarfall receiver");
        std::cout << "EXPECTED COUNTERFACTUAL opening the Lunarfall conversation credits the quest and leaves a reward giver\n";
        return;
    }

    EnterQuestMap(player, field, SpawnPoint(ElodorSpawn));
    auto& elodor = FindActor(player, Zipfizzle, ElodorSpawn);
    Require(player.CanInteractWithQuestGiver(&elodor) && !OpenDepartureMenu(player, elodor), "Elodor must only offer quest interactions");
    SelectDeparture(player, elodor);
    Require(player.GetQuestStatus(Workers) == QUEST_STATUS_INCOMPLETE, "Elodor granted the missing departure credit");
    Accept(player, elodor, Wagon);
    Require(player.GetQuestStatus(Wagon) == QUEST_STATUS_NONE, "Zipfizzle offered Circle the Wagon before Migrant Workers was rewarded");

    EnterQuestMap(player, home, SpawnPoint(CourtyardSpawn));
    Require(!player.CanInteractWithQuestGiver(&courtyard) && !player.canSeeSpellClickOn(&courtyard),
        "Lunarfall still advertises a reward giver or spell-click");
    Require(OpenDepartureMenu(player, courtyard), "The original departure order is missing");
    Advance(player, 1500);
    Require(player.GetQuestStatus(Workers) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Workers, DepartureCredit),
        "The conversation credited the objective before selecting the departure");
    SelectDeparture(player, courtyard);
    Require(player.GetQuestStatus(Workers) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Workers, DepartureCredit) == 1,
        "Selecting the original option did not complete the objective");
    Require(!OpenDepartureMenu(player, courtyard), "Completed Migrant Workers still offers the departure order");
    SelectDeparture(player, courtyard);
    Require(player.GetQuestObjectiveData(Workers, DepartureCredit) == 1, "The same order credited twice");
    Reward(player, courtyard, Workers);
    Require(!player.GetQuestRewardStatus(Workers), "The quest could be rewarded in Lunarfall");

    auto const slot = player.FindQuestSlot(Workers);
    Require(slot < MAX_QUEST_LOG_SIZE, "The completed objective lost its quest slot before turn-in");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = slot;
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Move(player, SpawnPoint(MaraadSpawn));
    Accept(player, maraad, Workers);
    Require(OpenDepartureMenu(player, courtyard), "Accepting Migrant Workers again did not restore the departure order");
    SelectDeparture(player, courtyard);
    Require(player.GetQuestStatus(Workers) == QUEST_STATUS_COMPLETE, "The restarted quest could not earn the original objective");

    EnterQuestMap(player, field, SpawnPoint(ElodorSpawn));
    auto const resources = player.GetCurrency(824);
    Reward(player, elodor, Workers);
    Advance(player, 1000);
    Require(player.GetQuestRewardStatus(Workers) && player.GetCurrency(824) == resources + 25,
        "Elodor did not grant the original Migrant Workers reward");
    Accept(player, elodor, Wagon);
    Require(player.GetQuestStatus(Wagon) == QUEST_STATUS_INCOMPLETE, "Circle the Wagon did not open after Migrant Workers");
    std::cout << "PASS Migrant Workers original selection, Elodor-only reward and Circle the Wagon handoff\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMigrantWorkers, false); }
