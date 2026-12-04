#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MoveSplineInit.h"

void AddSC_wod_tanaan_jungle();

namespace
{
constexpr uint32 Tanaan = 1464, QuestId = 38599, Trix = 90991, Beacon = 241443, Tinker = 6477;
constexpr uint64 TrixSpawn = 299584, FirstBeaconSpawn = 910956, LastBeaconSpawn = 910960;

void LoadBeacons()
{
    LoadBarrensQuests(
#include "NativeTanaanTelemetryBeacons.inc"
        , 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=299584");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid BETWEEN 910956 AND 910960");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=38599");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=38599");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original NPC text");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Tanaan,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Tanaan,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_tanaan_jungle();
    sScriptMgr->SwapScriptContext(true);
}

GameObject& FindBeacon(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == Beacon && placement->mapid == Tanaan && placement->areaId == 7538,
        "A restored beacon was missing from the Throne of Kil'jaeden");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Tanaan, Beacon, spawn));
    Require(object && object->isSpawned() && object->GetGOInfo()->GetLockId() == 2173 &&
        object->GetGOInfo()->goober.spell == 183320, "The original beacon lock and spell did not publish");
    for (uint32 elapsed = 0; object->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        object->Update(1000);
    return *object;
}

void WalkToBeacon(LootPlayer& player, GameObject const& beacon)
{
    PathGenerator route(&player);
    route.SetPathLengthLimit(640.0f);
    Require(route.CalculatePath(beacon.GetPosition()) && (route.GetPathType() & PATHFIND_NORMAL),
        "No native walking route reached the next beacon");
    Movement::MoveSplineInit movement(player);
    movement.MovebyPath(route.GetPath());
    movement.SetVelocity(player.GetSpeed(MOVE_RUN));
    auto duration = movement.Launch();
    Require(duration > 0, "The native walking spline did not launch");
    Advance(player, duration + 1000);
    Require(player.IsWithinDistInMap(&beacon, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&beacon),
        "The walking spline did not reach a visible beacon");
}

void UseBeacon(LootPlayer& player, GameObject const& beacon)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = beacon.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Advance(player, 150);
}

void CheckBeacons()
{
    LoadBeacons();
    Map map(Tanaan, 368, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetCreatureData(TrixSpawn);
    Require(placement && placement->id == Trix, "Lil' Trix's original placement is absent");
    map.LoadGrid(placement->posX, placement->posY);
    auto trix = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Tanaan, Trix, TrixSpawn));
    Require(trix && trix->IsAlive(), "Lil' Trix did not appear at Vol'mar");
    LootPlayer player(KeepSession(map, "Tanaan telemetry"), map, 991, trix->GetPosition());
    LootPlayer ally(KeepSession(map, "Tanaan telemetry group"), map, 992, trix->GetPosition());
    LootPlayer observer(KeepSession(map, "Tanaan telemetry outsider"), map, 993, trix->GetPosition());
    Group group;
    for (auto visitor : {&player, &ally, &observer})
    {
        PrepareVisitor(*visitor, visitor == &observer ? RACE_HUMAN : RACE_ORC);
        visitor->SetLevel(100);
        Accept(*visitor, *trix, QuestId);
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && ally.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        observer.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Lil' Trix did not preserve the original Horde quest admission");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(QuestId, 0);
    for (auto member : {&player, &ally})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto ungroup = [&group, &ally](LootPlayer* member)
    {
        member->SetGroup(nullptr);
        ally.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&group);
    };
    auto registration = std::unique_ptr<LootPlayer, decltype(ungroup)>(&player, ungroup);

    auto count = [](LootPlayer const& member) { return member.GetQuestObjectiveData(QuestId, Beacon); };
    auto& first = FindBeacon(map, FirstBeaconSpawn);
    UseBeacon(player, first);
    Require(!count(player), "The beacon could be operated remotely from Vol'mar");
    Move(player, first.GetPosition());
    Move(ally, first.GetPosition());
    Move(observer, first.GetPosition());
    UseBeacon(observer, first);
    Require(!count(observer) && !observer.canSeeOrDetect(&first), "An unqualified observer could see or operate the beacon");
    Require(player.CastSpell(&first, Tinker, false) == SPELL_CAST_OK, "The native tinkering cast did not start");
    Advance(player, 5000);
    Require(count(player) == 1 && !count(ally), "The native tinkering action missed the operator or credited the group partner");
    UseBeacon(player, first);
    Require(count(player) == 1, "A second use of the same beacon advanced the objective");
    UseBeacon(ally, first);
    Require(count(ally) == 1, "One player blocked the same beacon for another eligible player");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = ally.FindQuestSlot(QuestId);
    ally.GetSession()->HandleQuestLogRemoveQuest(abandon);
    UseBeacon(ally, first);
    Require(!count(ally) && !ally.canSeeOrDetect(&first), "An abandoned quest retained beacon visibility or credit");
    Move(ally, trix->GetPosition());
    Accept(ally, *trix, QuestId);
    Move(ally, first.GetPosition());
    UseBeacon(ally, first);
    Require(count(ally) == 1, "Reaccepting the quest retained the former site receipt");

    for (uint64 spawn = FirstBeaconSpawn + 1; spawn <= LastBeaconSpawn; ++spawn)
    {
        auto& next = FindBeacon(map, spawn);
        WalkToBeacon(player, next);
        UseBeacon(player, next);
        Require(count(player) == int32(spawn - FirstBeaconSpawn + 1), "A distinct reachable beacon did not advance the original objective");
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && count(ally) == 1,
        "Five beacon positions did not complete only the operator's quest");
    Require(player.getQuestStatus(QuestId)->SavedScriptData == 31, "The five activation receipts were not in saved quest progress");
    Move(player, trix->GetPosition());
    Reward(player, *trix, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "Lil' Trix did not reward the completed quest");
    std::cout << "PASS native Infrastructure Improvements: Vol'mar offer, five real beacons, distinct personal credits, abandonment retry and reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckBeacons, false);
}
