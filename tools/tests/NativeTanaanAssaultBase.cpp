#define TANAAN_OBSTACLE_NATIVE_SUPPORT_ONLY
#include "NativeTanaanObstacleCourse.cpp"
#undef TANAAN_OBSTACLE_NATIVE_SUPPORT_ONLY

#include "ConversationData.h"
#include "CreatureTextMgr.h"
#include "ScenePackets.h"
#include "SmartScriptMgr.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"

void AddTanaanAssaultBaseScripts();

namespace
{
LONG CALLBACK TraceAssaultCrash(EXCEPTION_POINTERS* error)
{
    if (error->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
        return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT context = *error->ContextRecord;
    auto const module = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    for (uint32 frame = 0; context.Rip && frame < 12; ++frame)
    {
        std::cerr << "Assault exception frame " << std::hex << (context.Rip - module) << std::dec << std::endl;
        DWORD64 image = 0;
        auto* function = RtlLookupFunctionEntry(context.Rip, &image, nullptr);
        if (!function)
            break;
        void* data = nullptr;
        DWORD64 establisher = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, context.Rip, function, &context, &data, &establisher, nullptr);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

struct AssaultRoute
{
    uint32 Quest, PreviousQuest, Giver, GiverSpawn, Escort, EscortCredit, Banner, Scene, Receiver, ReceiverSpawn;
    Position Start, Flag, End;
};

AssaultRoute const AllianceAssault{38445, 38444, 91923, 11317739, 91929, 91932, 241036, 1022, 90309, 299518,
    {4035.35f, -1570.16f, 65.5443f}, {3859.46f, -1312.36f, 91.3614f}, {3820.90f, -1364.06f, 95.0018f}};
AssaultRoute const HordeAssault{37935, 37934, 90238, 11317733, 90466, 90375, 240006, 1021, 90481, 299610,
    {4152.42f, -1576.77f, 54.3554f}, {4289.41f, -1487.19f, 80.0244f}, {4329.61f, -1521.61f, 88.1068f}};

void LoadAssaultData(char const* update, bool reportProbe, char const* reportUpdate)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(11317733,11317739,299518,299610,25394109,25394111)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(240006,241036)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37935,38445,39422,39423)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37935,38445,39422,39423)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "source_type=0 AND (entryorguid IN(90466,91929) OR entryorguid IN(90238,91923) AND id=1)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints SELECT * FROM legion_world.waypoints WHERE entry IN(90466,91929)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=6723 AND SourceEntry IN(7,8,11,12)) OR "
        "(SourceTypeOrReferenceId=22 AND SourceEntry IN(90466,91929)) OR "
        "(SourceTypeOrReferenceId=19 AND SourceEntry IN(39422,39423))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6723 AND entry IN(7,8,11,12)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(180051,182368)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(1021,1022)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(1021,1022)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(90466,91929)");
    if (update)
    {
        for (char const* table : {"gameobject_template", "spell_scene", "conditions"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The assault migration requires isolated world tables");
        }
        ApplyMigration(update);
    }
    if (reportProbe)
    {
        constexpr char const* quests = "ID IN(37934,37935,38259,38444,38445,38574,39056,39243,39422,39423)";
        for (char const* table : {"quest_template", "quest_template_addon", "quest_offer_reward"})
            WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE %s SELECT * FROM legion_world.%s WHERE %s", table, table, quests);
        // The isolated world snapshot predates the released dry dock actor placements.
        WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) "
            "SELECT 25394109,93822,1473,6719,7706,1,1,'',2184.72,379.35,5.9669,3.09,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=25394109)");
        WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) "
            "SELECT 25394111,94789,1474,6720,7703,1,1,'',5327.27,4962.58,3.3592,0.51,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=25394111)");
        if (reportUpdate)
        {
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_offer_reward_locale (PRIMARY KEY (ID,Locale)) "
                "SELECT * FROM legion_world.quest_offer_reward_locale WHERE ID=39423");
            for (char const* table : {"quest_template", "quest_template_addon", "quest_offer_reward", "quest_offer_reward_locale", "conditions", "creature_queststarter"})
            {
                auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
                Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                    "Shipyard Report must only update temporary world tables");
            }
            ApplyMigration(reportUpdate);
            ApplyMigration(std::getenv("LEGION_SHIPYARD_REPORT_LOCALE_UPDATE"));
            auto text = WorldDatabase.Query("SELECT R.RewardText, E.OfferRewardText, U.OfferRewardText "
                "FROM quest_offer_reward R JOIN quest_offer_reward_locale E ON E.ID=R.ID AND E.Locale='enUS' "
                "JOIN quest_offer_reward_locale U ON U.ID=R.ID AND U.Locale='ruRU' WHERE R.ID=39423");
            Require(text && text->Fetch()[0].GetString() == text->Fetch()[1].GetString() && !text->Fetch()[2].GetString().empty(),
                "Shipyard Report must use the existing English text by default and preserve the Russian localization");
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, reportProbe ?
        " WHERE ID IN(37934,37935,38259,38444,38445,38574,39056,39243,39422,39423)" : " WHERE ID IN(37934,37935,38444,38445)");
    LoadBarrensQuests(sql.c_str(), reportProbe ? 10 : 4);
    sObjectMgr->LoadScriptNames();
    if (update)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddTanaanAssaultBaseScripts();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sCreatureTextMgr->LoadCreatureTexts();
    sConversationDataStore->LoadConversationData();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadPhaseDefinitions();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellScene();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360604);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, reportProbe ? 25394200 : 11317900);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25150800);
    ObjectAccessor::SetGuidSize(HighGuid::Conversation, 20000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(11317900);
    sObjectMgr->GetGenerator<HighGuid::GameObject>()->Set(25150800);
    sObjectMgr->LoadCreatures();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();

    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {JungleMap, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{JungleMap, DraenorMap}, {AllianceShipyardMap, DraenorMap}, {HordeShipyardMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

Creature* FindAssaultEscort(Player& player, uint32 entry)
{
    Creature* result = nullptr;
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn())
        {
            Require(!result, "The original acceptance published duplicate assault scouts");
            result = creature;
        }
    return result;
}

uint32 ActiveAssaultScene(Player const& player, uint32 misc)
{
    for (auto const& [instance, scene] : player.*Access(SceneInstancesTag{}))
        if (scene == misc)
            return instance;
    return 0;
}

void CheckShipyardReport(LootPlayer& traveler, Creature& commander, LootPlayer& visitor, bool horde, bool fixed)
{
    uint32 const quest = horde ? 39423 : 39422;
    uint32 const naval = horde ? 39243 : 39056;
    if (!fixed)
    {
        Accept(traveler, commander, quest);
        Require(!commander.hasQuest(quest) && !traveler.IsActiveQuest(quest),
            "The stock report should be unavailable even after the real Assault Base turn-in");
        std::cout << "EXPECTED COUNTERFACTUAL the assault commander has no Shipyard Report offer " << quest << '\n';
        return;
    }

    Require(commander.hasQuest(quest) && !commander.hasQuest(horde ? 39422 : 39423), "Only the original faction report must be offered");
    MoveVisitor(*visitor.GetMap(), visitor, commander.GetPosition());
    visitor.Update(100);
    Accept(visitor, commander, quest);
    Require(!visitor.IsActiveQuest(quest), "The nearby visitor has not earned The Assault Base reward");
    visitor.SetRewardedQuest(horde ? 37935 : 38445);
    visitor.SetRewardedQuest(naval);
    Accept(visitor, commander, quest);
    Require(!visitor.IsActiveQuest(quest), "A player who already completed Naval Commander must not need the breadcrumb");

    Accept(traveler, commander, quest);
    Require(traveler.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !traveler.GetQuestRewardStatus(quest),
        "The report must be ready for the dock foreman after native acceptance");
    TurnInCouncil(traveler, commander, quest);
    Require(!traveler.GetQuestRewardStatus(quest), "The assault commander must not accept the report reward");

    uint16 const slot = traveler.FindQuestSlot(quest);
    Require(slot < MAX_QUEST_LOG_SIZE, "The accepted report must occupy a real quest log slot");
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = uint8(slot);
    traveler.GetSession()->HandleQuestLogRemoveQuest(remove);
    Require(!traveler.IsActiveQuest(quest), "The report must be abandonable");
    Accept(traveler, commander, quest);
    Require(traveler.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The commander must offer a fresh attempt");

    auto const& shipyard = horde ? HordeShipyard : AllianceShipyard;
    GiveVerifiedShipyard(traveler, shipyard);
    Map dock(shipyard.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    auto& slotMap = maps.at(shipyard.DockMap);
    Require(!slotMap, "The native report requires an isolated dock map");
    slotMap = &dock;
    struct Detach
    {
        Map*& Slot;
        ~Detach() { Slot = nullptr; }
    } detach{slotMap};
    Position const dockPosition = horde ? Position{5327.27f, 4962.58f, 3.3592f} : Position{2184.72f, 379.35f, 5.9669f};
    dock.LoadGrid(dockPosition.GetPositionX(), dockPosition.GetPositionY());
    auto* foreman = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(shipyard.DockMap, horde ? 94789 : 93822, horde ? 25394111 : 25394109));
    Require(foreman && foreman->hasInvolvedQuest(quest), "The original dock foreman must accept the faction report");
    auto& source = *traveler.GetMap();
    auto const returnPosition = traveler.GetPosition();
    PortToDock(traveler, dock, dockPosition);
    traveler.Update(100);
    TurnInCouncil(traveler, *foreman, quest);
    uint64 const money = traveler.GetMoney();
    TurnInCouncil(traveler, *foreman, quest);
    Require(traveler.GetQuestRewardStatus(quest) && !traveler.IsActiveQuest(quest) && traveler.GetMoney() == money,
        "The foreman must reward the report exactly once");
    PortToDock(traveler, source, returnPosition);
    std::cout << "PASS Native Shipyard Report actual Assault Base reward, offer guards, retry, dock travel and one foreman reward " << quest << '\n';
}

void TraceAssault(AssaultRoute const& route, bool horde, bool baseline, bool reportProbe, bool reportFixed)
{
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map jungle(JungleMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(JungleMap), "The assault base probe needs its own maps");
    maps.at(DraenorMap) = &mainland;
    maps.at(JungleMap) = &jungle;
    struct Detach
    {
        std::vector<Map*>& Maps;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(JungleMap) = nullptr; }
    } detach{maps};

    for (auto const& position : {route.Start, route.Flag, route.End})
        jungle.LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto* giver = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(JungleMap, route.Giver, route.GiverSpawn));
    auto* receiver = jungle.GetCreature(ObjectGuid::Create<HighGuid::Creature>(JungleMap, route.Receiver, route.ReceiverSpawn));
    Require(giver && receiver && giver->hasQuest(route.Quest) && receiver->hasInvolvedQuest(route.Quest), "The original assault quest actors must be present");

    LootPlayer runner(KeepSession(mainland, "Tanaan assault escort"), mainland, 360600 + uint32(horde), TrailCamp);
    PrepareVisitor(runner, horde ? RACE_ORC : RACE_HUMAN);
    runner.SetLevel(100);
    runner.GetSession()->SetServerControlledPlayer();
    runner.SetRewardedQuest(route.PreviousQuest);
    PortToDock(runner, jungle, giver->GetPosition());
    runner.Update(100);
    Creature* escort = nullptr;
    auto followScout = [&]
    {
        MoveVisitor(jungle, runner, giver->GetPosition());
        runner.Update(100);
        Accept(runner, *giver, route.Quest);
        for (uint32 i = 0; i < 10; ++i)
            runner.Update(100);

        escort = FindAssaultEscort(runner, route.Escort);
        Require(runner.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && escort,
            "The original scout must accept and summon the faction escort");
        if (!baseline)
            Require(escort->HasQuestObjectScope() && escort->CanTargetQuestObject(&runner),
                "The original scout must be scoped to the current accepted attempt");

        for (uint32 elapsed = 0; elapsed < 180000 && !runner.GetQuestObjectiveData(route.Quest, route.EscortCredit); elapsed += 100)
        {
            escort->Update(100);
            jungle.MoveAllCreaturesInMoveList();
            if (runner.GetExactDist(escort) > 10.f)
                MoveVisitor(jungle, runner, escort->GetPosition());
            runner.Update(100);
        }
        std::cout << "POINT " << route.Quest << " escort credit " << runner.GetQuestObjectiveData(route.Quest, route.EscortCredit)
            << " distance to banner " << escort->GetExactDist(route.Flag) << std::endl;
        Require(runner.GetQuestObjectiveData(route.Quest, route.EscortCredit) == 1, "The actual original scout route must reach the banner");
        MoveVisitor(jungle, runner, route.Flag);
        auto* flag = runner.FindNearestGameObject(route.Banner, 3.f);
        Require(flag && flag->GetSummonerGUID() == escort->GetGUID(), "The real escort must plant the authored banner");
        return flag;
    };
    auto* banner = followScout();
    std::unique_ptr<LootPlayer> visitor;
    if (!baseline)
    {
        visitor = std::make_unique<LootPlayer>(KeepSession(mainland, "Tanaan banner visitor"), mainland, 360602 + uint32(horde), TrailCamp);
        PrepareVisitor(*visitor, horde ? RACE_ORC : RACE_HUMAN);
        visitor->SetLevel(100);
        visitor->GetSession()->SetServerControlledPlayer();
        PortToDock(*visitor, jungle, route.Flag);
        Require(banner->HasQuestObjectScope() && banner->GetQuestObjectScope().lock() == escort->GetQuestObjectScope().lock() &&
            banner->CanCollideWith(&runner) && !banner->CanCollideWith(visitor.get()) && !visitor->canSeeOrDetect(banner),
            "The authored banner must inherit the escort's private visibility and collision scope");
        UseDocument(*visitor, *banner);
        Require(!ActiveAssaultScene(*visitor, route.Scene), "An unrelated visitor must not play another player's banner scene");
    }
    uint32 const sceneSpell = banner->GetGOInfo()->spellCaster.spell;
    auto const* sceneSpellInfo = sSpellMgr->GetSpellInfo(sceneSpell);
    Require(sceneSpellInfo, "The original banner needs its scene spell");
    std::cout << "POINT " << route.Quest << " banner type " << unsigned(banner->GetGoType()) << " spell " << sceneSpell
        << " player area " << runner.GetAreaId() << " flags " << banner->GetUInt32Value(GAMEOBJECT_FIELD_FLAGS)
        << " phase " << banner->GetPhaseMask() << " visible " << runner.canSeeOrDetect(banner)
        << " distance " << runner.GetExactDist(banner) << " cast time " << sceneSpellInfo->CalcCastTime() << std::endl;
    // Spline updates advance encounter time. The ordinary spell cooldown uses the system clock.
    std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    UseDocument(runner, *banner);
    for (uint32 i = 0; i < (sceneSpellInfo->CalcCastTime() / 100) + 10; ++i)
        runner.Update(100);
    uint32 scene = ActiveAssaultScene(runner, route.Scene);
    std::cout << "POINT " << route.Quest << " native banner scene " << scene << " aura " << runner.HasAura(sceneSpell) << std::endl;
    Require(scene && runner.HasAura(sceneSpell), "The original banner must start its faction-specific scene");

    WorldPackets::Scene::SceneInstance complete{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    if (!baseline)
    {
        if (horde)
        {
            auto const oldEscort = escort->GetGUID();
            auto const oldScope = banner->GetQuestObjectScope().lock();
            uint16 const slot = runner.FindQuestSlot(route.Quest);
            Require(slot < MAX_QUEST_LOG_SIZE, "The current Assault Base quest log slot is missing");
            WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            remove.Entry = uint8(slot);
            runner.GetSession()->HandleQuestLogRemoveQuest(remove);
            complete.SceneInstanceID = scene;
            runner.GetSession()->HandleScenePlaybackComplete(complete);
            Require(oldScope && oldScope->Cancelled && !runner.IsActiveQuest(route.Quest) &&
                !runner.HasAura(sceneSpell) && !ActiveAssaultScene(runner, route.Scene),
                "Abandonment must expire the private scout and banner and retire the unacknowledged scene");
            jungle.RemoveAllObjectsInRemoveList();
            banner = followScout();
            Require(escort->GetGUID() != oldEscort && banner->GetQuestObjectScope().lock() != oldScope &&
                !runner.GetQuestObjectiveData(route.Quest, 90374), "A fresh attempt must not inherit the abandoned scene or flags");
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
            UseDocument(runner, *banner);
            for (uint32 i = 0; i < (sceneSpellInfo->CalcCastTime() / 100) + 10; ++i)
                runner.Update(100);
            uint32 const afterAbandon = ActiveAssaultScene(runner, route.Scene);
            Require(afterAbandon && afterAbandon != scene, "A fresh native banner must launch a new attempt");
            scene = afterAbandon;
        }

        WorldPackets::Scene::SceneTriggerEvent forged{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
        forged.SceneInstanceID = scene;
        forged.Event = "complete";
        runner.GetSession()->HandleSceneTriggerEvent(forged);
        Require(!runner.GetQuestObjectiveData(route.Quest, 90374), "A generic scene trigger must not count as playback completion");
        std::cout << "POINT " << route.Quest << " imitation rejected" << std::endl;
        WorldPackets::Scene::SceneInstance cancel{WorldPacket(CMSG_SCENE_PLAYBACK_CANCELED)};
        cancel.SceneInstanceID = scene;
        runner.GetSession()->HandleScenePlaybackCanceled(cancel);
        complete.SceneInstanceID = scene;
        runner.GetSession()->HandleScenePlaybackComplete(complete);
        Require(!runner.GetQuestObjectiveData(route.Quest, 90374) && !runner.HasAura(sceneSpell) && !ActiveAssaultScene(runner, route.Scene),
            "Cancellation and a stale completion must leave the flag objective untouched");
        std::cout << "POINT " << route.Quest << " cancel acknowledged" << std::endl;

        ObjectGuid const initialBanner = banner->GetGUID();
        banner->Delete();
        jungle.RemoveAllObjectsInRemoveList();
        std::cout << "POINT " << route.Quest << " original banner removed" << std::endl;
        runner.UpdateZone(6723, runner.GetAreaId());
        banner = runner.FindNearestGameObject(route.Banner, 3.f);
        Require(banner && banner->GetGUID() != initialBanner && banner->GetSummonerGUID() == runner.GetGUID() &&
            banner->HasQuestObjectScope() && banner->CanTargetQuestObject(&runner), "The actual escort checkpoint must recover a missing private banner");
        std::cout << "POINT " << route.Quest << " replacement banner published" << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(2000));
        WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        report.Guid = banner->GetGUID();
        runner.GetSession()->HandleGameobjectReportUse(report);
        for (uint32 i = 0; i < (sceneSpellInfo->CalcCastTime() / 100) + 10; ++i)
            runner.Update(100);
        uint32 const retry = ActiveAssaultScene(runner, route.Scene);
        Require(retry && retry != scene, "The recovered banner must play a fresh native scene from the report-use packet");
        std::cout << "POINT " << route.Quest << " replacement scene " << retry << std::endl;
        scene = retry;
    }

    complete.SceneInstanceID = scene;
    runner.GetSession()->HandleScenePlaybackComplete(complete);
    std::cout << "POINT " << route.Quest << " playback packet processed" << std::endl;
    for (uint32 i = 0; i < 10; ++i)
        runner.Update(100);
    if (baseline)
    {
        Require(!runner.GetQuestObjectiveData(route.Quest, 90374) && runner.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
            "The stock scene must reproduce the missing required banner objective");
        std::cout << "EXPECTED COUNTERFACTUAL native assault scene completion leaves banner credit absent " << route.Quest << std::endl;
        return;
    }

    runner.GetSession()->HandleScenePlaybackComplete(complete);
    Require(runner.GetQuestObjectiveData(route.Quest, 90374) == 1 && runner.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The actual current scene completion must register one native flag credit");
    std::cout << "POINT " << route.Quest << " flag receipt present" << std::endl;
    MoveVisitor(jungle, runner, route.End);
    runner.Update(100);
    std::cout << "POINT " << route.Quest << " original commander reached" << std::endl;
    TurnInCouncil(runner, *receiver, route.Quest);
    Require(runner.GetQuestRewardStatus(route.Quest), "The original base commander must accept the completed assault quest");
    std::cout << "PASS Native Assault Base escort, scoped banner, cancel, retry and base commander reward " << route.Quest << std::endl;
    if (reportProbe)
        CheckShipyardReport(runner, *receiver, *visitor, horde, reportFixed);
}

void CheckAssaults()
{
    char const* update = std::getenv("LEGION_TANAAN_ASSAULT_UPDATE");
    bool const reportProbe = update && std::getenv("LEGION_SHIPYARD_REPORT_PROBE");
    char const* reportUpdate = std::getenv("LEGION_SHIPYARD_REPORT_UPDATE");
    LoadAssaultData(update, reportProbe, reportUpdate);
    TraceAssault(AllianceAssault, false, !update, reportProbe, reportUpdate);
    TraceAssault(HordeAssault, true, !update, reportProbe, reportUpdate);
}
}

int main(int argc, char** argv)
{
    void* trace = AddVectoredExceptionHandler(1, TraceAssaultCrash);
    int const result = RunBarrensNativeProbe(argc, argv, CheckAssaults, false);
    if (trace)
        RemoveVectoredExceptionHandler(trace);
    return result;
}
