#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "DynamicTree.h"
#include "GameObjectModel.h"
#include "GameObjectPackets.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "ScenePackets.h"
#include "SmartScriptMgr.h"
#include <thread>

void AddSC_truthguard_northrend_ritual();

struct SagaSceneInstances
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(SagaSceneInstances);
};
template struct FixtureAccess<SagaSceneInstances, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Northrend = 571;
constexpr uint32 ToNorthrend = 42002;
constexpr uint32 Saga = 42005;
constexpr uint32 Stone = 136710;
constexpr uint32 Talk = 108669;
constexpr uint32 Hero = 108670;
constexpr uint32 Ritual = 105788;
constexpr uint32 Scene = 1256;
constexpr uint32 RitualAura = 209705;
constexpr uint32 TahuMenu = 19517;

void LoadSaga(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(42002,42005)");
    ShadowWorldTable("quest_template_addon", "ID IN(42002,42005)");
    ShadowWorldTable("quest_objectives", "QuestID IN(42002,42005)");
    ShadowWorldTable("creature", "guid IN(366107,366108,366109)");
    ShadowWorldTable("creature_queststarter", "quest=42005");
    ShadowWorldTable("creature_questender", "quest IN(42002,42005)");
    ShadowWorldTable("gameobject", "guid IN(128048,128049,128050)");
    ShadowWorldTable("gameobject_template", "entry IN(249044,249045,251288)");
    ShadowWorldTable("gossip_menu", "MenuID=19517");
    ShadowWorldTable("gossip_menu_option", "MenuID=19517");
    ShadowWorldTable("conditions", "SourceTypeOrReferenceId=15 AND SourceGroup=19517");
    ShadowWorldTable("smart_scripts", "source_type=0 AND entryorguid IN(105724,105727)");
    ShadowWorldTable("spell_scene", "MiscValue=1256");
    ShadowWorldTable("spell_scene_event", "MiscValue=1256");
    ShadowWorldTable("spell_linked_spell", "spell_trigger IN(209570,209575,209576,209705,209726,227470)");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "NativeTruthguardNorthrendRitual.inc"
        , 2);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!migration.empty())
    {
        sConditionMgr->LoadConditions();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_truthguard_northrend_ritual();
        sScriptMgr->SwapScriptContext(true);
    }
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellScene();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 366110);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 128051);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    LoadGameObjectModelList(sWorld->GetDataPath());
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Northrend, {}}, {1220, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Northrend, {}}, {1220, {}}});
}

void MoveSagaPlayer(LootPlayer& player, Position const& location)
{
    auto* map = player.GetMap();
    map->LoadGrid(location.GetPositionX(), location.GetPositionY());
    map->PlayerRelocation(&player, location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.SetPhaseId({6285}, false);
}

GameObject& ApproachGrave(LootPlayer& player, uint64 guid, uint32 entry)
{
    auto const* placement = sObjectMgr->GetGOData(guid);
    Require(placement && placement->id == entry && placement->mapid == Northrend, "Missing an original Shield Hill gravestone");
    auto* map = player.GetMap();
    map->LoadGrid(placement->posX, placement->posY);
    auto* grave = map->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Northrend, entry, guid));
    Require(grave, "The original gravestone failed to publish");
    grave->Update(5000);
    unsigned floors = 0;
    unsigned inRange = 0;
    unsigned visible = 0;
    uint32 observedZone = 0;
    for (float distance : {1.5f, 2.5f, 3.5f})
        for (unsigned direction = 0; direction < 12; ++direction)
        {
            float const angle = float(direction) * float(M_PI) / 6.f;
            float const x = placement->posX + std::cos(angle) * distance;
            float const y = placement->posY + std::sin(angle) * distance;
            float const z = player.GetHeight(x, y, placement->posZ + 3.f);
            if (std::abs(z - placement->posZ) > 6.f)
                continue;
            ++floors;
            MoveSagaPlayer(player, {x, y, z, angle + float(M_PI)});
            observedZone = player.GetZoneId();
            if (!grave->IsWithinDistInMap(&player, grave->GetInteractionDistance()))
                continue;
            ++inRange;
            DynamicTreeCallback collision;
            collision.filter = [grave](GameObject const* obstacle) { return obstacle != grave; };
            auto const contact = grave->GetHitSpherePointFor(player.GetPosition());
            if (!map->isInLineOfSight(x, y, z + 2.f, contact.GetPositionX(), contact.GetPositionY(),
                contact.GetPositionZ() + 2.f, player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &collision, &player))
                continue;
            ++visible;
            if (observedZone == 495)
                return *grave;
        }
    throw std::runtime_error("No reachable surface at original gravestone " + std::to_string(guid) + ", floors=" +
        std::to_string(floors) + ", near=" + std::to_string(inRange) + ", visible=" + std::to_string(visible) +
        ", zone=" + std::to_string(observedZone));
}

void ClickGrave(LootPlayer& player, GameObject const& grave)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = grave.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Advance(player, 900);
}

uint32 ActiveRitual(LootPlayer const& player)
{
    auto const& scenes = player.*Access(SagaSceneInstances{});
    for (auto const& scene : scenes)
        if (scene.second == Scene)
            return scene.first;
    return 0;
}

void CheckSaga()
{
    auto const migration = sConfigMgr->GetStringDefault("TruthguardSaga.Migration", "");
    LoadSaga(migration);
    Map map(Northrend, 300, 0, DIFFICULTY_NONE);
    Map dalaran(1220, 300, 0, DIFFICULTY_NONE);
    Position const camp{-56.2f, -4837.1f, 292.31f, 0.f};
    LootPlayer player(KeepSession(map, "Shield Hill ritual"), map, 42005, camp);
    PrepareVisitor(player, RACE_HUMAN);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PALADIN);
    player.SetLevel(104);
    MoveSagaPlayer(player, camp);
    auto* orik = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Northrend, 105724, 366108));
    auto* tahu = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Northrend, 105727, 366107));
    Require(orik && tahu && player.canSeeOrDetect(orik) && player.canSeeOrDetect(tahu),
        "The original Shield Hill camp did not publish Orik and Tahu in phase 6285");
    auto const* introduction = sQuestDataStore->GetQuestTemplate(ToNorthrend);
    player.AddQuest(introduction, orik);
    player.SetQuestStatus(ToNorthrend, QUEST_STATUS_COMPLETE);
    player.RewardQuest(introduction, 0, orik, false);

    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = orik->GetGUID();
    accept.QuestID = Saga;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(Saga) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(Stone),
        "The original follow-up should start at Orik and wait for Tahu's stone");
    if (!migration.empty())
    {
        auto& grave = ApproachGrave(player, 128048, 251288);
        ClickGrave(player, grave);
        Require(!player.GetQuestObjectiveData(Saga, 251288) && !ActiveRitual(player),
            "The correct grave admitted a player before Tahu supplied the Aura Stone");
        MoveSagaPlayer(player, camp);
    }

    player.PrepareGossipMenu(tahu, TahuMenu, false);
    player.SendPreparedGossip(tahu);
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = tahu->GetGUID();
    select.GossipID = TahuMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Advance(player, 500);
    Require(player.GetQuestObjectiveData(Saga, Talk) == 1, "Tahu's original gossip did not register the conversation");
    if (migration.empty())
    {
        Require(!player.GetItemCount(Stone), "The original missing Aura Stone did not reproduce");
        ClickGrave(player, ApproachGrave(player, 128048, 251288));
        Require(player.GetQuestObjectiveData(Saga, Ritual) == 1, "The original premature ritual credit did not reproduce");
        std::cout << "BASELINE Tahu supplied no stone and the correct grave granted the ritual before the scene event\n";
        return;
    }
    Require(player.GetItemCount(Stone) == 1, "Tahu's native Create Tahu Stone did not deliver the Aura Stone");

    for (auto const& wrong : {std::pair{128050u, 249044u}, {128049u, 249045u}})
    {
        ClickGrave(player, ApproachGrave(player, wrong.first, wrong.second));
        Require(player.GetQuestObjectiveData(Saga, wrong.second) == 1 &&
            !player.GetQuestObjectiveData(Saga, Hero) && !player.GetQuestObjectiveData(Saga, Ritual) && !ActiveRitual(player),
            "A wrong gravestone started the correct grave ritual");
    }

    auto& correct = ApproachGrave(player, 128048, 251288);
    ClickGrave(player, correct);
    auto first = ActiveRitual(player);
    Require(first && player.HasAura(RitualAura) && player.GetQuestObjectiveData(Saga, Hero) == 1 &&
        !player.GetQuestObjectiveData(Saga, Ritual) && player.GetQuestStatus(Saga) == QUEST_STATUS_INCOMPLETE,
        "The original correct grave did not launch its scene with the ritual still pending");
    WorldPackets::Scene::SceneInstance cancel{WorldPacket(CMSG_SCENE_PLAYBACK_CANCELED)};
    cancel.SceneInstanceID = first;
    player.GetSession()->HandleScenePlaybackCanceled(cancel);
    Require(!ActiveRitual(player) && !player.GetQuestObjectiveData(Saga, Ritual), "Canceling the scene granted ritual credit");

    std::this_thread::sleep_for(std::chrono::seconds(4));
    GameTime::UpdateGameTimers();
    correct.Update(5000);
    correct.Update(5000);
    ClickGrave(player, correct);
    auto const retry = ActiveRitual(player);
    Require(retry && retry != first, "The re-opened grave did not issue a new native scene");
    WorldPackets::Scene::SceneTriggerEvent signal{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    signal.SceneInstanceID = first;
    signal.Event = "Send Kill Credit";
    player.GetSession()->HandleSceneTriggerEvent(signal);
    Require(!player.GetQuestObjectiveData(Saga, Ritual), "The canceled scene granted a late ritual receipt");
    signal.SceneInstanceID = retry;
    player.GetSession()->HandleSceneTriggerEvent(signal);
    Advance(player, 500);
    player.GetSession()->HandleSceneTriggerEvent(signal);
    Require(player.GetQuestObjectiveData(Saga, Ritual) == 1 && player.GetQuestStatus(Saga) == QUEST_STATUS_COMPLETE,
        "The original scene signal did not grant exactly one ritual credit");
    WorldPackets::Scene::SceneInstance complete{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    complete.SceneInstanceID = retry;
    player.GetSession()->HandleScenePlaybackComplete(complete);
    Require(!ActiveRitual(player) && !player.HasAura(RitualAura), "The ritual scene did not retire after completion");

    // The usual return is free travel. Position the same quest log beside the
    // original Dalaran receiver and exercise the real reward request.
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&dalaran);
    player.Relocate(-860.0f, 4275.8f, 746.367f, 0.f);
    dalaran.LoadGrid(player.GetPositionX(), player.GetPositionY());
    dalaran.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    player.Unit::AddToWorld();
    player.UpdateZone(7502, 7505);
    player.SetPhaseId({6518}, false);
    auto* receiver = dalaran.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1220, 105813, 366109));
    Require(receiver && player.canSeeOrDetect(receiver), "The original Dalaran Orik did not publish in phase 6518");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = receiver->GetGUID();
    reward.QuestID = Saga;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Saga) && !player.GetItemCount(Stone), "The Dalaran receiver did not consume the quest stone and reward the saga");
    std::cout << "PASS original Orik offer, Tahu's stone, three graves, cancel and retry, named ritual signal, and the Dalaran turn-in\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSaga, false); }
