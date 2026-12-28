#define KAIROZDORMU_POWER_PROBE
#include "NativeNagrandDragonsTale.cpp"
#include "AreaTrigger.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "ScenePackets.h"
#include <thread>

struct ActiveSceneTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(ActiveSceneTag); };
template struct FixtureAccess<ActiveSceneTag, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Upgrade = Trail::PowerUnleashed, Arrival = 84792, Ritual = 84794;
constexpr uint32 Portal = 230872, Scene = 841, Start = 169473, Finish = 169472, Beam = 173473, Light = 173462;
constexpr uint32 SceneMenu = 16796;
Position const PortalPoint{3737.1f, 4072.3f, 216.742f, 3.29f};
Position const NearBeam{3168.0f, 754.0f, 81.32f, 3.8f};

void OpenTower(LootPlayer& player, Creature& tower)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = tower.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void ChooseRitual(LootPlayer& player, Creature& tower, uint32 option = 2)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = tower.GetGUID();
    select.GossipID = SceneMenu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

GameObject* PortalFor(LootPlayer& player)
{
    std::list<GameObject*> portals;
    player.GetGameObjectListWithEntryInGrid(portals, Portal, 25.f);
    for (auto* portal : portals)
        if (auto scope = portal->GetQuestObjectScope().lock(); scope && scope->Owner == player.GetGUID() &&
            !portal->IsQuestObjectExpired() && portal->isSpawned())
            return portal;
    return nullptr;
}

void TakeOffer(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.SetUInt32Value(PLAYER_FIELD_CURRENT_SPEC_ID, SPEC_WARRIOR_ARMS);
    player.SetLootSpecID(race == RACE_ORC ? SPEC_WARRIOR_PROTECTION : SPEC_WARRIOR_ARMS);
    player.SetRewardedQuest(Trail::DragonsTale);
    At(player, Trail::Glade);
    auto* glade = FindActorAt(player, Trail::Khadgar, Trail::Glade);
    Require(glade && !PortalFor(player), "The Glade portal appeared before real quest acceptance");
    if (!player.GetQuestRewardStatus(Trail::TarnishedBronze))
    {
        Accept(player, *glade, Upgrade);
        Require(!player.IsActiveQuest(Upgrade), "Power Unleashed was offered before Tarnished Bronze");
        player.SetRewardedQuest(Trail::TarnishedBronze);
    }
    Accept(player, *glade, Upgrade);
    Require(player.GetQuestStatus(Upgrade) == QUEST_STATUS_INCOMPLETE, "Glade Khadgar did not start Power Unleashed");
    At(player, PortalPoint);
}

void UsePortal(LootPlayer& player, GameObject& portal, bool report)
{
    if (report)
    {
        WorldPackets::GameObject::GameObjReportUse click{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        click.Guid = portal.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(click);
    }
    else
    {
        WorldPackets::GameObject::GameObjectUse click{WorldPacket(CMSG_GAME_OBJ_USE)};
        click.Guid = portal.GetGUID();
        player.GetSession()->HandleGameObjectUse(click);
    }
}

void TakePortal(LootPlayer& player, LootPlayer& observer, bool report)
{
    auto* portal = PortalFor(player);
    Require(portal && portal->GetGOInfo()->spellCaster.spell == 171600 &&
        !observer.canSeeOrDetect(portal), "The private arrival portal is missing or changed the ordinary Ley Portal data");
    UsePortal(observer, *portal, report);
    Require(!observer.HasPendingTeleport(), "A foreign player could use another accepted quest's portal");
    UsePortal(player, *portal, report);
    Tick(player, 200);
    Require(player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(&NearBeam) < 3.f &&
        !player.GetQuestObjectiveData(Upgrade, Arrival), "The portal did not request the native tower teleport independently of arrival credit");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.HasPendingTeleport() && player.GetExactDist(&NearBeam) < 3.f, "Native teleport acknowledgement did not actually reach Zangarra");
}

uint32 BeginScene(LootPlayer& player, Creature& tower)
{
    OpenTower(player, tower);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == SceneMenu && menu.GetItem(2) && menu.GetItem(31),
        "The authentic tower actor did not publish the original ritual and ring options");
    Require(!menu.GetItem(4) && !menu.GetItem(5), "Unrelated options duplicated the ring ritual text");
    Require(player.GetQuestObjectiveData(Upgrade, Arrival) == 1, "Visiting the authentic tower actor did not record arrival");
    ChooseRitual(player, tower);
    auto const& scenes = player.*Access(ActiveSceneTag{});
    Require(player.HasAura(Start) && scenes.size() == 1 && scenes.begin()->second == Scene,
        "The native package 1028 was not launched by the intended option");
    Require(player.GetQuestStatus(Upgrade) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Upgrade, Ritual),
        "Starting the cinematic awarded its final objective");
    return scenes.begin()->first;
}

void SceneReply(LootPlayer& player, uint32 instance, bool cancel = false)
{
    WorldPackets::Scene::SceneInstance message{WorldPacket(cancel ? CMSG_SCENE_PLAYBACK_CANCELED : CMSG_SCENE_PLAYBACK_COMPLETE)};
    message.SceneInstanceID = instance;
    if (cancel)
        player.GetSession()->HandleScenePlaybackCanceled(message);
    else
        player.GetSession()->HandleScenePlaybackComplete(message);
}

void EnterBeam(LootPlayer& player, LootPlayer& other)
{
    auto* anchor = PersonalActor(player, 86688);
    auto* light = anchor ? anchor->GetAreaObject(Beam) : nullptr;
    Require(anchor && light && anchor->HasQuestObjectScope() && light->HasQuestObjectScope() &&
        !other.canSeeOrDetect(light), "The authored column did not publish in the real accepted quest scope");
    At(other, light->GetPosition());
    light->Update(150);
    Require(!other.HasAura(Light, anchor->GetGUID()), "The private column advanced another player's scene");
    At(player, light->GetPosition());
    Require(light->IsInArea(&player), "The participant did not reach the true column");
    light->Update(150);
    Require(player.HasAura(Light, anchor->GetGUID()) && ConditionMgr::IsPlayerMeetingCondition(&player, 28915),
        "Entering the column did not satisfy the client scene's native player condition");
}

void PrepareRingChoice(LootPlayer& player, Creature& tower, WorldPackets::Quest::QuestGiverChooseReward& reward)
{
    auto const* choices = sDB2Manager.GetQuestPackageItems(606);
    Require(choices && choices->size() == 5, "The five original Timeless Solium Band choices are missing");
    uint32 item = 0;
    for (auto const* choice : *choices)
        if (player.CanSelectQuestPackageItem(choice))
        {
            item = choice->ItemID;
            break;
        }
    Require(item >= 118295 && item <= 118299, "No authentic ring was available for the player's loot specialization");
    reward.QuestGiverGUID = tower.GetGUID();
    reward.QuestID = Upgrade;
    reward.ItemChoiceID = item;
}

void RewardRing(LootPlayer& player, Creature& tower, bool fullBags)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    PrepareRingChoice(player, tower, reward);
    uint32 const item = reward.ItemChoiceID;
    if (fullBags)
    {
        FillCoinBags(player);
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(!player.GetQuestRewardStatus(Upgrade) && !player.HasItemCount(item), "The reward consumed the quest when bags were full");
        player.DestroyItemCount(25, player.GetItemCount(25), true);
    }
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Upgrade) && player.GetItemCount(item) == 1,
        "Native reward selection did not store exactly one real item");
    std::cout << "PASS 36004 native reward ring " << item << " for race " << unsigned(player.getRace()) << '\n';
}

void CheckPower()
{
    LoadFugitiveDragon(true);
    sObjectMgr->LoadNPCText();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    VMAP::VMapFactory::createOrGetVMapManager()->setEnableLineOfSightCalc(true);
    Map draenor(Trail::MapId, 327, 0, DIFFICULTY_NONE);
    draenor.LoadGrid(Trail::Glade.GetPositionX(), Trail::Glade.GetPositionY());
    draenor.LoadGrid(NearBeam.GetPositionX(), NearBeam.GetPositionY());
    auto* tower = draenor.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Trail::MapId, TowerActor, TowerSpawn));
    Require(tower, "The original tower actor did not publish");
    auto const* scene = sSpellMgr->GetSpellScene(Scene);
    Require(scene && scene->SceneScriptPackageID == 1028, "Unexpected native ritual package");

    LootPlayer alliance(KeepSession(draenor, "Power Unleashed Alliance"), draenor, 360013, Trail::Glade);
    LootPlayer horde(KeepSession(draenor, "Power Unleashed Horde"), draenor, 360014, Trail::Glade);
    LootPlayer observer(KeepSession(draenor, "Power Unleashed observer"), draenor, 360015, Trail::Glade);
    TakeOffer(alliance, RACE_HUMAN);
    TakeOffer(horde, RACE_ORC);
    TakeOffer(observer, RACE_HUMAN);

#ifdef KAIROZDORMU_POWER_BASELINE
    Require(!PortalFor(alliance), "The old executable unexpectedly created a Glade portal");
    At(alliance, NearBeam);
    OpenTower(alliance, *tower);
    ChooseRitual(alliance, *tower);
    Require(!(alliance.HasAura(Start) || alliance.GetQuestObjectiveData(Upgrade, Arrival) ||
        alliance.GetQuestObjectiveData(Upgrade, Ritual)), "The old executable unexpectedly advanced the tower ritual");
    std::cout << "EXPECTED COUNTERFACTUAL the native portal, tower arrival and ritual had no working caller\n";
    return;
#endif

    bool const recoveryBaseline = std::getenv("LEGION_POWER_UNLEASHED_RECOVERY_BASELINE") != nullptr;
    if (!recoveryBaseline)
    {
        alliance.CompleteQuest(Upgrade);
        auto const slot = alliance.FindQuestSlot(Upgrade);
        Require(slot < MAX_QUEST_LOG_SIZE && (alliance.GetQuestSlotState(slot) & QUEST_STATE_COMPLETE),
            "The old complete entry did not publish its quest-log flag");
        (alliance.*Access(LoadTrailObjectivesTag{}))({});
        Require(alliance.GetQuestStatus(Upgrade) == QUEST_STATUS_INCOMPLETE &&
            !(alliance.GetQuestSlotState(slot) & QUEST_STATE_COMPLETE) &&
            !alliance.GetQuestObjectiveData(Upgrade, Arrival) && !alliance.GetQuestObjectiveData(Upgrade, Ritual),
            "Loading old completion without objectives did not reopen Power Unleashed");
    }

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(36004, 0);
    sGroupMgr->AddGroup(&party);
    struct Detach
    {
        Group& Party;
        Player& First;
        Player& Second;
        ~Detach()
        {
            First.SetGroup(nullptr, 0);
            Second.SetGroup(nullptr, 0);
            sGroupMgr->RemoveGroup(&Party);
        }
    } detach{party, alliance, observer};
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    for (auto* player : {&alliance, &observer})
    {
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

    TakePortal(alliance, observer, false);
    TakePortal(horde, observer, true);
    Require(!observer.GetQuestObjectiveData(Upgrade, Arrival), "A Glade bystander received tower arrival");
    auto abandoned = observer.GetQuestCancellationReceipt(Upgrade);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = observer.FindQuestSlot(Upgrade);
    observer.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(abandoned->load() && !PortalFor(observer), "The abandoned portal remained usable");
    TakeOffer(observer, RACE_HUMAN);
    At(observer, NearBeam);
    tower->AI()->MoveInLineOfSight_Safe(&observer);
    Require(observer.GetQuestObjectiveData(Upgrade, Arrival) == 1, "The ordinary overland tower arrival was excluded");

    observer.CompleteQuest(Upgrade);
    auto const oldSlot = observer.FindQuestSlot(Upgrade);
    Require(oldSlot < MAX_QUEST_LOG_SIZE && observer.GetQuestStatus(Upgrade) == QUEST_STATUS_COMPLETE &&
        !observer.GetQuestObjectiveData(Upgrade, Ritual), "The legacy fixture did not preserve the missing ritual");
    WorldPackets::Quest::QuestGiverChooseReward staleReward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    PrepareRingChoice(observer, *tower, staleReward);
    observer.GetSession()->HandleQuestGiverChooseReward(staleReward);
    if (recoveryBaseline)
    {
        Require(observer.GetQuestRewardStatus(Upgrade) && observer.GetItemCount(staleReward.ItemChoiceID) == 1,
            "The retained server did not reproduce a ring reward without a ritual");
        std::cout << "EXPECTED COUNTERFACTUAL the native ring choice rewarded a stale complete log with only tower arrival\n";
        return;
    }
    Require(observer.GetQuestStatus(Upgrade) == QUEST_STATUS_INCOMPLETE &&
        !(observer.GetQuestSlotState(oldSlot) & QUEST_STATE_COMPLETE) && !observer.GetQuestRewardStatus(Upgrade) &&
        !observer.HasItemCount(staleReward.ItemChoiceID) && observer.GetQuestObjectiveData(Upgrade, Arrival) == 1 &&
        !observer.GetQuestObjectiveData(Upgrade, Ritual), "The native reward packet failed to recover the stale quest without granting a ring");

    ChooseRitual(alliance, *tower);
    Require(!alliance.HasAura(Start), "A selection before opening the native menu started the scene");
    auto first = BeginScene(alliance, *tower);
    SceneReply(alliance, first, true);
    Require(!alliance.HasAura(Start) && !alliance.GetQuestObjectiveData(Upgrade, Ritual), "Scene cancellation credited or retained the ritual");
    auto second = BeginScene(alliance, *tower);
    SceneReply(alliance, second);
    Require(!alliance.HasAura(Start) && !alliance.GetQuestObjectiveData(Upgrade, Ritual), "An early scene end credited the ritual");
    auto interrupted = BeginScene(observer, *tower);
    EnterBeam(observer, alliance);
    sScriptMgr->OnPlayerBeforeLogout(&observer);
    SceneReply(observer, interrupted);
    Require(!observer.HasAura(Start) && !observer.HasAura(Light) && !observer.GetQuestObjectiveData(Upgrade, Ritual) &&
        observer.GetQuestObjectiveData(Upgrade, Arrival) == 1, "Logout after real column entry retained transient progress");
    At(alliance, NearBeam);
    auto third = BeginScene(alliance, *tower);
    auto other = BeginScene(horde, *tower);
    alliance.CastSpell(&alliance, Finish, true);
    Require(alliance.HasAura(Start) && !alliance.GetQuestObjectiveData(Upgrade, Ritual), "A direct cleanup cast interfered with the ritual");
    EnterBeam(alliance, observer);
    EnterBeam(horde, observer);
    Require(!observer.HasAura(Light), "A traveler standing in a foreign column gained the native aura");
    At(observer, NearBeam);
    auto spectator = BeginScene(observer, *tower);
    std::cout << "POINT both native beam receipts arrived; waiting for the real playback interval" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(33));
    SceneReply(observer, spectator);
    Require(!observer.GetQuestObjectiveData(Upgrade, Ritual) && !observer.HasAura(Start),
        "Finished playback without a column contact awarded the ritual");
    for (auto const& [player, id] : {std::pair{&alliance, third}, std::pair{&horde, other}})
    {
        SceneReply(*player, id);
        SceneReply(*player, id);
        Tick(*player, 250);
        Require(player->GetQuestStatus(Upgrade) == QUEST_STATUS_COMPLETE && !player->HasAura(Start) &&
            !player->HasAura(Light) && player->GetQuestObjectiveData(Upgrade, Arrival) == 1 &&
            player->GetQuestObjectiveData(Upgrade, Ritual) == 1, "The scene, column and actual tower arrival did not complete Power Unleashed exactly once");
        (player->*Access(LoadTrailObjectivesTag{}))({});
        Require(player->GetQuestStatus(Upgrade) == QUEST_STATUS_COMPLETE, "The quest loader reopened a real completed ritual");
        At(*player, NearBeam);
        RewardRing(*player, *tower, player == &horde);
    }
    std::cout << "PASS recovering old completion preserves actual arrival, native ritual, logout retry and ring reward\n";
    std::cout << "PASS Power Unleashed optional portal, real tower arrival, scoped column and package 606 reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPower, false); }
