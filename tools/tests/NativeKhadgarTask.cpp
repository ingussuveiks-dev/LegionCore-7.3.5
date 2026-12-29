#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "GroupMgr.h"
#include "ScenePackets.h"
#include <chrono>
#include <fstream>
#include <thread>

namespace KhadgarTask { void AddSC_talador_khadgar_task(); }
namespace HunterHunted { void AddSC_talador_hunter_hunted(); }

struct SceneInstancesTag
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(SceneInstancesTag);
};
template struct FixtureAccess<SceneInstancesTag, &Player::m_sceneInstanceID>;

struct LoadScryingStatusTag
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(LoadScryingStatusTag);
};
template struct FixtureAccess<LoadScryingStatusTag, &Player::_LoadQuestStatus>;

struct LoadScryingObjectivesTag
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(LoadScryingObjectivesTag);
};
template struct FixtureAccess<LoadScryingObjectivesTag, &Player::_LoadQuestStatusObjectives>;

namespace
{
constexpr uint32 Task = 35989, Spires = 36157, Flame = 35990;
constexpr uint32 MapId = 1116, KhadgarSpawn = 14620011, Khadgar = 83823, Menu = 16796;
constexpr uint32 AllianceScene = 825, HordeScene = 876, AllianceAura = 167768, HordeAura = 173155;
constexpr uint32 Blood = 35993, Eyes = 35994, Power = 36158, Dragon = 36000;
constexpr uint32 EyesScene = 840, EyesAura = 169316, EyesCredit = 169319, CastingOption = 1;
constexpr uint32 EyesObjective = 84690;

void ApplyMigration(char const* path)
{
    if (!path)
        return;
    std::ifstream input(path);
    Require(bool(input), "Missing staged Khadgar migration");
    std::string statement((std::istreambuf_iterator<char>(input)), {});
    for (auto part = statement.find(';'); part != std::string::npos; part = statement.find(';'))
    {
        WorldDatabase.DirectExecute(statement.substr(0, part).c_str());
        statement.erase(0, part + 1);
    }
}

void Load(char const* update, char const* hunterUpdate = nullptr, char const* kirinTorUpdate = nullptr,
    char const* foundryUpdate = nullptr, char const* prisonerUpdate = nullptr, char const* demonUpdate = nullptr)
{
    char const* powerUpdate = std::getenv("LEGION_NAGRAND_POWER_UPDATE");
    char const* highmaulUpdate = std::getenv("LEGION_HIGHMAUL_RING_UPDATE");
    char const* secondScryingUpdate = std::getenv("LEGION_KHADGAR_SECOND_SCRYING_UPDATE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=14620011");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35989,35990,35994,36000,36005,36006,36007,36009,36016,36017,37834,37836,37964)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(35989,35990,35994,36000,36005,36006,36007,36009,36016,36017,37836,37964)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=16796");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16796");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(14,15) AND SourceGroup=16796) OR "
        "(SourceTypeOrReferenceId=19 AND SourceEntry IN(35990,35991,35992,35993,35994,35998,36005,36016,36017,36158,37834,37836))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(825,840,841,845,853,857,858,876,879,950)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(825,840,845,876)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN(167842,169319,169470,169472,169473,169746,170076,170197,170199,170590,170610,174577,174588,178041,180336,180347,180348)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=25700051");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=233775");
    for (char const* table : {"creature_template", "conditions", "gossip_menu", "spell_scene", "spell_script_names", "gameobject", "gameobject_loot_template"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Khadgar migration requires isolated temporary tables");
    }
    // Keep INSERT IGNORE idempotent when the snapshot already contains released bindings.
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD UNIQUE KEY (spell_id, ScriptName)");
    ApplyMigration(update);
    ApplyMigration(std::getenv("LEGION_KHADGAR_CORES_UPDATE"));
    ApplyMigration(std::getenv("LEGION_KHADGAR_EYES_UPDATE"));
    if (powerUpdate || foundryUpdate || demonUpdate)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=230872");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts SELECT * FROM legion_world.areatrigger_scripts WHERE entry IN(7897,7956,8608)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_actions SELECT * FROM legion_world.areatrigger_actions WHERE entry IN(3227,3286,3899) AND customEntry IN(7897,7956,8608)");
        for (char const* table : {"gameobject_template", "areatrigger_scripts", "areatrigger_actions"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Power Unleashed migration requires isolated temporary tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE areatrigger_scripts ADD PRIMARY KEY (entry)");
        WorldDatabase.DirectExecute("ALTER TABLE areatrigger_actions ADD PRIMARY KEY (entry, id, customEntry)");
        ApplyMigration(powerUpdate);
    }
    if (highmaulUpdate)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(77428,79015)");
        auto table = WorldDatabase.Query("SHOW CREATE TABLE creature_loot_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Highmaul admission migration requires isolated loot data");
        ApplyMigration(highmaulUpdate);
    }
    ApplyMigration(secondScryingUpdate);
    if (hunterUpdate)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon");
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template_addon");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Hunter's prerequisites require a private quest addon");
        ApplyMigration(hunterUpdate);
    }
    ApplyMigration(kirinTorUpdate);
    ApplyMigration(foundryUpdate);
    ApplyMigration(prisonerUpdate);
    if (demonUpdate)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=180347");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_wdb SELECT * FROM legion_world.creature_template_wdb");
        for (char const* table : {"spell_target_position", "creature_template_wdb"})
        {
            auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
            Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Garona demon requires an isolated destination and health data");
        }
        ApplyMigration(demonUpdate);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos,
        " WHERE ID IN(35989,35990,35991,35992,35993,35994,35997,35998,36000,36004,36005,36006,36007,36009,36010,36012,36013,36014,36016,36017,36157,36158,37834,37836,37964,39019,39022)");
    LoadBarrensQuests(sql.c_str(), 27);
    auto links = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE ID IN(35989,35994,35997,35998,36005)");
    Require(links && links->GetRowCount() == 5, "The native follow-up quest relationships are missing");
    do
    {
        auto* fields = links->Fetch();
        int32 const quest = fields[0].GetInt32();
        uint32 const next = fields[1].GetUInt32();
        auto* nextQuest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(next));
        Require(nextQuest, "Khadgar's native follow-up changed");
        nextQuest->prevQuests.push_back(quest);
    } while (links->NextRow());

    sObjectMgr->LoadScriptNames();
    if (update)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        KhadgarTask::AddSC_talador_khadgar_task();
        if (hunterUpdate)
            HunterHunted::AddSC_talador_hunter_hunted();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadTrinityStrings();
    if (demonUpdate)
        sObjectMgr->LoadWDBCreatureTemplates();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    if (update)
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellScene();
    if (demonUpdate)
        sSpellMgr->LoadSpellTargetPositions();
    sScriptDataStore->LoadSpellScriptNames();
    if (update)
        sScriptDataStore->ValidateSpellScripts();

    ObjectAccessor::SetGuidSize(HighGuid::Creature, KhadgarSpawn + 64);
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360080);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(KhadgarSpawn + 1);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(359890000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{MapId, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void Open(LootPlayer& player, Creature& khadgar)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = khadgar.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Choose(LootPlayer& player, Creature& khadgar, uint32 option = 0)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = khadgar.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

uint32 Start(LootPlayer& player, Creature& khadgar, uint32 scene, uint32 aura, uint32 option = 0)
{
    Open(player, khadgar);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == Menu && menu.GetItem(option), "The native Khadgar gossip option is missing");
    Choose(player, khadgar, option);
    auto const& scenes = player.*Access(SceneInstancesTag{});
    Require(player.HasAura(aura) && scenes.size() == 1 && scenes.begin()->second == scene, "The native scene aura did not publish its matching scene");
    return scenes.begin()->first;
}

void Finish(LootPlayer& player, uint32 instance, bool cancel = false)
{
    WorldPackets::Scene::SceneInstance message{WorldPacket(cancel ? CMSG_SCENE_PLAYBACK_CANCELED : CMSG_SCENE_PLAYBACK_COMPLETE)};
    message.SceneInstanceID = instance;
    if (cancel)
        player.GetSession()->HandleScenePlaybackCanceled(message);
    else
        player.GetSession()->HandleScenePlaybackComplete(message);
}

void CheckIncomplete(LootPlayer& player, char const* stage, uint32 quest = Task)
{
    auto const status = player.GetQuestStatus(quest);
    auto const scenes = (player.*Access(SceneInstancesTag{})).size();
    bool const aura = player.HasAura(AllianceAura) || player.HasAura(HordeAura) || player.HasAura(EyesAura);
    if (status != QUEST_STATUS_INCOMPLETE || aura || scenes)
    {
        std::cerr << stage << " quest status=" << unsigned(status) << " intro aura=" << aura << " active scenes=" << scenes << '\n';
        Require(false, "An interrupted attempt must clean up without granting credit");
    }
}

struct TestParty
{
    TestParty(LootPlayer& first, LootPlayer& second, uint32 id) : Players{&first, &second}
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(id, 0);
        sGroupMgr->AddGroup(&Party);
        for (auto* player : Players)
        {
            player->SetGroup(&Party, 0);
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
        }
    }

    ~TestParty()
    {
        for (auto* player : Players)
            player->SetGroup(nullptr, 0);
        sGroupMgr->RemoveGroup(&Party);
    }

    LootPlayer* Players[2];
    Group Party;
};

void MoveVisitor(Map& map, LootPlayer& player, Position const& position)
{
    map.LoadGrid(position.GetPositionX(), position.GetPositionY());
    player.RemoveFromGrid();
    player.Relocate(position);
    map.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
}

void PrepareEyes(LootPlayer& player, Creature& khadgar, bool fixed, uint32 firstReward)
{
    Open(player, khadgar);
    if (fixed)
        Require(!player.PlayerTalkClass->GetGossipMenu().GetItem(CastingOption), "Scrying is visible without the accepted quest");
    Choose(player, khadgar, CastingOption);
    Require((player.*Access(SceneInstancesTag{})).empty(), "Scrying started before quest acceptance");
    for (uint32 preceding : {firstReward, firstReward == Blood ? Power : Blood})
    {
        Accept(player, khadgar, Eyes);
        Require(!player.IsActiveQuest(Eyes), "Eyes of the Archmage must require both actual preceding rewards");
        player.SetRewardedQuest(preceding);
    }
    Accept(player, khadgar, Eyes);
    CheckIncomplete(player, "Fresh scrying acceptance", Eyes);
    Accept(player, khadgar, Dragon);
    Require(!player.IsActiveQuest(Dragon), "Fugitive Dragon opened before the scrying quest reward");
}

PreparedQueryResult ReadSavedScrying(Player const& player, CharacterDatabaseStatements query)
{
    auto* statement = CharacterDatabase.GetPreparedStatement(query);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    PreparedQueryResult result;
    auto callback = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&](PreparedQueryResult rows) { result = std::move(rows); });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading persisted scrying data");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return result;
}

void CheckSavedEyes(Map& tower, Creature& khadgar, bool baseline)
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Scrying reload requires an isolated character schema");
    auto occupied = CharacterDatabase.Query("SELECT "
        "(SELECT COUNT(*) FROM character_queststatus WHERE guid IN(359897,359898)) + "
        "(SELECT COUNT(*) FROM character_queststatus_objectives WHERE guid IN(359897,359898))");
    Require(occupied && !occupied->Fetch()[0].GetUInt64(), "Scrying reload fixture IDs are already in use");
    struct SavedRows
    {
        ~SavedRows()
        {
            CharacterDatabase.DirectExecute("DELETE FROM character_queststatus_objectives WHERE guid=359898 AND quest=35994 AND account=0");
            CharacterDatabase.DirectExecute("DELETE FROM character_queststatus WHERE guid IN(359897,359898) AND quest=35994 AND account=0");
        }
    } rows;
    LootPlayer stale(KeepSession(tower, "Saved scrying without objective"), tower, 359897, khadgar.GetPosition());
    LootPlayer earned(KeepSession(tower, "Saved scrying with objective"), tower, 359898, khadgar.GetPosition());
    auto const* quest = sQuestDataStore->GetQuestTemplate(Eyes);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives().front().ObjectID == EyesObjective &&
        quest->GetObjectives().front().Amount == 1, "The native scrying objective is missing");
    CharacterDatabase.DirectPExecute("INSERT INTO character_queststatus (guid,quest,status,timer,account) "
        "VALUES (359897,35994,%u,0,0),(359898,35994,%u,0,0)", uint32(QUEST_STATUS_COMPLETE), uint32(QUEST_STATUS_COMPLETE));
    CharacterDatabase.DirectPExecute("INSERT INTO character_queststatus_objectives (guid,quest,objective,data,account) "
        "VALUES (359898,35994,%d,1,0)", int32(quest->GetObjectives().front().StorageIndex));

    for (auto* player : {&stale, &earned})
    {
        PrepareVisitor(*player, RACE_HUMAN);
        player->SetLevel(100);
        player->SetRewardedQuest(Blood);
        player->SetRewardedQuest(Power);
        (player->*Access(LoadScryingStatusTag{}))(ReadSavedScrying(*player, CHAR_SEL_CHARACTER_QUESTSTATUS));
        auto const slot = player->FindQuestSlot(Eyes);
        Require(slot < MAX_QUEST_LOG_SIZE && player->GetQuestStatus(Eyes) == QUEST_STATUS_COMPLETE &&
            (player->GetQuestSlotState(slot) & QUEST_STATE_COMPLETE), "The saved complete log entry failed to load");
        (player->*Access(LoadScryingObjectivesTag{}))(ReadSavedScrying(*player, CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES));
        bool const complete = player == &earned || baseline;
        Require(player->GetQuestObjectiveData(Eyes, EyesObjective) == (player == &earned ? 1 : 0) &&
            player->GetQuestStatus(Eyes) == (complete ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE) &&
            bool(player->GetQuestSlotState(slot) & QUEST_STATE_COMPLETE) == complete,
            "Scrying reload did not preserve or recover the expected saved progress");
        Open(*player, khadgar);
        Require(bool(player->PlayerTalkClass->GetGossipMenu().GetItem(CastingOption)) == !complete,
            "The casting option did not match the saved scrying progress");
    }
    Require(earned.CanRewardQuest(quest, false), "Reloading earned scrying credit prevented the reward");
}

void RewardEyes(LootPlayer& player, Creature& khadgar)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = khadgar.GetGUID();
    reward.QuestID = Eyes;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void CheckEyes(Map& tower, Creature& khadgar, bool fixed)
{
    auto const* scrying = sSpellMgr->GetSpellScene(EyesScene);
    Require(scrying && scrying->SceneScriptPackageID == 997, "The native scrying package is missing");
    LootPlayer alliance(KeepSession(tower, "Alliance scrying player"), tower, 359894, khadgar.GetPosition());
    LootPlayer horde(KeepSession(tower, "Horde scrying player"), tower, 359895, khadgar.GetPosition());
    LootPlayer observer(KeepSession(tower, "Scrying group observer"), tower, 359896, khadgar.GetPosition());
    for (auto* player : {&alliance, &horde, &observer})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        PrepareEyes(*player, khadgar, fixed, player == &horde ? Power : Blood);
    }
    if (!fixed)
    {
        Open(alliance, khadgar);
        Require(alliance.PlayerTalkClass->GetGossipMenu().GetItem(CastingOption), "Original casting gossip is missing from the baseline");
        Choose(alliance, khadgar, CastingOption);
        CheckIncomplete(alliance, "Baseline casting option", Eyes);
        std::cout << "EXPECTED COUNTERFACTUAL the native Eyes casting option did not publish package 997\n";
        return;
    }

    bool const savedBaseline = std::getenv("LEGION_KHADGAR_EYES_SAVE_BASELINE") != nullptr;
    CheckSavedEyes(tower, khadgar, savedBaseline);
    observer.CompleteQuest(Eyes);
    Require(observer.GetQuestObjectiveData(Eyes, EyesObjective) == 0, "The legacy status fixture unexpectedly earned scrying credit");
    RewardEyes(observer, khadgar);
    if (savedBaseline)
    {
        Require(observer.GetQuestRewardStatus(Eyes), "The retained baseline did not reproduce a reward without scrying");
        std::cout << "EXPECTED COUNTERFACTUAL a saved complete entry had no casting option, and an equivalent online entry was rewarded without scrying\n";
        return;
    }
    CheckIncomplete(observer, "Reward request on an old complete entry", Eyes);
    Require(!observer.GetQuestRewardStatus(Eyes), "Khadgar rewarded the old entry without scrying");
    std::cout << "PASS 35994 saved incomplete recovery, saved earned objective and online reward guard\n";

    alliance.CastSpell(&alliance, EyesCredit, true);
    Tick(alliance, 20);
    CheckIncomplete(alliance, "Direct scrying credit spell", Eyes);
    auto scene = Start(alliance, khadgar, EyesScene, EyesAura, CastingOption);
    WorldPackets::Scene::SceneTriggerEvent forged{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    forged.SceneInstanceID = scene;
    forged.Event = "complete";
    alliance.GetSession()->HandleSceneTriggerEvent(forged);
    Require(alliance.HasAura(EyesAura) && alliance.GetQuestStatus(Eyes) == QUEST_STATUS_INCOMPLETE,
        "A named trigger must leave the active scrying scene incomplete");
    Finish(alliance, scene, true);
    CheckIncomplete(alliance, "Canceled scrying playback", Eyes);
    scene = Start(alliance, khadgar, EyesScene, EyesAura, CastingOption);
    Finish(alliance, scene);
    CheckIncomplete(alliance, "Premature scrying completion", Eyes);
    scene = Start(alliance, khadgar, EyesScene, EyesAura, CastingOption);
    sScriptMgr->OnPlayerBeforeLogout(&alliance);
    khadgar.AI()->UpdateAI(1000);
    Finish(alliance, scene);
    CheckIncomplete(alliance, "Scrying logout", Eyes);

    scene = Start(observer, khadgar, EyesScene, EyesAura, CastingOption);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = observer.FindQuestSlot(Eyes);
    observer.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!observer.IsActiveQuest(Eyes), "The scrying attempt did not abandon");
    Accept(observer, khadgar, Eyes);
    khadgar.AI()->UpdateAI(1000);
    Finish(observer, scene);
    CheckIncomplete(observer, "Canceled scrying attempt followed by another acceptance", Eyes);
    TestParty party(alliance, observer, Eyes);
    auto const allianceInstance = Start(alliance, khadgar, EyesScene, EyesAura, CastingOption);
    auto const hordeInstance = Start(horde, khadgar, EyesScene, EyesAura, CastingOption);
    Open(alliance, khadgar);
    Choose(alliance, khadgar, CastingOption);
    Require((alliance.*Access(SceneInstancesTag{})).count(allianceInstance) == 1 &&
        (alliance.*Access(SceneInstancesTag{})).size() == 1, "Repeated casting gossip restarted the player's scene");
    Finish(horde, allianceInstance);
    Require(horde.HasAura(EyesAura), "A foreign scene instance ended a player's scrying");
    MoveVisitor(tower, alliance, {3181.96f, 780.837f, 78.1299f, 0.0f});
    khadgar.AI()->UpdateAI(1000);
    Require(alliance.HasAura(EyesAura), "Moving to the original outdoor scene location canceled playback");

    std::cout << "POINT both first scrying scenes are active, waiting for the authored duration" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(53));
    for (auto const& [player, instance] : {std::pair{&alliance, allianceInstance}, std::pair{&horde, hordeInstance}})
    {
        Finish(*player, instance);
        Finish(*player, instance);
        Tick(*player, 20);
        Require(player->GetQuestStatus(Eyes) == QUEST_STATUS_COMPLETE && !player->HasAura(EyesAura) &&
            (player->*Access(SceneInstancesTag{})).empty(), "Scrying playback did not award the native objective with cleanup");
        MoveVisitor(tower, *player, khadgar.GetPosition());
        Open(*player, khadgar);
        Require(!player->PlayerTalkClass->GetGossipMenu().GetItem(CastingOption), "Completed scrying remained selectable");
        RewardEyes(*player, khadgar);
        Require(player->GetQuestRewardStatus(Eyes), "Khadgar did not reward the completed Eyes quest");
        Accept(*player, khadgar, Dragon);
        Require(player->IsActiveQuest(Dragon), "Fugitive Dragon did not open after the scrying reward");
    }
    CheckIncomplete(observer, "Nearby group member without scrying playback", Eyes);
    std::cout << "PASS 35994 both handoffs and factions, original casting scene, native turn-in and Fugitive Dragon admission\n";
}

void RewardRing(LootPlayer& player, Creature& khadgar)
{
    uint32 item = 0;
    auto const* choices = sDB2Manager.GetQuestPackageItems(607);
    Require(choices && !choices->empty(), "The original Khadgar ring reward package is missing");
    for (auto const* choice : *choices)
        if (player.CanSelectQuestPackageItem(choice))
        {
            item = choice->ItemID;
            break;
        }
    Require(item, "The player has no eligible ring in package 607");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = khadgar.GetGUID();
    reward.QuestID = Task;
    reward.ItemChoiceID = item;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Task) && player.GetItemCount(item) == 1, "Khadgar did not grant exactly one native reward choice");
    Accept(player, khadgar, Flame);
    Require(player.IsActiveQuest(Flame), "Core of Flame did not open after Khadgar's Task");
}

void Check()
{
    auto const* update = std::getenv("LEGION_KHADGAR_TASK_UPDATE");
    Load(update);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "The restored Zangarra Khadgar placement is missing");
    Map tower(MapId, 320, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    Require(khadgar, "The original Zangarra actor did not publish");
    if (std::getenv("LEGION_KHADGAR_EYES_TEST"))
    {
        CheckEyes(tower, *khadgar, bool(std::getenv("LEGION_KHADGAR_EYES_UPDATE")));
        return;
    }
    auto const* allyScene = sSpellMgr->GetSpellScene(AllianceScene);
    auto const* hordeScene = sSpellMgr->GetSpellScene(HordeScene);
    Require(allyScene && allyScene->SceneScriptPackageID == 977 && hordeScene && hordeScene->SceneScriptPackageID == 1027,
        "The native faction-specific scene packages were replaced");

    LootPlayer alliance(KeepSession(tower, "Alliance ring player"), tower, 359891, khadgar->GetPosition());
    LootPlayer horde(KeepSession(tower, "Horde ring player"), tower, 359892, khadgar->GetPosition());
    LootPlayer partner(KeepSession(tower, "Khadgar group observer"), tower, 359893, khadgar->GetPosition());
    for (auto* player : {&alliance, &horde, &partner})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->SetUInt32Value(PLAYER_FIELD_CURRENT_SPEC_ID, SPEC_WARRIOR_ARMS);
        player->SetLootSpecID(SPEC_WARRIOR_ARMS);
        Accept(*player, *khadgar, Task);
        Require(!player->IsActiveQuest(Task), "The actual preceding Skyreach reward is required");
        if (update)
        {
            Open(*player, *khadgar);
            Require(!player->PlayerTalkClass->GetGossipMenu().GetItem(0), "The plan option is available without the quest");
            Choose(*player, *khadgar);
            Require((player->*Access(SceneInstancesTag{})).empty(), "An ineligible selection opened the scene");
        }
        player->SetRewardedQuest(Spires);
        Accept(*player, *khadgar, Task);
        CheckIncomplete(*player, "Fresh acceptance");
    }

    if (!update)
    {
        Open(alliance, *khadgar);
        Require(alliance.PlayerTalkClass->GetGossipMenu().GetItem(0), "Original plan gossip is missing from the baseline");
        Choose(alliance, *khadgar);
        CheckIncomplete(alliance, "Baseline gossip");
        std::cout << "EXPECTED COUNTERFACTUAL the native Khadgar option had no scene or credit binding\n";
        return;
    }

    alliance.CastSpell(&alliance, 167842, true);
    Tick(alliance, 20);
    CheckIncomplete(alliance, "Direct native credit spell without a scene");
    auto scene = Start(alliance, *khadgar, AllianceScene, AllianceAura);
    WorldPackets::Scene::SceneTriggerEvent forged{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    forged.SceneInstanceID = scene;
    forged.Event = "complete";
    alliance.GetSession()->HandleSceneTriggerEvent(forged);
    Require(alliance.HasAura(AllianceAura) && alliance.GetQuestStatus(Task) == QUEST_STATUS_INCOMPLETE, "A named event is only a scene trigger");
    Finish(alliance, scene, true);
    CheckIncomplete(alliance, "Canceled playback");
    scene = Start(alliance, *khadgar, AllianceScene, AllianceAura);
    Finish(alliance, scene);
    CheckIncomplete(alliance, "Premature completion");
    scene = Start(alliance, *khadgar, AllianceScene, AllianceAura);
    sScriptMgr->OnPlayerBeforeLogout(&alliance);
    khadgar->AI()->UpdateAI(1000);
    Finish(alliance, scene);
    CheckIncomplete(alliance, "Before logout");

    scene = Start(partner, *khadgar, AllianceScene, AllianceAura);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = partner.FindQuestSlot(Task);
    partner.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!partner.IsActiveQuest(Task), "The original abandon packet did not remove the accepted attempt");
    Accept(partner, *khadgar, Task);
    khadgar->AI()->UpdateAI(1000);
    Finish(partner, scene);
    CheckIncomplete(partner, "Abandoned scene followed by another acceptance");

    TestParty party(alliance, partner, Task);

    auto const allianceInstance = Start(alliance, *khadgar, AllianceScene, AllianceAura);
    auto const hordeInstance = Start(horde, *khadgar, HordeScene, HordeAura);
    Open(alliance, *khadgar);
    Choose(alliance, *khadgar);
    Require((alliance.*Access(SceneInstancesTag{})).count(allianceInstance) == 1 &&
        (alliance.*Access(SceneInstancesTag{})).size() == 1, "A repeated selection replayed the scene");
    Finish(horde, allianceInstance);
    Require(horde.HasAura(HordeAura), "A foreign instance ID ended the Horde scene");
    std::cout << "POINT both native faction scenes are active, waiting for the authored duration" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(98));
    for (auto const& [player, instance] : {std::pair{&alliance, allianceInstance}, std::pair{&horde, hordeInstance}})
    {
        Finish(*player, instance);
        Finish(*player, instance);
        Tick(*player, 20);
        Require(player->GetQuestStatus(Task) == QUEST_STATUS_COMPLETE && !player->HasAura(AllianceAura) && !player->HasAura(HordeAura),
            "Matching playback completion must award the native objective and remove the intro aura");
        RewardRing(*player, *khadgar);
    }
    CheckIncomplete(partner, "Nearby group participant without playback");
    std::cout << "PASS 35989 both original scenes and reward choices, cancellation, stale packets, abandonment and group isolation\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Check, false); }
