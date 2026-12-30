#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "GarrisonMgr.h"
#include "GossipData.h"
#include "NPCPackets.h"
#include "ScriptsData.h"

void AddDraenorNavalTutorialScripts();
void AddDraenorDestroyerTutorialScripts();
void AddDraenorReplacementDestroyerScripts();
void AddDraenorNavalEquipmentScripts();

namespace
{
Position const YanasDock{2182.49f, 270.14f, 1.05436f};
Position const RoarkDock{5410.85f, 5017.62f, 3.1248f};

enum class ShipyardProbeStage { Transport, Naval, Destroyer, Replacement, Equipment, Commander, FleetUpgrades, CommandOfTheSeas, LegendaryFleet };

void LoadShipShape(char const* update, ShipyardProbeStage stage, char const* navalUpdate,
    char const* destroyerUpdate = nullptr, char const* replacementUpdate = nullptr, char const* equipmentUpdate = nullptr,
    char const* commanderUpdate = nullptr, char const* fleetUpdate = nullptr, char const* commandUpdate = nullptr,
    char const* legendaryUpdate = nullptr)
{
    bool const navalProbe = stage >= ShipyardProbeStage::Naval;
    bool const destroyerProbe = stage >= ShipyardProbeStage::Destroyer;
    bool const replacementProbe = stage >= ShipyardProbeStage::Replacement;
    bool const equipmentProbe = stage >= ShipyardProbeStage::Equipment;
    bool const commanderProbe = stage >= ShipyardProbeStage::Commander;
    bool const fleetProbe = stage >= ShipyardProbeStage::FleetUpgrades;
    bool const commandProbe = stage >= ShipyardProbeStage::CommandOfTheSeas;
    bool const legendaryProbe = stage == ShipyardProbeStage::LegendaryFleet;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid BETWEEN 25394109 AND 25394113 OR guid BETWEEN 25394125 AND 25394128 OR guid IN(25394139,25394140)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    std::string questRelations = commandProbe ? "(37841,39054,39055,39056,39057,39067,39068,39082,39236,39241,39242,39243,39245,39246,39276,39401,39404,39655,39665,39666,39674,39675,39676)" :
        fleetProbe ? "(39054,39055,39056,39067,39068,39082,39236,39241,39242,39243,39245,39246,39276,39401,39404,39655,39665,39666,39674,39675,39676)" :
        commanderProbe ? "(39054,39055,39056,39082,39236,39241,39242,39243,39276,39401,39404,39655,39665,39666,39674,39675,39676)" :
        equipmentProbe ? "(39054,39055,39056,39082,39236,39241,39242,39243,39276,39401,39404,39655,39666,39674,39675)" :
        replacementProbe ? "(39054,39055,39056,39082,39236,39241,39242,39243,39276,39401,39404,39655,39674)" :
        destroyerProbe ? "(39054,39055,39056,39082,39236,39241,39242,39243,39276,39401,39404)" :
            "(39054,39055,39056,39082,39236,39241,39242,39243,39276)";
    if (legendaryProbe)
        questRelations.insert(questRelations.size() - 1, ",39697");
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN%s", questRelations.c_str());
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN%s", questRelations.c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(37837,37841,37889,38259,38435,38574,39054,39055,39056,39057,39067,39068,39082,39236,39241,39242,39243,39245,39246,39276,39401,39404,39655,39665,39666,39674,39675,39676,39697)");
    WorldDatabase.DirectPExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN%s", questRelations.c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(37841,38259,38574,39054,39055,39056,39057,39067,39068,39082,39236,39241,39242,39243,39245,39246,39276,39401,39404,39655,39665,39666,39674,39675,39676,39697)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(39054,39055,39082,39236,39241,39242,39276,39401,39404,39655,39666,39674,39675)) OR "
        "(SourceTypeOrReferenceId=15 AND SourceGroup IN(18486,18567))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(18486,18567)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE garrison_shipment SELECT * FROM legion_world.garrison_shipment WHERE ContainerID IN(109,114,115,119,121)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(38259,38574,39054,39055,39082,39236,39241,39242,39276)");
    for (char const* table : {"creature", "creature_template", "creature_queststarter", "creature_questender", "quest_template",
        "quest_template_addon", "quest_objectives", "conditions", "gossip_menu_option", "garrison_shipment", "mission_quest_link"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Ship Shape requires isolated world data");
    }
    auto const* dryDocks = std::getenv("LEGION_DRY_DOCK_UPDATE");
    auto const* strangeTools = std::getenv("LEGION_STRANGE_TOOLS_UPDATE");
    Require(dryDocks && strangeTools, "The isolated stock data must include both released dry dock migrations");
    ApplyMigration(dryDocks);
    ApplyMigration(strangeTools);
    ApplyMigration(update);
    if (navalUpdate)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_offer_reward SELECT * FROM legion_world.quest_offer_reward WHERE ID IN(39056,39243,39655,39666,39674,39675)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_offer_reward_locale (PRIMARY KEY (ID,Locale)) "
            "SELECT * FROM legion_world.quest_offer_reward_locale WHERE ID IN(39056,39243,39655,39666,39674,39675)");
        for (auto const* table : {"quest_offer_reward", "quest_offer_reward_locale"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "Naval Commander requires private locale tables");
        }
        ApplyMigration(navalUpdate);
    }
    if (destroyerUpdate)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(185609,191191)");
        auto temporary = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The destroyer blueprint requires isolated spell script data");
        ApplyMigration(destroyerUpdate);
    }
    if (replacementUpdate)
    {
        Require(destroyerUpdate && navalUpdate, "Replacement requires the released destroyer and foreman data");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_locale SELECT * FROM legion_world.quest_template_locale WHERE ID IN(39057,39067,39068,39245,39246,39655,39666,39674,39675,39697)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives_locale SELECT * FROM legion_world.quest_objectives_locale WHERE ID IN(278873,278950,279046,279047,279050,279051,279101,279102,279103,279104,279105,279106,279793,279794,279804,279815,279821,279822,279823,279824)");
        for (auto const* table : {"quest_template_locale", "quest_objectives_locale"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "Replacement destroyer requires private quest locale data");
        }
        ApplyMigration(replacementUpdate);
    }
    if (equipmentUpdate)
    {
        Require(replacementUpdate, "Equipment requires the released replacement quests");
        ApplyMigration(equipmentUpdate);
    }
    if (commanderUpdate)
    {
        Require(equipmentUpdate, "The original blockade requires the preceding equipment quest");
        ApplyMigration(commanderUpdate);
    }
    if (fleetProbe)
    {
        Require(commanderUpdate && replacementUpdate, "Fleet upgrades require the original blockade and related locale data");
        if (fleetUpdate)
            ApplyMigration(fleetUpdate);
        else
            WorldDatabase.DirectExecute("DELETE FROM creature_queststarter WHERE quest IN(39067,39068,39245,39246)");
    }
    if (commandProbe)
    {
        auto const* finalAssault = std::getenv("LEGION_FINAL_ASSAULT_UPDATE");
        Require(fleetUpdate && finalAssault, "Command of the Seas requires the released dock handoff and fleet upgrade");
        WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY(id,quest)");
        ApplyMigration(finalAssault);
        if (commandUpdate)
            ApplyMigration(commandUpdate);
        else
            WorldDatabase.DirectExecute("DELETE FROM creature_queststarter WHERE quest=39057");
    }
    if (legendaryProbe)
    {
        Require(commandUpdate, "The legendary fleet requires the released Command of the Seas offer");
        if (legendaryUpdate)
            ApplyMigration(legendaryUpdate);
        else
            WorldDatabase.DirectExecute("DELETE FROM creature_queststarter WHERE quest=39697");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, commandProbe ?
        " WHERE ID IN(37837,37841,37889,38259,38435,38574,39054,39055,39056,39057,39067,39068,39082,39236,39241,39242,39243,39245,39246,39276,39401,39404,39655,39665,39666,39674,39675,39676)" : fleetProbe ?
        " WHERE ID IN(37889,38259,38435,38574,39054,39055,39056,39067,39068,39082,39236,39241,39242,39243,39245,39246,39276,39401,39404,39655,39665,39666,39674,39675,39676)" : commanderProbe ?
        " WHERE ID IN(37889,38259,38435,38574,39054,39055,39056,39082,39236,39241,39242,39243,39276,39401,39404,39655,39665,39666,39674,39675,39676)" : equipmentProbe ?
        " WHERE ID IN(37889,38259,38435,38574,39054,39055,39056,39082,39236,39241,39242,39243,39276,39401,39404,39655,39666,39674,39675)" : replacementProbe ?
        " WHERE ID IN(37889,38259,38435,38574,39054,39055,39056,39082,39236,39241,39242,39243,39276,39401,39404,39655,39674)" : destroyerProbe ?
        " WHERE ID IN(37889,38259,38435,38574,39054,39055,39056,39082,39236,39241,39242,39243,39276,39401,39404)" : navalProbe ?
        " WHERE ID IN(37889,38259,38435,38574,39054,39055,39056,39082,39236,39241,39242,39243,39276)" :
        " WHERE ID IN(38259,38574,39054,39055,39056,39082,39236,39241,39242,39243,39276)");
    if (legendaryProbe)
        sql.insert(sql.size() - 1, ",39697");
    LoadBarrensQuests(sql.c_str(), legendaryProbe ? 29 : commandProbe ? 28 : fleetProbe ? 25 : commanderProbe ? 21 : equipmentProbe ? 19 :
        replacementProbe ? 17 : destroyerProbe ? 15 : navalProbe ? 13 : 11);
    auto const* shipment = sCharShipmentStore.LookupEntry(FirstTransportOrder);
    Require(shipment && shipment->Duration == 60 && shipment->ContainerID == FirstTransportContainer &&
        shipment->SpellID == FirstTransportStartSpell && shipment->OnCompleteSpellID == FirstTransportPickupSpell,
        "The fixture requires the original 7.3.5 tutorial shipment");

    sObjectMgr->LoadScriptNames();
    if (navalUpdate)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddDraenorNavalTutorialScripts();
        if (destroyerUpdate)
            AddDraenorDestroyerTutorialScripts();
        if (replacementUpdate)
            AddDraenorReplacementDestroyerScripts();
        if (equipmentUpdate)
            AddDraenorNavalEquipmentScripts();
        sScriptMgr->SwapScriptContext(true);
    }
    if (destroyerUpdate)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sGarrisonMgr.Initialize();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    ObjectAccessor::SetGuidSize(HighGuid::Player, legendaryProbe ? 361000 : commandProbe ? 360940 : fleetProbe ? 360920 : commanderProbe ? 360770 : equipmentProbe ? 360750 :
        replacementProbe ? 360730 : destroyerProbe ? 360670 : 360580);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25394200);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25394200);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(25394150);
    sObjectMgr->GetGenerator<HighGuid::GameObject>()->Set(25394150);
    sObjectMgr->LoadCreatures();

    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{AllianceShipyardMap, DraenorMap}, {HordeShipyardMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

void CreateTransportOrder(LootPlayer& player, ObjectGuid actor, uint32 count = 1)
{
    WorldPackets::Garrison::CreateShipment request{WorldPacket(CMSG_CREATE_SHIPMENT)};
    request.NpcGUID = actor;
    request.Count = count;
    player.GetSession()->HandleCreateShipment(request);
}

void UseTransport(LootPlayer& player, ObjectGuid ship, bool report = true)
{
    if (report)
    {
        WorldPackets::GameObject::GameObjReportUse request{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        request.Guid = ship;
        player.GetSession()->HandleGameobjectReportUse(request);
    }
    else
    {
        WorldPackets::GameObject::GameObjectUse request{WorldPacket(CMSG_GAME_OBJ_USE)};
        request.Guid = ship;
        player.GetSession()->HandleGameObjectUse(request);
    }
}

void AbandonShipShape(LootPlayer& player, uint32 quest)
{
    uint16 const slot = player.FindQuestSlot(quest);
    Require(slot < MAX_QUEST_LOG_SIZE, "The active Ship Shape slot is missing");
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = uint8(slot);
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
    Require(!player.IsActiveQuest(quest), "The native abandon packet did not remove Ship Shape");
}

void CheckNavalCommander(LootPlayer& player, LootPlayer& visitor, Map& dock, bool horde, bool fixed)
{
    auto const& tutorial = NavalTutorialForPlayer(player);
    Position const dockForeman = horde ? Position{5327.27f, 4962.58f, 3.3592f} : Position{2184.72f, 379.35f, 5.9669f};
    dock.LoadGrid(dockForeman.GetPositionX(), dockForeman.GetPositionY());
    auto* starter = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), tutorial.Foreman, tutorial.StarterSpawn));
    Require(starter, "The original dock foreman must exist");
    MoveVisitor(dock, player, dockForeman);
    player.Update(100);
    if (!fixed)
    {
        player.SetRewardedQuest(horde ? 37889 : 38435);
        Accept(player, *starter, tutorial.Quest);
        Require(!starter->hasQuest(tutorial.Quest) && !player.IsActiveQuest(tutorial.Quest),
            "The stock dock foreman should have no Naval Commander offer after the native transport and invasion");
        std::cout << "EXPECTED COUNTERFACTUAL the native foreman cannot offer Naval Commander " << tutorial.Quest << '\n';
        return;
    }

    player.PrepareQuestMenu(starter->GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The foreman menu offered Naval Commander before the faction invasion");
    Accept(player, *starter, tutorial.Quest);
    Require(!player.IsActiveQuest(tutorial.Quest), "The player must progress past the faction invasion before the first mission");
    player.SetRewardedQuest(horde ? 37889 : 38435);
    player.PrepareQuestMenu(starter->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest) &&
        !player.PlayerTalkClass->GetQuestMenu().HasItem(horde ? 39056 : 39243),
        "The foreman menu must offer only the matching Naval Commander after Ship Shape and the invasion");
    Accept(player, *starter, tutorial.Quest);
    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(tutorial.Quest, tutorial.MeetCredit),
        "The dock foreman must offer the quest after Ship Shape without handing out the meeting objective");

    Position const tablePosition = horde ? Position{5382.31f, 4935.07f, 35.4765f} : Position{2137.82f, 379.35f, 16.3735f};
    dock.LoadGrid(tablePosition.GetPositionX(), tablePosition.GetPositionY());
    auto* table = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), tutorial.Table, tutorial.TableSpawn));
    auto* foreman = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), tutorial.Foreman, tutorial.ForemanSpawn));
    Require(table && foreman, "The actual table and upper foreman must exist on the terrain");
    auto& garrison = *player.GetGarrison();
    WorldPackets::Garrison::GarrisonOpenMissionNpcRequest open{WorldPacket(CMSG_OPEN_MISSION_NPC)};
    open.NpcGUID = table->GetGUID();
    open.GarrFollowerTypeID = GarrisonConst::FollowerType::Shipyard;
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    Require(!garrison.GetMissionByRecID(tutorial.Mission), "A distant table must not offer the training mission");

    MoveVisitor(dock, visitor, foreman->GetPosition());
    visitor.Update(100);
    foreman->AI()->MoveInLineOfSight_Safe(&visitor);
    visitor.GetSession()->HandleGarrisonOpenMissionNpc(open);
    Require(!visitor.IsActiveQuest(tutorial.Quest) && !visitor.GetGarrison()->GetMissionByRecID(tutorial.Mission),
        "A different player without the quest and transport must not get the tutorial");

    MoveVisitor(dock, player, foreman->GetPosition());
    player.Update(100);
    foreman->AI()->MoveInLineOfSight_Safe(&player);
    foreman->AI()->MoveInLineOfSight_Safe(&player);
    Require(player.GetQuestObjectiveData(tutorial.Quest, tutorial.MeetCredit) == 1, "The real upper foreman must provide one meeting credit");
    MoveVisitor(dock, player, tablePosition);
    player.Update(100);
    player.CompleteQuest(tutorial.Quest);
    Require(!player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(tutorial.Quest), false),
        "A saved complete quest without a real mission must not be rewardable");
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = table->GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto* mission = garrison.GetMissionByRecID(tutorial.Mission);
    auto const* missionEntry = sGarrMissionStore.LookupEntry(tutorial.Mission);
    Require(mission && missionEntry && missionEntry->MissionDuration == 60 && missionEntry->MissionCost == 5 && missionEntry->MissionCostCurrencyTypesID == 1101 &&
        mission->PacketInfo.State == MISSION_STATE_AVAILABLE && player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE,
        "The fleet table must reopen the stale quest and offer the original mission with its native duration and Oil cost");

    player.UpdateAchievementCriteria(CRITERIA_TYPE_START_GARRISON_MISSION, 2);
    player.UpdateAchievementCriteria(CRITERIA_TYPE_COMPLETE_GARRISON_MISSION_COUNT, 1);
    Require(!player.GetQuestObjectiveData(tutorial.Quest, tutorial.StartTree) && !player.GetQuestObjectiveData(tutorial.Quest, tutorial.CompleteTree),
        "A land mission must not satisfy the two naval mission objectives");

    uint64 const ship = garrison.GetFollowers(GARRISON_TYPE_GARRISON).begin()->first;
    WorldPackets::Garrison::GarrisonStartMission start{WorldPacket(CMSG_GARRISON_START_MISSION)};
    start.MissionRecID = tutorial.Mission;
    start.FollowerDBIDs = {ship};
    start.NpcGUID = table->GetGUID();
    Require(player.GetCurrency(1101) == 0, "The unaffordable mission check needs an empty Oil balance");
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(!mission->PacketInfo.StartTime, "The original Oil charge must be required");
    player.ModifyCurrency(1101, 25);
    start.FollowerDBIDs = {ship + 1000000};
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(!mission->PacketInfo.StartTime && player.GetCurrency(1101) == 25, "An unknown ship must not spend Oil or start the mission");
    start.FollowerDBIDs = {ship};
    start.NpcGUID = starter->GetGUID();
    player.GetSession()->HandleGarrisonStartMission(start);
    Require(!mission->PacketInfo.StartTime && player.GetCurrency(1101) == 25, "The ordinary dock foreman must not launch naval missions");

    start.NpcGUID = table->GetGUID();
    GameTime::UpdateGameTimers();
    player.GetSession()->HandleGarrisonStartMission(start);
    player.GetSession()->HandleGarrisonStartMission(start);
    for (uint32 i = 0; i < 3; ++i)
        player.Update(100);
    std::cout << "POINT " << tutorial.Quest << " native mission " << tutorial.Mission << " state " << mission->PacketInfo.State
        << " duration " << mission->PacketInfo.Duration << " Oil " << player.GetCurrency(1101)
        << " start objective " << player.GetQuestObjectiveData(tutorial.Quest, tutorial.StartTree)
        << " current ship mission " << garrison.GetFollower(ship)->PacketInfo.CurrentMissionID
        << " success chance " << mission->PacketInfo.SuccesChance << std::endl;
    Require(player.GetCurrency(1101) == 20 && mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && mission->PacketInfo.Duration == 60 &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.StartTree) == 1 && !player.GetQuestObjectiveData(tutorial.Quest, tutorial.CompleteTree) &&
        garrison.GetFollower(ship)->PacketInfo.CurrentMissionID == tutorial.Mission,
        "The actual launch must lock the received transport, debit exactly five Oil and give only the start milestone");

    WorldPackets::Garrison::GarrisonCompleteMission complete{WorldPacket(CMSG_GARRISON_COMPLETE_MISSION)};
    complete.NpcGUID = table->GetGUID();
    complete.MissionRecID = tutorial.Mission;
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    Require(mission->PacketInfo.State == MISSION_STATE_IN_PROGRESS && !player.GetQuestObjectiveData(tutorial.Quest, tutorial.CompleteTree),
        "The real completion packet must reject an unelapsed mission");
    auto const end = mission->PacketInfo.StartTime + mission->PacketInfo.Duration;
    while (GameTime::GetGameTime() < end)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        GameTime::UpdateGameTimers();
    }
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    for (uint32 i = 0; i < 15; ++i)
        player.Update(100);
    mission = garrison.GetMissionByRecID(tutorial.Mission);
    Require(mission && (mission->PacketInfo.State == MISSION_STATE_WAITING_BONUS || mission->PacketInfo.State == MISSION_STATE_WAITING_OWERMAX_BONUS) &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.CompleteTree) == 1 && player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_COMPLETE,
        "The genuine successful native mission must complete the original quest");
    player.GetSession()->HandleGarrisonCompleteMission(complete);
    WorldPackets::Garrison::GarrisonMissionBonusRoll bonus{WorldPacket(CMSG_GARRISON_MISSION_BONUS_ROLL)};
    bonus.NpcGUID = table->GetGUID();
    bonus.MissionRecID = tutorial.Mission;
    player.GetSession()->HandleGarrisonMissionBonusRoll(bonus);
    uint32 const shipXp = garrison.GetFollower(ship)->PacketInfo.Xp;
    player.GetSession()->HandleGarrisonMissionBonusRoll(bonus);
    Require(garrison.GetFollower(ship)->PacketInfo.Xp == shipXp && !garrison.GetFollower(ship)->PacketInfo.CurrentMissionID,
        "The actual claim must release the transport and pay XP only once");

    AbandonShipShape(player, tutorial.Quest);
    MoveVisitor(dock, player, dockForeman);
    player.Update(100);
    Accept(player, *starter, tutorial.Quest);
    MoveVisitor(dock, player, foreman->GetPosition());
    player.Update(100);
    foreman->AI()->MoveInLineOfSight_Safe(&player);
    player.GetSession()->HandleGarrisonOpenMissionNpc(open);
    for (uint32 i = 0; i < 15; ++i)
        player.Update(100);
    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_COMPLETE && player.GetCurrency(1101) == 20,
        "A fresh quest attempt must restore the real previously completed mission without starting another one");
    Require(player.GetQuestObjectiveData(tutorial.Quest, tutorial.MeetCredit) == 1 &&
        player.GetQuestObjectiveData(tutorial.Quest, tutorial.StartTree) == 1 && player.GetQuestObjectiveData(tutorial.Quest, tutorial.CompleteTree) == 1,
        "The renewed quest did not retain exactly one meeting, one launch and one successful mission credit");
    player.PrepareQuestMenu(foreman->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The upper foreman's menu omitted the finished Naval Commander");
    TurnInCouncil(player, *foreman, tutorial.Quest);
    auto const money = player.GetMoney();
    TurnInCouncil(player, *foreman, tutorial.Quest);
    Require(player.GetQuestRewardStatus(tutorial.Quest) && player.GetMoney() == money, "The upper foreman must reward the finished quest exactly once");
    std::cout << "PASS Native Naval Commander actual named transport, upper foreman, fleet table, timed Oil mission, claim and reward " << tutorial.Quest << '\n';
}

void CheckWorkshop(Shipyard const& route, ShipwrightWorkshop const& workshop, Position const& approach, bool horde, bool fixed, bool navalProbe, bool navalFixed)
{
    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map dock(route.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(route.DockMap), "The test requires isolated dock map slots");
    maps.at(DraenorMap) = &mainland;
    maps.at(route.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 DockMap;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(DockMap) = nullptr; }
    } detach{maps, dock.GetId()};
    dock.LoadGrid(approach.GetPositionX(), approach.GetPositionY());
    auto* actor = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), workshop.Starter, workshop.Spawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(workshop.Quest);
    Require(actor && quest && actor->hasInvolvedQuest(workshop.Quest), "The original dry dock workshop and its receiver relation are required");
    if (!fixed)
    {
        Require(!actor->hasQuest(workshop.Quest), "The missing first transport quest offer did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the native workshop cannot offer Ship Shape " << workshop.Quest << '\n';
        return;
    }

    uint32 const character = 360573 + uint32(horde);
    LootPlayer player(KeepSession(mainland, "First transport owner"), mainland, character, TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    GiveVerifiedShipyard(player, route);
    player.GetSession()->SetServerControlledPlayer();
    PortToDock(player, dock, approach);
    auto* garrison = player.GetGarrison();
    Require(!player.CanTakeQuest(quest, false) && !garrison->canAddShipmentOrder(actor), "The shipwright opened before the predecessor");
    CreateTransportOrder(player, actor->GetGUID());
    if (horde)
        player.SetRewardedQuest(39241);
    else
    {
        constexpr uint32 AllianceShipbuilding = 39054, StrangeTools = 39276;
        constexpr uint32 DryDockRoark = 94429, LunarfallRoark = 25394110;
        auto const* placement = sObjectMgr->GetCreatureData(LunarfallRoark);
        Require(placement && placement->id == DryDockRoark && placement->areaId == route.DockArea,
            "The Alliance blueprint handoff requires the real Lunarfall Roark");
        MoveVisitor(dock, player, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
        auto* roark = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), DryDockRoark, LunarfallRoark));
        Require(roark && roark->hasQuest(StrangeTools) && actor->hasInvolvedQuest(StrangeTools),
            "The original Strange Tools offer and receiver did not load");
        Accept(player, *roark, StrangeTools);
        Require(player.GetQuestStatus(StrangeTools) == QUEST_STATUS_NONE, "Roark offered Strange Tools before Shipbuilding");
        player.SetRewardedQuest(AllianceShipbuilding);
        Accept(player, *roark, StrangeTools);
        Require(player.GetQuestStatus(StrangeTools) == QUEST_STATUS_COMPLETE && !player.CanTakeQuest(quest, false),
            "The Alliance handoff did not preserve the separate Yanas turn-in");
        MoveVisitor(dock, player, approach);
        TurnInCouncil(player, *actor, StrangeTools);
        Require(player.GetQuestRewardStatus(StrangeTools), "Yanas did not accept the actual Strange Tools visit");
        std::cout << "PASS Alliance Strange Tools handoff from Roark to Yanas before Ship Shape\n";
    }
    Accept(player, *actor, workshop.Quest);
    Require(player.GetQuestStatus(workshop.Quest) == QUEST_STATUS_INCOMPLETE && garrison->canAddShipmentOrder(actor), "The native workshop did not open for the real quest");

    player.CastSpell(&player, FirstTransportStartSpell, true);
    player.CastSpell(&player, FirstTransportPickupSpell, true);
    Require(!player.GetQuestObjectiveData(workshop.Quest, FirstTransportStarted) && !garrison->HasCollectedFirstTransport(), "A cast without the work order or ship earned a milestone");

    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor->GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == (horde ? 18567 : 18486) && menu.GetItem(5) && menu.GetItem(5)->OptionNpc == GossipOptionNpc::ShipmentCrafter,
        "The original workshop gossip did not expose the native shipment option");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor->GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 5;
    player.GetSession()->HandleGossipSelectOption(select);

    CreateTransportOrder(player, actor->GetGUID(), 0);
    Require(!player.GetQuestObjectiveData(workshop.Quest, FirstTransportStarted), "An order for zero ships credited Ship Shape");
    GameTime::UpdateGameTimers();
    time_t const start = GameTime::GetGameTime();
    CreateTransportOrder(player, actor->GetGUID(), 2);
    CreateTransportOrder(player, actor->GetGUID());
    Require(player.GetQuestObjectiveData(workshop.Quest, FirstTransportStarted) == 1 &&
        player.GetQuestStatus(workshop.Quest) == QUEST_STATUS_INCOMPLETE, "The real successful order did not record only the start objective");
    std::cout << "POINT placed native 60-second transport order " << workshop.Quest << std::endl;

    std::list<GameObject*> ships;
    player.GetGameObjectListWithEntryInGrid(ships, FirstTransportObject, 80.f);
    Require(ships.size() == 1, "A single scoped native ship must appear after the work order");
    auto* ship = ships.front();
    auto shipGuid = ship->GetGUID();
    Position const shipPosition{workshop.ShipX, workshop.ShipY, workshop.ShipZ, workshop.ShipOrientation};
    MoveVisitor(dock, player, shipPosition);
    UseTransport(player, shipGuid, false);
    Require(!garrison->HasCollectedFirstTransport() && garrison->GetFollowers(GARRISON_TYPE_GARRISON).empty(), "The ship was collected before the 60-second order matured");
    Require(!player.CanRewardQuest(quest, false), "Starting an order made Ship Shape rewardable without the actual transport");

    AbandonShipShape(player, workshop.Quest);
    Require(ship->IsQuestObjectExpired() && !ship->CanCollideWith(&player), "Abandoning left the old private ship active");
    MoveVisitor(dock, player, approach);
    Accept(player, *actor, workshop.Quest);
    garrison->Update(15000);
    ships.clear();
    player.GetGameObjectListWithEntryInGrid(ships, FirstTransportObject, 80.f);
    ships.remove_if([](GameObject const* object) { return object->IsQuestObjectExpired(); });
    Require(ships.size() == 1 && ships.front()->GetGUID() != shipGuid && player.GetQuestObjectiveData(workshop.Quest, FirstTransportStarted) == 1,
        "A renewed attempt did not resume the actual order with a new private object");
    ship = ships.front();
    shipGuid = ship->GetGUID();
    MoveVisitor(dock, player, shipPosition);

    LootPlayer visitor(KeepSession(mainland, "Another shipyard visitor"), mainland, 360575 + uint32(horde), TrailCamp);
    PrepareVisitor(visitor, horde ? RACE_ORC : RACE_HUMAN);
    visitor.SetLevel(100);
    GiveVerifiedShipyard(visitor, route);
    visitor.GetSession()->SetServerControlledPlayer();
    PortToDock(visitor, dock, shipPosition);
    Require(!visitor.canSeeOrDetect(ship) && player.canSeeOrDetect(ship) && !ship->CanCollideWith(&visitor) && ship->CanCollideWith(&player),
        "The ship must have owner-scoped visibility and collision on the shared dock");

    while (GameTime::GetGameTime() < start + 60)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        GameTime::UpdateGameTimers();
    }
    UseTransport(visitor, shipGuid);
    Require(!visitor.GetGarrison()->HasCollectedFirstTransport() && !garrison->HasCollectedFirstTransport(), "A nonowner collected the finished transport");
    UseTransport(player, shipGuid);
    UseTransport(player, shipGuid, false);
    Require(garrison->HasCollectedFirstTransport() && garrison->GetFollowers(GARRISON_TYPE_GARRISON).size() == 1 &&
        garrison->GetFollowers(GARRISON_TYPE_GARRISON).begin()->second.PacketInfo.GarrFollowerID == HungryRiverbeast &&
        player.GetQuestStatus(workshop.Quest) == QUEST_STATUS_COMPLETE,
        "The single real pickup did not add the named ship or complete the original quest");

    AbandonShipShape(player, workshop.Quest);
    MoveVisitor(dock, player, approach);
    Accept(player, *actor, workshop.Quest);
    garrison->Update(15000);
    Require(player.GetQuestStatus(workshop.Quest) == QUEST_STATUS_COMPLETE && garrison->GetFollowers(GARRISON_TYPE_GARRISON).size() == 1,
        "The collected order did not restore the renewed quest without provisioning another ship");
    TurnInCouncil(player, *actor, workshop.Quest);
    TurnInCouncil(player, *actor, workshop.Quest);
    Require(player.GetQuestRewardStatus(workshop.Quest) && !player.IsActiveQuest(workshop.Quest), "Only the actual workshop should pay the finished Ship Shape");
    std::cout << "PASS Native Ship Shape gossip, work order, elapsed construction, owned pickup, fleet reward and turn-in " << workshop.Quest << std::endl;
    if (navalProbe)
        CheckNavalCommander(player, visitor, dock, horde, navalFixed);
}

void CheckShipShape()
{
    auto const* update = std::getenv("LEGION_SHIP_SHAPE_UPDATE");
    bool const navalProbe = update && std::getenv("LEGION_NAVAL_COMMANDER_PROBE");
    auto const* navalUpdate = std::getenv("LEGION_NAVAL_COMMANDER_UPDATE");
    LoadShipShape(update, navalProbe ? ShipyardProbeStage::Naval : ShipyardProbeStage::Transport, navalUpdate);
    CheckWorkshop(AllianceShipyard, LunarfallWorkshop, YanasDock, false, update != nullptr, navalProbe, navalUpdate);
    CheckWorkshop(HordeShipyard, FrostwallWorkshop, RoarkDock, true, update != nullptr, navalProbe, navalUpdate);
}
}

#ifndef SHIP_SHAPE_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    auto* trace = AddVectoredExceptionHandler(1, [](EXCEPTION_POINTERS* error) -> LONG
    {
        auto const* record = error->ExceptionRecord;
        if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
            std::cerr << "Ship Shape probe fault RVA " << std::hex
                << (reinterpret_cast<uintptr_t>(record->ExceptionAddress) - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))) << '\n';
        return EXCEPTION_CONTINUE_SEARCH;
    });
    int const status = RunBarrensNativeProbe(argc, argv, CheckShipShape, false);
    if (trace)
        RemoveVectoredExceptionHandler(trace);
    return status;
}
#endif
