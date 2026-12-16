#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"
#include "GameObjectPackets.h"
#include "ScenePackets.h"

#include <fstream>

void AddSC_the_jade_forest();

struct ChoSceneInstances
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(ChoSceneInstances);
};
template struct FixtureAccess<ChoSceneInstances, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 31121, Credit = 63114, Scene = 106;
constexpr uint32 Cho = 55768, ChoSpawn = 372244, Teapot = 212900, TeapotSpawn = 85772;

void ApplyMigration()
{
    std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
    Require(input.good(), "Expected the actual Cho migration path");
    std::string sql, line;
    while (std::getline(input, line))
        if (line.rfind("--", 0) != 0)
            sql += line + '\n';

    std::istringstream commands(sql);
    for (std::string command; std::getline(commands, command, ';');)
        if (command.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(command.c_str());
}

void LoadChoInputs(bool baseline)
{
    std::string query =
#include "NativeEchoesOfDeathwing.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29822,31121) ORDER BY ID");
    LoadBarrensQuests(query.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=870 AND guid=372244");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=870 AND guid=85772");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=212900");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN (106,218)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_scene ADD PRIMARY KEY (SceneScriptPackageID, MiscValue), ADD UNIQUE KEY (MiscValue)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=106");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31121");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31121");
    if (!baseline)
    {
        ApplyMigration();
        ApplyMigration();
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    if (!baseline)
    {
        // Only these scripts are dispatched after the fixture's temporary bindings replace the world values.
        using ScriptNames = std::remove_const_t<std::remove_reference_t<decltype(sObjectMgr->GetAllScriptNames())>>;
        const_cast<ScriptNames&>(sObjectMgr->GetAllScriptNames()).clear();
        sObjectMgr->LoadScriptNames();
        sSpellMgr->LoadSpellScene();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_the_jade_forest();
        sScriptMgr->SwapScriptContext(true);
        auto scene = sSpellMgr->GetSpellScene(Scene);
        Require(scene && scene->SceneScriptPackageID == 147 && scene->scriptID, "The native scene package or callback was not loaded");
    }
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
    HashMapHolder<GameObject>::SetSize(TeapotSpawn + 1);
}

void CheckChoTea()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    LoadChoInputs(baseline);
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetCreatureData(ChoSpawn);
    Require(placement && placement->id == Cho && placement->mapid == Pandaria, "The original Cho placement was missing");
    auto session = new WorldSession(0, "Cho tea probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2877131, Position(placement->posX, placement->posY, placement->posZ, placement->orientation));
    player.GetMotionMaster()->Initialize();
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(80);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(29822);

    auto cho = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, Cho, ChoSpawn));
    Require(cho && cho->hasQuest(QuestId) && cho->hasInvolvedQuest(QuestId), "The original Cho did not publish both quest relations");
    auto teapotPlacement = sObjectMgr->GetGOData(TeapotSpawn);
    Require(teapotPlacement && teapotPlacement->id == Teapot, "The original teapot placement was missing");
    map.LoadGrid(teapotPlacement->posX, teapotPlacement->posY);
    auto teapot = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Pandaria, Teapot, TeapotSpawn));
    Require(teapot, "The original teapot failed grid loading");
    teapot->Update(100);

    auto use = [&]
    {
        Move(player, teapot->GetPosition());
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
        WorldPackets::GameObject::GameObjectUse drink{WorldPacket(CMSG_GAME_OBJ_USE)};
        drink.Guid = teapot->GetGUID();
        session->HandleGameObjectUse(drink);
        Tick(player, 200);
    };
    auto accept = [&]
    {
        Move(player, cho->GetPosition());
        Accept(player, *cho, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The real Cho offer failed");
    };

    if (!baseline)
    {
        use();
        Require(!player.HasSceneStatus(Scene, SCENE_LAUNCH), "The teapot offered a scene without an accepted quest");
    }
    accept();
    use();
    Require(player.HasAura(123246), "The teapot did not apply its original aura");
    if (baseline)
    {
        Require(!player.HasSceneStatus(Scene, SCENE_LAUNCH) && !player.GetQuestObjectiveData(QuestId, Credit),
            "The baseline no longer reproduces the missing scene");
        std::cout << "EXPECTED COUNTERFACTUAL: the original teapot casts its aura without scene or quest credit.\n";
        return;
    }

    Require(player.HasSceneStatus(Scene, SCENE_LAUNCH) && !player.GetQuestObjectiveData(QuestId, Credit),
        "The native scene was not published or the drink awarded early credit");
    auto activeScene = [&]
    {
        uint32 instance = 0;
        for (auto const& scene : player.*Access(ChoSceneInstances{}))
            if (scene.second == Scene)
                instance = std::max(instance, scene.first);
        return instance;
    };
    auto complete = [&](uint32 instance)
    {
        WorldPackets::Scene::SceneInstance presentation{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
        presentation.SceneInstanceID = instance;
        session->HandleScenePlaybackComplete(presentation);
    };
    uint32 const original = activeScene();
    Require(original, "No scene instance was issued");
    use();
    Require(activeScene() == original, "Repeated drinking restarted the active scene");
    WorldPackets::Scene::SceneTriggerEvent signal{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    signal.SceneInstanceID = original;
    signal.Event = "complete";
    session->HandleSceneTriggerEvent(signal);
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "An ordinary scene trigger was credited as playback completion");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    session->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The original attempt was not abandoned");
    accept();
    complete(original);
    Require(!player.GetQuestObjectiveData(QuestId, Credit), "The abandoned scene credited the new quest attempt");
    use();
    uint32 const retry = activeScene();
    Require(retry > original, "Reacceptance did not publish a new scene");
    complete(retry);
    Require(!player.HasAura(123246) && player.GetQuestObjectiveData(QuestId, Credit) == 1 &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The native scene completion did not advance Cho's quest exactly once");
    complete(retry);
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 1, "A duplicate scene completion was credited");
    Move(player, cho->GetPosition());
    Reward(player, *cho, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "Cho did not issue the ordinary quest reward");
    std::cout << "PASS Cho: original object, native scene completion, exactly one objective and ordinary Cho reward.\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckChoTea, false); }
