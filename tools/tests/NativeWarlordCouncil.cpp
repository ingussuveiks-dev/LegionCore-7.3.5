#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "MovementPackets.h"
#include "ScenePackets.h"
#include "WarlordCouncil.h"
#include <fstream>

void AddSC_warlord_council();

struct CouncilScenesTag
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(CouncilScenesTag);
};
template struct FixtureAccess<CouncilScenesTag, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 MapId = 1116;
constexpr uint32 Azuka = 83416;
constexpr uint32 Cage = 233269;
constexpr uint32 Meeting = 167257;
constexpr uint32 Net = 167172;
constexpr uint32 CaptureStun = 167158;
constexpr uint32 Credit = 83395;
constexpr uint32 Scene = WarlordCouncil::Scene;
Position const Cell(3524.f, 6935.f, 28.19f, 3.14159f);

struct Route
{
    uint8 Race;
    uint32 Previous, Quest, Follow, Giver, Receiver;
    uint64 GiverSpawn, ReceiverSpawn;
};

void LoadCouncil()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(322107,14620009)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35838,35839,35844,35845)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(35838,35839,35844,35845)",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=233269",
        "CREATE TEMPORARY TABLE spell_scene SELECT * FROM legion_world.spell_scene WHERE MiscValue=819",
        "CREATE TEMPORARY TABLE spell_scene_event SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=819"})
        WorldDatabase.DirectExecute(statement);
    auto* migration = std::getenv("LEGION_WARLORD_COUNCIL_UPDATE");
    Require(migration, "Set the staged Warlord's Council migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged Warlord's Council migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35837,35838,35839,35843,35844,35845)");
    LoadBarrensQuests(query.c_str(), 6);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_warlord_council();
    sScriptMgr->SwapScriptContext(true);
    sSpellMgr->LoadSpellScene();
    auto const* scene = sSpellMgr->GetSpellScene(Scene);
    Require(scene && scene->SceneScriptPackageID == 969 && scene->PlaybackFlags == 16 &&
        scene->scriptID == sObjectMgr->GetScriptId("scene_warlord_council"), "The original scene package or callback binding is missing");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616935);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 19616935);
    sObjectMgr->LoadCreatures();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    if (auto* position = sWorldSafeLocsStore.LookupEntry(1295))
        std::cout << "SITE native Sunspring location " << position->Loc.X << '/' << position->Loc.Y << '/' << position->Loc.Z << '\n';
}

Creature& FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry, "Missing original Warlord's Council placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(creature && creature->IsAlive(), "The real Warlord's Council actor did not load");
    return *creature;
}

void AdvanceCouncil(LootPlayer& player, uint32 duration)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        sScriptMgr->OnUpdate(&player, 100);
        if (auto* azuka = Owned(player, Azuka))
            azuka->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Arrive(LootPlayer& player)
{
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    AdvanceCouncil(player, 200);
}

uint32 CouncilInstance(LootPlayer& player)
{
    for (auto const& [instance, scene] : player.*Access(CouncilScenesTag{}))
        if (scene == Scene)
            return instance;
    return 0;
}

GameObject* FindCage(LootPlayer& player)
{
    std::list<GameObject*> cages;
    player.GetGameObjectListWithEntryInGrid(cages, Cage, 12.f);
    for (auto* cage : cages)
        if (cage->HasQuestObjectScope() && !cage->IsQuestObjectExpired() && cage->CanTargetQuestObject(&player))
            return cage;
    return nullptr;
}

uint32 WitnessMeeting(LootPlayer& player, Creature& giver, Route const& route, bool retry)
{
    Move(player, giver.GetPosition());
    if (retry)
    {
        WorldPackets::Quest::QuestGiverHello packet{WorldPacket(CMSG_QUEST_GIVER_HELLO)};
        packet.QuestGiverGUID = giver.GetGUID();
        player.GetSession()->HandleQuestGiverHello(packet);
    }
    else
        Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && Owned(player, Azuka) &&
        player.HasAura(CaptureStun) && player.HasAura(Net), "The original questgiver did not start a private capture");
    AdvanceCouncil(player, 12100);
    Require(player.IsBeingTeleportedNear() && !CouncilInstance(player) &&
        player.GetTeleportDest().GetExactDist(Cell) < 3.f, "The scene started before the real arrival at the cage");
    Arrive(player);
    uint32 const scene = CouncilInstance(player);
    Require(scene && player.HasAura(Meeting) && !player.HasAura(CaptureStun) && !player.HasAura(Net) &&
        player.GetExactDist(Cell) < 3.f && FindCage(player), "The arrival did not present the original Council scene and private cage");
    return scene;
}

void CheckCouncil(Route const& route, bool cancelFirst)
{
    Map map(MapId, route.Quest, 0, DIFFICULTY_NONE);
    auto& giver = FindActor(map, route.Giver, route.GiverSpawn);
    auto& receiver = FindActor(map, route.Receiver, route.ReceiverSpawn);
    LootPlayer player(KeepSession(map, "Warlord Council captive"), map, 3584400 + route.Race, giver.GetPosition());
    LootPlayer visitor(KeepSession(map, "Warlord Council visitor"), map, 3584500 + route.Race, Cell);
    for (auto* actor : {&player, &visitor})
    {
        PrepareVisitor(*actor, route.Race);
        actor->SetLevel(100);
        actor->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(actor->getLevel()));
    }
    player.SetRewardedQuest(route.Previous);
    uint32 first = WitnessMeeting(player, giver, route, false);
    auto* cage = FindCage(player);
    Require(cage && cage->CanCollideWith(&player) && !cage->CanCollideWith(&visitor) &&
        !cage->CanTargetQuestObject(&visitor) && !receiver.AI()->CanBeVisibleFor(&visitor) &&
        !receiver.AI()->CanBeVisibleFor(&player), "The private cage or rescuer used the wrong audience");
    WorldPackets::Scene::SceneInstance packet{WorldPacket(cancelFirst ? CMSG_SCENE_PLAYBACK_CANCELED : CMSG_SCENE_PLAYBACK_COMPLETE)};
    packet.SceneInstanceID = first;
    if (cancelFirst)
    {
        AdvanceCouncil(player, 84500);
        Require(!player.GetQuestObjectiveData(route.Quest, Credit) && player.HasAura(Meeting),
            "The meeting completed silently without its native receipt");
        player.GetSession()->HandleScenePlaybackCanceled(packet);
    }
    else
        player.GetSession()->HandleScenePlaybackComplete(packet);
    AdvanceCouncil(player, 200);
    if (player.IsBeingTeleportedNear())
        Arrive(player);
    std::cout << "SITE reset race=" << unsigned(route.Race) << " credit=" << player.GetQuestObjectiveData(route.Quest, Credit) <<
        " aura=" << player.HasAura(Meeting) << " cage=" << bool(FindCage(player)) << " capture=" << bool(Owned(player, Azuka)) <<
        " distance=" << player.GetExactDist(giver.GetPosition()) << " teleport=" << player.HasPendingTeleport() << '\n';
    Require(!player.GetQuestObjectiveData(route.Quest, Credit) && !player.HasAura(Meeting) && !FindCage(player) &&
        !Owned(player, Azuka) && player.GetExactDist(giver.GetPosition()) < 4.f, "A canceled or early scene did not safely reset the capture");

    uint32 second = WitnessMeeting(player, giver, route, true);
    Require(first != second, "The retry reused an old scene instance");
    cage = FindCage(player);
    Require(cage && cage->isSpawned() && cage->getLootState() == GO_READY && cage->m_model &&
        cage->m_model->isCollisionEnabled(), "The native cage did not spawn closed and ready");
    auto const cageGuid = cage->GetGUID();
    WorldPackets::Scene::SceneInstance receipt{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    receipt.SceneInstanceID = first;
    player.GetSession()->HandleScenePlaybackComplete(receipt);
    AdvanceCouncil(player, 84500);
    player.TrigerScene(second, "complete");
    Require(!player.GetQuestObjectiveData(route.Quest, Credit) && !receiver.AI()->CanBeVisibleFor(&player),
        "The old scene instance or running timer awarded the council credit");
    receipt.SceneInstanceID = second;
    player.GetSession()->HandleScenePlaybackComplete(receipt);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && receiver.AI()->CanBeVisibleFor(&player) && !player.HasAura(Meeting) &&
        player.GetQuestObjectiveData(route.Quest, Credit) == 1, "The real completed scene did not open the cage and reveal the quest receiver");
    cage = map.GetGameObject(cageGuid);
    Require(cage && cage->GetGoState() == GO_STATE_ACTIVE && cage->getLootState() == GO_ACTIVATED &&
        !cage->m_model->isCollisionEnabled(),
        "The completed meeting did not open the native door");
    player.GetSession()->HandleScenePlaybackComplete(receipt);
    AdvanceCouncil(player, 4500);
    Require(!FindCage(player) && !Owned(player, Azuka), "The released prisoner still owns the capture props");

    Move(player, receiver.GetPosition());
    auto const beforeMoney = player.GetMoney();
    Reward(player, receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetMoney() > beforeMoney, "The actual rescuer did not grant the council reward");
    auto const paid = player.GetMoney();
    Reward(player, receiver, route.Quest);
    Require(player.GetMoney() == paid, "The same Council reward paid twice");
    Accept(player, receiver, route.Follow);
    Require(player.GetQuestStatus(route.Follow) == QUEST_STATUS_INCOMPLETE, "The faction rescuer did not offer Plans of War");
    player.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE race=" << unsigned(route.Race) << " private cage and council scene, " << (cancelFirst ? "cancellation" : "premature completion") <<
        " and recovery, valid receipt, release and real reward\n";
}

void TestCouncil()
{
    LoadCouncil();
    CheckCouncil({RACE_ORC, 35843, 35844, 35845, 83052, 83054, 322107, 19616934}, true);
    CheckCouncil({RACE_HUMAN, 35837, 35838, 35839, 83051, 83053, 14620009, 19616933}, false);
    std::cout << "PASS both Warlord's Council routes, actual scene receipt, private capture, retry, and native turn-in\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestCouncil, false); }
