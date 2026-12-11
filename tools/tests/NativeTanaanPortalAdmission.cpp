#define main LegionBonusObjectiveMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "ConditionMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "MiscPackets.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 EasternKingdoms = 0, TanaanIntro = 1265;
constexpr uint32 BoardQuest = 34398, KhadgarQuest = 36881, MissiveQuest = 35933;
constexpr uint32 Board = 206111, BoardSpawn = 107883, KhadgarSpawn = 254786, TanaanKhadgarSpawn = 258186;
constexpr uint32 MenuId = 16863, ArrivalCredit = 78419;

void LoadPortal()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(254786,258186)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=107883");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34398,36881,35933)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34398,36881)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=34398 AND id=206111");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(4,7025)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(78423,78558)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=16863");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16863");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(4,7025)) OR (SourceTypeOrReferenceId=15 AND SourceGroup=16863) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(34398,36881,35933)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(78423,78558))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    Require(sObjectMgr->LoadTrinityStrings(), "The original server strings are unavailable");
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sQuestDataStore->LoadQuests();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, TanaanKhadgarSpawn + 1);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, BoardSpawn + 1);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenuItems();
    sGossipDataStore->LoadGossipMenu();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void Visit(DungeonPlayer& player, Map& map, WorldObject& target)
{
    Approach(player, map, target);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.InSamePhase(&target), "The original Dark Portal actor is unavailable in this phase");
}

void AcceptPortalQuest(DungeonPlayer& player, WorldObject const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

bool OffersPortalDialogue(DungeonPlayer& player, Creature const& khadgar)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = khadgar.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == MenuId && menu.GetItem(0);
}

void CheckPortal(uint8 race, uint32 quest)
{
    Map origin(EasternKingdoms, quest + race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(origin, race, 2780000 + (quest - BoardQuest) * 4 + race);
    Prepare(player);
    player.SetLevel(90);
    auto& khadgar = FindEnemy(origin, KhadgarSpawn);
    Visit(player, origin, khadgar);
    Require(!OffersPortalDialogue(player, khadgar), "Khadgar offered the portal bypass without an accepted quest");
    if (quest == BoardQuest)
    {
        auto const* placement = sObjectMgr->GetGOData(BoardSpawn);
        Require(placement && placement->id == Board && placement->mapid == EasternKingdoms, "The original Hero's Call Board is missing");
        origin.LoadGrid(placement->posX, placement->posY);
        auto* board = origin.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(EasternKingdoms, Board, BoardSpawn));
        Require(board && board->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER, "The original Hero's Call Board is unavailable");
        Visit(player, origin, *board);
        AcceptPortalQuest(player, *board, quest);
        Visit(player, origin, khadgar);
        AcceptPortalQuest(player, khadgar, KhadgarQuest);
        Require(!player.IsActiveQuest(KhadgarQuest), "The alternate Khadgar quest coexisted with the board quest");
    }
    else
        AcceptPortalQuest(player, khadgar, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && OffersPortalDialogue(player, khadgar),
        "The original quest source did not open Khadgar's portal dialogue");

    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = khadgar.GetGUID();
    select.GossipID = MenuId;
    select.GossipIndex = 0;
    auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
    Require(sessions.emplace(0, WorldSessionPtr(player.GetSession(), [](WorldSession*) {})).second,
        "The portal transfer test session is already in use");
    player.GetSession()->HandleGossipSelectOption(select);
    for (uint32 t = 0; t < 3000 && !player.IsBeingTeleportedFar(); t += 50)
        player.Unit::Update(50);
    bool const movie = player.isWatchingMovie() && player.GetMapId() == EasternKingdoms && !player.GetTeleportMap();
    if (movie)
    {
        WorldPackets::Misc::CompleteMovie completion{WorldPacket(CMSG_COMPLETE_MOVIE)};
        player.GetSession()->HandleCompleteMovie(completion);
        for (uint32 t = 0; t < 3000 && !player.GetTeleportMap(); t += 50)
            player.Update(50);
    }
    bool const transfer = movie && player.IsBeingTeleportedFar() && player.GetTeleportMap() &&
        player.GetTeleportDest().GetMapId() == TanaanIntro;
    if (transfer)
        player.GetSession()->HandleWorldPortAck();
    sessions.erase(0);
    Require(transfer && player.IsInWorld() && player.GetMapId() == TanaanIntro,
        "Khadgar's confirmed choice did not transfer to the Tanaan introduction");
    Require(player.GetQuestObjectiveData(quest, ArrivalCredit) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "The original portal spell did not credit the arrival");

    Map& tanaan = *player.GetMap();
    auto& receiver = FindEnemy(tanaan, TanaanKhadgarSpawn);
    Visit(player, tanaan, receiver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest;
    reward.QuestGiverGUID = receiver.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest) && !player.IsActiveQuest(quest) && player.GetMoney() == money,
        "Khadgar did not give one original Dark Portal reward");
    AcceptPortalQuest(player, receiver, MissiveQuest);
    Require(player.IsActiveQuest(MissiveQuest), "Azeroth's Last Stand did not follow the original route");
    std::cout << "PASS quest " << quest << " race " << uint32(race) << " used the original portal and received its reward\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        LoadPortal();
        std::unordered_map<uint32, std::vector<uint32>> maps{{EasternKingdoms, {}}, {TanaanIntro, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckPortal(RACE_HUMAN, BoardQuest);
        CheckPortal(RACE_HUMAN, KhadgarQuest);
        CheckPortal(RACE_ORC, KhadgarQuest);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    return result;
}
