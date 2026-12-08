#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "GorgorekAwakening.h"
#include "ScenePackets.h"

void AddSC_wod_gorgrond();

namespace
{
namespace Awakening = GorgorekAwakening;

void LoadAwakening(bool baseline)
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36134,36136,36162,36248,36341,36342)");
    LoadBarrensQuests(query.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(261387,261202,25394051,1000025,301459,301498)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36134,36136,36341,36342)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36134,36136)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=887");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!baseline)
        AddSC_wod_gorgrond();
    sScriptMgr->SwapScriptContext(true);
    sSpellMgr->LoadSpellScene();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}, {1159, {}}, {1153, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void SetUpPlayer(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetMaxHealth(500000);
    player.SetHealth(500000);
}

void TakeAwakening(uint32 quest, uint32 prior, uint32 mapId, uint32 entry, uint64 spawn, uint8 race)
{
    MapInstanced parent(mapId, 0);
    InstanceMap map(mapId, 0, quest, DIFFICULTY_NORMAL, &parent);
    LootPlayer player(KeepSession(map, "Awakening starter"), map, quest * 10 + 1, SpawnPoint(spawn));
    SetUpPlayer(player, race);
    auto& starter = FindActor(player, entry, spawn);
    Accept(player, starter, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "Awakening offered before A Stolen Heart");
    player.SetRewardedQuest(prior);
    Accept(player, starter, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Awakening missing at the original garrison giver");
    player.GetSession()->SetPlayer(nullptr);
}

void OpenGuide(LootPlayer& player, Creature const& guide)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guide.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void ChooseGuide(LootPlayer& player, Creature const& guide)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guide.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void BeginScene(LootPlayer& player, Creature const& guide, uint32 quest)
{
    OpenGuide(player, guide);
    Require(player.PlayerTalkClass->GetGossipOptionAction(0) == Awakening::SceneSpell, "Gossip is missing on the actual guide");
    Require(!player.HasAura(Awakening::SceneSpell), "Opening the list started the cutscene");
    ChooseGuide(player, guide);
    Require(player.HasSceneStatus(Awakening::Scene, SCENE_LAUNCH) && !player.HasSceneStatus(Awakening::Scene, SCENE_COMPLETE) &&
        player.HasAura(Awakening::SceneSpell) && player.GetQuestObjectiveData(quest, Awakening::Thisalee) == 1 &&
        !player.GetQuestObjectiveData(quest, Awakening::Duurg), "The authored cast did not record just the personal conversation and publish its scene");
}

void FinishScene(LootPlayer& player, bool skip)
{
    WorldPackets::Scene::SceneInstance packet{WorldPacket(skip ? CMSG_SCENE_PLAYBACK_CANCELED : CMSG_SCENE_PLAYBACK_COMPLETE)};
    // A fresh test session has no scene before the explicit selection.
    packet.SceneInstanceID = 1;
    if (skip)
        player.GetSession()->HandleScenePlaybackCanceled(packet);
    else
        player.GetSession()->HandleScenePlaybackComplete(packet);

    Require(player.HasSceneStatus(Awakening::Scene, SCENE_COMPLETE) && !player.HasAura(Awakening::SceneSpell),
        "Ending the authored scene did not retire the cutscene aura");
}

void RunAwakeningRoute(bool alliance)
{
    uint8 const race = alliance ? RACE_HUMAN : RACE_ORC;
    uint32 const questId = alliance ? Awakening::AllianceQuest : Awakening::HordeQuest;
    uint32 const guideEntry = alliance ? Awakening::Thisalee : Awakening::Choluna;
    uint64 const guideSpawn = alliance ? Awakening::ThisaleeSpawn : Awakening::CholunaSpawn;
    uint32 const next = alliance ? 36341 : 36342;
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    Map map(Awakening::MapId, questId, 0, DIFFICULTY_NONE);
    Group party;
    Position const site = SpawnPoint(guideSpawn);
    Position const field = SpawnPoint(Awakening::DuurgSpawn);
    LootPlayer player(KeepSession(map, "Awakening player"), map, questId * 10 + 2, site);
    LootPlayer eligible(KeepSession(map, "Awakening member"), map, questId * 10 + 3, site);
    LootPlayer pending(KeepSession(map, "Awakening pending member"), map, questId * 10 + 4, site);
    struct Detach
    {
        std::array<LootPlayer*, 3> players;
        ~Detach()
        {
            for (auto* member : players)
            {
                member->SetGroup(nullptr);
                member->GetSession()->SetPlayer(nullptr);
            }
        }
    } detach{{&player, &eligible, &pending}};

    SetUpPlayer(player, race);
    auto& guide = FindActor(player, guideEntry, guideSpawn);
    OpenGuide(player, guide);
    Require(!player.PlayerTalkClass->GetGossipMenu().GetItem(0), "A visitor was offered the scene");
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(questId * 10, 0);
    for (LootPlayer* member : detach.players)
    {
        SetUpPlayer(*member, race);
        member->SetRewardedQuest(alliance ? 36162 : 36248);
        member->AddQuestAndCheckCompletion(quest, nullptr);
        member->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

    BeginScene(player, guide, questId);
    ChooseGuide(player, guide);
    Require(!eligible.GetQuestObjectiveData(questId, Awakening::Thisalee), "Personal gossip credited a nearby group member");
    BeginScene(eligible, guide, questId);
    FinishScene(eligible, !alliance);

    if (alliance)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(questId);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(!player.HasAura(Awakening::SceneSpell) && player.GetQuestStatus(questId) == QUEST_STATUS_NONE, "Abandon did not retire the personal scene");
        player.AddQuestAndCheckCompletion(quest, nullptr);
        BeginScene(player, guide, questId);
        player.SceneCompleted(1);
        Require(player.HasAura(Awakening::SceneSpell), "A stale scene acknowledgement finished the retried scene");
        player.CompleteActiveSpellScene(Awakening::Scene);
    }
    else
        FinishScene(player, false);

    for (LootPlayer* member : detach.players)
        Move(*member, field);
    auto& duurg = FindActor(player, Awakening::Duurg, Awakening::DuurgSpawn);
    Require(player.canSeeOrDetect(&duurg) && eligible.canSeeOrDetect(&duurg) && !pending.canSeeOrDetect(&duurg),
        "Duurg did not check each player's own progress");
    uint64 const health = duurg.GetHealth();
    pending.DealDamage(&duurg, 1);
    player.KilledMonsterCredit(Awakening::Duurg, duurg.GetGUID());
    Require(health > 10 && duurg.GetHealth() == health && !player.GetQuestObjectiveData(questId, Awakening::Duurg),
        "An unmet prerequisite or living Duurg produced progress");

    duurg.AI()->AttackStart(&player);
    player.DealDamage(&duurg, 10, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    duurg.AddThreat(&player, 10.f);
    Require(duurg.getVictim() == &player && duurg.isInCombat(), "Duurg did not engage the eligible player");
    for (unsigned tick = 0; tick < 160 && duurg.isInCombat(); ++tick)
    {
        duurg.Update(100);
        player.Unit::Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    bool const keptFighting = duurg.getVictim() == &player && duurg.isInCombat();
    if (std::getenv("AWAKENING_EXPECT_DUURG_EVADE"))
    {
        Require(!keptFighting, "The previous build no longer reproduced the premature evade");
        std::cout << "EXPECTED COUNTERFACTUAL: Duurg dropped the eligible target after a normal pull on quest " << questId << '\n';
        return;
    }
    Require(keptFighting && player.IsAlive() && !player.GetQuestObjectiveData(questId, Awakening::Duurg),
        "Duurg lost his eligible target or awarded credit during live combat");
    if (alliance)
    {
        LootPet pet(player, map);
        Defeat(pet, duurg);
    }
    else
        Defeat(player, duurg);
    Tick(player, 300);
    Tick(eligible, 300);
    Tick(pending, 300);

    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && eligible.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE &&
        !pending.GetQuestObjectiveData(questId, Awakening::Duurg), "Duurg's one-hit death did not honor native group credit and per-recipient prerequisites");
    Move(player, site);
    Reward(player, guide, questId);
    Require(player.GetQuestRewardStatus(questId) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(next), false),
        "The original guide did not turn the quest in and unlock Primal Fury");
}

void CheckAwakening()
{
    bool const baseline = std::getenv("STOLEN_HEART_BASELINE");
    LoadAwakening(baseline);
    auto const* scene = sSpellMgr->GetSpellScene(Awakening::Scene);
    if (baseline)
    {
        Require(!scene && !sObjectMgr->GetCreatureData(Awakening::ThisaleeSpawn), "Original missing scene or actor no longer reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: no 887 presentation or Alliance guide at Gorgorek's Fall\n";
        return;
    }

    Require(scene && scene->SceneScriptPackageID == Awakening::ScenePackage && scene->CustomDuration == 120000,
        "Missing authored The Sleepers package or finite scene aura cleanup");
    TakeAwakening(36134, 36162, 1159, 81492, 261387, RACE_HUMAN);
    TakeAwakening(36136, 36248, 1153, 78487, 261202, RACE_ORC);
    RunAwakeningRoute(true);
    RunAwakeningRoute(false);
    if (!std::getenv("AWAKENING_EXPECT_DUURG_EVADE"))
        std::cout << "PASS both original sources, scene playback and skip receipts, abandon and fresh retry, sustained Duurg combat, real player/pet death credit, group admission, and turn-in\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckAwakening, false);
}
