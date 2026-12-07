#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MoveSplineInit.h"

void AddSC_wod_tanaan_jungle();

namespace
{
constexpr uint32 Tanaan = 1464, Tinker = 6477;

struct Route
{
    uint32 Quest, Giver, Beacon, Spell;
    uint64 GiverSpawn, First, Last;
    uint8 Race, OpposingRace;
};

constexpr Route HordeRoute{38599, 90991, 241443, 183320, 299584, 910956, 910960, RACE_ORC, RACE_HUMAN};
constexpr Route AllianceRoute{38603, 92545, 241444, 190825, 299507, 910961, 910968, RACE_HUMAN, RACE_ORC};

void LoadBeacons()
{
    LoadBarrensQuests(
#include "NativeTanaanTelemetryBeacons.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(299584,299507)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid BETWEEN 910956 AND 910968");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38599,38603)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(38599,38603)");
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

GameObject& FindBeacon(Map& map, Route const& route, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == route.Beacon && placement->mapid == Tanaan && placement->areaId == 7538,
        "A restored beacon was missing from the Throne of Kil'jaeden");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Tanaan, route.Beacon, spawn));
    Require(object && object->isSpawned() && object->GetGOInfo()->GetLockId() == 2173 &&
        object->GetGOInfo()->goober.spell == route.Spell, "The original beacon lock and spell did not publish");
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

void CheckRoute(Route const& route, uint32 instance, bool baseline = false)
{
    Map map(Tanaan, instance, 0, DIFFICULTY_NONE);
    uint32 const quest = route.Quest;
    auto placement = sObjectMgr->GetCreatureData(route.GiverSpawn);
    Require(placement && placement->id == route.Giver, "The original quest giver's placement is absent");
    map.LoadGrid(placement->posX, placement->posY);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Tanaan, route.Giver, route.GiverSpawn));
    Require(giver && giver->IsAlive(), "The original quest giver did not publish");
    LootPlayer player(KeepSession(map, "Tanaan telemetry"), map, instance * 3, giver->GetPosition());
    LootPlayer ally(KeepSession(map, "Tanaan telemetry group"), map, instance * 3 + 1, giver->GetPosition());
    LootPlayer observer(KeepSession(map, "Tanaan telemetry outsider"), map, instance * 3 + 2, giver->GetPosition());
    Group group;
    for (auto visitor : {&player, &ally, &observer})
    {
        PrepareVisitor(*visitor, visitor == &observer ? route.OpposingRace : route.Race);
        visitor->SetLevel(100);
        Accept(*visitor, *giver, quest);
    }
    if (baseline)
    {
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE && !sObjectMgr->GetGOData(route.First),
            "The old missing offer and sensors were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Norman could not offer Setting the Signal and the sensors were absent\n";
        return;
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && ally.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE &&
        observer.GetQuestStatus(quest) == QUEST_STATUS_NONE, "The original offer did not preserve faction admission");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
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

    auto count = [&route, quest](LootPlayer const& member) { return member.GetQuestObjectiveData(quest, route.Beacon); };
    auto& first = FindBeacon(map, route, route.First);
    UseBeacon(player, first);
    Require(!count(player), "The beacon could be operated remotely from the quest giver");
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
    abandon.Entry = ally.FindQuestSlot(quest);
    ally.GetSession()->HandleQuestLogRemoveQuest(abandon);
    UseBeacon(ally, first);
    Require(!count(ally) && !ally.canSeeOrDetect(&first), "An abandoned quest retained beacon visibility or credit");
    Move(ally, giver->GetPosition());
    Accept(ally, *giver, quest);
    Move(ally, first.GetPosition());
    UseBeacon(ally, first);
    Require(count(ally) == 1, "Reaccepting the quest retained the former site receipt");

    for (uint64 spawn = route.First + 1; spawn <= route.First + 4; ++spawn)
    {
        auto& next = FindBeacon(map, route, spawn);
        WalkToBeacon(player, next);
        UseBeacon(player, next);
        Require(count(player) == int32(spawn - route.First + 1), "A distinct reachable beacon did not advance the original objective");
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && count(ally) == 1,
        "Five beacon positions did not complete only the operator's quest");
    Require(player.getQuestStatus(quest)->SavedScriptData == 31, "The five activation receipts were not in saved quest progress");
    Move(player, giver->GetPosition());
    Reward(player, *giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original quest giver did not reward the completed quest");

    if (route.Last > route.First + 4)
    {
        Move(ally, FindBeacon(map, route, route.First + 4).GetPosition());
        UseBeacon(ally, FindBeacon(map, route, route.First + 4));
        for (uint64 spawn = route.First + 5; spawn <= route.Last; ++spawn)
        {
            auto& beacon = FindBeacon(map, route, spawn);
            WalkToBeacon(ally, beacon);
            UseBeacon(ally, beacon);
            Require(count(ally) == int32(spawn - route.First - 2), "An alternate sensor did not give one credit");
        }
        Require(ally.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The alternate sensor route did not finish");
        Move(ally, giver->GetPosition());
        Reward(ally, *giver, quest);
        Require(ally.GetQuestRewardStatus(quest), "The alternate sensor route did not reward");
    }
    std::cout << "PASS native " << (route.Race == RACE_ORC ? "Infrastructure Improvements" : "Setting the Signal")
        << ": faction offer, reachable sensors, personal activation, abandonment retry and reward\n";
}

void CheckBeacons()
{
    LoadBeacons();
    CheckRoute(HordeRoute, 368);
    CheckRoute(AllianceRoute, 369, std::getenv("TANAAN_SIGNAL_BASELINE") != nullptr);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckBeacons, false);
}
