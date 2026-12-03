#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "BlazeOfGlory.h"
#include "ScenePackets.h"
#include "ScriptsData.h"
#include "SpellPackets.h"
#include <thread>

void AddSC_wod_dark_portal();
struct BlazeSceneTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(BlazeSceneTag); };
struct BlazeSaveTag { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(BlazeSaveTag); };
struct BlazeLoadTag { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(BlazeLoadTag); };
template struct FixtureAccess<BlazeSceneTag, &Player::m_sceneInstanceID>;
template struct FixtureAccess<BlazeSaveTag, &Player::_SaveQuestStatus>;
template struct FixtureAccess<BlazeLoadTag, &Player::_LoadQuestStatusObjectives>;

namespace
{
using namespace BlazeOfGlory;
constexpr uint32 Khadgar = 78559, KhadgarSpawn = 258487;

void LoadBlaze()
{
    LoadBarrensQuests(
#include "NativeBlazeOfGlory.inc"
        , 1);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=258487");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=34422");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34422");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (164609,164611)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN (770,771)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN (770,771)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=165988");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=164609");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

uint32 Instance(Player const& player, uint32 scene)
{
    uint32 instance = 0;
    for (auto const& pair : player.*Access(BlazeSceneTag{}))
        if (pair.second == scene)
            instance = std::max(instance, pair.first);
    return instance;
}

void Trigger(Player& player, uint32 instance, char const* event)
{
    WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    packet.SceneInstanceID = instance;
    packet.Event = event;
    player.GetSession()->HandleSceneTriggerEvent(packet);
}

void WalkTo(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void UseTorch(LootPlayer& player)
{
    player.RemoveSpellCooldown(Inferno);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Inferno));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = Inferno;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Inferno,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleCastSpellOpcode(packet);
    Tick(player, 200);
}

void ReloadObjectives(Player& player, uint16 expected)
{
    auto save = CharacterDatabase.BeginTransaction();
    (player.*Access(BlazeSaveTag{}))(save);
    CharacterDatabase.CommitTransaction(save);
    auto stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES);
    stmt->setUInt32(0, player.GetSession()->GetAccountId());
    stmt->setUInt64(1, player.GetGUIDLow());
    auto callback = CharacterDatabase.AsyncQuery(stmt);
    callback.WithPreparedCallback([&](PreparedQueryResult result)
    {
        Require(bool(result), "The accepted quest's objective rows were not saved");
        player.getQuestStatus(QuestId)->SavedScriptData = 0;
        (player.*Access(BlazeLoadTag{}))(result);
        Require(player.getQuestStatus(QuestId)->SavedScriptData == expected, "Loading quest objectives lost the burned hut identities");
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out reading the reloaded hut records");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void CheckBlaze()
{
    LoadBlaze();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeBlazeOfGlory.Baseline", false);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto spawn = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(spawn && spawn->id == Khadgar, "The original Khadgar spawn is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto khadgar = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    Require(khadgar && khadgar->IsAlive(), "Khadgar did not load at the mountain pass");
    LootPlayer player(KeepSession(map, "Blaze of Glory native probe"), map, 709, khadgar->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    player.SetPhaseId({3264}, false);
    for (auto const& hut : Huts)
    {
        WalkTo(player, hut);
        std::cout << "Hut area " << player.GetAreaId() << " zone " << player.GetZoneId() << " at "
            << hut.GetPositionX() << ',' << hut.GetPositionY() << '\n';
    }
    WalkTo(player, khadgar->GetPosition());
    Accept(player, *khadgar, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Khadgar did not offer Blaze of Glory");
    WalkTo(player, Huts[0]);
    Tick(player, 1000);
    auto const trail = Instance(player, TrailScene);
    auto const holdout = Instance(player, HoldoutScene);
    if (baseline)
    {
        Require(!trail && !holdout, "The contradictory original masks unexpectedly published the two scenes");
        std::cout << "EXPECTED COUNTERFACTUAL: the original data suppress the holdout and trail scenes\n";
        return;
    }
    if (!trail || !holdout)
        std::cerr << "Blaze area " << player.GetAreaId() << " zone " << player.GetZoneId() << '\n';
    Require(trail && holdout, "The native spell areas did not publish the holdout and trail scenes");
    Trigger(player, holdout, "Push");
    Require(!player.HasSceneStatus(HoldoutScene, SCENE_TRIGER), "The holdout advanced before the huts were burned");
    Trigger(player, trail, "Credit");
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "An unbacked scene event awarded quest credit");

    Trigger(player, trail, "Visual");
    Require(player.HasAura(TorchBar) && player.HasActiveSpell(Inferno), "The native action bar did not expose Inferno");
    UseTorch(player);
    Require(player.HasAura(Inferno), "The native cast packet did not apply Inferno");
    Trigger(player, trail, "Credit");
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "A scene event arrived before the authored missile could land");
    std::this_thread::sleep_for(std::chrono::milliseconds(600));
    Trigger(player, trail, "Credit");
    Trigger(player, trail, "Credit");
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 1, "A single isolated hut did not award exactly one credit");
    ReloadObjectives(player, 1);

    WalkTo(player, khadgar->GetPosition());
    Trigger(player, trail, "Clear");
    Require(!player.HasAura(TorchBar), "Leaving the huts retained the native action bar");
    WalkTo(player, Huts[0]);
    Trigger(player, trail, "Visual");
    Require(!player.HasAura(TorchBar), "A saved burned hut offered another Inferno on return");

    WalkTo(player, Huts[7]);
    Trigger(player, trail, "Visual");
    UseTorch(player);
    std::this_thread::sleep_for(std::chrono::milliseconds(600));
    for (unsigned i = 0; i < 3; ++i)
        Trigger(player, trail, "Credit");
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 3, "One native cast near two huts did not permit exactly two acknowledgements");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    WalkTo(player, khadgar->GetPosition());
    Accept(player, *khadgar, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.getQuestStatus(QuestId)->SavedScriptData,
        "A new accepted attempt carried the previous huts");
    uint16 checked = 0;
    uint32 expected = 0;
    for (auto const& hut : Huts)
    {
        WalkTo(player, hut);
        Tick(player, 200);
        auto const attempt = Instance(player, TrailScene);
        if (!attempt)
            std::cerr << "Trail missing at " << hut.GetPositionX() << ',' << hut.GetPositionY()
                << " area=" << player.GetAreaId() << " zone=" << player.GetZoneId() << " cached=" << player.GetCurrentAreaID()
                << " status=" << unsigned(player.GetQuestStatus(QuestId)) << " trailAura=" << player.HasAura(TrailAura)
                << " hasAuraHoldout=" << player.HasAura(164609) << " location="
                << unsigned(sSpellMgr->GetSpellInfo(TrailAura)->CheckLocation(MapId, player.GetZoneId(), player.GetAreaId(), &player)) << '\n';
        Require(attempt, "The new attempt did not resume the native trail");
        Trigger(player, trail, "Credit");
        Require(player.GetQuestObjectiveData(QuestId, Credit) == expected, "A retired scene advanced a new attempt");
        uint16 nearby = 0;
        for (uint8 index = 0; index < Huts.size(); ++index)
            if (hut.GetExactDist2d(Huts[index]) < 20.0f && !(checked & (1u << index)))
                nearby |= uint16(1u << index);
        if (!nearby)
            continue;
        Trigger(player, attempt, "Visual");
        UseTorch(player);
        std::this_thread::sleep_for(std::chrono::milliseconds(600));
        for (uint8 index = 0; index < Huts.size() && expected < 8; ++index)
            if (nearby & (1u << index))
            {
                Trigger(player, attempt, "Credit");
                checked |= uint16(1u << index);
                ++expected;
            }
        Require(player.GetQuestObjectiveData(QuestId, Credit) == expected, "A real native Inferno missed an eligible new hut");
        if (expected == 8)
            break;
    }
    Require(expected == 8 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "Eight distinct native huts did not complete the quest");
    WalkTo(player, khadgar->GetPosition());
    Reward(player, *khadgar, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original Khadgar did not reward Blaze of Glory");
    std::cout << "PASS native holdout and trail publication, temporary action bar, distinct hits, save/load, abandonment and Khadgar reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckBlaze);
}
