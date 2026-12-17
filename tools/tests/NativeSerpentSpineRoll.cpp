#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AchievementMgr.h"
#include "GameObjectModel.h"
#include "GossipDef.h"
#include "MovementPackets.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "SerpentSpineRoll.h"
#include "ScriptsData.h"
#include <fstream>

void AddSC_serpent_spine_roll();

namespace
{
using namespace SerpentSpineRoll;
std::string UpdateFile;
std::string DataPath;

void LoadRollCourse()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID=30261");
    LoadBarrensQuests(sql.c_str(), 1);
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=233559");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=30261");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=30261");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=54049");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu ADD PRIMARY KEY(MenuID,TextID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=54049");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu_option ADD PRIMARY KEY(MenuID,OptionID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID=54049");
    WorldDatabase.DirectExecute("ALTER TABLE npc_text ADD PRIMARY KEY(ID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=125418");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data SELECT * FROM legion_world.achievement_criteria_data WHERE criteria_id=20976");
    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged Serpent's Spine migration");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The fixture did not consume the staged migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14622231);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_serpent_spine_roll();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
}

void Tick(LootPlayer& player, Map& map, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        auto actors = *player.GetSummonList(Roller);
        for (auto const& guid : actors)
            if (auto* creature = map.GetCreature(guid))
                creature->Update(100);
        auto const oil = *player.GetSummonList(OilMarker);
        for (auto const& guid : oil)
            if (auto* creature = map.GetCreature(guid))
                creature->Update(100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

Creature* Start(LootPlayer& player, Creature& guide)
{
    Move(player, guide.GetNearPosition(1.0f,0.0f));
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    uint32 selectIndex = 0;
    for (; selectIndex < 16; ++selectIndex)
        if (auto* item = menu.GetItem(selectIndex); item && item->Action == 31261)
            break;
    Require(selectIndex < 16, "The active quest did not offer the native start choice");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guide.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = selectIndex;
    player.GetSession()->HandleGossipSelectOption(select);
    Tick(player, *player.GetMap(), 4000);
    auto* roller = player.GetVehicleBase();
    std::cout << "SITE started vehicle=" << (roller ? roller->GetEntry() : 0) << " player X " << player.GetPositionX()
        << " objective " << player.GetQuestObjectiveData(QuestId,Kelari) << '\n';
    Require(roller && roller->GetEntry() == Roller && player.GetUnitBeingMoved() == roller &&
        roller->GetExactDist(Checkpoints.front()) < 4.0f && player.GetQuestObjectiveData(QuestId, Kelari) == 1,
        "Kelari did not board the real Roller at the top after his own credit");
    return roller->ToCreature();
}

void CheckCourse()
{
    LoadRollCourse();
    LoadGameObjectModelList(DataPath);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto const* pose = sObjectMgr->GetCreatureData(KelariSpawn);
    Require(pose, "The original Kelari placement is missing");
    map.LoadGrid(pose->posX,pose->posY);
    auto* guide = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId,Kelari,KelariSpawn));
    Require(guide, "The original guide did not publish");

    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map, "Serpent Spine Roll Club"), map, 3026100 + race, Home);
        PrepareVisitor(player, race);
        player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
        player.SetLevel(90);
        Move(player,guide->GetPosition());
        Accept(player,*guide,QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The daily could not be accepted at the original guide");
        auto* roller = Start(player,*guide);

        // A genuine start still cannot award finish credit after skipping the middle of the course.
        map.LoadGrid(Checkpoints.back().GetPositionX(), Checkpoints.back().GetPositionY());
        roller->UpdatePosition(Checkpoints.back(), true);
        Tick(player,map,1000);
        std::cout << "SITE skipped ride=" << bool(player.GetVehicle()) << " home=" << player.GetExactDist(Home)
            << " credited=" << player.GetQuestObjectiveData(QuestId,FinishedCredit) << '\n';
        Require(!player.GetVehicle() && player.GetExactDist(Home) < 5.0f &&
            !player.GetQuestObjectiveData(QuestId,FinishedCredit), "Skipping the course let an invalid run finish or did not return the rider");
        roller = Start(player,*guide);

        if (race == RACE_HUMAN)
        {
            LootPlayer neighbor(KeepSession(map, "Unrelated Roll Club neighbor"), map, 3026199, Checkpoints.front());
            PrepareVisitor(neighbor, RACE_HUMAN);
            auto const& launch = Checkpoints[LaunchPoint];
            map.LoadGrid(launch.GetPositionX(), launch.GetPositionY());
            std::list<GameObject*> ramps;
            roller->UpdatePosition(launch, true);
            map.MoveAllCreaturesInMoveList();
            roller->GetGameObjectListWithEntryInGrid(ramps, 214348, 10.0f);
            Require(ramps.size() == 1 && ramps.front()->CanCollideWith(roller) && !ramps.front()->CanCollideWith(&neighbor),
                "The physical ramp did not use the rider's accepted quest collision scope");
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(QuestId);
            player.GetSession()->HandleQuestLogRemoveQuest(abandon);
            Tick(player,map,1000);
            Require(!player.GetVehicle() && player.GetExactDist(Home) < 5.0f &&
                player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Abandoning left the player on the course");
            Move(player,guide->GetPosition());
            Accept(player,*guide,QuestId);
            roller = Start(player,*guide);
            sScriptMgr->OnPlayerBeforeLogout(&player);
            Tick(player,map,1000);
            Require(!player.GetVehicle() && player.GetExactDist(Home) < 5.0f &&
                player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Logout did not return the player with the quest active");
            roller = Start(player,*guide);
        }
        if (race == RACE_ORC)
            Tick(player,map,34000);

        // Exercise the real transport mover through ordered deck positions. For
        // the break in the wall the native vehicle jump owns its displacement.
        for (std::size_t i = 1; i < Checkpoints.size() && player.GetVehicle(); ++i)
        {
            auto const& position = Checkpoints[i];
            map.LoadGrid(position.GetPositionX(), position.GetPositionY());
            roller->UpdatePosition(position, true);
            Tick(player,map,i == LaunchPoint ? 3500 : 1600);
            if (i == 1)
                Require(roller->HasAura(Boost), "Passing the native speed rune did not grant its real speed aura");
            if (i == 5)
            {
                Creature* pool = nullptr;
                for (auto const& guid : *player.GetSummonList(OilMarker))
                    if (auto* creature = map.GetCreature(guid); creature && creature->GetExactDist2d(position) < 10.0f)
                        pool = creature;
                Require(pool, "The reconstructed course did not publish the matching native oil marker");
                roller->UpdatePosition(pool->GetPosition(), true);
                Tick(player,map,3000);
                Require(roller->HasAura(OilSlow), "An actual oil contact did not slow the correct rider");
            }
            if (i == LaunchPoint)
            {
                std::cout << "SITE gap X " << roller->GetPositionX() << " Z " << roller->GetPositionZ() << '\n';
                Require(roller->GetExactDist(Checkpoints[i+1]) < 8.0f, "The real gap jump did not land on the opposite deck");
            }
        }
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !player.GetVehicle() && player.GetExactDist(Home) < 5.0f,
            "The valid ride did not register the finish, unseat and return the player");
        Require(player.GetAchievementMgr()->HasAchieved(7322, player.GetGUIDLow()) == (race == RACE_HUMAN),
            "The native achievement criteria did not distinguish a timely finish from a late quest completion");
        Move(player,guide->GetPosition());
        Reward(player,*guide,QuestId);
        Require(player.GetDailyQuestStatus(QuestId) == QUEST_STATUS_REWARDED, "Kelari did not award the real daily reward");
        std::cout << "PASS " << unsigned(race) << " quest, original vehicle, skipped-course refusal, genuine gap jump, finish and reward\n";
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    DataPath = argv[2];
    return RunBarrensNativeProbe(3, argv, CheckCourse, false);
}
