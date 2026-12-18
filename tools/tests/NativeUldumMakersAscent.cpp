#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MakersAscent.h"
#include <fstream>

void AddSC_uldum_makers_ascent();

namespace
{
using namespace MakersAscent;
constexpr uint32 Starter = 48698, Receiver = 47158;
constexpr uint64 StarterSpawn = 165913, ReceiverSpawn = 202612183;
Position const Arrival{-8693.f, 221.f, 332.938f};

void LoadAscent()
{
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=165913",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=241",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=206544",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28497,28613,27748)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(28497,28613,27748)"})
        WorldDatabase.DirectExecute(statement);

    auto* path = std::getenv("LEGION_MAKERS_ASCENT_UPDATE");
    Require(path, "Missing staged Maker's Ascent migration");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Maker's Ascent migration");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(28497,28613,27748)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_uldum_makers_ascent();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{1, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ReceiverSpawn + 1);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
}

void AdvanceAscent(LootPlayer& player, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration && !player.HasPendingTeleport(); elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto* camera = Owned(player, Camera))
            camera->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void Route(uint8 race, bool restart)
{
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* starter = Spawn(map, Starter, StarterSpawn);
    auto* receiver = Spawn(map, Receiver, ReceiverSpawn);
    Require(starter && receiver, "Missing original Harrison quest contacts");
    LootPlayer traveler(KeepSession(map, "Ascent traveler"), map, 2861300 + race, starter->GetPosition());
    LootPlayer visitor(KeepSession(map, "Ascent visitor"), map, 2861310 + race, starter->GetPosition());
    for (auto* player : {&traveler, &visitor})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(85);
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player->getLevel()));
    }
    Accept(traveler, *starter, QuestId);
    Require(!Owned(traveler, Camera) && !traveler.IsActiveQuest(QuestId), "The chain prerequisite was bypassed");
    traveler.SetRewardedQuest(28497);
    Accept(traveler, *starter, QuestId);
    auto* camera = Owned(traveler, Camera);
    Require(camera && traveler.GetViewpoint() == camera && !visitor.canSeeOrDetect(camera) &&
        !receiver->AI()->CanBeVisibleFor(&visitor), "The ascent did not begin as a private camera sequence");
    AdvanceAscent(traveler, 2000);
    Require(traveler.GetExactDist(camera) > 25.f && traveler.GetExactDist(starter) < 2.f && !traveler.HasPendingTeleport(),
        "The ascent moved the player before the camera finished");

    if (restart)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(QuestId);
        traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
        AdvanceAscent(traveler, 700);
        Require(!traveler.GetViewpoint() && !Owned(traveler, Camera) && !traveler.HasPendingTeleport(),
            "An abandoned quest retained the scene or transferred the player");
        Accept(traveler, *starter, QuestId);
        Require(traveler.GetViewpoint() && traveler.GetViewpoint() == Owned(traveler, Camera), "A new accepted attempt could not start the ascent");
    }

    AdvanceAscent(traveler, 37000);
    Require(traveler.IsBeingTeleportedNear() && !traveler.GetViewpoint() && !visitor.HasPendingTeleport(),
        "Harrison's camera did not restore the viewpoint and transfer only the traveler");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = traveler.GetGUID();
    traveler.GetSession()->HandleMoveTeleportAck(ack);
    Require(traveler.GetExactDist(&Arrival) < 1.f && traveler.GetAreaId() == 5671 &&
        traveler.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && receiver->AI()->CanBeVisibleFor(&traveler),
        "The transfer missed the real lower summit approach or the native quest state");

    Move(traveler, receiver->GetPosition());
    auto const xp = traveler.GetUInt32Value(PLAYER_FIELD_XP);
    Reward(traveler, *receiver, QuestId);
    Require(traveler.GetQuestRewardStatus(QuestId) && traveler.GetUInt32Value(PLAYER_FIELD_XP) > xp, "Harrison did not award the summit quest");
    auto const paid = traveler.GetUInt32Value(PLAYER_FIELD_XP);
    Reward(traveler, *receiver, QuestId);
    Require(traveler.GetUInt32Value(PLAYER_FIELD_XP) == paid, "The summit quest paid twice");
    Accept(traveler, *receiver, 27748);
    Require(traveler.GetQuestStatus(27748) == QUEST_STATUS_INCOMPLETE, "The receiver did not offer Fortune and Glory");
    traveler.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE race=" << unsigned(race) << " private camera traveled, driver acknowledged, summit quest rewarded and follow-up accepted\n";
}

void TestAscent()
{
    LoadAscent();
    Route(RACE_HUMAN, false);
    Route(RACE_ORC, true);
    std::cout << "PASS Maker's Ascent camera, native transfer and turn-in for both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestAscent, false); }
