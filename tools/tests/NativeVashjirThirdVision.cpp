#define VASHJIR_FIRST_VISION_SUPPORT_ONLY
#include "NativeVashjirFirstVision.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "MiscPackets.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"
#include "VashjirBattlemaiden.h"
#include <filesystem>
#include <thread>

void AddSC_areatrigger_scripts();
struct VashjirSaveOrders { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(VashjirSaveOrders); };
struct VashjirLoadOrders { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(VashjirLoadOrders); };
template struct FixtureAccess<VashjirSaveOrders, &Player::_SaveQuestStatus>;
template struct FixtureAccess<VashjirLoadOrders, &Player::_LoadQuestStatusObjectives>;

namespace
{
using namespace VashjirBattlemaiden;

constexpr uint32 FocusSpawnThird = 800102;
constexpr uint32 SiraKess = 41456, Nazjar = 42077, Hagrim = 42063;
constexpr uint32 Skinflayer = 42060, Dreadbringer = 42061, Fearweaver = 42062, Ozumat = 42172, BridgeCredit = 42135;
Position const Doorway{-7266.17f, 5074.22f, -271.605f};
Position const BridgeStart{-7300.44f, 4870.89f, -284.877f};
Position const BridgeMiddle{-7298.31f, 4619.68f, -284.960f};
Position const HagrimPosition{-7290.37f, 4513.03f, -261.145f};

void LoadThirdVision()
{
    LoadBarrensQuests(
#include "NativeVashjirThirdVision.inc"
        , 8);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(160648,161905,161907,162160,163914,163879,163888,163890,163898,163911,163913,163922,163925,163933,163965,163975,163932,163897,163923,163937,163930,163939,163950,163974,163876,163947,163875,163903) OR guid BETWEEN 910860 AND 910910");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(800100,800101,800102)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25626,25629,25860,25896,25951,26005,26006,26135)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25626,25629,25860,25896,25951,26005,26006,26135)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=41456");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=13 AND SourceEntry=77292) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(25629,25860,25896,25951))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 912000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 801000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_zone_vashjir();
    AddSC_areatrigger_scripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void GiveOrders(LootPlayer& player, Creature& maiden, Creature& actor)
{
    SwimTo(player, maiden, actor.GetPosition());
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckSavedOrders(LootPlayer& player, uint32 questId, uint32 entry)
{
    auto path = sConfigMgr->GetStringDefault("NativeVashjirThirdVision.CharacterFixturePath", "");
    if (path.empty())
        return;

    auto identity = CharacterDatabase.Query("SELECT DATABASE(), @@datadir");
    Require(identity && identity->Fetch()[0].GetString() == "fixture_char" &&
        std::filesystem::equivalent(identity->Fetch()[1].GetString(), path), "Order persistence requires the disposable character database");
    auto status = player.getQuestStatus(questId);
    uint32 const progress = player.GetVashjirOrderProgress(questId);
    Require(status && progress && player.GetQuestObjectiveData(questId, entry) == 1, "A real order did not record its actor identity and count");

    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    auto save = CharacterDatabase.BeginTransaction();
    (player.*Access(VashjirSaveOrders{}))(save);
    CharacterDatabase.CommitTransaction(save);
    auto statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    auto read = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&](PreparedQueryResult rows)
    {
        Require(bool(rows), "The native save did not persist the Temple orders");
        auto quest = sQuestDataStore->GetQuestTemplate(questId);
        player.SetQuestObjectiveData(quest, &quest->GetObjectives().front(), 0, true);
        status->SavedScriptData = 0;
        (player.*Access(VashjirLoadOrders{}))(std::move(rows));
        Require(player.GetVashjirOrderProgress(questId) == progress && player.GetQuestObjectiveData(questId, entry) == 1,
            "The native reload did not restore both the Temple orders' actor identity and count");
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!read.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out reading the real Temple order save");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    std::cout << "PASS Temple order save/load " << questId << '\n';
}

std::vector<Creature*> Formation(Creature& maiden, uint32 entry)
{
    std::list<Creature*> nearby;
    maiden.GetCreatureListWithEntryInGrid(nearby, entry, 350.0f);
    std::vector<Creature*> matches;
    for (Creature* actor : nearby)
        if (auto summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == maiden.GetGUID() &&
            !summon->IsDespawn() && summon->HasQuestObjectScope())
            matches.push_back(actor);
    return matches;
}

void UpdateScene(LootPlayer& player, Creature& maiden, uint32 millis)
{
    for (uint32 elapsed = 0; elapsed < millis; elapsed += 100)
    {
        maiden.Update(100);
        for (uint32 entry : {Nazjar, 42073u, 42075u, 42065u, Skinflayer, Dreadbringer, Fearweaver, Hagrim, Ozumat})
            for (Creature* actor : Formation(maiden, entry))
                actor->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
        player.GetPhaseMgr().Recalculate();
        player.GetPhaseMgr().Update();
    }
}

void KillWave(LootPlayer& player, Creature& maiden, uint32 front)
{
    for (uint32 entry : {front, Fearweaver})
    {
        auto actors = Formation(maiden, entry);
        Require(actors.size() == (entry == front ? 2 : 1), "The authored bridge wave did not publish its actual private enemies");
        for (Creature* actor : actors)
        {
            SwimTo(player, maiden, actor->GetPosition());
            KillInVision(player, maiden, *actor);
        }
    }
}

void CheckThirdVision()
{
    LoadThirdVision();
    Map map(0, 332, 0, DIFFICULTY_NONE);
    bool const horde = sConfigMgr->GetBoolDefault("NativeVashjirThirdVision.Horde", false);
    bool const alliedDefense = sConfigMgr->GetBoolDefault("NativeVashjirThirdVision.AlliedDefense", false);
    uint32 const wrapper = horde ? HordeRise : AllianceRise;
    Creature* speaker = horde ? GetActor(map, 40919, 161907) : GetActor(map, 39881, 161905);
    LootPlayer player(KeepSession(map, "Vashj'ir third Battlemaiden native probe"), map, 766, speaker->GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(81);
    Accept(player, *speaker, wrapper);
    player.CompleteQuest(wrapper);
    Require(!player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(wrapper), false),
        "A legacy completion without the entrance or final story could be rewarded");
    sScriptMgr->OnPlayerLogin(&player, false);
    Require(player.GetQuestStatus(wrapper) == QUEST_STATUS_INCOMPLETE, "Loading a legacy completion did not restore its unfinished objectives");

    auto placement = sObjectMgr->GetGOData(FocusSpawnThird);
    Require(placement && placement->id == Focus, "The third time focus is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto focus = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, Focus, FocusSpawnThird));
    Require(focus && focus->isSpawned(), "The third time focus did not publish");
    Visit(player, focus->GetPosition());
    UseBlade(player);
    Require(!player.GetVehicleBase(), "The upper focus replaced the native physical temple entrance");

    Visit(player, Doorway);
    WorldPackets::Misc::AreaTrigger doorway{WorldPacket(CMSG_AREA_TRIGGER)};
    doorway.AreaTriggerID = 5971;
    doorway.Entered = true;
    player.GetSession()->HandleAreaTrigger(doorway);
    sScriptMgr->OnUpdate(&player, 200);
    Require(player.GetQuestObjectiveData(wrapper, TempleEntry) == 1, "The real temple entrance did not record its objective");
    Visit(player, focus->GetPosition());
    UseBlade(player);
    Creature* maiden = GetThirdBattlemaiden(player);
    Require(maiden && player.GetUnitBeingMoved() == maiden && player.HasAura(SummonThird), "The actual third blade cast did not board the original Battlemaiden");
    UpdateScene(player, *maiden, 1100);

    Creature* sira = GetActor(map, SiraKess, 910860);
    Creature* lady = GetActor(map, Nazjar, 163914);
    SwimTo(player, *maiden, sira->GetPosition());
    Accept(player, *sira, AtAllCosts);
    Require(player.GetQuestStatus(AtAllCosts) == QUEST_STATUS_NONE, "At All Costs skipped the two actual prerequisites");
    Accept(player, *sira, DevoutAssembly);
    Require(player.GetQuestStatus(DevoutAssembly) == QUEST_STATUS_INCOMPLETE, "Lady Sira'kess did not offer Devout Assembly");
    for (uint32 index = 0; index < 6; ++index)
    {
        Creature* priestess = GetActor(map, TidePriestess, TemplePriestesses[index]);
        GiveOrders(player, *maiden, *priestess);
        if (!index)
            CheckSavedOrders(player, DevoutAssembly, TidePriestess);
        GiveOrders(player, *maiden, *priestess);
        Require(player.GetQuestObjectiveData(DevoutAssembly, TidePriestess) == int32(index + 1), "The distinct priestess orders failed to credit exactly once");
    }
    GiveOrders(player, *maiden, *GetActor(map, FathomCaller, FathomCallerSpawn));
    Require(player.GetQuestStatus(DevoutAssembly) == QUEST_STATUS_COMPLETE, "The actual Azrajar orders did not finish the separate objective");
    SwimTo(player, *maiden, sira->GetPosition());
    Reward(player, *sira, DevoutAssembly);

    SwimTo(player, *maiden, lady->GetPosition());
    Accept(player, *lady, HerLadysHand);
    Require(player.GetQuestStatus(HerLadysHand) == QUEST_STATUS_INCOMPLETE, "Lady Naz'jar did not offer Her Lady's Hand");
    for (uint32 index = 0; index < 8; ++index)
    {
        Creature* guard = GetActor(map, HonorGuard, TempleGuards[index]);
        GiveOrders(player, *maiden, *guard);
        Require(player.GetQuestObjectiveData(HerLadysHand, HonorGuard) == int32(index), "The living opponent did not block the order");
        Creature* opponent = GetActor(map, 41995, FirstGuardOpponentSpawn + index);
        SwimTo(player, *maiden, opponent->GetPosition());
        KillInVision(player, *maiden, *opponent);
        GiveOrders(player, *maiden, *guard);
        if (!index)
            CheckSavedOrders(player, HerLadysHand, HonorGuard);
        GiveOrders(player, *maiden, *guard);
        Require(player.GetQuestObjectiveData(HerLadysHand, HonorGuard) == int32(index + 1), "The defeated opponent and guard dialogue did not award one credit");
    }
    SwimTo(player, *maiden, lady->GetPosition());
    Reward(player, *lady, HerLadysHand);

    SwimTo(player, *maiden, sira->GetPosition());
    Accept(player, *sira, AtAllCosts);
    Require(player.GetQuestStatus(AtAllCosts) == QUEST_STATUS_INCOMPLETE, "Lady Sira'kess did not offer At All Costs after both rewards");
    for (uint64 spawn = 910890; spawn < 910910; ++spawn)
    {
        Creature* attacker = GetActor(map, 42057, spawn);
        SwimTo(player, *maiden, attacker->GetPosition());
        KillInVision(player, *maiden, *attacker);
    }
    Require(player.GetQuestStatus(AtAllCosts) == QUEST_STATUS_COMPLETE, "Twenty actual Temple attacker deaths did not complete At All Costs");
    SwimTo(player, *maiden, sira->GetPosition());
    Reward(player, *sira, AtAllCosts);
    UpdateScene(player, *maiden, 1100);
    Accept(player, *sira, FinalJudgment);
    Require(player.GetQuestStatus(FinalJudgment) == QUEST_STATUS_INCOMPLETE, "The actual Sira'kess did not start Final Judgment");

    SwimTo(player, *maiden, HagrimPosition);
    UpdateScene(player, *maiden, 1000);
    Require(Formation(*maiden, Hagrim).empty() && !player.GetQuestObjectiveData(FinalJudgment, BridgeCredit),
        "Approaching the distant end alone skipped the bridge's actual battle");
    SwimTo(player, *maiden, BridgeStart);
    UpdateScene(player, *maiden, 1000);
    if (alliedDefense)
    {
        UpdateScene(player, *maiden, 100000);
        auto remaining = Formation(*maiden, Skinflayer);
        Require(std::none_of(remaining.begin(), remaining.end(), [](Creature* actor) { return actor->IsAlive(); }),
            "The real allied formation did not finish its first wave without the Battlemaiden dealing damage");
    }
    else
        KillWave(player, *maiden, Skinflayer);
    SwimTo(player, *maiden, BridgeStart);
    UpdateScene(player, *maiden, 1500);
    SwimTo(player, *maiden, BridgeMiddle);
    UpdateScene(player, *maiden, 60000);
    KillWave(player, *maiden, Dreadbringer);
    SwimTo(player, *maiden, BridgeMiddle);
    UpdateScene(player, *maiden, 2200);
    Require(player.GetQuestObjectiveData(FinalJudgment, BridgeCredit) == 1 && !player.GetQuestObjectiveData(FinalJudgment, Hagrim),
        "The actual bridge waves did not grant the separate holding objective");
    if (!horde)
    {
        auto oldBoss = Formation(*maiden, Hagrim);
        Require(oldBoss.size() == 1, "The original bridge checkpoint did not publish Hagrim");
        ObjectGuid const oldBossGuid = oldBoss.front()->GetGUID();
        WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
        player.GetSession()->HandleRequestVehicleExit(exit);
        AcknowledgeReturn(player, *focus);
        maiden->m_Events.Update(200);
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetCreature(oldBossGuid) && player.GetQuestObjectiveData(FinalJudgment, BridgeCredit) == 1,
            "Leaving the vision did not remove the old attackers while keeping the real checkpoint");
        Visit(player, focus->GetPosition());
        Require(HasActiveRise(player) && player.InSamePhase(GetActor(map, 41484, 162160)),
            "The returning rider did not recover the ordinary focus phase and accepted quest");
        player.RemoveSpellCooldown(77292, false);
        UseBlade(player);
        maiden = GetThirdBattlemaiden(player);
        Require(maiden, "The real blade did not restore the accepted third vision after exit");
        SwimTo(player, *maiden, BridgeMiddle);
        UpdateScene(player, *maiden, 2200);
        Require(Formation(*maiden, Skinflayer).empty(), "Re-entry replayed an already completed first defense");
    }
    auto bosses = Formation(*maiden, Hagrim);
    Require(bosses.size() == 1 && Formation(*maiden, Ozumat).size() == 1, "The actual Hagrim and Ozumat did not appear after the bridge was held");
    SwimTo(player, *maiden, bosses.front()->GetPosition());
    if (horde)
    {
        LootPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.SetPhaseMask(player.GetPhaseMask(), false);
        pet.SetPhaseId(player.GetPhases(), false);
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        auto detach = [&player](LootPet* companion) { player.SetMinion(companion, false); };
        auto linked = std::unique_ptr<LootPet, decltype(detach)>(&pet, detach);
        KillInVision(player, pet, *bosses.front());
    }
    else
        KillInVision(player, *maiden, *bosses.front());
    SwimTo(player, *maiden, BridgeMiddle);
    UpdateScene(player, *maiden, 2000);
    auto commanders = Formation(*maiden, Nazjar);
    Require(commanders.size() == 1 && player.GetQuestStatus(FinalJudgment) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(FinalJudgment, Hagrim) == 1 && !player.GetQuestObjectiveData(wrapper, FinalStoryCredit),
        "The real Hagrim death did not complete the distinct bridge objective");
    SwimTo(player, *maiden, commanders.front()->GetPosition());
    Reward(player, *commanders.front(), FinalJudgment);
    player.Unit::Update(100);
    Require(player.GetQuestStatus(wrapper) == QUEST_STATUS_COMPLETE && !player.GetVehicleBase(),
        "The private Lady's final reward did not record the story and restore control");
    AcknowledgeReturn(player, *focus);
    Visit(player, speaker->GetPosition());
    Reward(player, *speaker, wrapper);
    Accept(player, *speaker, horde ? 26006 : 26005);
    Require(player.GetQuestRewardStatus(wrapper) && player.GetQuestStatus(horde ? 26006 : 26005) != QUEST_STATUS_NONE,
        "The real Wavespeaker did not reward Rise from the Deep and offer its next quest");
    std::cout << "PASS native third Battlemaiden from physical temple entry through all orders, the two waves, Hagrim and the Wavespeaker\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckThirdVision, false);
}
